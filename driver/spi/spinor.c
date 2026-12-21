#include <stdint.h>
#include "spinor.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "boot.h"
#include "printf.h"
#include "board.h"

static int spinor_qmode = 0;
int spi_nor_volatile_write = 0;
int spinor_qe_cfg_parsred = 0;
int spinor_qe_rdsr = 0x35;
int spinor_qe_wrsr = 0x31;
int spinor_qe_bit = 1;
u32 spinor_rx_sample_delay[3] = {0};
u32 spinor_phy_setting[3] = {0};

static struct part_map nor_part_infos[MAX_PARTITION_NUM] = {0};

struct spinor_device spinor = {
	.block_erase_size = SPINOR_ERASE_SIZE,
};

struct spinor_ctrl_ops spinor_default_ctrl_ops =
	SPINOR_CTRL_OPS(SPINOR_1S,
			SPINOR_READ_REG_OP(0, 1, 0),
			SPINOR_WRITE_REG_OP(0, 1, 0),
			SPINOR_BLK_ERASE_OP(0));

struct spinor_data_ops spinor_default_data_ops =
	SPINOR_DATA_OPS(SPINOR_READ_DATA_OP(0, 0, 0),
			SPINOR_PROG_LOAD(0, 0, 0));

static struct spinor_data_ops spinor_data_ops_quad_sdr =
	SPINOR_DATA_OPS(SPINOR_READ_DATA_OP_X4(0, 0, 0),
			SPINOR_PROG_LOAD_X4(0, 0, 0));

static struct spinor_ctrl_ops spinor_ctrl_ops_octal_dtr =
	SPINOR_CTRL_OPS(SPINOR_8D,
			SPINOR_READ_REG_OP_OCTAL_DTR(0, 1, 0),
			SPINOR_WRITE_REG_OP_OCTAL_DTR(0, 1, 0),
			SPINOR_BLK_ERASE_OP_OCTAL_DTR(0));

static struct spinor_data_ops spinor_data_ops_octal_dtr =
	SPINOR_DATA_OPS(SPINOR_READ_DATA_OP_OCTAL_DTR(0, 0, 0),
			SPINOR_PROG_LOAD_OCTAL_DTR(0, 0, 0));

static int spinor_read_reg(u32 flash_type, u8 opcode, u8 *val, int len)
{
	// struct spi_mem_op op = SPINOR_READ_REG_OP(opcode, len, val);
	struct spi_mem_op op = spinor.ctrl_ops->ops.read_reg;
	op.cmd.opcode = opcode;
	op.data.buf.in = val;
	op.data.nbytes = len;

	return spi_mem_exec_op(flash_type, &op);
}

static int spinor_write_reg(u32 flash_type, u8 opcode, u8 *buf, int len)
{
	struct spi_mem_op op = spinor.ctrl_ops->ops.write_reg;
	op.cmd.opcode = opcode;
	op.data.buf.out = buf;
	op.data.nbytes = len;

	return spi_mem_exec_op(flash_type, &op);
}

static int read_sr(u32 flash_type, u8 opcode, void *val)
{
	return spinor_read_reg(flash_type, opcode, val, 1);
}

static int write_sr(u32 flash_type, u8 opcode, u8 val)
{
	return spinor_write_reg(flash_type, opcode, &val, 1);
}

int write_enable(u32 flash_type)
{
	return spinor_write_reg(flash_type, spi_nor_volatile_write ? SPINOR_OP_VOLATILE_WRITE : SPINOR_OP_WREN, NULL, 0);
}

static int spinor_wait_till_ready(u32 flash_type)
{
	unsigned long timeout = 100000; //MAX = 1600ms for 32K blk erase
	u8 sr = 0;
	int ret;

	while (timeout--) {
		ret = read_sr(flash_type, SPINOR_OP_RDSR, &sr);
		if (ret < 0)
			return ret;

		if(!(sr & SR_WIP))
			break;
	}

	if(timeout < 0)
		return -1;

	return 0;
}

