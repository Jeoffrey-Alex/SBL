#include "boot.h"
#include "chip_reg.h"
#include "cmn.h"
#include "dma.h"
#ifdef SUPPORT_COMMON_FLASH_DRIVER
#include "spi_nand.h"
#include "spi_nor.h"
#include "spi_hyper.h"
#else
#include "spinand.h"
#include "spinor.h"
#include "hyperflash.h"
#endif
#include "secure.h"
#include "board.h"
#include "efuse_drv.h"
#include "trace.h"
#include "mmc.h"
#include "sdhci_cdns.h"
#include "ff.h"
#include "ax_gzipd_api.h"
#include "uart.h"
#include "dw_spi.h"
#include "printf.h"
#include "wdt.h"
#include "remap.h"
#if CONFIG_ROLLBACK_CHECK
#include "rollback.h"
#endif
#if SUPPORT_SECURE_DEBUG
#include "secure_debug.h"
#endif
#ifdef PRODUCT_SBL
#include "revision.h"
#endif
#ifdef CONFIG_MANAGE_AB
#include "android_ab.h"
#include "android_ab_manage.h"
#include "android_cmd.h"
#endif
#ifdef SUPPORT_PARSE_CONFIG_PART
#include "automacro.h"
#endif

static int flash_clk_array[] = {25000000, 10000000, 5000000};

#ifdef FLASH_TYPE_SD
static FATFS fs;
static FIL fil;
static u8 fatfs_mounted = 0;
#endif

u32 current_bus_width[2] = {1, 1};
u32 current_clock[2] = {0, 0};

extern u8 flash_tx_opcode_byteorder_convert[2];
extern u8 flash_data_byteorder_convert[2];
extern u8 emmc_dual_boot_initialized;
extern u8 emmc_dual_boot_read_header;
extern u8 sbl_opt_en[2];
extern struct sbl_opt_param_t flash_opt_param[2];

char g_flash_emmc_type = -1;

int last_jump_addr = 0;
enum boot_medium current_flash = BOOT_MEDIUM_PRIMARY;
int use_1s_mode = 0;
int part_init_flag = 0;

extern int ax_dma_word_checksum(u32 *out, u64 sar, int size);

extern u32 g_rtos_rollback_version;

static u32 cur_boot_cnt_info = 0;

static u32 calc_word_chksum(int *data, int size)
{
	int count = size / 4;
	int i;
	u32 sum = 0;

	if(ax_dma_word_checksum(&sum, remap_virt_to_phy_boot((u32)data), size)) {
		/* if dma calulate failed, use cpu calu. */
		sum = 0;
		for(i = 0; i < count; i++) {
			sum += data[i];
		}
	}
	return sum;
}

#ifdef FLASH_TYPE_SD
static int sdcard_read(u32 offset, u32 size, char *buf)
{
	int ret;
	UINT bw;

	ret = f_open(&fil, "0:fdl2.img", FA_OPEN_EXISTING | FA_READ);
	if(ret != FR_OK) {
		printf("f_open failed ret %d\n", ret);
		return -1;
	}
	ret = f_lseek(&fil, offset);
	if(ret != FR_OK) {
		printf("f_lseek failed ret %d\n", ret);
		f_close(&fil);
		return -1;
	}

	if(SPL_IMG_HEADER_SIZE == offset) {
		size = f_size(&fil) - SPL_IMG_HEADER_SIZE;
	}
	ret = f_read(&fil, buf, size, &bw);
	if(ret != FR_OK) {
		printf("f_read failed ret %d\n", ret);
		f_close(&fil);
		return -1;
	}
	f_close(&fil);

	return 0;
}
#endif

//detect main and ocm ready
static void detect_sys_ready(u32 flash_type)
{
	switch (flash_type) {
		case FLASH_SAFETY_NOR:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_SAFETY_NAND_4KMP:
			break;
		default:
			wait_main_sys_ready();
			break;
	}
	wait_ocm_ready();
}

static int flash_init(u32 flash_type, u32 clk, u32 bus_width, u32 read_cnt)
{
	int ret = 0;

	detect_sys_ready(flash_type);
	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		debug("%s", "init sd\n");
		ret = sd_init(clk, bus_width);
		if (ret < 0) {
			trace(SDCARD, SD_INIT_FAIL);
			return ret;
		}
		/* MUST mount fatfs after sd_init success */
		if (!fatfs_mounted) {
			ret = f_mount(&fs, "0:", 1);
			if(ret == FR_NO_FILESYSTEM) {
				trace(SDCARD, SD_MOUNT_FAT_FAIL);
				return -1;
			}
			fatfs_mounted = 1;
			trace(SDCARD, SD_MOUNT_FAT_SUCCESS);
		}
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		debug("%s", "init nor\n");
		ret = spinor_init(flash_type, clk, bus_width);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		debug("%s", "init nand 4K\n");
		ret = spinand_init(flash_type, clk, bus_width);
		if (ret < 0)
			return ret;
		break;
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
		debug("%s", "init nand 2K\n");
		ret = spinand_init(flash_type, clk, bus_width);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		debug("%s", "init emmc uda\n");
		/* first version default user partition */
		ret = emmc_init(clk, bus_width);
		if (ret < 0)
			return ret;
		break;
#endif
#if 0 /* emmc_boot/emmc_dual_boot is not involved in the current SBL phase */
	case FLASH_EMMC_BOOT:
		debug("%s", "init emmc boot\n");
		/* first version default boot partition1 */
		ret = emmc_boot_init(flash_type, clk, bus_width, read_cnt);
		if (ret < 0)
			return ret;
		break;
	case FLASH_EMMC_DUAL_BOOT:
		debug("%s", "init emmc dual boot\n");
		ret = emmc_dual_boot_init(flash_type, clk, bus_width, read_cnt);
		if (ret < 0)
			return ret;
		break;
#endif
#if 0 //no support
	case FLASH_HYPER:
		debug("%s", "init hyper\n");
		ret = hyper_flash_init(flash_type, clk, bus_width);
		if (ret < 0)
			return ret;
		break;
#endif
	default:
		return -1;
	}
	trace(BOOT, BOOT_INIT_DONE);
	return ret;
}
static int flash_read(u32 flash_type, char *buf, u32 flash_addr, int size)
{
	int ret;

	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		ret = sdcard_read(flash_addr, size, buf);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		ret = spinor_read(flash_type, flash_addr, size, (u8 *)buf);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		ret = spinand_read(flash_type, flash_addr, size, buf);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		ret = emmc_read(buf, flash_addr, size);
		if (ret < 0)
			return ret;
		break;
#endif
#if 0  /* emmc_boot/emmc_dual_boot is not involved in the current SBL phase */
	case FLASH_EMMC_BOOT:
		//do not need read
		break;
	case FLASH_EMMC_DUAL_BOOT:
		if (emmc_dual_boot_initialized != 1) {
			ret = emmc_read(buf, flash_addr, size);
			if (ret < 0)
				return ret;
		}
		break;
#endif
#if 0  //no support
	case FLASH_HYPER:
		ret = spi_hyper_read(flash_type, flash_addr, size, (u8 *)buf);
		if (ret < 0)
			return ret;
		break;
#endif
	default:
		return -1;
	}

	return size;
}

static int flash_erase_1s(u32 flash_type, u32 flash_addr, int nblk_size)
{
#if defined(FLASH_TYPE_NOR) || defined(FLASH_TYPE_NAND)
	int ret = 0;
#endif
	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		ret = spinor_erase(flash_type, flash_addr, nblk_size);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		ret = spinand_erase(flash_type, flash_addr, nblk_size);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		// do nothing
		break;
#endif
	case FLASH_HYPER:
		// to do in the future
		break;
	default:
		return -1;
	}

	return nblk_size;
}

static int flash_write_1s(u32 flash_type, char *buf, u32 flash_addr, int size)
{
#if !defined(FLASH_TYPE_SD)
	int ret = 0;
#endif

	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		ret = spinor_write(flash_type, flash_addr, size, (u8 *)buf);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		ret = spinand_write(flash_type, flash_addr, size, buf);
		if (ret < 0)
			return ret;
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		ret = emmc_write((char *)buf, flash_addr, size);
		if (ret < 0)
			return ret;
		break;
#endif
	case FLASH_HYPER:
		// to do in the future
		break;
	default:
		return -1;
	}

	return size;
}
static int flash_get_bus_clk(u32 flash_type, struct img_header *header);
static void flash_reset_param(u32 flash_type, struct img_header *header)
{
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	if (sbl_opt_en[current_flash] == 1U) {
		sbl_opt_en[current_flash] = 0U;
		flash_rxds_en[current_flash] = 0;
		flash_tx_opcode_byteorder_convert[current_flash] = 0;
		flash_data_byteorder_convert[current_flash] = 0;
		current_clock[current_flash] = flash_get_bus_clk(flash_type, header);
	}
#endif
}

#if 0
void flash_1line_rw_test(u32 flash_type, struct img_header *header)
{
	char buf_tmp[0x1000] ={0};
	char buf_tmp_rd[64] = {0};

	ax_memset(buf_tmp, 0xaa, 0x1000);
	printf("flash 1line read/write test start...\n");
	flash_reset_param(flash_type, header);
	flash_init(flash_type, current_clock, BUS_WIDTH_1, 0);
	if (flash_type == FLASH_SAFETY_NOR) {
		flash_read(flash_type, buf_tmp_rd, 0xa0000, 64);
		printf("\nnor read data:\n");
		for(int i = 0; i < 64; i++) {
			printf("%02x ", buf_tmp_rd[i]);
		}
		printf("\nerase and write data...\n");
		flash_erase_1s(flash_type, 0xa0000, 0x1000);
		flash_write_1s(flash_type, buf_tmp, 0xa0000, 0x1000);
		flash_read(flash_type, buf_tmp_rd, 0xa0000, 64);
		printf("\nnor read back data:\n");
		for(int i = 0; i < 64; i++) {
			printf("%02x ", buf_tmp_rd[i]);
		}
	} else {
		flash_read(flash_type, buf_tmp_rd, 0xc0000, 64);
		printf("\nnand read data:\n");
		for(int i = 0; i < 64; i++) {
			printf("%02x ", buf_tmp_rd[i]);
		}
		flash_erase_1s(flash_type, 0xc0000, 0x40000);
		flash_write_1s(flash_type, buf_tmp, 0xc0000, 0x1000);
		flash_read(flash_type, buf_tmp_rd, 0xc0000, 64);
		printf("\n nand read back data:\n");
		for(int i = 0; i < 64; i++) {
			printf("%02x ", buf_tmp_rd[i]);
		}
	}
}
#endif

static int part_info_init(u32 flash_type, struct storage_partition *safety_parts, u32 s_nparts, struct storage_partition *main_parts, u32 m_nparts)
{
	int ret = -1;
	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		ret = spinor_part_info_init(safety_parts, s_nparts, main_parts, m_nparts);
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		ret = spinand_part_info_init(safety_parts, s_nparts, main_parts, m_nparts);
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		ret = emmc_part_info_init(safety_parts, s_nparts, main_parts, m_nparts);
		break;
#endif
	case FLASH_HYPER:
		// to do in the future
		break;
	default:
		return -1;
	}

	return ret;
}
static struct part_map *get_partition(u32 flash_type, u8* part_name)
{
	struct part_map *part = NULL;
	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		part = spinor_get_partition(part_name);
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		part = spinand_get_partition(part_name);
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		part = emmc_get_partition(part_name);
		break;
#endif
	case FLASH_HYPER:
		// to do in the future
		break;
	default:
		return NULL;
	}

	return part;
}

int get_erase_size(u32 flash_type, u32 *erase_size)
{
	switch (flash_type) {
#if defined(FLASH_TYPE_NAND)
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			*erase_size = 1u<<spinand_blk_size_shift;
			break;
#endif
#if defined(FLASH_TYPE_NOR)
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			*erase_size = SPINOR_ERASE_SIZE;
			break;
#endif
		default:
			printf("part_write not support emmc now\n");
			return -1;
	}
	return 0;
}

