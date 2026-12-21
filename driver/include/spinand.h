#ifndef __SPINAND_H
#define __SPINAND_H

#include "cmn.h"
#include "errno.h"
#include "spi-mem.h"
#include "part.h"
/**
 * Standard SPI NAND flash operations
 */
#define SPINAND_RESET_OP						\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0xff, 1),				\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_WR_EN_DIS_OP(enable)					\
	SPI_MEM_OP(SPI_MEM_OP_CMD((enable) ? 0x06 : 0x04, 1),		\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_READID_OP(ndummy, buf, len)				\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x9f, 1),				\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_DUMMY(ndummy, 1),				\
		   SPI_MEM_OP_DATA_IN(len, buf, 1))

#define SPINAND_SET_FEATURE_OP(reg, valptr)				\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x1f, 1),				\
		   SPI_MEM_OP_ADDR(1, reg, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_DATA_OUT(1, valptr, 1))

#define SPINAND_GET_FEATURE_OP(reg, valptr)				\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x0f, 1),				\
		   SPI_MEM_OP_ADDR(1, reg, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_DATA_IN(1, valptr, 1))

#define SPINAND_BLK_ERASE_OP(addr)					\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0xd8, 1),				\
		   SPI_MEM_OP_ADDR(3, addr, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PAGE_READ_OP(addr)					\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x13, 1),				\
		   SPI_MEM_OP_ADDR(3, addr, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PAGE_READ_FROM_CACHE_OP(addr, ndummy, buf, len)	\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x03, 1),		\
		   SPI_MEM_OP_ADDR(2, addr, 1),				\
		   SPI_MEM_OP_DUMMY(ndummy, 1),				\
		   SPI_MEM_OP_DATA_IN(len, buf, 1))

#define SPINAND_PAGE_READ_FROM_CACHE_X4_OP(addr, ndummy, buf, len)	\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x6b, 1),		\
		   SPI_MEM_OP_ADDR(2, addr, 1),				\
		   SPI_MEM_OP_DUMMY(ndummy, 1),				\
		   SPI_MEM_OP_DATA_IN(len, buf, 4))

#define SPINAND_PROG_EXEC_OP(addr)					\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x10, 1),				\
		   SPI_MEM_OP_ADDR(3, addr, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PROG_LOAD(addr, buf, len)			\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x84, 1),		\
		   SPI_MEM_OP_ADDR(2, addr, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_DATA_OUT(len, buf, 1))

#define SPINAND_PROG_LOAD_X4(addr, buf, len)			\
	SPI_MEM_OP(SPI_MEM_OP_CMD(0x34, 1),		\
		   SPI_MEM_OP_ADDR(2, addr, 1),				\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_DATA_OUT(len, buf, 4))

#define SPINAND_RESET_OP_OCTAL_DTR					\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0xffff, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_WR_EN_DIS_OP_OCTAL_DTR(enable)				\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, (enable) ? 0x0606 : 0x0404, 8,	\
				      SPI_MEM_OP_DTR),			\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_SET_FEATURE_OP_OCTAL_DTR(reg, valptr)			\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x1f1f, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, reg, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_EXT_DATA_OUT(2, valptr, 8, SPI_MEM_OP_DTR))

#define SPINAND_GET_FEATURE_OP_OCTAL_DTR(reg, valptr)			\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x0f0f, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, reg, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_EXT_DUMMY(14, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_EXT_DATA_IN(2, valptr, 8, SPI_MEM_OP_DTR))

#define SPINAND_BLK_ERASE_OP_OCTAL_DTR(addr)				\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0xd8d8, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, addr, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PAGE_READ_OP_OCTAL_DTR(addr)				\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x1313, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, addr, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PAGE_READ_FROM_CACHE_OCTALIO_DTR_OP(addr, ndummy, buf, len) \
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x9d9d, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, addr, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_EXT_DUMMY(ndummy, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_EXT_DATA_IN(len, buf, 8, SPI_MEM_OP_DTR))

#define SPINAND_PROG_EXEC_OP_OCTAL_DTR(addr)				\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x1010, 8, SPI_MEM_OP_DTR),	\
		   SPI_MEM_OP_EXT_ADDR(2, addr, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

#define SPINAND_PROG_LOAD_OCTALIO_DTR(reset, addr, buf, len)		\
	SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, reset ? 0x0202 : 0x8484, 8,	\
				      SPI_MEM_OP_DTR),			\
		   SPI_MEM_OP_EXT_ADDR(2, addr, 8, SPI_MEM_OP_DTR),		\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_EXT_DATA_OUT(len, buf, 8, SPI_MEM_OP_DTR))

/* feature register */
#define REG_BLOCK_LOCK		0xa0
#define BL_ALL_UNLOCKED		0x00

/* configuration register */
#define REG_CFG				0xb0
#define CFG_OTP_ENABLE		BIT(6)
#define CFG_ECC_ENABLE		BIT(4)
#define CFG_QUAD_ENABLE		BIT(0)

