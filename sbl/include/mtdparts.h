/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#ifndef __MTDPARTS_H_
#define __MTDPARTS_H_

#include "cmn.h"
#include "part.h"
#ifndef SUPPORT_COMMON_FLASH_DRIVER
#include "spinor.h"
#include "spinand.h"
#else
#include "spi_nor.h"
#include "spi_nand.h"
#endif

#define MTDPARTS_SIGNATURE_UBOOT 0x535452415044544DULL     // 'MTDPARTS'
#define MTDPARTS_REVISION_V1     0x00010000
#define MTDPARTS_SIZE            (1024)

typedef struct {
	u8 b[16];
} mtdparts_guid_t __attribute__((aligned(8)));

typedef struct mtd_parts {
	__le64 signature;
	__le32 revision;
	__le32 header_size;
	__le32 header_crc32;
	__le64 my_lba;
	__le32 my_offset;
	__le64 alternate_lba;
	__le32 alternate_offset;
	mtdparts_guid_t disk_guid;
	__le32 total_size;
	__le32 sizeof_mtdparts;
	__le32 mtdparts_crc32;
	char mtdparts_str[];
} __attribute__((__packed__)) mtdparts_t;

int validate_mtdparts(mtdparts_t *mpr);
int parse_mtdparts(char *full_mtdparts, u32 flash_type);


#if SPINOR_DEBUG_ENABLE || SPINAND_DEBUG_ENABLE
/* These APIs just for nor/nand test */
int write_mtdparts(mtdparts_t *mpr, u32 blksz, u32 slot_size, u32 slot_base_addr);
int write_mtdparts_continue_backup(mtdparts_t *mpr);
#endif

#endif