int part_write(u32 flash_type, u8* part_name, u8* pbuf, u32 offset, u32 nbytes, enum boot_medium medium)
{
	struct part_map *part;
	int ret = -1;
	u32 bus_width;
	u32 write_offset;
	u32 write_len;
	u32 erase_offset;
	u32 erase_len;
	u32 erase_size;

	current_flash = medium;
	part = get_partition(flash_type, part_name);
	if (part == NULL) {
		printf("Partition %s not found!\n", part_name);
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	bus_width = current_bus_width[current_flash];
	if ((flash_type != FLASH_EMMC) && (bus_width != BUS_WIDTH_1) ) {
		printf("Only 1-bit width flash support part write!\n");
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	write_len = nbytes;
	write_offset = part->phy_start + offset;
	if (offset + nbytes > part->len) {
		printf("Write size 0x%x exceeds partition %s size 0x%x\n",
			nbytes, part_name, part->len);
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	if (flash_type != FLASH_EMMC) {
		ret = get_erase_size(flash_type, &erase_size);
		if (ret < 0) {
			current_flash = BOOT_MEDIUM_PRIMARY;
			return ret;
		}

		erase_offset = write_offset & ~(erase_size-1);
		erase_len = ((write_offset + write_len + erase_size -1) & ~(erase_size-1)) - erase_offset;
		debug("flash_erase_1s: erase_offset=0x%x, erase_len=0x%x\n", erase_offset, erase_len);
		ret = flash_erase_1s(flash_type, erase_offset, erase_len);
		if (ret < 0) {
			printf("flash_erase_1s failed!\n");
			current_flash = BOOT_MEDIUM_PRIMARY;
			return ret;
		}
	}

	debug("flash_write_1s: write_offset=0x%x, write_len=0x%x pbuf[0]=0x%x\n", write_offset, write_len, pbuf[0]);
	ret = flash_write_1s(flash_type, (char *)pbuf, write_offset, write_len);
	if (ret < 0) {
		printf("flash_write_1s failed!\n");
		current_flash = BOOT_MEDIUM_PRIMARY;
		return ret;
	}

	current_flash = BOOT_MEDIUM_PRIMARY;
	return ret;
}

int part_read(u32 flash_type, u8* part_name, u8* pbuf, u32 offset, u32 nbytes, enum boot_medium medium)
{
	struct part_map *part;
	int ret = -1;
	u32 bus_width;
	u32 read_offset;
	u32 read_len;

	current_flash = medium;
	part = get_partition(flash_type, part_name);
	if (part == NULL) {
		printf("Partition %s not found!\n", part_name);
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	bus_width = current_bus_width[current_flash];
	if ((flash_type != FLASH_EMMC) && (bus_width != BUS_WIDTH_1) ) {
		printf("Only 1-bit width flash support part read!\n");
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	read_len = nbytes;
	read_offset = part->phy_start + offset;
	if (offset + nbytes > part->len) {
		printf("Read size 0x%x exceeds partition %s size 0x%x\n",
			nbytes, part_name, part->len);
		current_flash = BOOT_MEDIUM_PRIMARY;
		return -1;
	}

	debug("flash_read: read_offset=0x%x, read_len=0x%x\n", read_offset, read_len);
	ret = flash_read(flash_type, (char *)pbuf, read_offset, read_len);
	if (ret < 0) {
		current_flash = BOOT_MEDIUM_PRIMARY;
		return ret;
	}
	debug("part_read done: read_offset=0x%x, read_len=0x%x pbuf[0]=0x%x\n", read_offset, read_len, pbuf[0]);
	current_flash = BOOT_MEDIUM_PRIMARY;
	return 0;
}

#ifdef CONFIG_MANAGE_AB
static int flash_init_ext(u32 flash_type, u32 clk, u32 bus_width, u32 read_cnt, enum boot_medium medium)
{
	int ret = -1;
	current_flash = medium;
	ret = flash_init(flash_type, clk, bus_width, 0);
	current_flash = BOOT_MEDIUM_PRIMARY;
	return ret;
}
static int set_secondflash_params(u32 flash_type)
{
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	int sample_delay = -1;
#endif

	switch (flash_type) {
#ifdef FLASH_TYPE_SD
	case FLASH_SD:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NOR
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_NAND
	case FLASH_NAND_2K:
		spinand_page_size_shift = 11; //2KB
		spinand_blk_size_shift = 17; //128KB
		spinand_oob_size_shift = 6; //64Byte
		spinand_oob_len = 1;
		spinand_planes = 1;
		break;
	case FLASH_NAND_2KMP:
		spinand_page_size_shift = 11; //2KB
		spinand_blk_size_shift = 18; //256KB
		spinand_oob_size_shift = 6; //64Byte
		spinand_oob_len = 1;
		spinand_planes = 2;// maybe suport
		break;
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
		// do nothing
		break;
	case FLASH_NAND_4K:
		spinand_page_size_shift = 12; //4KB
		spinand_blk_size_shift = 18; //256KB
		spinand_oob_size_shift = 7; //128 bytes
		spinand_oob_len = 1;
		spinand_planes = 1;
		break;
	case FLASH_NAND_4KMP:
		spinand_page_size_shift = 12; //4KB
		spinand_blk_size_shift = 19; //512KB
		spinand_oob_size_shift = 7; //128 bytes
		spinand_oob_len = 1;
		spinand_planes = 2;// maybe suport
		break;
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		// do nothing
		break;
#endif
#ifdef FLASH_TYPE_EMMC
	case FLASH_EMMC:
		// do nothing
		break;
#endif
	case FLASH_HYPER:
		// to do in the future
		break;
	default:
		return -1;
	}

#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	if(FLASH_NAND_2K == flash_type || FLASH_NAND_2KMP == flash_type || FLASH_NAND_4K == flash_type || FLASH_NAND_4KMP == flash_type) {
		sample_delay = parse_main_nand_para_sample_delay_from_config();
		if(sample_delay < 0) {
			printf("parse_main_nand_para_sample_delay_from_config get %d failed\n", sample_delay);
			return -1;
		}
		debug("parse_main_nand_para_sample_delay_from_config get %d\n", sample_delay);
		flash_delay_setting[3] = sample_delay;
		flash_delay_setting[4] = sample_delay;
	}
#endif

	return 0;
}
#endif

#if 0 /* Just reserved for flash API test */
void part_write_read_test(u32 flash_type, u8* part_name, u8* pbuf, u32 offset, u32 nbytes, enum boot_medium second_flash)
{
	int ret = -1;
	u8 read_buf[4096] = {0};
	ret = part_write(flash_type, part_name, pbuf, offset, nbytes, second_flash);
	if (ret < 0) {
		printf("part write failed! flash_type: %u part_name: %s, nbytes: %u\n, second_flash: %d\n", flash_type, part_name, nbytes, second_flash);
		return ;
	}
	ret = part_read(flash_type, part_name, read_buf, offset, nbytes, second_flash);
	if (ret < 0) {
		printf("part read failed! flash_type: %u part_name: %s, nbytes: %u\n, second_flash: %d\n", flash_type, part_name, nbytes, second_flash);
		return ;
	}
	if (ax_memcmp(pbuf, read_buf, nbytes) != 0) {
		printf("part write/read data mismatch! flash_type: %u part_name: %s, nbytes: %u\n, second_flash: %d\n", flash_type, part_name, nbytes, second_flash);
		return ;
	}
	printf("part write/read test success! flash_type: %u part_name: %s, nbytes: %u\n, second_flash: %d\n", flash_type, part_name, nbytes, second_flash);
	return ;
}
#endif

static int flash_get_bus_width(u32 flash_type, struct img_header *header)
{
	int bus_width = BUS_WIDTH_1;

	switch (flash_type) {
	case FLASH_SD:
		if (SDCARD_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		break;
	case FLASH_NOR:
		if (SPI_NOR_BUSWIDTH_8 & header->capability)
			bus_width = BUS_WIDTH_8;
		else if (SPI_NOR_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		break;
	case FLASH_SAFETY_NOR:
		if (SPI_NOR_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		break;
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
		if (SPI_NAND_BUSWIDTH_8 & header->capability)
			bus_width = BUS_WIDTH_8;
		else if (SPI_NAND_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		break;
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		if (SPI_NAND_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		break;
	case FLASH_EMMC:
		if (MMC_BUSWIDTH_4 & header->capability)
			bus_width = BUS_WIDTH_4;
		if (MMC_BUSWIDTH_8 & header->capability)
			bus_width = BUS_WIDTH_8;
		break;
#if 0  /* emmc_boot/emmc_dual_boot is not involved in the current SBL phase */
	case FLASH_EMMC_DUAL_BOOT:
		if (emmc_dual_boot_initialized != 1) {
			if (MMC_BUSWIDTH_4 & header->capability)
				bus_width = BUS_WIDTH_4;
			if (MMC_BUSWIDTH_8 & header->capability)
				bus_width = BUS_WIDTH_8;
		}
		break;
#endif
	case FLASH_HYPER:
		if (SPI_NOR_BUSWIDTH_8 & header->capability)
			bus_width = BUS_WIDTH_8;
		break;
	}

	return bus_width;
}

static int flash_get_bus_clk(u32 flash_type, struct img_header *header)
{
	int bus_clk = DEFAULT_EMMC_CLK;

	switch (flash_type) {
	case FLASH_SD:
		//TBD:
		bus_clk = DEFAULT_SD_CLK;
		break;

	case FLASH_EMMC:
		if (MMC_BUSCLK_25M & header->capability)
			bus_clk = LEGACY_EMMC_CLK;
		if (MMC_BUSCLK_50M & header->capability)
			bus_clk = HS_EMMC_CLK;
		break;
#if 0 /* emmc_boot/emmc_dual_boot is not involved in the current SBL phase */
	case FLASH_EMMC_DUAL_BOOT:
		if (emmc_dual_boot_initialized != 1) {
			if (MMC_BUSCLK_25M & header->capability)
				bus_clk = LEGACY_EMMC_CLK;
			if (MMC_BUSCLK_50M & header->capability)
				bus_clk = HS_EMMC_CLK;
		}
		break;
#endif
	case FLASH_NAND_2K:
	case FLASH_NAND_2KMP:
	case FLASH_SAFETY_NAND_2K:
	case FLASH_SAFETY_NAND_2KMP:
	case FLASH_NAND_4K:
	case FLASH_NAND_4KMP:
	case FLASH_SAFETY_NAND_4K:
	case FLASH_SAFETY_NAND_4KMP:
		bus_clk = SPINAND_DEFAULT_CLK;
		if (SPI_NAND_BUSCLK_25M & header->capability)
			bus_clk = SPINAND_25M_CLK;
		if (SPI_NAND_BUSCLK_50M & header->capability)
			bus_clk = SPINAND_50M_CLK;
		break;
	case FLASH_HYPER:
	case FLASH_NOR:
	case FLASH_SAFETY_NOR:
		bus_clk = SPINOR_DEFAULT_CLK;
		if (SPI_NOR_BUSCLK_25M & header->capability)
			bus_clk = SPINOR_25M_CLK;
		if (SPI_NOR_BUSCLK_50M & header->capability)
			bus_clk = SPINOR_50M_CLK;
		break;
	}

	return bus_clk;
}

static int verify_img_header(struct img_header *header)
{
	if(header->magic_data != IMG_HEADER_MAGIC_DATA)
		return -1;

	if(calc_word_chksum((int *)&header->capability, FIRST_HEAD_SIZE - 8) != header->check_sum)
		return -1;

	return 0;
}

#if 0
static void set_emmc_boot_param(u32 flash_type, u32 * bus_width, u32 * read_cnt)
{
	switch (flash_type) {
		case FLASH_EMMC_BOOT:
			flash_clk_array[0] = 50000000;
			flash_clk_array[1] = 25000000;
			flash_clk_array[2] = 10000000;
			*bus_width = BUS_WIDTH_4;
			*read_cnt = 0x200; /* 256K, block:512B */
			break;
		case FLASH_EMMC_DUAL_BOOT:
			flash_clk_array[1] = 50000000;
			flash_clk_array[2] = 25000000;
			*bus_width = BUS_WIDTH_4;
			*read_cnt = 0x100; /* 128K, block:512B */
			break;
		default:
			*read_cnt = 0x200; /* 256K, block:512B */
			*bus_width = BUS_WIDTH_1;
			break;
	}
}
#endif

int read_img_header(u32 flash_type, struct img_header *header, u32 slot)
{
	int i = 0;
	u32 read_cnt = 0;
	u32 bus_width = BUS_WIDTH_1;
	int bus_clk = 0;
	int ret = 0;

#if 0     //mark done: sbl don't read sbl's header again  in this stage
	int clk_nums = sizeof(flash_clk_array) / sizeof(flash_clk_array[0]);
	u32 flash_addr = 0;
	u32 base_addr = 0;
	u32 slot_size = 0x20000;/* 128K */

	/* read image header, try different bus frequency if failed
	 * emmc/sd use 10Mhz
	 */
	switch (flash_type) {
		case FLASH_EMMC_BOOT: /* BOOT 256K */
			/* if is emmc boot, if emmc boot read verify filed, try again */
			i = 0;
			cpu_clk_config();
			set_emmc_boot_param(flash_type, &bus_width, &read_cnt);
			clk_nums = (sizeof(flash_clk_array) / sizeof(flash_clk_array[0]));
			break;
		case FLASH_EMMC:
			/* if is emmc uda, we use 10Mhz freq, do not reduce frequency processing. */
			base_addr = EMMC_GPT_SIZE;
			i = 1;
			clk_nums = (sizeof(flash_clk_array) / sizeof(flash_clk_array[0])) - 1;
			break;
		case FLASH_EMMC_DUAL_BOOT:
			/* try 2 times */
			i = 1;
			emmc_dual_boot_read_header = 1;
			cpu_clk_config();
			set_emmc_boot_param(flash_type, &bus_width, &read_cnt);
			clk_nums = (sizeof(flash_clk_array) / sizeof(flash_clk_array[0]));
			break;
		case FLASH_SD:
			/* if is sd, we use 10Mhz freq, do not reduce frequency processing. */
			i = 1;
			clk_nums = (sizeof(flash_clk_array) / sizeof(flash_clk_array[0])) - 1;
			break;
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			spinand_page_size_shift = 12;
			spinand_blk_size_shift = 18;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
			i = 2;
			clk_nums = sizeof(flash_clk_array) / sizeof(flash_clk_array[0]);
			slot_size = 0xC0000; //768K
			spinand_init_part_info(0, 0);
			break;
		case FLASH_HYPER:
			slot_size = 0x40000; //256K
		case FLASH_NOR:
		case FLASH_SAFETY_NOR:
		default:
			i = 2;
			clk_nums = sizeof(flash_clk_array) / sizeof(flash_clk_array[0]);
			break;
	}

	for(; i < clk_nums; i++) {
		flash_addr = base_addr + slot_size * slot;
		if (flash_type == FLASH_EMMC_DUAL_BOOT) {
			flash_addr = base_addr;
		}
		if(flash_init(flash_type, flash_clk_array[i], bus_width, read_cnt) < 0)
		{
			log_print_to_buf(LOG_FLASH_INIT_FAIL);
			trace(BOOT, BOOT_FLASH_CLK_BW_DEFAULT_INIT_FAIL);
			continue;
		}

		/* read first img header from flash 0 or 128K or 256K */
		if(flash_read(flash_type, (char *)header, flash_addr, FIRST_HEAD_SIZE) < 0)
		{
			log_print_to_buf(LOG_FLASH_READ_FAIL);
			trace(BOOT, BOOT_READ_IMG_HEADER_FAIL);
			continue;
		}
		if (flash_type == FLASH_EMMC_BOOT) {
			/* copy to header from boot addr */
			dma_memcpy((ulong)header, (ulong)EMMC_BOOT_BASE + (ulong)flash_addr, IMG_HEADER_SIZE);
		}
#ifdef DEBUG
		dump_reg((unsigned int)header, 256);
#endif

		if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized == 1)) {
			/* copy to header from boot addr */
			dma_memcpy((ulong)header, (ulong)EMMC_BOOT_BASE + (ulong)flash_addr, IMG_HEADER_SIZE);
		}
		/* continue slow down if checksum failed */
		if(verify_img_header(header) < 0) {
			log_print_to_buf(LOG_FLASH_CHKSUM_FAIL);
			trace(BOOT, BOOT_VERIFY_HEADER_FAIL);
			continue;
		}
		break;
	}

	/* all bus frequency don't work */
	if(i >= clk_nums) {
		return BOOT_READ_HEADER_FAIL;
	}
#else
	switch (flash_type) {
		case FLASH_EMMC:  /* if is emmc uda, we use 10Mhz freq, do not reduce frequency processing. */
		case FLASH_SD:    /* if is sd, we use 10Mhz freq, do not reduce frequency processing. */
			i = 1;
			break;
#ifdef FLASH_TYPE_NAND
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
#ifndef SUPPORT_COMMON_FLASH_DRIVER
			spinand_page_size_shift = 12;
			spinand_blk_size_shift  = 18;
#endif
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
			i = 2;
#ifndef SUPPORT_COMMON_FLASH_DRIVER
	if (part_init_flag == 0) {
		#if CONFIG_PARTITION_FROM_STORAGE
			spinand_init_part_info(0, 0, 0, 0);
		#else
			#ifdef CONFIG_MANAGE_AB
			spinand_init_part_info(FLASH_BASE_ADDR_NAND_SPL, (FLASH_BASE_ADDR_NAND_SPL + SLOT_SIZE_NAND_SPL),
									FLASH_BASE_ADDR_NAND_AUTOSAR, (FLASH_BASE_ADDR_NAND_AUTOSAR + SLOT_SIZE_NAND_AUTOSAR));
			#else
			spinand_init_part_info(FLASH_BASE_ADDR_NAND_SPL, FLASH_BASE_ADDR_NAND_AUTOSAR,
									(FLASH_BASE_ADDR_NAND_AUTOSAR + SLOT_SIZE_NAND_AUTOSAR), 0);
			#endif
		#endif
	}
#endif
			break;
#endif
		default:
			i = 2;
			break;
	}

#ifdef FLASH_TYPE_NAND
	/* sync from ROM last commit(88ec1779625902f424968317473114e6ed703184) */
	#ifndef SUPPORT_COMMON_FLASH_DRIVER
	if (flash_type == FLASH_NAND_4KMP ||
		flash_type == FLASH_SAFETY_NAND_4KMP ||
		flash_type == FLASH_NAND_2KMP ||
		flash_type == FLASH_SAFETY_NAND_2KMP) {
		spinand_planes = 2;
	}
	#endif
#endif

	#if SPINOR_DEBUG_ENABLE || SPINAND_DEBUG_ENABLE ||  defined WRITE_TEST
	printf("Add 1 line flash_init for spinor/spinand/hyper/emmc write image scene\n");
	flash_init(flash_type, flash_clk_array[i], bus_width, read_cnt);
	#endif
#endif

#ifndef SUPPORT_COMMON_FLASH_DRIVER
	/* decode nand org info */
	if (flash_type  == FLASH_NAND_2K || flash_type  == FLASH_NAND_4K
		|| flash_type  == FLASH_NAND_2KMP || flash_type  == FLASH_NAND_4KMP
		|| flash_type == FLASH_NOR || flash_type == FLASH_SAFETY_NOR
		|| flash_type  == FLASH_SAFETY_NAND_2K || flash_type  == FLASH_SAFETY_NAND_4K
		|| flash_type == FLASH_SAFETY_NAND_2KMP || flash_type  == FLASH_SAFETY_NAND_4KMP
		|| flash_type  == FLASH_HYPER) {
#if defined(FLASH_TYPE_NAND)
		spinand_page_size_shift = (header->nand_nor_cfg & GENMASK(1, 0)) + 11;
		spinand_blk_size_shift =  ((header->nand_nor_cfg & GENMASK(4, 2)) >> 2) + 16;
		spinand_oob_size_shift = ((header->nand_nor_cfg & GENMASK(6, 5)) >> 5) + 6;
		spinand_oob_len = (header->nand_nor_cfg & BIT(7)) ? 2 : 1;
		spinand_planes = (header->nand_ext_cfg & GENMASK(1, 0));
#endif
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
		flash_delay_setting[0] = header->flash_delay_setting[0];
		flash_delay_setting[1] = header->flash_delay_setting[1];
#endif
#if defined(FLASH_TYPE_NOR)
		spinor_qe_rdsr = (header->nand_nor_cfg & GENMASK(15, 8)) >> 8;
		spinor_qe_wrsr = (header->nand_nor_cfg & GENMASK(23, 16)) >> 16;
		spinor_qe_bit = (header->nand_nor_cfg & GENMASK(31, 24)) >> 24;
		spinor_qe_cfg_parsred = 1;
#endif
	}

	#if 0   /*  sbl don't read sbl's header to  decode nand part info */
	/* decode nand part info */
	if (flash_type  == FLASH_NAND_2K || flash_type  == FLASH_NAND_4K
		|| flash_type  == FLASH_NAND_2KMP || flash_type  == FLASH_NAND_4KMP
		|| flash_type  == FLASH_SAFETY_NAND_2K || flash_type  == FLASH_SAFETY_NAND_4K
		|| flash_type == FLASH_SAFETY_NAND_2KMP || flash_type  == FLASH_SAFETY_NAND_4KMP) {
		ret = spinand_init_part_info(header->autosar_flash_addr[0], header->autosar_flash_addr[1]);
		if(ret < 0) {
			trace(BOOT, BOOT_READ_IMG_HEADER_FAIL);
			return BOOT_READ_HEADER_FAIL;
		}
	}
	#endif

#if defined(FLASH_TYPE_NOR)
	if (BIT(2) & header->nand_ext_cfg) {
		spi_nor_volatile_write = 1;
	}
#endif

#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	if (BIT(3) & header->nand_ext_cfg) {
		spi_dynamic_qe = 1;
	}

	if (SPI_DQS_EN & header->capability) {
		flash_rxds_en[current_flash] = 1;
	}

	if (FLASH_TX_OPCODE_BYTEORDER_CONVERT & header->capability) {
		flash_tx_opcode_byteorder_convert[current_flash] = 1;
	}

	if (FLASH_DATA_BYTEORDER_CONVERT & header->capability) {
		flash_data_byteorder_convert[current_flash] = 1;
	}
	if (SBL_USE_INDEPENDENT_OPTIMIZATIONS & header->capability) {
		sbl_opt_en[current_flash] = 1U;
	}

	if (sbl_opt_en[current_flash] == 1U) {
		flash_opt_param[current_flash] = header->sbl_opt_param;
		flash_rxds_en[current_flash] = flash_opt_param[current_flash].dqs_en;
		flash_tx_opcode_byteorder_convert[current_flash] = flash_opt_param[current_flash].cmd_convert;
		flash_data_byteorder_convert[current_flash] = flash_opt_param[current_flash].data_convert;
	}
#endif
#endif

#if 0  /* emmc_boot/emmc_dual_boot is not involved in the current SBL phase */
	if (flash_type == FLASH_EMMC_BOOT) {
		trace(BOOT, BOOT_READ_HEADER);
		return 0;
	}
	if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized == 1)) {
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_BOOT_READ_HEADER_FINISH);
		return 0;
	} else {
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_READ_HEADER_FINISH);
		emmc_dual_boot_read_header = 0;
	}
	if(flash_type == FLASH_EMMC_DUAL_BOOT) {
		emmc_phy_legacy_delayline = header->emmc_phy_legacy_delayline;
		emmc_phy_hs_delayline = header->emmc_phy_hs_delayline;
	}
#endif
#if defined(FLASH_TYPE_EMMC)
	if(flash_type == FLASH_EMMC) {
		emmc_phy_legacy_delayline = header->emmc_phy_legacy_delayline;
		emmc_phy_hs_delayline = header->emmc_phy_hs_delayline;
	}
#endif
#if defined(FLASH_TYPE_SD)
	if(flash_type == FLASH_SD)
		sd_phy_default_delayline = header->sd_phy_default_delayline;
#endif
	/* configure bus width and bus clk if needed */
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	if (use_1s_mode) {
		bus_width = BUS_WIDTH_1;
		sbl_opt_en[current_flash] = 0U;
	} else {
		bus_width = flash_get_bus_width(flash_type, header);
	}

	if (sbl_opt_en[current_flash] == 1U) {
		bus_clk = flash_opt_param[current_flash].bus_clk * 1000000U;
		debug("sbl_opt_en bus_clk: %d\n", bus_clk);
	} else {
		bus_clk = flash_get_bus_clk(flash_type, header);
	}
#else
	bus_width = flash_get_bus_width(flash_type, header);
	bus_clk = flash_get_bus_clk(flash_type, header);
#endif

	if ((bus_width != current_bus_width[current_flash]) || (bus_clk != current_clock[current_flash])) {
		ret = flash_init(flash_type, bus_clk, bus_width, read_cnt);//mark don't need emmc boot
		if(ret < 0) {
			printf("flash init failed: ret %d flash_type %d bus_clk %d bus_width %d\n", ret, flash_type, bus_clk, bus_width);
			trace(BOOT, BOOT_FLASH_CLK_BW_PERROMANCE_SWITCH_FAIL);
			if(flash_init(flash_type, flash_clk_array[i], BUS_WIDTH_1, read_cnt) < 0)
			{
				printf("flash init failed: flash_type %d bus_clk %d bus_width %d\n", flash_type, flash_clk_array[i], BUS_WIDTH_1);
				trace(BOOT, BOOT_FLASH_CLK_BW_DEFAULT_SWITCH_FAIL);
				return BOOT_FLASH_INIT_FAIL;
			}
		}
		current_bus_width[current_flash] = bus_width;
		current_clock[current_flash] = bus_clk;
	}
	trace(BOOT, BOOT_READ_HEADER);
	return 0;
}

#if 0  //mark done: ce init already done in ROM phase
int ce_hw_init(u32 flash_type, struct img_header *header, u32 slot)
{
	u32 base_addr = 0;
	u32 flash_addr = 0;
	u32 slot_size = 0x20000;//128K
	int secure_en = is_secure_enable() || (header->security_attr & SW_SECUREBOOT_ENABLE);
	int cipher_en = is_cipher_enable() || (header->security_attr & IMG_CIPHER_ENABLE) ? 1 : 0;
	int ce_clk_up_flag = (header->security_attr & CE_CLK_UP_MODE) ? 1 : 0;
	int ce_wait_done = 0;
	char *img_addr = (char *)CE_FW_LOAD_ADDR;

	/* if hash and crypto not enabled, just return */
	if (!secure_en && !cipher_en)
	{
		trace(BOOT, BOOT_CE_BYPASS);
		return 0;
	}

	switch (flash_type) {
		case FLASH_EMMC:
			base_addr = EMMC_GPT_SIZE;
			break;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			slot_size = 0xC0000; //768K
			break;
		case FLASH_HYPER:
			slot_size = 0x40000; //256K
			break;
		default:
			break;
	}

	/* read ce fw */
	flash_addr = base_addr + slot_size * slot + header->fw_flash_offset;
	if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized != 1)) {
		flash_addr = base_addr + header->fw_flash_offset;
	}
	if(flash_read(flash_type, img_addr, flash_addr, header->fw_size) < 0)
	{
		log_print_to_buf(LOG_FLASH_READ_FAIL);
		trace(BOOT, BOOT_READ_CE_FW_FAIL);
		return BOOT_IMG_READ_FAIL;
	}
	if (flash_type == FLASH_EMMC_BOOT) {
		img_addr = (char *)(ulong)(EMMC_BOOT_BASE + flash_addr);
	}
	if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized == 1)) {
		img_addr = (char *)(ulong)(EMMC_BOOT_BASE + flash_addr);
	}

	/* verify checksum if needed */
	if(header->capability & FW_CHECK_ENABLE) {
		/* read the bankup ce fw if checksum failed */
		if (calc_word_chksum((int *)img_addr, header->fw_size) != header->fw_check_sum) {
			log_print_to_buf(LOG_FLASH_CHKSUM_FAIL);
			trace(BOOT, BOOT_VERIFY_CE_FW_FAIL);
			return BOOT_IMG_CHECK_FAIL;
		}
	}

	/* run fw to initial ce hw don't wait init done*/
	set_ce_fw_addr((u32)img_addr);
	set_ce_fw_size(header->fw_size);
	if (secure_init((u32)img_addr, header->fw_size, ce_clk_up_flag, ce_wait_done) < 0)
	{
		log_print_to_buf(LOG_SECURE_INIT_FAIL);
		trace(BOOT, BOOT_SECURE_INIT_FAIL);
		return BOOT_EIP_INIT_FAIL;
	}
	trace(BOOT, BOOT_CE_INIT);

	return 0;
}
#endif


