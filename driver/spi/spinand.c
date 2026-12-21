#include <stdint.h>
#include "spinand.h"
#include "cmn.h"
#include "spinor.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "printf.h"
#include "boot.h"
#include "board.h"

/* nand org info, will be updated during boot */
int spinand_page_size_shift = 11; //2KB
int spinand_blk_size_shift = 17; //128KB
int spinand_oob_size_shift = 6; //64Byte
int spinand_oob_len = 1;
int spinand_planes = 1;
int spinand_eraseblock_no;
u8 oob_buf[512]; /* Put this stack variable into the global variable for reset boot scene */
/*
 * logic to physical block mapping table, i is logic blk num,
 * map_table[i] is the corresponding GOOD physical blk num.
 * currently we just support 16 logic blk.
 */

static int spinand_qmode = 0;
struct spinand_device spinand;

static struct part_map part_infos[MAX_PARTITION_NUM] = {
#ifdef CONFIG_MANAGE_AB
	PART_MAP(0, 0,                        SLOT_SIZE_NAND_SBL),
	PART_MAP(0, (0 + SLOT_SIZE_NAND_SBL), SLOT_SIZE_NAND_SBL),
	PART_MAP(0, FLASH_BASE_ADDR_NAND_METADATA,                             SLOT_SIZE_NAND_METADATA),
	PART_MAP(0, (FLASH_BASE_ADDR_NAND_METADATA + SLOT_SIZE_NAND_METADATA), SLOT_SIZE_NAND_METADATA),
	PART_MAP(0, 0, 0),
	PART_MAP(0, 0, 0),
	PART_MAP(0, 0, 0),
	PART_MAP(0, 0, 0),
#else
	PART_MAP(0, 0,                        SLOT_SIZE_NAND_SBL),
	PART_MAP(0, FLASH_BASE_ADDR_NAND_METADATA,                             SLOT_SIZE_NAND_METADATA),
	PART_MAP(0, (FLASH_BASE_ADDR_NAND_METADATA + SLOT_SIZE_NAND_METADATA), SLOT_SIZE_NAND_METADATA),
	PART_MAP(0, 0, 0),
	PART_MAP(0, 0, 0),
#endif
};
/* Packed block mapping table with exact bit-width based on SPINAND_MAX_LOGIC_BLK */
/* Calculate minimum bits needed: ceil(log2(SPINAND_MAX_LOGIC_BLK)) */
/* Uses GCC builtin: bits = 32 - __builtin_clz(max_value - 1) */
#define BITS_PER_ENTRY \
	(((SPINAND_MAX_LOGIC_BLK <= 1) ? 1 : \
	 (32 - __builtin_clz(SPINAND_MAX_LOGIC_BLK - 1))) + 1)

#define BLOCK_MAP_SIZE  (((SPINAND_MAX_LOGIC_BLK * BITS_PER_ENTRY + 7) / 8) + MAX_PARTITION_NUM) // extra space for partition separation
#define BLOCK_MAP_MASK  ((1U << BITS_PER_ENTRY) - 1) /* unassigned = all bits set */

static uint8_t block_map_table[BLOCK_MAP_SIZE];

static struct spinand_ctrl_ops spinand_default_ctrl_ops =
		SPINAND_CTRL_OPS(SPINAND_1S,
			SPINAND_RESET_OP,
			SPINAND_GET_FEATURE_OP(0, NULL),
			SPINAND_SET_FEATURE_OP(0, NULL),
			SPINAND_WR_EN_DIS_OP(1),
			SPINAND_BLK_ERASE_OP(0),
			SPINAND_PAGE_READ_OP(0),
			SPINAND_PROG_EXEC_OP(0));

static struct spinand_data_ops spinand_default_data_ops =
		SPINAND_DATA_OPS(
			SPINAND_PAGE_READ_FROM_CACHE_OP(0, 1, NULL, 0),
			SPINAND_PROG_LOAD(0, NULL, 0),
			SPINAND_PROG_LOAD(0, NULL, 0));

static struct spinand_data_ops spinand_data_ops_quad_sdr =
		SPINAND_DATA_OPS(
			SPINAND_PAGE_READ_FROM_CACHE_X4_OP(0, 1, NULL, 0),
			SPINAND_PROG_LOAD_X4(0, NULL, 0),
			SPINAND_PROG_LOAD_X4(0, NULL, 0));

static struct spinand_ctrl_ops spinand_ctrl_ops_octal_dtr =
		SPINAND_CTRL_OPS(SPINAND_8D,
			SPINAND_RESET_OP_OCTAL_DTR,
			SPINAND_GET_FEATURE_OP_OCTAL_DTR(0, NULL),
			SPINAND_SET_FEATURE_OP_OCTAL_DTR(0, NULL),
			SPINAND_WR_EN_DIS_OP_OCTAL_DTR(1),
			SPINAND_BLK_ERASE_OP_OCTAL_DTR(0),
			SPINAND_PAGE_READ_OP_OCTAL_DTR(0),
			SPINAND_PROG_EXEC_OP_OCTAL_DTR(0));

static struct spinand_data_ops spinand_data_ops_octal_dtr =
		SPINAND_DATA_OPS(
				SPINAND_PAGE_READ_FROM_CACHE_OCTALIO_DTR_OP(0, 24, NULL, 0),
				SPINAND_PROG_LOAD_OCTALIO_DTR(1, 0, NULL, 0),
				SPINAND_PROG_LOAD_OCTALIO_DTR(0, 0, NULL, 0));