static int spinor_read_data(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	struct spi_mem_op op = spinor.data_ops->read_data;
	u32 remaining = len;
	int ret;

	op.addr.val = addr;
	op.data.buf.in = buf;

	while (remaining) {
		op.data.nbytes = remaining;
		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
		{
			trace(NOR, NOR_READ_DATA_FAIL);
			return ret;
		}

		op.addr.val += op.data.nbytes;
		remaining -= op.data.nbytes;
		op.data.buf.in += op.data.nbytes;
	}

	return len;
}

int spinor_read_id(u32 flash_type, u8 *buf)
{
	struct spi_mem_op op = SPINOR_RDID_OP(buf, SPINOR_MAX_ID_LEN);
	return spi_mem_exec_op(flash_type, &op);
}

static int write_disable(u32 flash_type)
{
	return spinor_write_reg(flash_type, SPINOR_OP_WRDI, NULL, 0);
}

static int spinor_write_data(u32 flash_type, u32 addr, u32 len, const u8 *buf)
{
	int ret;
	struct spi_mem_op op = spinor.data_ops->write_data;

	op.data.nbytes = len;
	ret = spi_mem_adjust_op_size(&op);
	if (ret)
		return ret;

	op.addr.val = addr;
	op.data.buf.out = buf;
	op.data.nbytes = len < op.data.nbytes ? len : op.data.nbytes;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	return op.data.nbytes;
}

static int spinor_erase_sector(u32 flash_type, u32 addr)
{
	struct spi_mem_op op = spinor.ctrl_ops->ops.block_erase;
	op.addr.val = addr;

	return spi_mem_exec_op(flash_type, &op);
}

int spinor_erase(u32 flash_type, u32 addr, int nsec_size)
{
	int ret = 0;

	while (nsec_size > 0) {
		write_enable(flash_type);

		ret = spinor_erase_sector(flash_type, addr);
		if (ret)
			goto erase_err;

		addr += SPINOR_ERASE_SIZE;
		nsec_size -= SPINOR_ERASE_SIZE;

		ret = spinor_wait_till_ready(flash_type);
		if (ret)
			goto erase_err;
	}

erase_err:
	write_disable(flash_type);

	return ret;
}

int spinor_unlock_block(u32 flash_type)
{
	int ret;
	u8 val;

	ret = read_sr(flash_type, SPINOR_OP_RDSR, &val);
	if (ret < 0)
		return ret;

	write_enable(flash_type);
	val &= ~(SR_BP0 | SR_BP1 | SR_BP2 | SR_TB);
	write_sr(flash_type, SPINOR_OP_WRSR, val);

	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	return 0;
}

int spinor_write(u32 flash_type, u32 addr, u32 len, const u8 *buf)
{
	u32 page_offset, page_remain, i;
	int ret = 0;

	for (i = 0; i < len; ) {
		int written;
		u32 offset = addr + i;

		page_offset = offset & (SPINOR_PAGE_SIZE - 1);
		/* the size of data remaining on the first page */
		page_remain = (SPINOR_PAGE_SIZE - page_offset) < (len - i) ? \
		(SPINOR_PAGE_SIZE - page_offset) : (len - i);

		write_enable(flash_type);
		ret = spinor_write_data(flash_type, offset, page_remain, buf + i);
		if (ret < 0)
			goto write_err;
		written = ret;

		ret = spinor_wait_till_ready(flash_type);
		if (ret < 0)
			goto write_err;
		i += written;
	}

write_err:
	return ret;
}
#if SPINOR_DEBUG_ENABLE
#define SRC_OCM_ADDR 0x220000
#define DST_OCM_ADDR 0x300000
int spinor_test(u32 flash_type, u64 src_mem_addr, u64 dst_mem_addr, u32 flash_addr, u32 len)
{
	int i = 0;

	printf("spinor test: \r\n");
	ax_memset((void *)(uintptr_t)dst_mem_addr, 0, len);
	ax_memset((void *)(uintptr_t)src_mem_addr, 0, len);

	for (i = 0; i < len; i++) {
		*((u8 *)(uintptr_t)src_mem_addr + i) = i + 1;
	}

	// spinor_erase(flash_type, flash_addr, 0x2000);
	// spinor_write(flash_type, flash_addr, len, (u8 *)(uintptr_t)src_mem_addr);
	spinor_read(flash_type, flash_addr, len, (u8 *)(uintptr_t)dst_mem_addr);

	if (ax_memcmp((void *)(uintptr_t)dst_mem_addr, (void *)(uintptr_t)src_mem_addr, len) == 0)
		printf("spinor write and read test success 001\r\n");
	else
		printf("spinor write and read test failed 001\r\n");

	mdelay(2000);

	ax_memset((void *)(uintptr_t)dst_mem_addr, 0, len);
	spinor_write(flash_type, len, len, (u8 *)(uintptr_t)src_mem_addr);
	spinor_read(flash_type, len, len, (u8 *)(uintptr_t)dst_mem_addr);

	if (ax_memcmp((void *)(uintptr_t)dst_mem_addr, (void *)(uintptr_t)src_mem_addr, len) == 0)
		printf("spinor write and read test success 002\r\n");
	else
		printf("spinor write and read test failed 002\r\n");


	printf("spinor test done\r\n");
	return 0;
}