int secure_boot_image(struct basic_img_header *header, char *img_addr, IMAGE_TYPE img_type, u32 flash_type)
{
	int ret = 0;
	int secure_en        = 0;
	int cipher_en        = 0;
	int key_len          = 0;
	int *rootkey         = NULL;
	int *wrap_key        = NULL;

	/* SecureBoot: secure init at sbl phase */
	secure_en = is_secure_enable();
	cipher_en = is_cipher_enable() || (header->capability & BASIC_IMG_CIPHER_ENABLE) ? 1 : 0;
	key_len   = (header->capability & BASIC_RSA_3072_MODE) ? 3072 : 2048;
	if(FLASH_SD == flash_type) {
		cipher_en = 0;
	}
#ifdef SECURE_BOOT_ENABLE
	secure_en = 1;
#endif
	if(secure_en || cipher_en) {
		ret = secure_init();
		if(SECURE_SUCCESS != ret) {
			printf("secure init failed(%d)\n", ret);
			return BOOT_EIP_INIT_FAIL;
		}
		debug("secure_init ok\n");
	}

	/* SecureBoot: decryption image data */
	if (cipher_en) {
		wrap_key = get_aes_wrapkey();
		rootkey  = get_rootkey();
		ret = cipher_aes_ecb_wrapkey_decrypto(rootkey, wrap_key, remap_virt_to_phy_boot((u32)img_addr), remap_virt_to_phy_boot((u32)img_addr), header->img_size - (header->img_size % 16));
		if (ret < 0) {
			printf("secure aes decrypto failed(%d)\n", ret);
			printf("[secure dbg] CE status(0x683fe0) = 0x%x, mailbox status(0x683f00) = 0x%x\n", readl(0x683fe0), readl(0x683f00));
			return BOOT_AES_FAIL;
		}
		debug("decryption image %d ok\n", img_type);
	}

	/* SecureBoot: signature verification for image data */
	if (secure_en) {
		ret = public_key_verify(remap_virt_to_phy_boot((u32)&header->key_n_header), (int)((u32)&header->sig_header - (u32)&header->key_n_header));
		if (ret < 0) {
			printf("secure public key verify failed(%d)\n", ret);
			printf("[secure dbg] CE status(0x683fe0) = 0x%x, mailbox status(0x683f00) = 0x%x\n", readl(0x683fe0), readl(0x683f00));
			return SECURE_PUBLIC_KEY_CHECK_FAIL;
		}
		ret = cipher_sha256(remap_virt_to_phy_boot((u32)img_addr), (char *)hash_digest, header->img_size);
		if (ret < 0) {
			printf("secure cipher sha256 failed(%d)\n", ret);
			return BOOT_SHA_FAIL;
		}
		ret = cipher_rsa_verify(remap_virt_to_phy_boot((u32)&header->key_n_header), remap_virt_to_phy_boot((u32)&header->sig_header), hash_digest, key_len);
		if (ret < 0) {
			printf("secure cipher rsa verify failed(%d)\n", ret);
			return BOOT_RSA_FAIL;
		}
		debug("signature verification image %d ok\n", img_type);
	}

	if(secure_en || cipher_en) {
		ret = secure_deinit();
		if(ret) {
			printf("secure deinit failed(%d)\n", ret);
			return ret;
		}
		debug("secure_deinit ok\n");
	}

	return 0;
}


static void set_secureboot_failed(u32 flash_type, IMAGE_TYPE img_type, u32 slot)
{
	const char *name = NULL;
	int ret = 0;

	switch (img_type) {
	case IMAGE_SPL:
		name = "spl";
		break;
	case IMAGE_RTOS:
		name = "rtos";
		break;
	default:
		printf("Invalid img_type number %d\n", img_type);
		ret = -1;
		break;
	}
	if (ret == 0) {
		printf("Secure boot: mark %s  slot:%d partition as failed\n", name, (slot));
		/* write failure status to storage or environment variable here */
	}
}