int spinand_init_part_info(u32 part2_phy_start, u32 part3_phy_start, u32 part4_phy_start, u32 part5_phy_start)
{
	memset((void *)block_map_table, 0xffU, BLOCK_MAP_SIZE);
#ifdef CONFIG_MANAGE_AB
	if (part2_phy_start != 0 || part3_phy_start != 0 || part4_phy_start != 0 || part5_phy_start != 0) {
		if (part2_phy_start < (part_infos[3].phy_start + part_infos[3].len) || part3_phy_start < (part_infos[3].phy_start + part_infos[3].len)
			|| part3_phy_start < part2_phy_start
			|| part4_phy_start < part3_phy_start || part5_phy_start < part4_phy_start) {
			printf("%s failed: part phy:0x%x 0x%x 0x%x 0x%x\n", __func__, part2_phy_start, part3_phy_start, part4_phy_start, part5_phy_start);
			return -1;
		}
	}
	part_infos[4].phy_start = part2_phy_start;
	part_infos[4].len       = part3_phy_start - part2_phy_start;
	part_infos[5].phy_start = part3_phy_start;
	part_infos[5].len       = part3_phy_start - part2_phy_start;

	part_infos[6].phy_start = part4_phy_start;
	part_infos[6].len       = part5_phy_start - part4_phy_start;
	part_infos[7].phy_start = part5_phy_start;
	part_infos[7].len       = part5_phy_start - part4_phy_start;

	part_infos[0].nBlock    = part_infos[0].len >> spinand_blk_size_shift;
	part_infos[1].nBlock    = part_infos[1].len >> spinand_blk_size_shift;
	part_infos[2].nBlock    = part_infos[2].len >> spinand_blk_size_shift;
	part_infos[3].nBlock    = part_infos[3].len >> spinand_blk_size_shift;

	part_infos[4].nBlock    = part_infos[4].len >> spinand_blk_size_shift;
	part_infos[5].nBlock    = part_infos[5].len >> spinand_blk_size_shift;

	part_infos[6].nBlock    = part_infos[6].len >> spinand_blk_size_shift;
	part_infos[7].nBlock    = part_infos[7].len >> spinand_blk_size_shift;
#else
	if (part2_phy_start != 0 || part3_phy_start != 0 || part4_phy_start != 0) {
		if (part2_phy_start < (part_infos[2].phy_start + part_infos[2].len)
			|| part3_phy_start < part2_phy_start
			|| part4_phy_start < part3_phy_start) {
			printf("%s failed: part phy:0x%x 0x%x 0x%x\n", __func__, part2_phy_start, part3_phy_start, part4_phy_start);
			return -1;
		}
	}
	part_infos[3].phy_start = part2_phy_start;
	part_infos[3].len       = part3_phy_start - part2_phy_start;
	part_infos[4].phy_start = part3_phy_start;
	part_infos[4].len       = part4_phy_start - part3_phy_start;

	part_infos[0].nBlock    = part_infos[0].len >> spinand_blk_size_shift;
	part_infos[1].nBlock    = part_infos[1].len >> spinand_blk_size_shift;
	part_infos[2].nBlock    = part_infos[2].len >> spinand_blk_size_shift;

	part_infos[3].nBlock    = part_infos[3].len >> spinand_blk_size_shift;
	part_infos[4].nBlock    = part_infos[4].len >> spinand_blk_size_shift;
#endif

	return 0;
}

static uint16_t get_block_map(uint32_t idx)
{
	uint32_t bit_offset = idx * BITS_PER_ENTRY;
	uint32_t byte_idx = bit_offset / 8;
	uint32_t shift = bit_offset % 8;
	uint32_t val = 0;

	/* Determine bytes needed based on shift + BITS_PER_ENTRY */
	if (shift + BITS_PER_ENTRY <= 8) {
		/* Fully within one byte */
		if (byte_idx >= BLOCK_MAP_SIZE) {
			printf("get_block_map: index %u out of bounds\n", idx);
			return BLOCK_MAP_MASK; /* Out of bounds, return unassigned */
		}
		val = block_map_table[byte_idx];
	} else if (shift + BITS_PER_ENTRY <= 16) {
		/* Spans 2 bytes */
		if (byte_idx + 1 >= BLOCK_MAP_SIZE) {
			printf("get_block_map: index %u out of bounds\n", idx);
			return BLOCK_MAP_MASK; /* Out of bounds, return unassigned */
		}
		val = ((uint32_t)block_map_table[byte_idx] |
		       ((uint32_t)block_map_table[byte_idx+1] << 8));
	} else if (shift + BITS_PER_ENTRY <= 24) {
		/* Spans 3 bytes */
		if (byte_idx + 2 >= BLOCK_MAP_SIZE) {
			printf("get_block_map: index %u out of bounds\n", idx);
			return BLOCK_MAP_MASK; /* Out of bounds, return unassigned */
		}
		val = ((uint32_t)block_map_table[byte_idx] |
		       ((uint32_t)block_map_table[byte_idx+1] << 8) |
		       ((uint32_t)block_map_table[byte_idx+2] << 16));
	} else {
		/* Spans 4 bytes */
		if (byte_idx + 3 >= BLOCK_MAP_SIZE) {
			printf("get_block_map: index %u out of bounds\n", idx);
			return BLOCK_MAP_MASK; /* Out of bounds, return unassigned */
		}
		val = ((uint32_t)block_map_table[byte_idx] |
		       ((uint32_t)block_map_table[byte_idx+1] << 8) |
		       ((uint32_t)block_map_table[byte_idx+2] << 16) |
		       ((uint32_t)block_map_table[byte_idx+3] << 24));
	}

	return (val >> shift) & BLOCK_MAP_MASK;
}

static void set_block_map(uint32_t idx, uint16_t val)
{
	uint32_t bit_offset = idx * BITS_PER_ENTRY;
	uint32_t byte_idx = bit_offset / 8;
	uint32_t shift = bit_offset % 8;
	uint32_t temp = 0;
	int bytes_needed;

	/* Determine bytes needed based on shift + BITS_PER_ENTRY */
	if (shift + BITS_PER_ENTRY <= 8) {
		bytes_needed = 1;
	} else if (shift + BITS_PER_ENTRY <= 16) {
		bytes_needed = 2;
	} else if (shift + BITS_PER_ENTRY <= 24) {
		bytes_needed = 3;
	} else {
		bytes_needed = 4;
	}
	if (byte_idx + bytes_needed - 1 >= BLOCK_MAP_SIZE) {
		printf("set_block_map: index %u out of bounds\n", idx);
		return; /* Out of bounds, do nothing */
	}
	for (int i = 0; i < bytes_needed; i++)
		temp |= ((uint32_t)block_map_table[byte_idx + i] << (i * 8));

	temp = (temp & ~(BLOCK_MAP_MASK << shift)) | ((val & BLOCK_MAP_MASK) << shift);

	for (int i = 0; i < bytes_needed; i++)
		block_map_table[byte_idx + i] = (temp >> (i * 8)) & 0xFF;
}

static void spinand_bbt_init(void)
{
	memset((void *)block_map_table, 0xffU, BLOCK_MAP_SIZE);
	memset((void *)part_infos, 0U, sizeof(part_infos));
}