/* status register */
#define REG_STATUS		0xc0
#define STATUS_BUSY		BIT(0)
#define STATUS_ERASE_FAILED	BIT(2)
#define STATUS_PROG_FAILED	BIT(3)
#define STATUS_ECC_MASK		GENMASK(5, 4)
#define STATUS_ECC_NO_BITFLIPS	(0 << 4)
#define STATUS_ECC_HAS_BITFLIPS	(1 << 4)
#define STATUS_ECC_UNCOR_ERROR	(2 << 4)

#define SPINAND_MAX_ID_LEN            4
#define SPINAND_MAX_LOGIC_BLK         (4096) //total nand blocks for spi nand.

#define SIZE_KB(size)                 (size * 1024)

#define SPINAND_BB_SKIPPED		1

#define SPINAND_DEBUG_ENABLE	0
#define SPINAND_DEBUG_ENABLE_ERASE_NO_BBSKIP	0

#define SPINAND_DEFAULT_CLK 	(6000000)
#define SPINAND_25M_CLK 	(25000000)
#define SPINAND_50M_CLK 	(50000000)

/* Octal DTR SPI mode (8D-8D-8D) with Data Strobe output*/
#define WINBOND_VCR_IO_MODE_OCTAL_DTR	0xE7
#define WINBOND_VCR_IO_MODE_SINGLE_STR	0xFF
#define WINBOND_VCR_IO_MODE_ADDR	0x00

/* Use 12 dummy clk cycles for using Octal DTR SPI at max 120MHZ */
#define WINBOND_VCR_DUMMY_CLK_COUNT	12
#define WINBOND_VCR_DUMMY_CLK_DEFAULT	0xFF
#define WINBOND_VCR_DUMMY_CLK_ADDR	0x01

#define WINBOND_ID_LEN			3

enum spinand_protocol {
	SPINAND_1S,
	SPINAND_2S,
	SPINAND_4S,
	SPINAND_8S,
	SPINAND_8D,
};

struct spinand_ctrl_ops {
	struct {
		struct spi_mem_op reset;
		struct spi_mem_op get_feature;
		struct spi_mem_op set_feature;
		struct spi_mem_op write_enable;
		struct spi_mem_op block_erase;
		struct spi_mem_op page_read;
		struct spi_mem_op program_execute;
	} ops;
	const enum spinand_protocol protocol;
};

#define SPINAND_CTRL_OPS(__protocol, __reset, __get_feature, __set_feature,	\
			 __write_enable, __block_erase, __page_read,		\
			 __program_execute)					\
	{									\
		.ops = {							\
			.reset = __reset,					\
			.get_feature = __get_feature,				\
			.set_feature = __set_feature,				\
			.write_enable = __write_enable,				\
			.block_erase = __block_erase,				\
			.page_read = __page_read,				\
			.program_execute = __program_execute,			\
		},								\
		.protocol = __protocol,						\
	}

struct spinand_data_ops{
	struct spi_mem_op read_cache;
	struct spi_mem_op write_cache;
	struct spi_mem_op update_cache;
};

#define SPINAND_DATA_OPS(__read_cache, __write_cache, __update_cache)\
	{									\
		.read_cache = __read_cache,						\
		.write_cache = __write_cache,						\
		.update_cache = __update_cache,						\
	}

struct spinand_device {
	u8 id[SPINAND_MAX_ID_LEN];
	struct spinand_ctrl_ops *ctrl_ops;
	struct spinand_data_ops *data_ops;
	enum spinand_protocol protocol;
};

#define PART_MAP(__nBlock, __phy_start, __len)	\
	{							\
		.nBlock    = __nBlock,				\
		.phy_start = __phy_start,			\
		.len   = __len,					\
	}

extern int spinand_blk_size_shift;
extern int spinand_page_size_shift;
extern int spinand_oob_size_shift;
extern int spinand_oob_len;
extern int spinand_planes;
extern u32 current_bus_width[2];
extern u32 current_clock[2];
extern u32 sf_current_bus_width;
extern u32 sf_current_clock;
extern struct spinand_device spinand;

int spinand_init(u32 flash_type, u32 clk, u32 buswidth);
int spinand_quad_enable(u32 flash_type, u8 enable);
int spinand_read(u32 flash_type, u32 addr, u32 nbytes, char *pbuf);
int spinand_init_part_info(u32 part2_phy_start, u32 part3_phy_start, u32 part4_phy_start, u32 part5_phy_start);
int nand_get_cover_cmd(void);
int spinand_erase(u32 flash_type, u32 addr, int nblk_size);
int spinand_write(u32 flash_type, u32 addr, u32 nbytes, char *pbuf);
int spinand_block_markbad(u32 flash_type, u32 addr);
int spinand_markbad_mem_by_phyaddr(u32 phy_addr);
int spinand_part_info_init(struct storage_partition *safety_parts, u32 s_nparts, struct storage_partition *main_parts, u32 m_nparts);
struct part_map *spinand_get_partition(u8* part_name);
#endif /* ___SPINAND_H */