__attribute__((optimize("O0"))) int read_image(u32 flash_type, IMAGE_TYPE img_type, u32 slot)
{
	u32 base_addr        = 0;
	u32 slot_size        = 0;
	u32 flash_addr       = 0;
	u32 header_size      = 0;
	struct basic_img_header *header = NULL;
	char *img_addr       = NULL;
	u32  img_load_zip_addr = 0;
	u32  boot_addr       = 0;
	u32  header_img_size = 0;
	int zip_en           = 0;
	int check_enable     = 0;
	u32 img_size         = 0;
	gzipd_header_info_t *gzipd_header = NULL;
	int ret = 0;
	u32 cpy_size         = 0;

	struct img_header *header_sbl = get_img_header();
	int rom_secure_en = is_secure_enable() || (header_sbl->security_attr & SW_SECUREBOOT_ENABLE);
	int rom_cipher_en = is_cipher_enable() || (header_sbl->security_attr & IMG_CIPHER_ENABLE) ? 1 : 0;
	u8 flag_parall_load_rtos = 0;
	u8 flag_parall_load_rtos_header_valid = 0;
	u8 flag_parall_load_rtos_had_done = 0;

	if(IMAGE_SPL == img_type) {
		header       = (struct basic_img_header *)SPL_IMG_HEADER_BASE;
		header_size  = SPL_IMG_HEADER_SIZE;
		boot_addr    = SPL_IMG_DATA_BASE;
		img_load_zip_addr = SPL_IMG_ZIP_BASE;
	} else if(IMAGE_RTOS == img_type) {
		header       = (struct basic_img_header *)AUTOSAR_IMG_HEADER_BASE;
		if((rom_secure_en || rom_cipher_en) && (header_sbl->autosar_load_addr > 0)) {
			/* Updated flags related to RTOS parallel loading conditions */
			if(0 == g_reset_boot_flag) {
				flag_parall_load_rtos = 1;
				header   = (struct basic_img_header *)header_sbl->autosar_load_addr;
				if(0 == verify_img_header((struct img_header *)header)) {
					flag_parall_load_rtos_header_valid = 1;
				}
				debug("parall rtos(first): update flags 0x%x 0x%x  header 0x%x \n", flag_parall_load_rtos, flag_parall_load_rtos_header_valid, header);
			} else {
				flag_parall_load_rtos = 0;
			}
		}
		header_size  = AUTOSAR_IMG_HEADER_SIZE;
		boot_addr    = AUTOSAR_IMG_DATA_BASE;
		img_load_zip_addr = AUTOSAR_IMG_ZIP_BASE;
	} else {
		return -EINVAL;
	}

	debug("read_image: flash_type 0x%x, img_type 0x%x, slot 0x%x\n", flash_type, img_type, slot);
#if CONFIG_PARTITION_FROM_STORAGE
	if(FLASH_SD != flash_type) {
		if(IMAGE_SPL == img_type) {
			#ifdef CONFIG_MANAGE_AB
			ret  = find_offset_by_part_name("spl_a", &base_addr);
			ret |= find_size_by_part_name("spl_a",   &slot_size);
			#else
			ret  = find_offset_by_part_name("spl",   &base_addr);
			ret |= find_size_by_part_name("spl",     &slot_size);
			#endif
			if(ret) {
				return -EINVAL;
			}
		} else if (IMAGE_RTOS == img_type) {
			#ifdef CONFIG_MANAGE_AB
			ret  = find_offset_by_part_name("rtos_a", &base_addr);
			ret |= find_size_by_part_name("rtos_a",   &slot_size);
			#else
			ret  = find_offset_by_part_name("rtos",   &base_addr);
			ret |= find_size_by_part_name("rtos",     &slot_size);
			#endif
			if(ret) {
				return -EINVAL;
			}
		}
	}
	debug("partition parse (storage): offset 0x%x, size 0x%x\n", base_addr, slot_size);
#else
	switch (flash_type) {
		case FLASH_EMMC:
			if(IMAGE_SPL == img_type) {
				base_addr = FLASH_BASE_ADDR_EMMC_SPL;
				slot_size = SLOT_SIZE_EMMC_SPL;
			} else {
				base_addr = FLASH_BASE_ADDR_EMMC_AUTOSAR;
				slot_size = SLOT_SIZE_EMMC_AUTOSAR;
			}
			break;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			if(IMAGE_SPL == img_type) {
				base_addr = FLASH_BASE_ADDR_NAND_SPL;
				slot_size = SLOT_SIZE_NAND_SPL;
			} else {
				base_addr = FLASH_BASE_ADDR_NAND_AUTOSAR;
				slot_size = SLOT_SIZE_NAND_AUTOSAR;
			}
			break;
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			if(IMAGE_SPL == img_type) {
				base_addr = FLASH_BASE_ADDR_NOR_SPL;
				slot_size = SLOT_SIZE_NOR_SPL;
			} else {
				base_addr = FLASH_BASE_ADDR_NOR_AUTOSAR;
				slot_size = SLOT_SIZE_NOR_AUTOSAR;
			}
			break;
		case FLASH_HYPER:
			if(IMAGE_SPL == img_type) {
				base_addr = FLASH_BASE_ADDR_HYPER_SPL;
				slot_size = SLOT_SIZE_HYPER_SPL;
			} else {
				base_addr = FLASH_BASE_ADDR_HYPER_AUTOSAR;
				slot_size = SLOT_SIZE_HYPER_AUTOSAR;
			}
			break;
		default:
			base_addr = 0x0;
			slot_size = 0x20000;
			break;
	}
	debug("partition parse (config file): offset 0x%x, size 0x%x\n", base_addr, slot_size);
#endif

	if(0 != header_size) {
		if( (0 == flag_parall_load_rtos) || ((1 == flag_parall_load_rtos) && (0 == flag_parall_load_rtos_header_valid)) ) {
			/* read img header conditions:
				1. SPL  load
				2. RTOS basic load
				3. RTOS parallel load : happened && verify header failed */
			flash_addr = base_addr + slot_size * slot;
			if((1 == flag_parall_load_rtos) && (0 == flag_parall_load_rtos_header_valid)) {
				flash_addr = header_sbl->autosar_flash_addr[slot];
				debug("parall rtos(before read header): update flash_addr 0x%x\n", flash_addr);
			}
			if(flash_read(flash_type, (char *)header, flash_addr, header_size) < 0)
			{
				printf("flash read failed: flash_type %d header 0x%x flash_addr 0x%x header_size 0x%x\n", flash_type, header, flash_addr, header_size);
				return BOOT_IMG_READ_FAIL;
			}
			/* verify img header */
			if(verify_img_header((struct img_header *)header) < 0) {
				printf("verify img header failed: header 0x%x\n", header);
				return BOOT_HEADER_CHECK_FAIL;
			}
		}
		#ifdef DEBUG
			dump_reg((unsigned int)header, 32);
		#endif
		zip_en       = (header->capability & BASIC_IMG_GZIP_EN) ? 1 : 0;
		check_enable = 1;     /* Header(spl/autosar) doesn't have capability's IMG_CHECK_ENABLE bit, so default 1 here*/

		if(IMAGE_RTOS == img_type) {
			if(0 == g_reset_boot_flag) {
				ret = config_remap_func(REMAP_FUNC_DDR_BIN_RUN,  0, CONFIG_REMAP_CORE0_RUN_IMG_PHY_ADDR, CONFIG_REMAP_CORE0_RUN_IMG_SIZE);
				if(ret) {
					return BOOT_CONFIG_REMAP_FAIL;
				}
				ret = config_remap_func(REMAP_FUNC_DDR_BIN_RUN,  1, CONFIG_REMAP_CORE1_RUN_IMG_PHY_ADDR, CONFIG_REMAP_CORE1_RUN_IMG_SIZE);
				if(ret) {
					return BOOT_CONFIG_REMAP_FAIL;
				}
			}

			/* RTOS img: only ocm_bin */
			if(0 == header->ddr_bin_offset) {
				if(1 == g_reset_boot_flag) {
					debug("reset boot: not need continue load rtos(only ocm_bin) img data, so return here\n");
					return boot_addr;
				}
			}

			/* RTOS img: ocm_ddr_bin */
			if(0 != header->ddr_bin_offset) {
				if(0 == g_reset_boot_flag) {
					ret = config_remap_func(REMAP_FUNC_DDR_BIN_BOOT, 0, CONFIG_REMAP_CORE0_LOAD_IMG_PHY_ADDR, CONFIG_REMAP_CORE0_LOAD_IMG_SIZE);
					if(ret) {
						return BOOT_CONFIG_REMAP_FAIL;
					}
					ret = config_remap_func(REMAP_FUNC_DDR_BIN_BOOT, 1, CONFIG_REMAP_CORE1_LOAD_IMG_PHY_ADDR, CONFIG_REMAP_CORE1_LOAD_IMG_SIZE);
					if(ret) {
						return BOOT_CONFIG_REMAP_FAIL;
					}
				}

				if(1 == flag_parall_load_rtos && 1 == flag_parall_load_rtos_header_valid) {
					cpy_size = header_size + header->pre_img_size;
				} else {
					cpy_size = header_size;
				}
				ret = dma_memcpy(remap_virt_to_phy_boot(AUTOSAR_DDR_IMG_HEADER_BASE), (u64)(u32)header, cpy_size);
				if(ret) {
					printf("dma_memcpy failed src 0x%x, size 0x%x\n", header, cpy_size);
					return BOOT_DMA_MEMCPY_FAIL;
				}
				header       = (struct basic_img_header *)AUTOSAR_DDR_IMG_HEADER_BASE;
				header_size  = AUTOSAR_IMG_HEADER_SIZE;
				boot_addr    = AUTOSAR_DDR_IMG_DATA_BASE;
				img_load_zip_addr = AUTOSAR_DDR_IMG_ZIP_BASE;
			}
		}

		img_addr = (char *)boot_addr;
		header_img_size = header->img_size;
		flash_addr = base_addr + slot_size * slot + header_size;

		if(1 == flag_parall_load_rtos) {
			/* Readjust img_addr/flash_addr/header_img_size conditions for the following flash_read img data:
				1. RTOS parallel load : happened && verify header success
					1.1. header->img_size <  header->pre_img_size
					1.2. header->img_size >= header->pre_img_size , update flag_parall_load_rtos_had_done to 1
				2. RTOS parallel load : happened && verify header failed  */
			if ((1 == flag_parall_load_rtos_header_valid) && (header->pre_img_size < header->img_size)) {
				img_addr        = (char *)(header) + header_size + header->pre_img_size;
				flash_addr      = header_sbl->autosar_flash_addr[slot] + header_size + header->pre_img_size;
				header_img_size = header->img_size - header->pre_img_size;
			} else {
				img_addr        = (char *)(header) + header_size;
				flash_addr      = header_sbl->autosar_flash_addr[slot] + header_size;
				header_img_size = header->img_size;
				if ((1 == flag_parall_load_rtos_header_valid) && (header->pre_img_size >= header->img_size)) {
					flag_parall_load_rtos_had_done = 1;
				}
			}
			debug("parall rtos(before read img data): pre_img_size 0x%x ~ img_size 0x%x, update img_addr 0x%x flash_addr 0x%x header_img_size 0x%x load_rtos_had_done 0x%x\n",
					header->pre_img_size, header->img_size, img_addr, flash_addr, header_img_size, flag_parall_load_rtos_had_done);
		}
	} else {
		img_addr        = (char *)boot_addr;
		header_img_size = 1*1024*1024;
		flash_addr = base_addr + slot_size * slot + header_size;
	}

	/* read image data */
	if(0 == flag_parall_load_rtos_had_done) {
		if (flash_read(flash_type, img_addr, flash_addr, header_img_size) < 0) {
			printf("flash read failed: flash_type %d img_addr 0x%x flash_addr 0x%x header_img_size 0x%x\n", flash_type, img_addr, flash_addr, header_img_size);
			return BOOT_IMG_READ_FAIL;
		}
	}
	if(1 == flag_parall_load_rtos) {
		if((1 == flag_parall_load_rtos_header_valid) && (header->pre_img_size < header->img_size)) {
			/* Readjust img_addr/header_img_size for the following process :
				1. RTOS parallel load : happened && verify header success
					1.1.  header->img_size <  header->pre_img_size  */
			img_addr        = (char *)(header) + header_size;
			header_img_size = header->img_size;
			debug("parall rtos(after read img data): update img_addr 0x%x header_img_size 0x%x\n", img_addr, header_img_size);
		}

		/* dma copy image data : header_sbl->autosar_load_addr  -->  boot_addr - header_size
			1. RTOS parallel load : happened && verify header success
				1.1. header->img_size <  header->pre_img_size
				1.2. header->img_size >= header->pre_img_size
			2. RTOS parallel load : happened && verify header failed  */
		if((u32)img_addr > boot_addr) {
			ret = dma_memcpy((ulong)(boot_addr - header_size) , (ulong)(img_addr - header_size), (header_size + header_img_size));
			if(ret) {
				printf("dma_memcpy failed from 0x%x to 0x%x\n", (img_addr - header_size), (boot_addr - header_size));
				return BOOT_DMA_MEMCPY_FAIL;
			}
			debug("parall rtos(after read img data): dma_memcpy from 0x%x to 0x%x size 0x%x\n", (img_addr - header_size), (boot_addr - header_size), (header_size + header_img_size));
			img_addr = (char *)boot_addr;
			header   = (struct basic_img_header *)(boot_addr - header_size);
			debug("		then update img_addr 0x%x  header 0x%x\n",  boot_addr, (u32)header);
		}
	}

	#ifdef DEBUG
		dump_reg((unsigned int)img_addr, 256);
	#endif
	debug("flash read success\n");

	ret = secure_boot_image(header, img_addr, img_type, flash_type);
	if(ret) {
		set_secureboot_failed(flash_type, img_type, slot);
		return BOOT_SECURE_BOOT_FAIL;
	}

	/* ungzip image data */
	if (zip_en) {
		/* dma copy image data first (when zip_en ) */
		ret = dma_memcpy(remap_virt_to_phy_boot(img_load_zip_addr), remap_virt_to_phy_boot((u32)img_addr), header_img_size);
		if(ret) {
			printf("dma_memcpy failed from 0x%x to 0x%x\n", img_addr, img_load_zip_addr);
			return BOOT_DMA_MEMCPY_FAIL;
		}
		img_addr = (char *)img_load_zip_addr;

		/* unzip */
		if (ax_gzip_decode(img_addr, (char *)boot_addr) < 0) {
			printf("gzip decode failed: img_addr 0x%x boot_addr 0x%x\n", img_addr, boot_addr);
			return BOOT_GZIPD_FAIL;
		}
		gzipd_header = (gzipd_header_info_t *)img_addr;
	}
	/* verify image data */
	if (check_enable) {
		img_size = zip_en ? gzipd_header->osize : header_img_size;
		if (calc_word_chksum((int *)(boot_addr), img_size) != header->img_check_sum) {
			printf("calc word chksum failed: boot_addr 0x%x img_size 0x%x header->img_check_sum 0x%x\n", boot_addr, img_size, header->img_check_sum);
			return BOOT_IMG_CHECK_FAIL;
		}
	}

	if((IMAGE_RTOS == img_type) && (0 != header->ddr_bin_offset)) {
		if(0 == g_reset_boot_flag) {
			cpy_size = header->ddr_bin_offset;
			ret = dma_memcpy(remap_virt_to_phy_boot(AUTOSAR_DDR_IMG_RELOCATE_OCM_BIN_BASE), remap_virt_to_phy_boot(boot_addr), cpy_size);
			if(ret) {
				printf("dma_memcpy failed src 0x%x, size 0x%x\n", boot_addr, cpy_size);
				return BOOT_DMA_MEMCPY_FAIL;
			}
		}

		cpy_size = img_size - header->ddr_bin_offset;
		ret = dma_memcpy(remap_virt_to_phy_boot(AUTOSAR_DDR_IMG_RELOCATE_DDR_BIN_BASE), remap_virt_to_phy_boot(boot_addr + header->ddr_bin_offset), cpy_size);
		if(ret) {
			printf("dma_memcpy failed src 0x%x, size 0x%x\n", boot_addr + header->ddr_bin_offset, cpy_size);
			return BOOT_DMA_MEMCPY_FAIL;
		}
		boot_addr = AUTOSAR_IMG_DATA_BASE;
	}

	return (int)(ulong)boot_addr;
}