int spinand_part_info_init(struct storage_partition *safety_parts, u32 s_nparts, struct storage_partition *main_parts, u32 m_nparts)
{
	u32 i, j = 0;

	spinand_bbt_init();
	debug("spinand_part_info_init start\n");
	if (s_nparts + m_nparts > MAX_PARTITION_NUM) {
		printf("Partition count exceeds maximum mapping limit\n");
		return -1;
	}
	if (safety_parts != NULL) {
		for (i = 0; i < s_nparts; i++) {
			if (safety_parts[i].size != 0) {
				strncpy((char *)part_infos[j].name,
					(const char *)safety_parts[i].name, MAX_LEN_PARTITION_NAME);
				part_infos[j].nBlock =
					(u32)(safety_parts[i].size >> spinand_blk_size_shift);
				part_infos[j].phy_start =
					(u32)(safety_parts[i].offset);
				part_infos[j].len =
					(u32)(safety_parts[i].size);
				//debug("part_infos[%u]: name=%s nBlock=0x%x phy_start=0x%x len=0x%x\n", j, part_infos[j].name, part_infos[j].nBlock, part_infos[j].phy_start, part_infos[j].len);
				j++;
			}
		}
	}
	if (main_parts != NULL) {
		for (i = 0; i < m_nparts; i++) {
			if (main_parts[i].size != 0) {
				strncpy((char *)part_infos[j].name,
					(const char *)main_parts[i].name, MAX_LEN_PARTITION_NAME);
				part_infos[j].nBlock =
					(u32)(main_parts[i].size >> spinand_blk_size_shift);
				part_infos[j].phy_start =
					(u32)(main_parts[i].offset);
				part_infos[j].len =
					(u32)(main_parts[i].size);
				//debug("part_infos[%u]: name=%s nBlock=0x%x phy_start=0x%x len=0x%x\n", j, part_infos[j].name, part_infos[j].nBlock, part_infos[j].phy_start, part_infos[j].len);
				j++;
			}
		}
	}
	if(j == 0) {
		printf("No partition info found!\n");
		return -1;
	}
	return 0;
}

struct part_map *spinand_get_partition(u8* part_name)
{
	int i;

	for (i = 0; i < MAX_PARTITION_NUM; i++) {
		if (strcmp((const char *)part_infos[i].name, (const char *)part_name) == 0) {
			return &part_infos[i];
		}
	}
	return NULL;
}

static int spinand_read_reg_op(u32 flash_type, u8 reg, u8 *val)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.get_feature;
	op.data.buf.out = val;
	ax_memset(&op.addr.val, reg, op.addr.nbytes);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_write_reg_op(u32 flash_type, u8 reg, u8 val)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.set_feature;
	op.data.buf.out = &val;
	ax_memset(&op.addr.val, reg, op.addr.nbytes);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_read_status(u32 flash_type, u8 *status)
{
	return spinand_read_reg_op(flash_type, REG_STATUS, status);
}

int spinand_upd_cfg(u32 flash_type, u8 mask, u8 val)
{
	int ret;
	u8 cfg;

	ret = spinand_read_reg_op(flash_type, REG_CFG, &cfg);
	if (ret)
		return ret;

	cfg &= ~mask;
	cfg |= val;

	ret = spinand_write_reg_op(flash_type, REG_CFG, cfg);
	if (ret)
		return ret;

	return 0;
}

static int spinand_load_page_op(u32 flash_type, u32 row)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.page_read;
	if(op.cmd.nbytes == 1 && op.cmd.dtr == 1) { //fix: dtr read, need to adjust row value and cmd opcode according to W35N04 spec.
		op.cmd.opcode = op.cmd.opcode << 8U;
		op.cmd.opcode &= 0xff00U;
		op.cmd.opcode |= (u16)(((row) >> 15U) & 0xffU);
		op.cmd.nbytes = 2;
		op.addr.nbytes = 2;
		row = row & 0x7fffU;
	}
	op.addr.val = row;
	return spi_mem_exec_op(flash_type, &op);
}

static int fls(int x)
{
	int r = 32;

	if (!x)
		return 0;
	if (!(x & 0xffff0000u)) {
		x <<= 16;
		r -= 16;
	}
	if (!(x & 0xff000000u)) {
		x <<= 8;
		r -= 8;
	}
	if (!(x & 0xf0000000u)) {
		x <<= 4;
		r -= 4;
	}
	if (!(x & 0xc0000000u)) {
		x <<= 2;
		r -= 2;
	}
	if (!(x & 0x80000000u)) {
		x <<= 1;
		r -= 1;
	}
	return r;
}

static void spinand_cache_op_adjust_colum(u32 *column)
{
	unsigned int shift;

	if (spinand_planes < 2)
		return;

	/* The plane number is passed in MSB just above the column address */
	shift = fls(1 << spinand_page_size_shift);
	*column |= ((spinand_eraseblock_no % spinand_planes) << shift);
	//info("shift=%d, col=0x%x\r\n", shift, *column);
}

static int spinand_read_from_cache_op(u32 flash_type, u8 *pbuf, u32 column, u32 nbytes)
{
	struct spi_mem_op op = spinand.data_ops->read_cache;
	int ret;

	spinand_cache_op_adjust_colum(&column);
	op.addr.val = column;
	/*
	 * Some controllers are limited in term of max RX data size. In this
	 * case, just repeat the READ_CACHE operation after updating the
	 * column.
	 */
	while (nbytes) {
		op.data.buf.in = pbuf;
		op.data.nbytes = nbytes;
		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
			return ret;

		pbuf += op.data.nbytes;
		nbytes -= op.data.nbytes;
		op.addr.val += op.data.nbytes;
	}

	return 0;
}

static int spinand_wait(u32 flash_type, u8 *s)
{
	u32 status;
	int ret;

	u32 timeout = 10000; //MAX = 600us for page program(with ECC)
	do {
		ret = spinand_read_status(flash_type, (uint8 *)&status);
		if (ret)
			return ret;

		if (!(status & STATUS_BUSY))
			goto out;
	} while (timeout-- > 0);

	/*
	 * Extra read, just in case the STATUS_READY bit has changed
	 * since our last check
	 */
	ret = spinand_read_status(flash_type, (uint8 *)&status);
	if (ret)
		return ret;

out:
	if (s)
		*s = (uint8)status;

	return status & STATUS_BUSY ? -1 : 0;
}

static int spinand_reset_op(u32 flash_type)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.reset;
	int ret;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;
	udelay(1000);

	return spinand_wait(flash_type, NULL);
}

static int spinand_check_ecc_status(u8 status)
{
	switch (status & STATUS_ECC_MASK) {
	case STATUS_ECC_NO_BITFLIPS:
	case STATUS_ECC_HAS_BITFLIPS:
		return 0;

	case STATUS_ECC_UNCOR_ERROR:
		return -STATUS_ECC_UNCOR_ERROR;

	default:
		break;
	}

	return -1;
}