static void spinor_write_sbl(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	if(*((u32 *)(buf+4)) == 0x55543322) {
		printf("spinor write sbl start:\r\n");
		spinor_erase(flash_type, addr, len);
		spinor_write(flash_type, addr, len, buf);
		spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR);

		if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
			printf("spinor write sbl success\r\n");
		else
			printf("spinor write sbl failed\r\n");
	} else {
		printf("flash write don't find sbl bin on ocm: %x %x\n", *((u32 *)(buf+0)), *((u32 *)(buf+4)));
	}
}

static void spinor_write_metadata(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	printf("spinor write metadata start:\r\n");
	spinor_erase(flash_type, addr, len);
	spinor_write(flash_type, addr, len, buf);
	spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR);

	if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
		printf("spinor write metadata success\r\n");
	else
		printf("spinor write metadata failed\r\n");
}

static u8 rollback_debug_data[] = {
	0x9a, 0xa0, 0x58, 0x33, 0xe8, 0x9b, 0x94, 0xee, 0xa7, 0x92, 0x1a, 0x78, 0x33, 0x73, 0x7e, 0x8d,
	0x4b, 0xe6, 0x3a, 0x74, 0x5c, 0x1f, 0x19, 0xef, 0x63, 0x35, 0xd0, 0x20, 0x10, 0xb2, 0xea, 0xfe,
	0x5b, 0xe9, 0x20, 0x03, 0x10, 0x80, 0xaa, 0xb4, 0xe1, 0xb2, 0xea, 0xde, 0xc5, 0xdc, 0x91, 0xf0,
	0xfe, 0xa8, 0x44, 0x11, 0x87, 0x1d, 0xea, 0x26, 0xb9, 0x43, 0x03, 0x86, 0xd4, 0x4e, 0xdf, 0x22,
	0x25, 0xba, 0x1c, 0x07, 0x7d, 0x90, 0x98, 0xf1, 0x89, 0x18, 0xa9, 0x2b, 0x4f, 0x6b, 0xa8, 0xb9,
	0xef, 0xe8, 0x0d, 0x43, 0x6c, 0xb9, 0x53, 0x3d, 0x25, 0xff, 0x77, 0x05, 0x33, 0x2e, 0x97, 0x02,
	0x24, 0x8e, 0x84, 0x9e, 0x22, 0x12, 0xb9, 0x9c, 0xe2, 0xa7, 0x34, 0x74, 0x5c, 0x8c, 0xb9, 0x6c,
	0x42, 0x41, 0x43, 0x4b, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static int write_rollback(u8 *rollback_buf_base, u32 rollback_buf_size)
{
	u32 i = 0;
	u32 len = sizeof(rollback_debug_data);

	for(i = 0; i < len; i++) {
		rollback_buf_base[rollback_buf_size - len + i] = rollback_debug_data[i];
	}
	debug("write_rollback papare %d buf\n", len);
	#ifdef DEBUG
	dump_reg((u32)rollback_buf_base + rollback_buf_size - len, len);
	#endif

	return 0;
}

static void spinor_write_spl(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	if(*((u32 *)(buf+4)) == 0x55543322) {
		printf("spinor write spl start:\r\n");
		spinor_erase(flash_type, addr, len);
		spinor_write(flash_type, addr, len, buf);
		spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR + 128*1024);

		if (ax_memcmp((void *)DST_OCM_ADDR + 128*1024, (void *)buf, len) == 0)
			printf("spinor write spl success\r\n");
		else
			printf("spinor write spl failed\r\n");
	} else {
		printf("flash write don't find spl bin on ocm: %x %x\n", *((u32 *)(buf+0)), *((u32 *)(buf+4)));
	}
}