#if 0
int read_image_data(u32 flash_type, struct img_header *header, u32 slot)
{
	u32 base_addr = 0;
	u32 flash_addr = 0;
	u32 second_head_addr = 0;
	u32 slot_size = 0x20000;//128K
	u32 boot_addr = IMG_DATA_OCM_BASE;
	int secure_en = is_secure_enable() || (header->security_attr & SW_SECUREBOOT_ENABLE);
	int cipher_en = is_cipher_enable() || (header->security_attr & IMG_CIPHER_ENABLE) ? 1 : 0;
	int zip_en = (header->capability & IMG_GZIP_EN) ? 1 : 0;
	int blk_cnt = (header->img_size + MAX_BLK__SIZE - 1) / MAX_BLK__SIZE;
	int check_enable = (header->capability & IMG_CHECK_ENABLE) ? 1 : 0;
	int key_len = (header->security_attr & RSA_3072_MODE) ? 3072 : 2048;
	char *img_addr = zip_en ? (char *)header->img_load_zip_addr : (char *)boot_addr;
	struct img_header *autosar_header;
	gzipd_header_info_t *gzipd_header = NULL;
	u32 img_size = 0;
	int *rootkey = NULL;
	int *wrap_key = NULL;

	switch (flash_type) {
		case FLASH_EMMC:
			base_addr = EMMC_GPT_SIZE;
			break;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			slot_size = 0xC0000; //768K
			break;
		case FLASH_HYPER:
			slot_size = 0x40000; //256K
			break;
		default:
			base_addr = 0;
			slot_size = 0x20000; //128K
			break;
	}

	/* if image size less than iRam image buffer size */
	if (blk_cnt == 1) {
		flash_addr = base_addr + slot_size * slot + IMG_HEADER_SIZE;
		if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized != 1)) {
			flash_addr = base_addr + IMG_HEADER_SIZE;
		}
		/* read image data */
		if (flash_read(flash_type, img_addr, flash_addr, header->img_size) < 0) {
			log_print_to_buf(LOG_FLASH_READ_FAIL);
			trace(BOOT, BOOT_READ_IMAGE_FAIL);
			return BOOT_IMG_READ_FAIL;
		}
#ifdef DEBUG
		dump_reg((unsigned int)img_addr, 256);
#endif
		trace(BOOT, BOOT_READ_IMAGE_SUCCESS);
		if (flash_type == FLASH_EMMC_BOOT) {
			if (!zip_en)
				dma_memcpy((ulong)img_addr, (ulong)EMMC_BOOT_BASE + (ulong)flash_addr, header->img_size);
			else
				img_addr = (char *)(ulong)(EMMC_BOOT_BASE + flash_addr);
		}
		if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized == 1)) {
			if (!zip_en)
				dma_memcpy((ulong)img_addr, (ulong)EMMC_BOOT_BASE + (ulong)flash_addr, header->img_size);
			else
				img_addr = (char *)(ulong)(EMMC_BOOT_BASE + flash_addr);
		}
		log_print_to_buf(LOG_FLASH_READ_SUCC);

		/* hash verification if secure enabled */
		if (secure_en || cipher_en) {
			if (header->autosar_load_addr > 0) {
				/* read autosar image header */
				if(flash_read(flash_type, (char *)(header->autosar_load_addr), header->autosar_flash_addr[slot], IMG_HEADER_SIZE) < 0) {
					log_print_to_buf(LOG_AUTOSAR_HEAD_FAIL);
					trace(BOOT, BOOT_READ_AUTOSAR_FAIL);
					goto wait_secure_init;
				}
				autosar_header = (struct img_header *)header->autosar_load_addr;
				if(verify_img_header(autosar_header) < 0) {
					log_print_to_buf(LOG_FLASH_AUTOSAR_CHKSUM_FAIL);
					trace(BOOT, BOOT_READ_AUTOSAR_FAIL);
					goto wait_secure_init;
				}
				trace(BOOT, BOOT_READ_AUTOSAR_HEADER_SUCCESS);
				/* read autosar image data */
				if(flash_read(flash_type, (char *)(header->autosar_load_addr + IMG_HEADER_SIZE), header->autosar_flash_addr[slot] + IMG_HEADER_SIZE, autosar_header->img_size) < 0) {
					log_print_to_buf(LOG_LOAD_AUTOSAR_FAIL);
					trace(BOOT, BOOT_READ_AUTOSAR_FAIL);
				}
				trace(BOOT, BOOT_READ_AUTOSAR_IMG_SUCCESS);
			}
wait_secure_init:
			if (wait_secure_init_done(1000) < 0) {
				log_print_to_buf(LOG_SECURE_INIT_FAIL);
				trace(BOOT, BOOT_SECURE_INIT_FAIL);
				return BOOT_EIP_INIT_FAIL;
			}
		}
		/* decrypto if crypto enabled */
		if (cipher_en) {
			wrap_key = get_aes_wrapkey();
			rootkey = get_rootkey();
			if (cipher_aes_ecb_wrapkey_decrypto(rootkey, wrap_key, (u32)img_addr, (u32)img_addr, header->img_size - (header->img_size % 16)) < 0) {
				log_print_to_buf(LOG_AES_DEC_FAIL);
				trace(BOOT, BOOT_AES_DECRYPTO_FAIL);
				return BOOT_AES_FAIL;
			}
			trace(BOOT, BOOT_AES_DEC_SUCCESS);
		}
		if (secure_en) {
			if (flash_type != FLASH_EMMC_BOOT) {
				if ((flash_type == FLASH_EMMC_DUAL_BOOT) && (emmc_dual_boot_initialized == 1)) {
					//not need do everything.
				} else {
					/* read second img header from flash 512 or 128K+512 or 256K+512 */
					second_head_addr = base_addr + slot_size * slot + FIRST_HEAD_SIZE;
					if (flash_type == FLASH_EMMC_DUAL_BOOT)
						second_head_addr = base_addr + FIRST_HEAD_SIZE;
					if (flash_read(flash_type, (char *)header + FIRST_HEAD_SIZE, second_head_addr, SECOND_HEAD_SIZE) < 0)
					{
						log_print_to_buf(LOG_S_FLASH_READ_FAIL);
						trace(BOOT, BOOT_READ_S_IMG_HEADER_FAIL);
						return BOOT_READ_HEADER_FAIL;
					}
				}
			}
			if (public_key_verify((u32)&header->key_n_header, (int)((u32)&header->sig_header - (u32)&header->key_n_header)) < 0) {
				log_print_to_buf(LOG_SECURE_PUBKEY_FAIL);
				trace(BOOT, BOOT_VERIFY_PUBKEY_FAIL);
				return SECURE_PUBLIC_KEY_CHECK_FAIL;
			}

			if (cipher_sha256(img_addr, (char *)hash_digest, header->img_size) < 0)
			{
				log_print_to_buf(LOG_SECURE_SHA_FAIL);
				trace(BOOT, BOOT_CIPHER_SHA_FAIL);
				return BOOT_SHA_FAIL;
			}
			if (cipher_rsa_verify((char *)&header->key_n_header, (char *)&header->sig_header, hash_digest, key_len) < 0) {
				log_print_to_buf(LOG_SECURE_RSA_FAIL);
				trace(BOOT, BOOT_VERIFY_RSA_FAIL);
				return BOOT_RSA_FAIL;
			}
			trace(BOOT, BOOT_RSA_VERIFY_SUCCESS);
		}

		if (zip_en) {
			if (ax_gzip_decode(img_addr, (char *)boot_addr) < 0) {
				log_print_to_buf(LOG_GZIPD_FAIL);
				trace(BOOT, BOOT_IMG_UNZIP_FAIL);
				return BOOT_GZIPD_FAIL;
			}
			gzipd_header = (gzipd_header_info_t *)img_addr;
			trace(BOOT, BOOT_GZIP_DEC_SUCCESS);
		}
		if (check_enable) {
			img_size = zip_en ? gzipd_header->osize : header->img_size;
			if (calc_word_chksum((int *)(boot_addr), img_size) != header->img_check_sum) {
				log_print_to_buf(LOG_FLASH_CHKSUM_FAIL);
				trace(BOOT, BOOT_VERIFY_IMAGE_FAIL);
				return BOOT_IMG_CHECK_FAIL;
			}
		}
		trace(BOOT, BOOT_READ_IMAGE_FINISH);
		/* this is only for EDA simulation */
		trace(EDA, EDA_SIM_END);
		return (int)(ulong)boot_addr;
	}

	return -1;
}
#endif


#if CONFIG_PARTITION_FROM_STORAGE
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
static int part_read_mtdparts(u32 flash_type, u32 slot)
{
	mtdparts_t *mtdparts = NULL;
	u32 mtdpart_size = 0;

	u32 base_addr    = 0;
	u32 slot_size    = 0;
	u32 flash_addr   = 0;
	int ret = 0;

	mtdparts     = (mtdparts_t *)MTDPARTS_RAM_BASE;
	mtdpart_size = MTDPARTS_SIZE;

	switch (flash_type) {
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			base_addr = FLASH_BASE_ADDR_NAND_METADATA + METADATA_OFFSET_MTDPARTS;
			slot_size = SLOT_SIZE_NAND_METADATA;
			break;
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_MTDPARTS;
			slot_size = SLOT_SIZE_NOR_METADATA;
			break;
		case FLASH_HYPER:
			base_addr = FLASH_BASE_ADDR_HYPER_METADATA + METADATA_OFFSET_MTDPARTS;
			slot_size = SLOT_SIZE_HYPER_METADATA;
			break;
		default:
			base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_MTDPARTS;
			slot_size = SLOT_SIZE_NOR_METADATA;
			break;
	}

	/* read mtdparts */
	flash_addr = base_addr + slot_size * slot;
	ret = flash_read(flash_type, (char *)mtdparts, flash_addr, mtdpart_size);
	if(ret < 0) {
		printf("flash read mtdparts failed:%d\n", ret);
		goto MTDARTS_BACKUP_USE;
	}
	debug("mtdparts_str: %s\n", mtdparts->mtdparts_str);
	#ifdef DEBUG
		dump_reg((unsigned int)mtdparts, 128);
	#endif

	ret = fill_boot_params_Acore(BOOT_PARAMS_MTDPARTS, (u32)mtdparts);
	if(ret) {
		printf("failed to fill mtdparts 0x%x to boot params\n", mtdparts);
	}

	/* verify mtdparts */
	ret = validate_mtdparts(mtdparts);
	if(ret) {
		printf("validate mtdparts failed:%d\n", ret);
		goto MTDARTS_BACKUP_USE;
	}
	goto MTDARTS_PARSE_CONTINUE;

MTDARTS_BACKUP_USE:
	/* read bakcup mtdparts */
	slot = !slot;
	flash_addr = base_addr + slot_size * slot;
	ret = flash_read(flash_type, (char *)mtdparts, flash_addr, mtdpart_size);
	if(ret < 0) {
		printf("flash read bakcup mtdparts failed:%d\n", ret);
		return -EINVAL;
	}

	debug("bakcup mtdparts_str: %s\n", mtdparts->mtdparts_str);
	#ifdef DEBUG
		dump_reg((unsigned int)mtdparts, 128);
	#endif

	ret = fill_boot_params_Acore(BOOT_PARAMS_MTDPARTS, (u32)mtdparts);
	if(ret) {
		printf("failed to fill bakcup mtdparts 0x%x to boot params\n", mtdparts);
	}

	/* verify mtdparts */
	ret = validate_mtdparts(mtdparts);
	if(ret) {
		printf("validate bakcup mtdparts failed:%d\n", ret);
		return -EINVAL;
	}
	printf("***  Using Backup mtdparts  ***\n");

MTDARTS_PARSE_CONTINUE:
	/* parse mtdparts */
	ret = parse_mtdparts(mtdparts->mtdparts_str, flash_type);
	if(ret) {
		printf("parse mtdparts failed:%d\n", ret);
		return -EINVAL;
	}

	debug("part_read_mtdparts success\n");
	return 0;
}
#endif

#if defined(FLASH_TYPE_EMMC)
int is_gpt_valid(u32 flash_type, u64 lba, gpt_header *gpt_h, gpt_entry *gpt_e, u64 lastlba)
{
	u32 flash_addr = 0, read_size = 0;
	int ret = 0;

	/* read GPT Header*/
	flash_addr = lba * MMC_MAX_BLOCK_LEN;
	read_size  = 1 * MMC_MAX_BLOCK_LEN;
	ret = flash_read(flash_type, (char *)gpt_h, flash_addr, read_size);
	if(ret < 0) {
		printf("flash read GPT Header failed:%d\n", ret);
		return 0;
	}
	#ifdef DEBUG
		dump_reg((unsigned int)gpt_h, sizeof(gpt_header));
	#endif

	/* verify GPT header */
	ret = validate_gpt_header(gpt_h, lba, lastlba);
	if(ret) {
		printf("validate GPT Header failed:%d\n", ret);
		return 0;
	}

	/* read GPT entries*/
	flash_addr = (gpt_h->partition_entry_lba) * MMC_MAX_BLOCK_LEN;
	read_size  = le32_to_cpu(gpt_h->num_partition_entries) * le32_to_cpu(gpt_h->sizeof_partition_entry);
	ret = flash_read(flash_type, (char *)gpt_e, flash_addr, read_size);
	if(ret < 0) {
		printf("flash read GPT entries failed:%d\n", ret);
		return 0;
	}
	#ifdef DEBUG
		dump_reg((unsigned int)gpt_e, 8*128);
	#endif

	/* verify GPT entries */
	ret = validate_gpt_entries(gpt_h, gpt_e);
	if(ret) {
		printf("validate GPT entries failed:%d\n", ret);
		return 0;
	}

	/* parse GPT entries */
	ret = parse_gpt_entries(gpt_e, gpt_h, flash_type);
	if(ret) {
		printf("parse GPT entries failed:%d\n", ret);
		return 0;
	}

	return 1;
}