static int spinand_write_enable_op(u32 flash_type)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.write_enable;
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_read_id_op(u32 flash_type, u8 *pbuf)
{
	struct spi_mem_op op = SPINAND_READID_OP(1, pbuf, SPINAND_MAX_ID_LEN);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_lock_block(u32 flash_type, u8 lock)
{
	return spinand_write_reg_op(flash_type, REG_BLOCK_LOCK, lock);
}

static int spinand_ecc_enable(u32 flash_type, u8 enable)
{
	return spinand_upd_cfg(flash_type, CFG_ECC_ENABLE, enable ? CFG_ECC_ENABLE : 0);
}

static int spinand_write_to_cache_op(u32 flash_type, u8 *pbuf, u32 column, u32 nbytes)
{
	struct spi_mem_op op = spinand.data_ops->write_cache;
	int ret;

	spinand_cache_op_adjust_colum(&column);
	op.addr.val = column;
	/*
	 * Some controllers are limited in term of max TX data size. In this
	 * case, split the operation into one LOAD CACHE and one or more
	 * LOAD RANDOM CACHE.
	 */
	while (nbytes) {
		op.data.buf.out = pbuf;
		op.data.nbytes = nbytes;

		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
			return ret;

		pbuf += op.data.nbytes;
		nbytes -= op.data.nbytes;
		op.addr.val += op.data.nbytes;
	}

	return 0;
}

static int spinand_program_op(u32 flash_type, u32 row)
{
	struct spi_mem_op op = SPINAND_PROG_EXEC_OP(row);

	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_erase_op(u32 flash_type, u32 addr)
{
	unsigned int row = addr >> spinand_page_size_shift;
	struct spi_mem_op op = SPINAND_BLK_ERASE_OP(row);

	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_write_page(u32 flash_type, u32 addr, u8 *pbuf, u32 nbytes, u8 oob_op)
{
	u8 status;
	int ret;
	u32 row = addr >> spinand_page_size_shift;
	u32 column = oob_op ? (1 << spinand_page_size_shift) : \
		(addr & ((1 << spinand_page_size_shift) - 1));

	if (oob_op && nbytes > (1 << spinand_oob_size_shift))
		return -1;

	if (!oob_op && (column + nbytes) > (1 << spinand_page_size_shift))
		return -1;

	if (nbytes < ((1 << spinand_page_size_shift) + (1 << spinand_oob_size_shift))) {
		ret = spinand_load_page_op(flash_type, row);
		if (ret)
			return ret;

		ret = spinand_wait(flash_type, &status);
		if (ret < 0)
			return ret;

		ret = spinand_check_ecc_status(status);
		if (ret < 0)
			return ret;
	}

	ret = spinand_write_enable_op(flash_type);
	if (ret)
		return ret;

	ret = spinand_write_to_cache_op(flash_type, pbuf, column, nbytes);
	if (ret)
		return ret;

	ret = spinand_program_op(flash_type, row);
	if (ret)
		return ret;

	ret = spinand_wait(flash_type, &status);
	if (!ret && (status & STATUS_PROG_FAILED))
		ret = -STATUS_PROG_FAILED;

	return ret;
}

static int spinand_write_blk(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 page_offset, page_remain, i;
	u8 oob_op = 0;
	int ret;

	spinand_eraseblock_no = addr >> spinand_blk_size_shift;
	//write pages within one block
	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;

		page_offset = offset & ((1 << spinand_page_size_shift) - 1);
		/* the size of data remaining on the first page */
		page_remain = ((1 << spinand_page_size_shift) - page_offset) < (nbytes - i) ? \
		((1 << spinand_page_size_shift) - page_offset) : (nbytes - i);

		ret = spinand_write_page(flash_type, offset, (u8 *)pbuf + i, page_remain, oob_op);
		if (ret < 0)
			return ret;

		i += page_remain;
	}

	return 0;
}

int spinand_block_markbad(u32 flash_type, u32 addr)
{
	int ret;
	u8 oob_op = 1;
	u8 oob_buf[2];
	addr &= ~((1 << spinand_blk_size_shift) - 1);

	for (int i = 0; i < sizeof(oob_buf); i++) {
		oob_buf[i] = 0xaa;
	}

	ret = spinand_write_page(flash_type, addr, oob_buf, spinand_oob_len, oob_op);
	if (ret)
		return ret;

	return 0;
}

static int spinand_read_page(u32 flash_type, u32 addr, u8 *pbuf, u32 nbytes, u8 oob_op)
{
	int ret;
	u8 status;
	u32 row = addr >> spinand_page_size_shift;
	u32 column = oob_op ? (1 << spinand_page_size_shift) : \
		(addr & ((1 << spinand_page_size_shift) - 1));

	if (oob_op && nbytes > (1 << spinand_oob_size_shift))
		return -1;

	if (!oob_op && (column + nbytes) > (1 << spinand_page_size_shift))
		return -1;

	ret = spinand_load_page_op(flash_type, row);
	if (ret)
		return ret;

	ret = spinand_wait(flash_type, &status);
	if (ret < 0)
		return ret;

	ret = spinand_read_from_cache_op(flash_type, pbuf, column, nbytes);
	if (ret)
		return ret;

	return spinand_check_ecc_status(status);
}

int spinand_block_isbad(u32 flash_type, u32 addr)
{
	int ret;
	u8 oob_op = 1;
	/* u8 oob_buf[512]; */  /* Put this stack variable into the global variable for reset boot scene */
	addr &= ~((1 << spinand_blk_size_shift) - 1);

	spinand_eraseblock_no = addr >> spinand_blk_size_shift;
	ret = spinand_read_page(flash_type, addr, oob_buf, (1 << spinand_oob_size_shift), oob_op);
	if (ret)
		return ret;

	for (int i = 0; i < spinand_oob_len; i++) {
		if(oob_buf[i] != 0xff)
			return 1;
	}

	return 0;
}

int spinand_markbad_mem_by_phyaddr(u32 phy_addr)
{
	u32 bad_blk;
	int i;

	phy_addr &= ~((1 << spinand_blk_size_shift) - 1);
	bad_blk = phy_addr >> spinand_blk_size_shift;

	for (i = 0; i < MAX_PARTITION_NUM; i++) {
		struct part_map *part = &part_infos[i];
		u32 base_idx;
		u32 mark_idx = BLOCK_MAP_MASK;
		u32 j;

		if (part->nBlock == 0)
			break;

		if (phy_addr < part->phy_start || phy_addr >= (part->phy_start + part->len))
			continue;

		base_idx = (part->phy_start >> spinand_blk_size_shift);
		if (base_idx + part->nBlock > SPINAND_MAX_LOGIC_BLK)
			return -1;

		for (j = 0; j < part->nBlock; j++) {
			if (get_block_map(base_idx + j) == bad_blk) {
				mark_idx = j;
				break;
			}
		}

		if (mark_idx == BLOCK_MAP_MASK)
			return 0;

		for (j = mark_idx; j < part->nBlock; j++)
			set_block_map(base_idx + j, BLOCK_MAP_MASK);

		return 0;
	}

	return -1;
}

static int ajust_offset(u32 flash_type, struct part_map *part, u32 part_offset)
{
	int i;
	u32 phy_blk_addr;
	u32 base_idx = (part->phy_start >> spinand_blk_size_shift);
	u32 logic_blk = (part_offset >> spinand_blk_size_shift);
	u32 offset = part_offset & ((1 << spinand_blk_size_shift) - 1);
	u16 phys_block;

	if (logic_blk >= part->nBlock)
		return -1;
	if (base_idx + part->nBlock > SPINAND_MAX_LOGIC_BLK)
		return -1;

	phys_block = get_block_map(base_idx + logic_blk);
	if (phys_block != BLOCK_MAP_MASK)  /* BLOCK_MAP_MASK is the "unassigned" marker (all bits set) */
		return ((phys_block << spinand_blk_size_shift) + offset);

	for (i = 0; i < part->nBlock; i++) {
		if (get_block_map(base_idx + i) == BLOCK_MAP_MASK)
			break;
	}

	phy_blk_addr = i > 0 ? ((get_block_map(base_idx + i - 1) + 1) << spinand_blk_size_shift) : part->phy_start;
	while (i <= logic_blk) {
		//printf("scan phy_blk_addr=0x%x for part %s\r\n", phy_blk_addr, part->name);
		if (!spinand_block_isbad(flash_type, phy_blk_addr)) {
			set_block_map(base_idx + i, phy_blk_addr >> spinand_blk_size_shift);
			i++;
		}
		phy_blk_addr += (1 << spinand_blk_size_shift);
		if (phy_blk_addr >= (part->phy_start + part->len))
			break;
	}

	if (i <= logic_blk)
		return -1;

	phys_block = get_block_map(base_idx + logic_blk);
	if (phys_block == BLOCK_MAP_MASK)
		return -1;

	return ((phys_block << spinand_blk_size_shift) + offset);
}

static int spinand_L2P(u32 flash_type, u32 part_addr)
{
	int i = 0, ret = -1;

	for (i = 0; i < MAX_PARTITION_NUM; i++) {
		//printf("part[%d]: name=%s, phy_start=0x%x, len=0x%x, nBlock=0x%x\n",
		//	i, part_infos[i].name, part_infos[i].phy_start,
		//	part_infos[i].len, part_infos[i].nBlock);
		if (part_infos[i].nBlock == 0)
			break;
		if  (part_addr >= part_infos[i].phy_start
			&& part_addr < (part_infos[i].phy_start + part_infos[i].len)) {
			ret = ajust_offset(flash_type, &part_infos[i], part_addr - part_infos[i].phy_start);
			break;
		}
	}
	return ret;
}

int spinand_write(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 blk_offset, blk_remain, i;
	int ret;
#if SPINAND_BB_SKIPPED
	u32 try_cnt = 0;
#endif

	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;
#if SPINAND_BB_SKIPPED
		/* make sure we start from the good blk(logic blk) each time */
		int phy_off = spinand_L2P(flash_type, offset);
		if (phy_off < 0)
			return -1;
#else
		int phy_off = offset;
#endif
		blk_offset = phy_off & ((1 << spinand_blk_size_shift) - 1);
		/* the size of data remaining on the first block */
		blk_remain = ((1 << spinand_blk_size_shift) - blk_offset) < (nbytes - i) ? \
		((1 << spinand_blk_size_shift) - blk_offset) : (nbytes - i);
#if SPINAND_BB_SKIPPED
		for(try_cnt = 0; try_cnt < 3; try_cnt++) {
			ret = spinand_write_blk(flash_type, phy_off, blk_remain, pbuf + i);
			if (ret == -STATUS_PROG_FAILED || ret == -STATUS_ECC_UNCOR_ERROR)
				continue;
			else
				break;
		}
		if(try_cnt >= 3) {
			if (spinand_block_markbad(flash_type, phy_off) != 0)
				return -1;
			if (spinand_markbad_mem_by_phyaddr((u32)phy_off) < 0)
				return -1;
			continue;
		} else {
			if (ret < 0)
				return ret;

			i += blk_remain;
		}
#else
		ret = spinand_write_blk(flash_type, phy_off, blk_remain, pbuf + i);
		if (ret < 0)
			return ret;

		i += blk_remain;
#endif
	}

	return 0;
}

int spinand_erase(u32 flash_type, u32 addr, int nblk_size)
{
	u8 status;
	int phy_addr;
	int ret;
#if SPINAND_BB_SKIPPED
	u32 try_cnt = 0;
#endif

	while (nblk_size > 0) {
#if SPINAND_BB_SKIPPED
		phy_addr = spinand_L2P(flash_type, addr);
		if (phy_addr < 0)
			return -1;

		for(try_cnt = 0; try_cnt < 3; try_cnt++) {
			ret = spinand_write_enable_op(flash_type);
			if (ret)
				break;

			 ret = spinand_erase_op(flash_type, phy_addr);
			 if (ret)
				 break;

			 ret = spinand_wait(flash_type, &status);
			 if (ret < 0)
				 break;

			 if (status & STATUS_ERASE_FAILED)
				 continue;
			 else
				 break;
		}
		if(try_cnt >= 3) {
			if (spinand_block_markbad(flash_type, phy_addr) != 0)
				return -1;
			if (spinand_markbad_mem_by_phyaddr((u32)phy_addr) < 0)
				return -1;
		} else {
			 if (ret < 0) {
				return ret;
			 } else {
				addr += (1 << spinand_blk_size_shift);
				nblk_size -= (1 << spinand_blk_size_shift);
			}
		}
#else
		phy_addr = addr;

		ret = spinand_write_enable_op(flash_type);
		if (ret)
			return ret;
		ret = spinand_erase_op(flash_type, phy_addr);
		if (ret)
			return ret;

		ret = spinand_wait(flash_type, &status);
		if (ret < 0)
			return ret;

		if (status & STATUS_ERASE_FAILED)
			return -1;

		addr += (1 << spinand_blk_size_shift);
		nblk_size -= (1 << spinand_blk_size_shift);
#endif
	}
	return 0;
}
#if SPINAND_DEBUG_ENABLE
#if SPINAND_DEBUG_ENABLE && SPINAND_DEBUG_ENABLE_ERASE_NO_BBSKIP
int spinand_erase_no_bb_skip(u32 flash_type, u32 addr, int nblk_size)
{
	u8 status;
	int phy_addr;
	int ret;

	while (nblk_size > 0) {
		phy_addr = addr;

		ret = spinand_write_enable_op(flash_type);
		if (ret)
			return ret;

		ret = spinand_erase_op(flash_type, phy_addr);
		if (ret)
			return ret;

		ret = spinand_wait(flash_type, &status);
		if (!ret && (status & STATUS_ERASE_FAILED))
			return -1;

		addr += (1 << spinand_blk_size_shift);
		nblk_size -= (1 << spinand_blk_size_shift);
	}
	return 0;
}
#endif

static void ddr_set(u64 mem_addr, u32 len)
{
	int i;
	u32 * pbuf = (u32 *)(uintptr_t)mem_addr;

	for (i = 0; i < len / 4; i++) {
		pbuf[i] = i * 4;
	}
}

static int ddr_check(u64 mem_addr, u32 len)
{
	int ret = 0;
	u32 i;
	u32 * pbuf = (u32 *)(uintptr_t)mem_addr;

	for (i = 0; i < len / 4; i++) {
		if ((i * 4) != pbuf[i]) {
			info("i=%d, mem_addr=0x%llx, val=0x%x\r\n", i, (u64)(uintptr_t)&pbuf[i], pbuf[i]);
			ret = -1;
			break;
		}
	}
	return ret;
}

static int ddr_cmp(u64 src, u64 dst, u32 len)
{
	int ret = 0;
	u32 i;
	u32 * psrcbuf = (u32 *)(uintptr_t)src;
	u32 * pdstbuf = (u32 *)(uintptr_t)dst;

	for (i = 0; i < len / 4; i++) {
		if (psrcbuf[i] != pdstbuf[i]) {
			info("i=%d, src=[0x%llx, 0x%x], dst=[0x%llx, 0x%x]\r\n", i,
				(u64)(uintptr_t)&psrcbuf[i], psrcbuf[i], (u64)(uintptr_t)&pdstbuf[i], pdstbuf[i]);
			ret = -1;
			break;
		}
	}
	return ret;
}

#define SPL_HDR_MAGIC_OFF 0x4
#define SPL_HDR_CAP_OFF   0x8
#define SPL_HDR_MAGIC_VAL 0x55543322
#define SRC_OCM_ADDR 0x220000
#define DST_OCM_ADDR 0x300000

static int spinand_test(u32 flash_type, u64 src_mem_addr, u64 dst_mem_addr, u32 flash_addr, u32 len)
{
	int ret = -1;
	int spl_img_test = 0;
	int quad_en = 0;
	u32 tmp1, tmp2;

	// for (i = 0; i < len; i++) {
	// 	*((u8 *)src_mem_addr + i) = i + 1;
	// }

	info("%s: src_mem_addr=0x%llx, dst_mem_addr=0x%llx, flash_addr=0x%x, len=0x%x\r\n",
		  __func__, src_mem_addr, dst_mem_addr, flash_addr, len);

	tmp1 = *((u32 *)(uintptr_t)(src_mem_addr + SPL_HDR_MAGIC_OFF));
	tmp2 = *((u32 *)(uintptr_t)(src_mem_addr + SPL_HDR_CAP_OFF));
	info("spl magic: addr 0x%llx, val 0x%x\r\n", (src_mem_addr + SPL_HDR_MAGIC_OFF), tmp1);
	info("spl cap: addr 0x%llx, val 0x%x\r\n", (src_mem_addr + SPL_HDR_CAP_OFF), tmp2);
	if (SPL_HDR_MAGIC_VAL == tmp1) {
		spl_img_test = 1;
		if (tmp2 & BIT(2))
			quad_en = 1;
	} else {
		spl_img_test = 0;
		if (tmp1)
			quad_en = 1;
	}

	if (quad_en) {
		ret = spinand_quad_enable(flash_type, 1);
		if (ret) {
			info("spinand_quad_enable ret=%d\r\n", ret);
			return ret;
		}
	}

	if (!spl_img_test)
		ddr_set(src_mem_addr, len);
	ax_memset((void *)(uintptr_t)dst_mem_addr, 0, len);

	spinand_erase(flash_type, flash_addr, 0x40000);
	spinand_write(flash_type, flash_addr, len, (char *)(uintptr_t)src_mem_addr);
	spinand_read(flash_type, flash_addr, len, (char *)(uintptr_t)dst_mem_addr);

	spinand_write(flash_type, flash_addr + len, len, (char *)(uintptr_t)src_mem_addr);
	spinand_read(flash_type, flash_addr + len, len, (char *)(uintptr_t)dst_mem_addr);

	spinand_erase(flash_type, 0x40000, 0x40000);
	spinand_write(flash_type, 0x40000, len, (char *)(uintptr_t)src_mem_addr);
	spinand_read(flash_type, 0x40000, len, (char *)(uintptr_t)dst_mem_addr);

	if (!spl_img_test)
		ret = ddr_check(dst_mem_addr, len);
	else
		ret = ddr_cmp(src_mem_addr, dst_mem_addr, len);
	if (0 == ret) {
		info("%s: %s x%d pass\r\n", __func__, spl_img_test ? "spl" : "rw", quad_en ? 4 : 1);
		udelay(10000000);
	} else {
		info("%s: %s x%d fail\r\n", __func__, spl_img_test ? "spl" : "rw", quad_en ? 4 : 1);
		udelay(10000000);
	}
	printf("%s done\r\n", __func__);
	return 0;
}

static void spinand_write_sbl(u32 flash_type, u32 addr, u32 len, char *buf)
{
	if(*((u32 *)(buf+4)) == 0x55543322) {
		printf("spinand write sbl start:\r\n");
		spinand_erase(flash_type, addr, len);
		spinand_write(flash_type, addr, len, buf);
		spinand_read(flash_type, addr, len, (char *)DST_OCM_ADDR);

		if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
			printf("spinand write sbl success\r\n");
		else
			printf("spinand write sbl failed\r\n");
	} else {
		printf("flash write don't find sbl bin on ocm: %x %x\n", *((u32 *)(buf+0)), *((u32 *)(buf+4)));
	}
}

static void spinand_write_metadata(u32 flash_type, u32 addr, u32 len, char *buf)
{
	printf("spinand write metadata start:\r\n");
	spinand_erase(flash_type, addr, len);
	spinand_write(flash_type, addr, len, buf);
	spinand_read(flash_type, addr, len, (char *)DST_OCM_ADDR);

	if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
		printf("spinand write metadata success\r\n");
	else
		printf("spinand write metadata failed\r\n");

}

static void spinand_write_spl(u32 flash_type, u32 addr, u32 len, char *buf)
{
	if(*((u32 *)(buf+4)) == 0x55543322) {
		printf("spinand write spl start:\r\n");
		spinand_erase(flash_type, addr, len);
		spinand_write(flash_type, addr, len, buf);
		spinand_read(flash_type, addr, len, (char *)DST_OCM_ADDR + 128*1024);

		if (ax_memcmp((void *)DST_OCM_ADDR + 128*1024, (void *)buf, len) == 0)
			printf("spinand write spl success\r\n");
		else
			printf("spinand write spl failed\r\n");
	} else {
		printf("flash write don't find spl bin on ocm: %x %x\n", *((u32 *)(buf+0)), *((u32 *)(buf+4)));
	}
}

static void spinand_write_rtos(u32 flash_type, u32 addr, u32 len, char *buf)
{
	printf("spinand write rtos/barem start:\r\n");
	spinand_erase(flash_type, addr, len);
	spinand_write(flash_type, addr, len, buf);
	spinand_read(flash_type, addr, len, (char *)DST_OCM_ADDR + 3*128*1024);

	if (ax_memcmp((void *)DST_OCM_ADDR + 3*128*1024, (void *)buf, len) == 0)
		printf("spinand write rtos/barem success\r\n");
	else
		printf("spinand write rtos/barem failed\r\n");
}
#endif
static int spinand_read_blk(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 page_offset, page_remain, i;
	u8 oob_op = 0;
	int ret;

	spinand_eraseblock_no = addr >> spinand_blk_size_shift;
	//read pages within one block
	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;

		page_offset = offset & ((1 << spinand_page_size_shift) - 1);
		/* the size of data remaining on the first page */
		page_remain = ((1 << spinand_page_size_shift) - page_offset) < (nbytes - i) ? \
		((1 << spinand_page_size_shift) - page_offset) : (nbytes - i);

		ret = spinand_read_page(flash_type, offset, (u8 *)pbuf + i, page_remain, oob_op);
		if (ret < 0)
			return ret;

		i += page_remain;
	}

	return 0;
}