static void spinor_write_rtos(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	printf("spinor write rtos/barem start:\r\n");
	spinor_erase(flash_type, addr, len);
	spinor_write(flash_type, addr, len, buf);
	spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR + 3*128*1024);

	if (ax_memcmp((void *)DST_OCM_ADDR + 3*128*1024, (void *)buf, len) == 0)
		printf("spinor write rtos/barem success\r\n");
	else
		printf("spinor write rtos/barem failed\r\n");
}

#endif

int spinor_reset(u32 flash_type)
{
	int ret;
	ret = spinor_write_reg(flash_type, SPINOR_OP_RSTEN, NULL, 0);
	if (ret < 0)
		return ret;
	ret = spinor_write_reg(flash_type, SPINOR_OP_RESET, NULL, 0);
	if (ret < 0)
		return ret;

	/* bug fix: RESET cmd needs an recover time */
	udelay(100);

	return 0;
}

int spinor_quad_enable(u32 flash_type, u8 enable)
{
	int ret;
	u8 val;

	if (!spinor_qe_cfg_parsred)
		return 0;

	spinor_qmode =  (enable ? 1 : 0);
	write_enable(flash_type);
	ret = read_sr(flash_type, spinor_qe_rdsr, &val);
	if (ret < 0)
		return ret;

	if (enable) {
		if (val & (1 << spinor_qe_bit))
			return 0;
		val |= 1 << spinor_qe_bit;
	} else {
		if (!(val & (1 << spinor_qe_bit)))
			return 0;
		val &= ~(1 << spinor_qe_bit);
	}

	write_sr(flash_type, spinor_qe_wrsr, val);
	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	return 0;
}

static int spinor_dynamic_qe(u32 flash_type)
{
	int ret;

	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	return nor_get_cover_cmd();

}

int spinor_read(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	return spinor_read_data(flash_type, addr, len, buf);
}

int spinor_op_is_octal_dtr(const struct spi_mem_op *op)
{
	return  op->cmd.buswidth == 8 && op->cmd.dtr &&
		op->addr.buswidth == 8 && op->addr.dtr &&
		op->data.buswidth == 8 && op->data.dtr;
}

int nor_get_cover_cmd(void)
{
	int ret = 0;

	ret = flash_get_cover_cmd(TYPE_CTRL, (struct spi_mem_op *)&spinor.ctrl_ops->ops,
		      sizeof(spinor.ctrl_ops->ops) / sizeof(struct spi_mem_op));
	if (ret)
		return ret;

	return flash_get_cover_cmd(TYPE_DATA, (struct spi_mem_op *)spinor.data_ops,
		      sizeof(*spinor.data_ops) / sizeof(struct spi_mem_op));
}

#if 0
static int spi_nor_macronix_octal_dtr_enable(u32 flash_type)
{
	int ret;
	struct spi_mem_op op;
	u8 buf[1];
	u8 id[SPINOR_MAX_ID_LEN];

	// if (!spinor_qe_cfg_parsred)
	// 	return 0;

	// printf("%s\r\n", __func__);
	write_enable(flash_type);

	*buf = SPINOR_REG_MXIC_DC_20;
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_CMD(SPINOR_OP_WR_CR2, 1),
			   SPI_MEM_OP_ADDR(4, SPINOR_REG_MXIC_CR2_DC, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, buf, 1));

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	write_enable(flash_type);

	*buf = SPINOR_REG_MXIC_OPI_DTR_EN;
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_CMD(SPINOR_OP_WR_CR2, 1),
			   SPI_MEM_OP_ADDR(4, SPINOR_REG_MXIC_CR2_MODE, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, buf, 1));
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret) {
		// printf("Failed to enable octal DTR mode\n");
		return ret;
	}

	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x9f60, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_ADDR(4, 0, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DUMMY(8, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DATA_IN(SPINOR_MAX_ID_LEN, id, 8, SPI_MEM_OP_DTR));
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	// printf("id:");
	// for (int i = 0; i < 6; i++)
	// 	printf("%02x ", id[i]);
	// printf("\r\n");

	return 0;
}
#endif