static int part_read_mmc_gpt(u32 flash_type)
{
	lbaint_t lba = 0, lastlba = 0;
	int ret = 0;
	gpt_header *gpt_h = (gpt_header *)GPT_RAM_BASE;
	gpt_entry  *gpt_e = (gpt_entry *)(GPT_RAM_BASE + 1*MMC_MAX_BLOCK_LEN);

	if(1 == g_reset_boot_flag) {
		gpt_h = (gpt_header *)RST_BOOT_SCENE_GPT_RAM_BASE;
		gpt_e = (gpt_entry *)(RST_BOOT_SCENE_GPT_RAM_BASE + 1*MMC_MAX_BLOCK_LEN);
	}

	lba     = GPT_PRIMARY_PARTITION_TABLE_LBA;
#if CONFIG_SUPPPRT_GET_EMMC_BLOCKS_NUM == 1
	lastlba = get_mmc_capacity_user()/MMC_MAX_BLOCK_LEN;
#endif

	ret = is_gpt_valid(flash_type, lba, gpt_h, gpt_e, lastlba);
#if CONFIG_SUPPPRT_GET_EMMC_BLOCKS_NUM == 1
	if(1 != ret) {
		ret = is_gpt_valid(flash_type, lastlba-1, gpt_h, gpt_e, lastlba);
		if(1 != ret) {
			printf("%s: *** ERROR: Invalid Backup GPT ***\n",  __func__);
			return -EINVAL;
		}
		printf("%s: ***        Using Backup GPT ***\n", __func__);
	}
#else
	if(1 != ret) {
		printf("%s: *** ERROR: Invalid Current GPT ***\n",  __func__);
		return -EINVAL;
	}
#endif

	debug("part_read_mmc_gpt success\n");
	return 0;
}
#endif

#if defined(SUPPORT_PARSE_CONFIG_PART)
static int parse_config_part(u32 flash_type)
{
	int ret = 0;
	char *parts_str = NULL;

	parts_str = (char *)CONFIG_PARTS_DEFAULT;
	if(NULL == parts_str) {
		printf("parse_config_part failed, Please Correct CONFIG_PARTS_DEFAULT first\n");
		return -1;
	}

	ret = parse_mtdparts(parts_str, flash_type);
	if(ret) {
		printf("parse_mtdparts failed:%d\n", ret);
		return -1;
	}

	debug("parse_config_part success. CONFIG_PARTS_DEFAULT is %s\n", CONFIG_PARTS_DEFAULT);
	return 0;
}
#endif

static int partition_init(u32 flash_type, u32 slot)
{
	int ret = 0;

	if(flash_type == FLASH_SD) {
		return 0;
	}

#if defined(SUPPORT_PARSE_CONFIG_PART)
	ret = parse_config_part(flash_type);
	if(ret) {
		printf("parse_config_part failed:%d\n", ret);
		return ret;
	}
	return ret;
#endif

#if defined(FLASH_TYPE_EMMC)
	if(flash_type == FLASH_EMMC) {
		ret = part_read_mmc_gpt(flash_type);
		if(ret) {
			printf("partition_init read mmc gpt failed:%d\n", ret);
			return ret;
		}
	}
#endif
#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
	if(flash_type != FLASH_EMMC) {
		ret = part_read_mtdparts(flash_type, slot);
		if(ret) {
			printf("partition_init read mtdparts failed:%d\n", ret);
			return ret;
		}

	#if 0
		#ifndef SUPPORT_COMMON_FLASH_DRIVER
		#ifdef FLASH_TYPE_NAND
		if(part_init_flag == 0) {
			if(flash_type == FLASH_NAND_4K || flash_type == FLASH_NAND_4KMP || flash_type == FLASH_SAFETY_NAND_4K || flash_type == FLASH_SAFETY_NAND_4KMP
				|| flash_type == FLASH_NAND_2K || flash_type == FLASH_NAND_2KMP || flash_type == FLASH_SAFETY_NAND_2K || flash_type == FLASH_SAFETY_NAND_2KMP) {
				#ifdef CONFIG_MANAGE_AB
				ret = spinand_init_part_info(safety_partitions[PARTITIONS_SPL_A].offset, safety_partitions[PARTITIONS_SPL_B].offset,
											safety_partitions[PARTITIONS_RTOS_A].offset, safety_partitions[PARTITIONS_RTOS_B].offset);
				#else
				ret = spinand_init_part_info(safety_partitions[PARTITIONS_SPL_A].offset, safety_partitions[PARTITIONS_RTOS_A].offset,
											(safety_partitions[PARTITIONS_RTOS_A].offset + safety_partitions[PARTITIONS_RTOS_A].size), 0);
				#endif
				if(ret) {
					printf("partition_init spinand_init_part_info failed:%d\n", ret);
					return ret;
				}
			}
		}
		#endif
		#endif
	#endif
	}
#endif
	return ret;
}

static int part_fill_mtdparts(void)
{
	int ret = fill_boot_params_Acore(BOOT_PARAMS_MTDPARTS, MTDPARTS_RAM_BASE);
	if(ret) {
		printf("failed to fill mtdparts 0x%x to boot params\n", MTDPARTS_RAM_BASE);
	}

	return 0;
}
#else
static inline int part_fill_mtdparts(void)
{
	return 0;
}
#endif

#if SUPPORT_HSM_FW_LOAD
static int hsm_fw_init(u32 flash_type, u32 slot)
{
	int ret = 0;
	u32 sbl_base_addr = 0;
	u32 sbl_slot_size = 0;
	u32 flash_addr = 0;
	u32 fw_addr = HSM_FW_RAM_BASE;
	struct img_header *header_sbl = get_img_header();

	if (is_hsm_fw_ready() >= 0) {
		debug("hsm fw already loaded\n");
		return 0;
	}
#if CONFIG_PARTITION_FROM_STORAGE
	if(FLASH_SD != flash_type) {
		if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type || FLASH_EMMC_BOOT == g_flash_emmc_type) {
			sbl_base_addr = 0x0;
			sbl_slot_size = SZ_128K;
		} else {
			#ifdef CONFIG_MANAGE_AB
			ret  = find_offset_by_part_name("sbl_a", &sbl_base_addr);
			ret |= find_size_by_part_name("sbl_a",   &sbl_slot_size);
			#else
			ret  = find_offset_by_part_name("sbl",   &sbl_base_addr);
			ret |= find_size_by_part_name("sbl",     &sbl_slot_size);
			#endif
			if(ret) {
				return -1;
			}
		}
	}
	debug("sbl partition parse (storage): offset 0x%x, size 0x%x\n", sbl_base_addr, sbl_slot_size);
#else
	switch (flash_type) {
		case FLASH_EMMC:
			sbl_slot_size = SLOT_SIZE_EMMC_SBL;
			break;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			sbl_slot_size = SLOT_SIZE_NAND_SBL;
			break;
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			sbl_slot_size = SLOT_SIZE_NOR_SBL;
			break;
		case FLASH_HYPER:
			sbl_slot_size = SLOT_SIZE_HYPER_SBL;
			break;
		default:
			sbl_slot_size = 0x20000;
			break;
	}
	debug("sbl partition parse (config file): offset 0x%x, size 0x%x\n", sbl_base_addr, sbl_slot_size);
#endif

	if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type) {
		flash_addr = sbl_base_addr + header_sbl->fw_flash_offset;
	} else {
		flash_addr = sbl_base_addr + sbl_slot_size * slot + header_sbl->fw_flash_offset;
	}
	ret = flash_read(flash_type, (char *)fw_addr, flash_addr, header_sbl->fw_size);
	if(ret < 0) {
		printf("flash read hsm failed:%d\n", ret);
		return 0;
	}
	ret = hsm_fw_load(fw_addr, header_sbl->fw_size);
	if(ret < 0) {
		printf("hsm fw load failed:%d\n", ret);
		return -1;
	}
	debug("hsm fw load success\n");
	return 0;
}
#endif

static int sw_version_delivery(void)
{
	int ret = 0;

	ret = fill_boot_params_sw_version(BOOT_PARAMS_SBL_CUR_VERSION, (u32)PRODUCT_SW_VERSION);
	if(ret) {
		printf("failed to fill sw version 0x%x to boot params\n", PRODUCT_SW_VERSION);
		return ret;
	}

	debug("sw version delivery success\n");
	return 0;
}

#if CONFIG_ROLLBACK_CHECK
static int rollback_check(u32 flash_type, u32 slot)
{
	u32 my_version = 0, base_version = 0, upgrade_version = 0;
	u32 rtos_base_version = 0, rtos_upgrade_version = 0;
	u32 flash_addr = 0, base_addr = 0, slot_size = 0;
	u32 rollback_size = 0;
	u8 *rollback_buf  = NULL;
	u8 is_rollback_enable = 0;
	int ret = 0;

	if(flash_type == FLASH_SD) {
		return 0;
	}

	/* efuse base verison check */
	my_version = PRODUCT_SW_VERSION;
	ret = rollback_base_version_get("sbl", &base_version);
	if(ret < 0) {
		printf("rollback get base version failed ret %d\n", ret);
		return -1;
	}
	debug("rollback: get base version 0x%x, my version 0x%x\n", base_version, my_version);
	if(my_version < base_version) {
		printf("rollback check base version failed: 0x%x < 0x%x\n", my_version, base_version);
		return -1;
	}

	is_rollback_enable = is_rollback_upgrade_version_enable();
	if(is_rollback_enable) {
		/* storage upgrade verison check */
		rollback_buf  = (u8 *)ROLLBACK_RAM_BASE;
		rollback_size = ROLLBACK_BUF_MAX_SIZE;
		switch (flash_type) {
			case FLASH_EMMC:
				base_addr = FLASH_BASE_ADDR_EMMC_METADATA + METADATA_OFFSET_ANTIROLLBACK;
				slot_size = SLOT_SIZE_EMMC_METADATA;
				break;
			case FLASH_NAND_2K:
			case FLASH_NAND_2KMP:
			case FLASH_SAFETY_NAND_2K:
			case FLASH_SAFETY_NAND_2KMP:
			case FLASH_NAND_4K:
			case FLASH_NAND_4KMP:
			case FLASH_SAFETY_NAND_4K:
			case FLASH_SAFETY_NAND_4KMP:
				base_addr = FLASH_BASE_ADDR_NAND_METADATA + METADATA_OFFSET_ANTIROLLBACK;
				slot_size = SLOT_SIZE_NAND_METADATA;
				break;
			case FLASH_SAFETY_NOR:
			case FLASH_NOR:
				base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_ANTIROLLBACK;
				slot_size = SLOT_SIZE_NOR_METADATA;
				break;
			case FLASH_HYPER:
				base_addr = FLASH_BASE_ADDR_HYPER_METADATA + METADATA_OFFSET_ANTIROLLBACK;
				slot_size = SLOT_SIZE_HYPER_METADATA;
				break;
			default:
				base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_ANTIROLLBACK;
				slot_size = SLOT_SIZE_NOR_METADATA;
				break;
		}
		flash_addr = base_addr + slot_size * slot;
		ret = flash_read(flash_type, (char *)rollback_buf, flash_addr, rollback_size);
		if(ret < 0) {
			printf("flash read rollback failed:%d\n", ret);
			goto ROLLBACK_BACKUP_USE;
		}
		#ifdef DEBUG
		dump_reg((unsigned int)rollback_buf + ROLLBACK_BUF_MAX_SIZE - 256, 256);
		#endif

		ret = fill_boot_params_Acore(BOOT_PARAMS_ANTIROLLBACK, (u32)rollback_buf);
		if(ret) {
			printf("failed to fill antirollback 0x%x to boot params\n", rollback_buf);
		}

		ret = rollback_upgrade_version_get(rollback_buf, ROLLBACK_BUF_MAX_SIZE, "sbl", &upgrade_version);
		if(ret < 0) {
			printf("rollback get upgrade version failed ret %d\n", ret);
			goto ROLLBACK_BACKUP_USE;
		}
		debug("rollback: get upgrade version 0x%x, my version 0x%x\n", upgrade_version, my_version);
		goto ROLLBACK_CONTINUE;

ROLLBACK_BACKUP_USE:
		/* read backup rollback */
		slot = !slot;
		flash_addr = base_addr + slot_size * slot;
		ret = flash_read(flash_type, (char *)rollback_buf, flash_addr, rollback_size);
		if(ret < 0) {
			printf("flash read backup rollback failed:%d\n", ret);
			return -1;
		}
		#ifdef DEBUG
		dump_reg((unsigned int)rollback_buf + ROLLBACK_BUF_MAX_SIZE - 256, 256);
		#endif

		ret = fill_boot_params_Acore(BOOT_PARAMS_ANTIROLLBACK, (u32)rollback_buf);
		if(ret) {
			printf("failed to fill backup antirollback 0x%x to boot params\n", rollback_buf);
		}

		ret = rollback_upgrade_version_get(rollback_buf, ROLLBACK_BUF_MAX_SIZE, "sbl", &upgrade_version);
		if(ret < 0) {
			printf("rollback get bakcup upgrade version failed ret %d\n", ret);
			return -1;
		}
		debug("rollback: Backup get upgrade version 0x%x, my version 0x%x\n", upgrade_version, my_version);
		printf("***  Using Backup rollback  ***\n");

ROLLBACK_CONTINUE:
		if(my_version < upgrade_version) {
			printf("rollback check upgrade version failed: 0x%x < 0x%x\n", my_version, upgrade_version);
			return -1;
		}
	}
	ret = rollback_base_version_get("rtos", &rtos_base_version);
	if(ret < 0) {
		printf("rtos get base version failed ret %d\n", ret);
		return -1;
	}
	if(is_rollback_enable) {
		ret = rollback_upgrade_version_get(rollback_buf, ROLLBACK_BUF_MAX_SIZE, "rtos", &rtos_upgrade_version);
		if(ret < 0) {
			printf("rtos get upgrade version failed ret %d\n", ret);
			return -1;
		}
		g_rtos_rollback_version = (rtos_upgrade_version > rtos_base_version) ? rtos_upgrade_version : rtos_base_version;
	}
	debug("rollback: rtos base version 0x%x, upgrade version 0x%x, rollback version 0x%x\n",
			rtos_base_version, rtos_upgrade_version, g_rtos_rollback_version);

	return 0;
}
#endif