int spinand_read(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 blk_offset, blk_remain, i;
	char tmp_data[2] = {0U};
	u8 tail_len = 0U;
	int ret;

	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;

#if SPINAND_BB_SKIPPED
		/* make sure we start from the good blk(logic blk) each time */
		int phy_off = spinand_L2P(flash_type, offset);
		if (phy_off < 0) {
			printf("spinand_L2P failed: flash_type=0x%x, offset=0x%x\n", flash_type, offset);
			trace(NAND, NAND_LEB_TO_PEB_FAIL);
			return -1;
		}
#else
		int phy_off = offset;
#endif
		blk_offset = phy_off & ((1 << spinand_blk_size_shift) - 1);
		/* the size of data remaining on the first block */
		blk_remain = ((1 << spinand_blk_size_shift) - blk_offset) < (nbytes - i) ? \
		((1 << spinand_blk_size_shift) - blk_offset) : (nbytes - i);
		tail_len = blk_remain % 2U;
		ret = spinand_read_blk(flash_type, phy_off, blk_remain - tail_len, pbuf + i);
		if (ret < 0) {
			printf("spinand_read_blk failed: flash_type=0x%x, phy_off=0x%x, blk_remain=0x%x\n", flash_type, phy_off, blk_remain);
			trace(NAND, NAND_READ_DATA_FAIL);
			return ret;
		}
		if (tail_len != 0U) {
			ret = spinand_read_blk(flash_type, phy_off + blk_remain - tail_len, 2U, tmp_data);
			if (ret < 0) {
				printf("2 spinand_read_blk failed: flash_type=0x%x, phy_off=0x%x, blk_remain=0x%x\n", flash_type, phy_off + blk_remain - tail_len, 2U);
				trace(NAND, NAND_READ_DATA_FAIL);
				return ret;
			}
			pbuf[i + blk_remain - tail_len] = tmp_data[0];
		}
		i += blk_remain;
	}

	return 0;
}