static int spinor_init_octal_dtr_enable(u32 flash_type)
{
	int ret;

	if (!(spinor_op_is_octal_dtr(&spinor.data_ops->read_data) &&
	 	  spinor_op_is_octal_dtr(&spinor.data_ops->write_data)))
		return 0;

	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	spinor.ctrl_ops = &spinor_ctrl_ops_octal_dtr;
	return nor_get_cover_cmd();
}

int spinor_init(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;
	u32 quad_en = 0;

	switch (clk) {
	case SPINOR_DEFAULT_CLK:
	default:
		spi_delay_init(flash_delay_setting[0 + current_flash*2]);
		break;

	case SPINOR_25M_CLK:
		spi_delay_init(flash_delay_setting[0 + current_flash*2]);
		break;

	case SPINOR_50M_CLK:
		spi_delay_init(flash_delay_setting[1 + current_flash*2]);
		break;
	}
	spi_hw_init(flash_type, clk);

	if (get_spi_stat() != 1) {
		spinor.protocol = SPINOR_1S;
		spinor.ctrl_ops = &spinor_default_ctrl_ops;
		spinor.data_ops = &spinor_default_data_ops;

		ret = spinor_reset(flash_type);
		if (ret < 0)
		{
			trace(NOR, NOR_RESET_FAIL);
			return ret;
		}

		ret = spinor_read_id(flash_type, spinor.id);
		if (ret < 0)
			return ret;
#if SPINOR_DEBUG_ENABLE
		printf("device id: %x %x %x\r\n", spinor.id[0], spinor.id[1], spinor.id[2]);
		spinor_write_sbl(flash_type,  0,                           128*1024, (u8 *)SRC_OCM_ADDR);
		spinor_write_spl(flash_type,  FLASH_BASE_ADDR_NOR_SPL,     256*1024, (u8 *)SRC_OCM_ADDR + 128*1024);
		spinor_write_rtos(flash_type, FLASH_BASE_ADDR_NOR_AUTOSAR, 512*1024, (u8 *)SRC_OCM_ADDR + 3*128*1024);

		/* write mtdparts / rollback */
		write_mtdparts((mtdparts_t *)(SRC_OCM_ADDR), 128*1024, SLOT_SIZE_NOR_METADATA, FLASH_BASE_ADDR_NOR_METADATA);
		write_rollback((u8 *)(SRC_OCM_ADDR + 1024), 1024);
		spinor_write_metadata(flash_type,  FLASH_BASE_ADDR_NOR_METADATA, 128*1024, (u8 *)SRC_OCM_ADDR);
		write_mtdparts_continue_backup((mtdparts_t *)(SRC_OCM_ADDR));
		spinor_write_metadata(flash_type,  (FLASH_BASE_ADDR_NOR_METADATA + SLOT_SIZE_NOR_METADATA), 128*1024, (u8 *)SRC_OCM_ADDR);
		while(1);
#endif
#if SPINOR_DEBUG_ENABLE
		printf("device id: %x %x %x\r\n", spinor.id[0], spinor.id[1], spinor.id[2]);

		ret = spinor_unlock_block(flash_type);
		if (ret < 0)
			return ret;

		printf("single sdr test:\r\n");
		spinor_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
#endif

		if (buswidth == BUS_WIDTH_4) {
			quad_en = 1;
			if (spi_dynamic_qe == 0) {
				ret = spinor_quad_enable(flash_type, quad_en);
				spinor.data_ops = &spinor_data_ops_quad_sdr;
			} else {
				spinor.data_ops = &spinor_data_ops_quad_sdr;
				ret = spinor_dynamic_qe(flash_type);
			}
			if (ret < 0) {
				trace(NOR, NOR_QUAD_EN_FAIL);
				spinor.ctrl_ops = &spinor_default_ctrl_ops;
				spinor.data_ops = &spinor_default_data_ops;
				return ret;
			}
			trace(NOR, NOR_QUAD_EN);
		}

#if SPINOR_DEBUG_ENABLE
		printf("quad sdr test:\r\n");
		spinor_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
#endif

		if (buswidth == BUS_WIDTH_8) {
			spinor.data_ops = &spinor_data_ops_octal_dtr;
			ret = spinor_init_octal_dtr_enable(flash_type);
			if (ret) {
				trace(NOR, NOR_OCTAL_EN_FAIL);
				spinor.ctrl_ops = &spinor_default_ctrl_ops;
				spinor.data_ops = &spinor_default_data_ops;
				return ret;
			}
			trace(NOR, NOR_OCTAL_EN);
			spinor.protocol = SPINOR_8D;
			set_spi_stat(1);
		}

#if SPINOR_DEBUG_ENABLE
		printf("octal dtr test:\r\n");
		spinor_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
		while (1);
#endif
	} else {
		buswidth = BUS_WIDTH_8;
		spinor.protocol = SPINOR_8D;
		spinor.data_ops = &spinor_data_ops_octal_dtr;
		spinor.ctrl_ops = &spinor_ctrl_ops_octal_dtr;
	}
	current_bus_width[current_flash] = buswidth;
	current_clock[current_flash] = clk;


	switch (clk) {
	case SPINOR_DEFAULT_CLK:
	default:
		trace(NOR, NOR_DEF_FREQ_INIT);
		break;

	case SPINOR_25M_CLK:
	case SPINOR_50M_CLK:
		trace(NOR, NOR_BOOST_FREQ_INIT);
		break;
	}

	return 0;
}