#if SUPPORT_SECURE_DEBUG
void secure_debug_int(u32 flash_type, u32 slot)
{
	uint32_t status = 0;
	uint32_t config_sta = 0;
	int i;
	u8 *buf = (u8 *)SECURE_DEBUG_RAM_BASE;
	u32 flash_addr = 0, base_addr = 0, slot_size = 0;
	struct secure_debug_bootparams params;
	int ret;

	if(flash_type == FLASH_SD) {
		return;
	}
#if USB_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_USB);
#endif
#if EMAC0_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_EMAC0);
#endif
#if EMAC1_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_EMAC1);
#endif
#if UART0_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_UART0);
#endif
#if UART1_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_UART1);
#endif
#if CAN6_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_CAN6);
#endif
#if JTAG_DEBUG_ENABLE
	status |= (1u << SECURE_DEBUG_DEV_JTAG);
#endif

	switch (flash_type) {
		case FLASH_EMMC:
			base_addr = FLASH_BASE_ADDR_EMMC_METADATA + METADATA_OFFSET_SECUREDEBUG;
			slot_size = SLOT_SIZE_EMMC_METADATA;
			break;
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			base_addr = FLASH_BASE_ADDR_NAND_METADATA + METADATA_OFFSET_SECUREDEBUG;
			slot_size = SLOT_SIZE_NAND_METADATA;
			break;
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_SECUREDEBUG;
			slot_size = SLOT_SIZE_NOR_METADATA;
			break;
		case FLASH_HYPER:
			base_addr = FLASH_BASE_ADDR_HYPER_METADATA + METADATA_OFFSET_SECUREDEBUG;
			slot_size = SLOT_SIZE_HYPER_METADATA;
			break;
		default:
			base_addr = FLASH_BASE_ADDR_NOR_METADATA + METADATA_OFFSET_SECUREDEBUG;
			slot_size = SLOT_SIZE_NOR_METADATA;
			break;
	}
	flash_addr = base_addr + slot_size * slot;
	ret = flash_read(flash_type, (char *)buf, flash_addr, SECURE_DEBUG_FILE_SIZE);
	if(ret < 0) {
		printf("flash read rollback failed:%d\n", ret);
		goto SECUREDEBUG_BACKUP_USE;
	}
	#ifdef DEBUG
	dump_reg((unsigned int)buf, SECURE_DEBUG_FILE_SIZE);
	#endif
	ret = secure_debug_config(buf, SECURE_DEBUG_FILE_SIZE, &config_sta);
	if (!ret || SECURE_DEBUG_CRYPTO_ERR == ret) {
		goto done;
	}
SECUREDEBUG_BACKUP_USE:
	/* read backup securedebug */
	slot = !slot;
	flash_addr = base_addr + slot_size * slot;
	ret = flash_read(flash_type, (char *)buf, flash_addr, SECURE_DEBUG_FILE_SIZE);
	if(ret < 0) {
		printf("flash read backup rollback failed:%d\n", ret);
		goto done;
	}
	#ifdef DEBUG
	dump_reg((unsigned int)buf, SECURE_DEBUG_FILE_SIZE);
	#endif
	secure_debug_config(buf, SECURE_DEBUG_FILE_SIZE, &config_sta);

done:
	status |= config_sta;
	params.magic = SECURE_DEBUG_MAGIC;
	params.status = status;
	ax_memcpy(params.file, buf, SECURE_DEBUG_FILE_SIZE);
	params.checksum = calc_word_chksum((int *)&params.status, sizeof(params) - 8);
	ret = fill_boot_params_Acore(BOOT_PARAMS_DEBUGPOLICY, (u32)&params);
	if(ret) {
		printf("failed to fill debugpolicy 0x%x to boot params\n", (u32)&params);
	}
	#ifdef DEBUG
	dump_reg((unsigned int)&params, sizeof(params));
	#endif
	for (i = 0; i < SECURE_DEBUG_DEV_MAX; i++) {
		if (status & (1u << i)) {
			secure_debug_set_status(i, DEBUG_ENABLE);
		} else {
			secure_debug_set_status(i, DEBUG_DISABLE);
		}
	}
}
#endif
struct img_header *get_img_header(void)
{
	return (struct img_header *)IMG_HEADER_BASE;
}

#ifdef SUPPORT_COMMON_FLASH_DRIVER
static int boot_process_post(u32 flash_type)
{
	int ret = 0;

	switch (flash_type) {
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
			ret = spinand_deinit(flash_type);
			break;
		case FLASH_HYPER:
			ret = hyper_flash_deinit(flash_type);
			break;
		case FLASH_NOR:
		case FLASH_SAFETY_NOR:
			ret = spinor_deinit(flash_type);
			break;
		case FLASH_EMMC_BOOT: /* BOOT 256K */
		case FLASH_EMMC:
		case FLASH_SD:
		default:
			break;
	}
	return ret;
}
#else
static int boot_process_post(u32 flash_type)
{
	int ret = 0;

	switch (flash_type) {
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_HYPER:
		case FLASH_NOR:
		case FLASH_SAFETY_NOR:
			#if defined(FLASH_TYPE_NAND) || defined(FLASH_TYPE_NOR)
			ret = flash_exec_post_cmd(flash_type);
			#endif
			set_spi_stat(0);
			break;
		case FLASH_EMMC_BOOT: /* BOOT 256K */
		case FLASH_EMMC:
		case FLASH_SD:
		default:
			break;
	}
	return ret;
}
#endif


static void fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO boot_cnt_info, int fill_data)
{
	if(CUR_BOOT_CNT_INFO_FAIL_TYPE == boot_cnt_info) {
		switch(fill_data) {
			case BOOT_PARTITION_INIT_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_PARTITION_INIT_MASK;
				break;
			case BOOT_HSM_FW_INIT_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_HSM_FW_INIT_MASK;
				break;
			case BOOT_ROLLBACK_CHECK_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_ROLLBACK_CHECK_MASK;
				break;
			case BOOT_IMG_READ_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_IMG_READ_MASK;
				break;
			case BOOT_HEADER_CHECK_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_HEADER_CHECK_MASK;
				break;
			case BOOT_CONFIG_REMAP_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_CONFIG_REMAP_MASK;
				break;
			case BOOT_DMA_MEMCPY_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_DMA_MEMCPY_MASK;
				break;
			case BOOT_SECURE_BOOT_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_SECURE_BOOT_MASK;
				break;
			case BOOT_GZIPD_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_GZIPD_MASK;
				break;
			case BOOT_IMG_CHECK_FAIL:
				cur_boot_cnt_info |= CUR_BOOT_CNT_INFO_FAIL_IMG_CHECK_MASK;
				break;
			default:
				break;
		}
	} else if (CUR_BOOT_CNT_INFO_FAIL_IMAGE == boot_cnt_info) {
		cur_boot_cnt_info |= ((u32)fill_data << CUR_BOOT_CNT_INFO_FAIL_BOOT_IMG_TYPE_SHIFT);
	} else if(CUR_BOOT_CNT_INFO_FAIL_SLOT == boot_cnt_info) {
		cur_boot_cnt_info |= ((u32)fill_data << CUR_BOOT_CNT_INFO_FAIL_BOOT_SLOT_SHIFT);
	}

	return;
}

static void update_boot_diag_info(boot_diag_info_t *boot_diag_info , u32 cur_boot_cnt_info)
{
	if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_PARTITION_INIT_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_partition_init ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_HSM_FW_INIT_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_hsm_fw_init ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_ROLLBACK_CHECK_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_rollback_check ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_IMG_READ_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_img_read ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_HEADER_CHECK_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_header_check ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_CONFIG_REMAP_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_config_remap ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_DMA_MEMCPY_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_dma_memcpy ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_SECURE_BOOT_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_secure_boot ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_GZIPD_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_gzipd ++;
	} else if(cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_IMG_CHECK_MASK) {
		(boot_diag_info->sbl_boot_cnt).fail_cnt_img_check ++;
	} else {
		return;
	}

	(boot_diag_info->last_reason_info).fail_boot_slot = (cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_BOOT_SLOT_MASK) >> CUR_BOOT_CNT_INFO_FAIL_BOOT_SLOT_SHIFT;
	(boot_diag_info->last_reason_info).fail_handle_img_type = BIT((cur_boot_cnt_info & CUR_BOOT_CNT_INFO_FAIL_BOOT_IMG_TYPE_MASK) >> CUR_BOOT_CNT_INFO_FAIL_BOOT_IMG_TYPE_SHIFT);
	(boot_diag_info->last_reason_info).fail_boot_stage = BIT(0); // stage on SBL

	return;
}

static void record_boot_diag_info(u32 flash_type)
{
	u32 flash_addr = 0, base_addr = 0, slot_size = 0, slot = 0, erase_size = 0;
	struct img_header *header = NULL;
	u8 *read_save_buf = NULL;
	boot_diag_info_t *boot_diag_info = NULL;
	u32 calc_crc32 = 0;
	int ret = 0;

#if defined(CONFIG_NO_BOOT_CNT)
	return;
#endif

	switch (flash_type) {
		case FLASH_NAND_2K:
		case FLASH_NAND_2KMP:
		case FLASH_SAFETY_NAND_2K:
		case FLASH_SAFETY_NAND_2KMP:
		case FLASH_NAND_4K:
		case FLASH_NAND_4KMP:
		case FLASH_SAFETY_NAND_4K:
		case FLASH_SAFETY_NAND_4KMP:
			base_addr  = FLASH_BASE_ADDR_NAND_METADATA;
			slot_size  = SLOT_SIZE_NAND_METADATA;
#if defined(FLASH_TYPE_NAND)
			erase_size = 1u<<spinand_blk_size_shift;
#endif
			break;
		case FLASH_SAFETY_NOR:
		case FLASH_NOR:
			base_addr  = FLASH_BASE_ADDR_NOR_METADATA;
			slot_size  = SLOT_SIZE_NOR_METADATA;
#if defined(FLASH_TYPE_NOR)
			erase_size = SPINOR_ERASE_SIZE;
#endif
			break;
		case FLASH_EMMC:
			base_addr  = FLASH_BASE_ADDR_EMMC_METADATA;
			slot_size  = SLOT_SIZE_EMMC_METADATA;
			if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type || FLASH_EMMC_BOOT == g_flash_emmc_type) {
				base_addr = EMMC_GPT_SIZE;
				slot_size = SLOT_SIZE_EMMC_METADATA;
			}
#if defined(FLASH_TYPE_EMMC)
			erase_size = MMC_MAX_BLOCK_LEN*8;
#endif
			break;
		default:   /* Don't support write to emmc now */
			return;
	}

	if(flash_type != FLASH_EMMC) {
		ret = boot_process_post(flash_type);
		if(ret < 0) {
			printf("try to record boot diag info, but boot_process_post failed ret %d flash_type %d\n", ret, flash_type);
			return;
		}
		header = get_img_header();
		flash_reset_param(flash_type, header);
		ret = flash_init(flash_type, current_clock[current_flash], BUS_WIDTH_1, 0);
		if(ret < 0) {
			printf("try to record boot diag info, but flash_init failed ret %d flash_type %d bus_clk %d bus_width %d\n", ret, flash_type, current_clock[current_flash], BUS_WIDTH_1);
			return;
		}
	}

	read_save_buf = (u8 *)BOOT_DIAG_INFO_DUMP_RAM_BASE;
	flash_addr = base_addr + slot_size * slot;
	ret = flash_read(flash_type, (char *)read_save_buf, flash_addr, erase_size);
	if(ret < 0) {
		printf("try to record boot diag info, but flash_read failed ret %d flash_type %d flash_addr 0x%x erase_size 0x%x\n", ret, flash_type, flash_addr, erase_size);
		return;
	}

	boot_diag_info = (boot_diag_info_t *)(read_save_buf + METADATA_OFFSET_BOOTDIGAINFO);
	#if 0
	printf("boot_diag: now cur_boot_cnt_info is 0x%x\n", cur_boot_cnt_info);
	printf("boot_diag: erase_size is 0x%x\n", erase_size);
	dump_reg((unsigned int)boot_diag_info, sizeof(boot_diag_info_t));
	#endif

	if((0xffffffffffffffff == boot_diag_info->magic) && (0xffffffff == boot_diag_info->crc32)) {
		ax_memset((void *)boot_diag_info, 0x0, sizeof(boot_diag_info_t));
	}
	update_boot_diag_info(boot_diag_info, cur_boot_cnt_info);
	boot_diag_info->magic = BOOT_DIAG_INFO_MAGIC;
	boot_diag_info->crc32 = 0;
	calc_crc32 = crc32(0, (void *)boot_diag_info, sizeof(boot_diag_info_t));
	boot_diag_info->crc32 = calc_crc32;

	#if 0
	printf("\nboot_diag: after update_boot_diag_info \n");
	dump_reg((unsigned int)boot_diag_info, sizeof(boot_diag_info_t));
	#endif

	for(slot = 0; slot <= 1; slot++) {
		flash_addr = base_addr + slot_size * slot;
		if(flash_type != FLASH_EMMC) {
			ret = flash_erase_1s(flash_type, flash_addr, erase_size);
			if(ret < 0) {
				printf("try to record boot diag info, but flash_erase_1s failed ret %d flash_type %d flash_addr 0x%x erase_size 0x%x\n", ret, flash_type, flash_addr, erase_size);
				return;
			}
			//printf("boot_diag: flash_erase_1s pass flash_type %d flash_addr 0x%x erase_size 0x%x\n", flash_type, flash_addr, erase_size);
		}

		ret = flash_write_1s(flash_type, (char *)read_save_buf, flash_addr, erase_size);
		if(ret < 0) {
			printf("try to record boot diag info, but flash_write_1s failed ret %d flash_type %d flash_addr 0x%x erase_size 0x%x\n", ret, flash_type, flash_addr, erase_size);
			return;
		}
		//printf("boot_diag: flash_write_1s pass flash_type %d flash_addr 0x%x erase_size 0x%x\n", flash_type, flash_addr, erase_size);
	}

	#if 0
	for(slot = 0; slot <= 1; slot++) {
		flash_addr = base_addr + slot_size * slot;
		printf("\n\nboot_diag: after flash write to slot%d flash_addr 0x%x erase_size 0x%x, then readback\n", slot, flash_addr, erase_size);
		flash_read(flash_type, (char *)(read_save_buf + erase_size), flash_addr, erase_size);
		dump_reg((unsigned int)(read_save_buf + erase_size + METADATA_OFFSET_BOOTDIGAINFO), sizeof(boot_diag_info_t));
	}
	#endif

	return;
}
#if 0 /* Just reserved for flash API test */
int boot_process(u32 flash_type, int slot)
{
	int ret;
	int start_addr = 0;
#if CONFIG_BOOT_RTOS
	int jump_addr = 0;
#endif
	struct img_header *header = get_img_header();
	u32 second_flash_type;
	u8 pbuf[4096];
	u8 appdata_part_name[] = "appdata";
	u8 userdata_part_name[] = "userdata";

	use_1s_mode = 1;
	// ret = read_img_header(flash_type, header, slot);
	// if(ret < 0) {
	// 	return ret;
	// }
	ret = read_img_header(flash_type, header, slot);
	if(ret < 0) {
		return ret;
	}
#if CONFIG_PARTITION_FROM_STORAGE
	ret = partition_init(flash_type, slot);
	if(ret < 0) {
		return BOOT_PARTITION_INIT_FAIL;
	}
#endif
	printf("boot_process: g_flag_dual_medium=%d\n", g_flag_dual_medium);
	if (g_flag_dual_medium)
		ret = part_info_init(flash_type, safety_partitions, safety_partitions_size, NULL, 0);
	else
		ret = part_info_init(flash_type, safety_partitions, safety_partitions_size, main_partitions, main_partitions_size);
	if(ret < 0) {
		printf("part_info_init failed ret %d flash_type %d\n", ret, flash_type);
		return ret;
	}
	part_init_flag = 1;
	if (g_flag_dual_medium) {
		second_flash_type = FLASH_NAND_4K; //from config file
		flash_delay_setting[3] = 3; //from config file
		flash_delay_setting[4] = 3; //from config file
		current_clock[BOOT_MEDIUM_SECONDARY] = 50000000; //fix parameter
		set_secondflash_params(second_flash_type);
		ret = flash_init_ext(second_flash_type, current_clock[BOOT_MEDIUM_SECONDARY], BUS_WIDTH_1, 0, BOOT_MEDIUM_SECONDARY);
		if(ret < 0) {
			printf("flash_init_ext failed ret %d flash_type %d bus_clk %d bus_width %d\n", ret, second_flash_type, current_clock[BOOT_MEDIUM_SECONDARY], BUS_WIDTH_1);
			return ret;
		}
		ret = part_info_init(second_flash_type, NULL, 0, main_partitions, main_partitions_size);
		if(ret < 0) {
			printf("part_info_init failed ret %d flash_type %d\n", ret, second_flash_type);
			return ret;
		}
	}

	memset(pbuf, 0xaa, 4096);
	part_write_read_test(flash_type, appdata_part_name, pbuf, 4090, 4096, BOOT_MEDIUM_PRIMARY);
	if(g_flag_dual_medium)
		part_write_read_test(second_flash_type, userdata_part_name, pbuf, 4090, 4096, BOOT_MEDIUM_SECONDARY);
	memset(pbuf, 0x55, 4096);
	part_write_read_test(flash_type, appdata_part_name, pbuf, 4090,4096, BOOT_MEDIUM_PRIMARY);
	if(g_flag_dual_medium)
		part_write_read_test(second_flash_type, userdata_part_name, pbuf, 4090, 4096, BOOT_MEDIUM_SECONDARY);
	printf("boot normal process start...\n");
	use_1s_mode = 0;
	ret = read_img_header(flash_type, header, slot);
	if(ret < 0) {
		return ret;
	}
	printf("read image header success\n");
#if SUPPORT_HSM_FW_LOAD
	ret = hsm_fw_init(flash_type, slot);
	if(ret < 0) {
		return BOOT_HSM_FW_INIT_FAIL;
	}
#endif
	ret = sw_version_delivery();
	if(ret < 0) {
		return ret;
	}
#if CONFIG_ROLLBACK_CHECK
	ret = rollback_check(flash_type, slot);
	if(ret < 0) {
		return BOOT_ROLLBACK_CHECK_FAIL;
	}
#endif
#if SUPPORT_SECURE_DEBUG
	secure_debug_int(flash_type, slot);
#endif

#if CONFIG_BOOT_RTOS
	if(FLASH_SD != flash_type) {
		jump_addr = read_image(flash_type, IMAGE_RTOS, slot);
		if(jump_addr < 0) {
			fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_IMAGE, IMAGE_RTOS);
			fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_SLOT,  slot);
			printf("read image(rtos flash_type:%d, slot:%d) failed\n", flash_type, slot);
			return jump_addr;
		} else {
			last_jump_addr = jump_addr;
		}
	}