int spinand_quad_enable(u32 flash_type, u8 enable)
{
	spinand_qmode =  (enable ? 1 : 0);
	return spinand_upd_cfg(flash_type, CFG_QUAD_ENABLE, enable ? CFG_QUAD_ENABLE : 0);
}

static int spinand_dynamic_qe(u32 flash_type)
{
	int ret;

	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	return nand_get_cover_cmd();
}

static int spinand_op_is_octal_dtr(const struct spi_mem_op *op)
{
	return  op->cmd.buswidth == 8 && op->cmd.dtr &&
		op->addr.buswidth == 8 && op->addr.dtr &&
		op->data.buswidth == 8 && op->data.dtr;
}

#if 0
static int winbond_write_vcr_op(u32 flash_type, u8 reg, u8 val)
{
	int ret;
	struct spi_mem_op op =
		SPI_MEM_OP(SPI_MEM_OP_CMD(0x81, 1),
			   SPI_MEM_OP_ADDR(3, reg, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, &val, 1));

	ret = spinand_write_enable_op(flash_type);
	if (ret)
		return ret;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	/*
	 * Write VCR operation doesn't set the busy bit in SR, so can't perform
	 * a status poll. Minimum time of 50ns is needed to complete the write.
	 * So, give thrice the minimum required delay.
	 */
	udelay(1000);
	return 0;
}