int spinor_part_info_init(struct storage_partition *safety_parts, u32 s_nparts, struct storage_partition *main_parts, u32 m_nparts)
{
	u32 i, j = 0;

	debug("spinor_part_info_init: s_nparts=%u, m_nparts=%u\n", s_nparts, m_nparts);
	if (s_nparts + m_nparts > MAX_PARTITION_NUM) {
		printf("Partition count exceeds maximum mapping limit\n");
		return -1;
	}
	if (safety_parts != NULL) {
		for (i = 0; i < s_nparts; i++) {
			//for (; j < MAX_PARTITION_NUM; j++) {
				strncpy((char *)nor_part_infos[j].name,
					(const char *)safety_parts[i].name, MAX_LEN_PARTITION_NAME);
				debug("safety_parts[%u].name=%s\n", i, safety_parts[i].name);
				nor_part_infos[j].nBlock =
					(u32)(safety_parts[i].size / SPINOR_ERASE_SIZE);
				nor_part_infos[j].phy_start =
					(u32)(safety_parts[i].offset);
				nor_part_infos[j].len =
					(u32)(safety_parts[i].size);
				j++;
			//}
		}
	}
	if (main_parts != NULL) {
		for (i = 0; i < m_nparts; i++) {
			//for (; j < MAX_PARTITION_NUM; j++) {
				strncpy((char *)nor_part_infos[j].name,
					(const char *)main_parts[i].name, MAX_LEN_PARTITION_NAME);
				debug("main_parts[%u].name=%s\n", i, main_parts[i].name);
				nor_part_infos[j].nBlock =
					(u32)(main_parts[i].size / SPINOR_ERASE_SIZE);
				nor_part_infos[j].phy_start =
					(u32)(main_parts[i].offset);
				nor_part_infos[j].len =
					(u32)(main_parts[i].size);
				j++;
			//}
		}
	}
	if(j == 0) {
		printf("No partition info found! safety_parts %p s_nparts %u main_nparts %p m_nparts %u\n", safety_parts, s_nparts, main_parts, m_nparts);
		return -1;
	}

	return 0;
}
struct part_map *spinor_get_partition(u8* part_name)
{
	int i;

	for (i = 0; i < MAX_PARTITION_NUM; i++) {
		if (strcmp((const char *)nor_part_infos[i].name, (const char *)part_name) == 0) {
			return &nor_part_infos[i];
		}
	}
	return NULL;
}