#endif
	/* Save the 1.5k data in the g_boot_params, as it conflicts with the spl header load ram addr */
	memcpy((void *)AUTOSAR_IMG_HEADER_BASE, (void *)SPL_IMG_HEADER_BASE, min(SPL_IMG_HEADER_SIZE, AUTOSAR_IMG_HEADER_SIZE));
	start_addr = read_image(flash_type, IMAGE_SPL, slot);
	if(start_addr < 0) {
		fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_IMAGE, IMAGE_SPL);
		fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_SLOT,  slot);
		return start_addr;
	}
	/* Restore the 1.5k data in the g_boot_params, as it conflicts with the spl header load ram addr */
	memcpy((void *)SPL_IMG_HEADER_BASE, (void *)AUTOSAR_IMG_HEADER_BASE, min(SPL_IMG_HEADER_SIZE, AUTOSAR_IMG_HEADER_SIZE));

	ret = boot_process_post(flash_type);
	if(ret < 0) {
		return ret;
	}

	return start_addr;
}
#endif
int boot_mbist_sw_init(void);
int boot_delay_init(void);

int boot_process(u32 flash_type, int slot)
{
	int ret;
	int start_addr = 0;
#if CONFIG_BOOT_RTOS
	int jump_addr = 0;
#endif
	struct img_header *header = get_img_header();

	if(FLASH_EMMC == flash_type) {
		ret = boot_mbist_sw_init();
		if(ret < 0) {
			return ret;
		}
	}

	if(FLASH_SD != flash_type)
	{
		use_1s_mode = 1;
		if(FLASH_EMMC == flash_type) {
			use_1s_mode = 0;
		}
		ret = read_img_header(flash_type, header, slot);
		if(ret < 0) {
			return ret;
		}
	#if CONFIG_PARTITION_FROM_STORAGE
		ret = partition_init(flash_type, slot);
		if(ret < 0) {
			return BOOT_PARTITION_INIT_FAIL;
		}
		if(1 == g_flag_dual_medium && BOOTMODE_MAIN_EMMC == g_main_bootmode) {
			#ifdef FLASH_TYPE_EMMC
			emmc_phy_legacy_delayline = 0;
			emmc_phy_hs_delayline = 0;
			#endif
			current_flash = BOOT_MEDIUM_SECONDARY;
			ret = flash_init(FLASH_EMMC, 50000000, BUS_WIDTH_8, 0);
			current_flash = BOOT_MEDIUM_PRIMARY;
			if(ret < 0) {
				printf("flash_init failed ret %d flash_type %d bus_clk %d bus_width %d\n", ret, FLASH_EMMC, 50000000, BUS_WIDTH_8);
				return ret;
			}
			ret = partition_init(FLASH_EMMC, slot);
			if(ret < 0) {
				return BOOT_PARTITION_INIT_FAIL;
			}
		}
		part_init_flag = 1;
	#endif
		if (g_flag_dual_medium) {
			ret = part_info_init(flash_type, safety_partitions, safety_partitions_size, NULL, 0);
		} else {
			ret = part_info_init(flash_type, safety_partitions, safety_partitions_size, main_partitions, main_partitions_size);
		}
		if(ret < 0) {
			printf("part_info_init failed ret %d g_flag_dual_medium %d flash_type %d\n", ret, g_flag_dual_medium, flash_type);
			return ret;
		}

		#ifdef CONFIG_MANAGE_AB
		struct part_dev_info part_dev_info = {0};
		ret = find_dev_info_by_part_name(CONFIG_BOOTLOADER_MESSAGE_AB_DEV_PART, &part_dev_info);
		if(ret < 0) {
			printf("find dev info by part_name %s failed, ret %d\n", CONFIG_BOOTLOADER_MESSAGE_AB_DEV_PART, ret);
			return BOOT_AB_MANAGE_FAIL;
		}
		if(TRUE == part_dev_info.on_second_flash) {
			if(FLASH_EMMC != part_dev_info.flash_type) {
				ret = set_secondflash_params(part_dev_info.flash_type);
				if(ret < 0) {
					printf("set secondflash params flash_type %d failed, ret %d\n", part_dev_info.flash_type, ret);
					return BOOT_AB_MANAGE_FAIL;
				}
				current_clock[BOOT_MEDIUM_SECONDARY] = 50000000; //fix parameter
				ret = flash_init_ext(part_dev_info.flash_type, current_clock[BOOT_MEDIUM_SECONDARY], BUS_WIDTH_1, 0, BOOT_MEDIUM_SECONDARY);
				if(ret < 0) {
					printf("flash_init_ext failed ret %d flash_type %d bus_clk %d bus_width %d\n", ret, part_dev_info.flash_type, current_clock[BOOT_MEDIUM_SECONDARY], BUS_WIDTH_1);
					return ret;
				}
			}

			ret = part_info_init(part_dev_info.flash_type, NULL, 0, main_partitions, main_partitions_size);
			if(ret < 0) {
				printf("part_info_init failed ret %d flash_type %d\n", ret, part_dev_info.flash_type);
				return ret;
			}
		}

		if(0 == g_reset_boot_flag) {
			ret = android_ab_manage(slot);
			if(ret < 0) {
				printf("android_ab_manage failed:%d\n", ret);
				return BOOT_AB_MANAGE_FAIL;
			}
		}
		#endif
	}

	if(FLASH_EMMC != flash_type) {
		ret = boot_mbist_sw_init();
		if(ret < 0) {
			return ret;
		}
	}
	ret = boot_delay_init();
	if(ret < 0) {
		return ret;
	}
	if((FLASH_EMMC != flash_type) && (FLASH_SD != flash_type)) {
		part_fill_mtdparts();
	}
	use_1s_mode = 0;
	current_flash = BOOT_MEDIUM_PRIMARY;
	current_bus_width[current_flash] = 1;
	current_clock[current_flash] = 0;
	if(FLASH_EMMC != flash_type) {
		ret = read_img_header(flash_type, header, slot);
		if(ret < 0) {
			return ret;
		}
	}

#if SUPPORT_HSM_FW_LOAD
	#if defined(FLASH_TYPE_EMMC) && defined(BOOT_USE_EMMC_BOOT)
	if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type) {
		ret = mmc_partconf(slot+1);
		if(ret < 0) {
			return ret;
		}
	} else if(FLASH_EMMC_BOOT == g_flash_emmc_type) {
		ret = mmc_partconf(1);
		if(ret < 0) {
			return ret;
		}
	}
	#endif

	ret = hsm_fw_init(flash_type, slot);
	if(ret < 0) {
		#if defined(FLASH_TYPE_EMMC) && defined(BOOT_USE_EMMC_BOOT)
		if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type || FLASH_EMMC_BOOT == g_flash_emmc_type) {
			ret = mmc_partconf(0);
			if(ret < 0) {
				return ret;
			}
		}
		#endif
		return BOOT_HSM_FW_INIT_FAIL;
	}

	#if defined(FLASH_TYPE_EMMC) && defined(BOOT_USE_EMMC_BOOT)
	if(FLASH_EMMC_DUAL_BOOT == g_flash_emmc_type || FLASH_EMMC_BOOT == g_flash_emmc_type) {
		ret = mmc_partconf(0);
		if(ret < 0) {
			return ret;
		}
	}
	#endif
#endif
	ret = sw_version_delivery();
	if(ret < 0) {
		return ret;
	}
#if CONFIG_ROLLBACK_CHECK
	ret = rollback_check(flash_type, slot);
	if(ret < 0) {
		return BOOT_ROLLBACK_CHECK_FAIL;
	}
#endif
#if SUPPORT_SECURE_DEBUG
	secure_debug_int(flash_type, slot);
#endif

#if CONFIG_BOOT_RTOS
	if(FLASH_SD != flash_type) {
		jump_addr = read_image(flash_type, IMAGE_RTOS, slot);
		if(jump_addr < 0) {
			fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_IMAGE, IMAGE_RTOS);
			fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_SLOT,  slot);
			printf("read image(rtos flash_type:%d, slot:%d) failed\n", flash_type, slot);
			return jump_addr;
		} else {
			last_jump_addr = jump_addr;
		}
	}
#endif
	/* Save the 1.5k data in the g_boot_params, as it conflicts with the spl header load ram addr */
	memcpy((void *)AUTOSAR_IMG_HEADER_BASE, (void *)SPL_IMG_HEADER_BASE, min(SPL_IMG_HEADER_SIZE, AUTOSAR_IMG_HEADER_SIZE));
	start_addr = read_image(flash_type, IMAGE_SPL, slot);
	if(start_addr < 0) {
		fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_IMAGE, IMAGE_SPL);
		fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_SLOT,  slot);
		return start_addr;
	}
	/* Restore the 1.5k data in the g_boot_params, as it conflicts with the spl header load ram addr */
	memcpy((void *)SPL_IMG_HEADER_BASE, (void *)AUTOSAR_IMG_HEADER_BASE, min(SPL_IMG_HEADER_SIZE, AUTOSAR_IMG_HEADER_SIZE));

	ret = boot_process_post(flash_type);
	if(ret < 0) {
		return ret;
	}

	return start_addr;
}

int flash_boot(u32 flash_type)
{
	int ret = 0;
	u32 slot = 0;

#if 0  //mark to do: wait IP owner(r5f) to uncomment
	if (flash_type != FLASH_SD) {
		if (get_boot_stat()) {
			set_slot(!get_slot()); /* switch another slot */
			boot_err_times_inc(); /* set boot err stat */
		}
		if (get_boot_err_times() > 1) {
			return -1; /* start download */
		}
		set_boot_stat(1);/* must set 0 when boot successful */
		slot = get_slot();
	}
#endif

#ifdef CONFIG_MANAGE_AB
	if (flash_type != FLASH_SD) {
		slot = get_slot();
	}
#endif
	ret = boot_process(flash_type, slot);
	if(ret < 0) {
		fill_cur_boot_cnt_info(CUR_BOOT_CNT_INFO_FAIL_TYPE, ret);
		if(0 == g_reset_boot_flag) {
			record_boot_diag_info(flash_type);
		}
		if (flash_type == FLASH_SD)
			return ret;
		trace(BOOT, BOOT_FAIL);
		printf("boot_process failed: ret %d, flash_type 0x%x, slot 0x%x\n", ret, flash_type, get_slot());
		//trace_print_all();
		return ret;
	}

	return ret;
}