static int winbond_spinand_octal_dtr_enable(u32 flash_type)
{
	int ret;
	u8 id[SPINAND_MAX_ID_LEN];
	struct spi_mem_op op;

	ret = winbond_write_vcr_op(flash_type, WINBOND_VCR_DUMMY_CLK_ADDR,
				   WINBOND_VCR_DUMMY_CLK_COUNT);
	if (ret)
		return ret;

	ret = winbond_write_vcr_op(flash_type, WINBOND_VCR_IO_MODE_ADDR,
				   WINBOND_VCR_IO_MODE_OCTAL_DTR);
	if (ret)
		return ret;

	/* Read flash ID to make sure the switch was successful. */
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x9f9f, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_NO_ADDR,
			   SPI_MEM_OP_EXT_DUMMY(16, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DATA_IN(SPINAND_MAX_ID_LEN, id, 8, SPI_MEM_OP_DTR));

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	if (ax_memcmp(id, spinand.id, WINBOND_ID_LEN))
		return -EINVAL;

	// printf("oddr enable success\r\n");

	return 0;
}
#endif

int nand_get_cover_cmd(void)
{
	int ret = 0;

	ret = flash_get_cover_cmd(TYPE_CTRL, (struct spi_mem_op *)&spinand.ctrl_ops->ops,
		      sizeof(spinand.ctrl_ops->ops) / sizeof(struct spi_mem_op));
	if (ret)
		return ret;

	return flash_get_cover_cmd(TYPE_DATA, (struct spi_mem_op *)spinand.data_ops,
			    sizeof(*spinand.data_ops) / sizeof(struct spi_mem_op));
}

static int spinand_init_octal_dtr_enable(u32 flash_type)
{
	int ret;

	if (!(spinand_op_is_octal_dtr(&spinand.data_ops->read_cache) &&
	 	  spinand_op_is_octal_dtr(&spinand.data_ops->write_cache) &&
		  spinand_op_is_octal_dtr(&spinand.data_ops->update_cache)))
		return 0;


	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	spinand.ctrl_ops = &spinand_ctrl_ops_octal_dtr;

	return nand_get_cover_cmd();
}

int spinand_init(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;
	u32 quad_en = 0;

	switch (clk) {
	case SPINAND_DEFAULT_CLK:
		spi_delay_init(flash_delay_setting[0 + current_flash*2]);
		break;

	case SPINAND_25M_CLK:
		spi_delay_init(flash_delay_setting[0 + current_flash*2]);
		break;

	case SPINAND_50M_CLK:
		spi_delay_init(flash_delay_setting[1 + current_flash*2]);
		break;
	}
	spi_hw_init(flash_type, clk);

	if (get_spi_stat() != 1) {
		spinand.protocol = SPINAND_1S;
		spinand.ctrl_ops = &spinand_default_ctrl_ops;
		spinand.data_ops = &spinand_default_data_ops;

		ret = spinand_reset_op(flash_type);
		if (ret) {
			trace(NAND, NAND_RESET_FAIL);
			return ret;
		}

		ret = spinand_read_id_op(flash_type, spinand.id);
		if (ret < 0)
			return ret;

#if SPINAND_DEBUG_ENABLE
		printf("device id = 0x%x 0x%x 0x%x 0x%x\r\n",
				spinand.id[0], spinand.id[1], spinand.id[2], spinand.id[3]);

		spinand_init_part_info(FLASH_BASE_ADDR_NAND_SPL, (FLASH_BASE_ADDR_NAND_SPL + SLOT_SIZE_NAND_SPL),
								FLASH_BASE_ADDR_NAND_AUTOSAR, (FLASH_BASE_ADDR_NAND_AUTOSAR + SLOT_SIZE_NAND_AUTOSAR));
		ret = spinand_ecc_enable(flash_type, 1);
		if (ret)
			return ret;

		ret = spinand_lock_block(flash_type, BL_ALL_UNLOCKED);
		if (ret)
			return ret;

		#if SPINAND_DEBUG_ENABLE_ERASE_NO_BBSKIP
		printf("[Debug erase] spinand_erase 0x0 -> 0x1100000 start:\n");
		ret = spinand_erase_no_bb_skip(flash_type, 0, 0x1100000);
		printf("[Debug erase] done. ret:0x%x\n");
		while(1);
		#endif

		#if 0
		spinand_block_markbad(flash_type, 0);
		spinand_block_markbad(flash_type, 0x40000);
		spinand_block_markbad(flash_type, 0xC0000);
		spinand_block_markbad(flash_type, 0x100000);

		spinand_block_markbad(flash_type, 0x180000);
		spinand_block_markbad(flash_type, 0x1C0000);
		spinand_block_markbad(flash_type, 0x200000);
		spinand_block_markbad(flash_type, 0x240000);
		spinand_block_markbad(flash_type, 0x280000);
		spinand_block_markbad(flash_type, 0x2C0000);

		spinand_block_markbad(flash_type, 0x580000);
		spinand_block_markbad(flash_type, 0x5C0000);
		spinand_block_markbad(flash_type, 0x600000);
		spinand_block_markbad(flash_type, 0x640000);
		spinand_block_markbad(flash_type, 0x680000);
		spinand_block_markbad(flash_type, 0x6C0000);
		#endif

		spinand_write_sbl(flash_type,  0,                            128*1024, (char *)SRC_OCM_ADDR);
		spinand_write_spl(flash_type,  FLASH_BASE_ADDR_NAND_SPL,     256*1024, (char *)SRC_OCM_ADDR + 128*1024);
		spinand_write_rtos(flash_type, FLASH_BASE_ADDR_NAND_AUTOSAR, 512*1024, (char *)SRC_OCM_ADDR + 3*128*1024);

		/* write mtdparts */
		write_mtdparts((mtdparts_t *)(SRC_OCM_ADDR), 256*1024, SLOT_SIZE_NAND_METADATA, FLASH_BASE_ADDR_NAND_METADATA);
		spinand_write_metadata(flash_type,  FLASH_BASE_ADDR_NAND_METADATA, 128*1024, (char *)SRC_OCM_ADDR);
		write_mtdparts_continue_backup((mtdparts_t *)(SRC_OCM_ADDR));
		spinand_write_metadata(flash_type,  (FLASH_BASE_ADDR_NAND_METADATA + SLOT_SIZE_NAND_METADATA), 128*1024, (char *)SRC_OCM_ADDR);
		while(1);
#endif
#if SPINAND_DEBUG_ENABLE
		printf("device id = 0x%x 0x%x 0x%x 0x%x\r\n",
				spinand.id[0], spinand.id[1], spinand.id[2], spinand.id[3]);
#endif
		ret = spinand_upd_cfg(flash_type, CFG_OTP_ENABLE, 0);
		if (ret)
			return ret;

		ret = spinand_ecc_enable(flash_type, 1);
		if (ret)
			return ret;

		ret = spinand_lock_block(flash_type, BL_ALL_UNLOCKED);
		if (ret)
			return ret;
#if SPINAND_DEBUG_ENABLE
		spinand_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
#endif

		if (buswidth == BUS_WIDTH_4) {
			quad_en = 1;
			spinand.data_ops = &spinand_data_ops_quad_sdr;
			if (spi_dynamic_qe == 0)
				ret = spinand_quad_enable(flash_type, quad_en);
			else
				ret = spinand_dynamic_qe(flash_type);
			if (ret) {
				trace(NAND, NAND_QUAD_EN_FAIL);
				spinand.data_ops = &spinand_default_data_ops;
				spinand.ctrl_ops = &spinand_default_ctrl_ops;
				return ret;
			}
			trace(NAND, NAND_QUAD_EN);
		}

		if (buswidth == BUS_WIDTH_8) {
			spinand.data_ops = &spinand_data_ops_octal_dtr;
			ret = spinand_init_octal_dtr_enable(flash_type);
			if (ret) {
				trace(NAND, NAND_OCTAL_EN_FAIL);
				spinand.data_ops = &spinand_default_data_ops;
				spinand.ctrl_ops = &spinand_default_ctrl_ops;
				return ret;
			}
			spinand.protocol = SPINAND_8D;
			set_spi_stat(1);
#if SPINAND_DEBUG_ENABLE
			spinand_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
#endif
		}
	} else {
		buswidth = BUS_WIDTH_8;
		spinand.protocol = SPINAND_8D;
		spinand.data_ops = &spinand_data_ops_octal_dtr;
		spinand.ctrl_ops = &spinand_ctrl_ops_octal_dtr;
	}
	current_bus_width[current_flash] = buswidth;
	current_clock[current_flash] = clk;

	switch (clk) {
	case SPINAND_DEFAULT_CLK:
	default:
		trace(NAND, NAND_DEF_FREQ_INIT);
		break;

	case SPINAND_25M_CLK:
	case SPINAND_50M_CLK:
		trace(NAND, NAND_BOOST_FREQ_INIT);
		break;
	}

	return 0;
}
