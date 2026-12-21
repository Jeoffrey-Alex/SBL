/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#ifndef _PART_H
#define _PART_H

#include "cmn.h"
#include "m57_common.h"

/**********************************************************************************/
#define MAX_LEN_PARTITION_NAME     (16)

#define MAX_SAFETY_PART_NUM	       (12)
#define MAX_MAIN_PART_NUM	       (20)
#define MAX_PARTITION_NUM	       (MAX_SAFETY_PART_NUM + MAX_MAIN_PART_NUM)

/* mask_flags for struct storage_partition */
#define PARTITION_FLAGS_BOOTABLE   BIT(0)
#define PARTITION_FLAGS_READONLY   BIT(1)

struct storage_partition {
	char name[MAX_LEN_PARTITION_NAME];	/* partition string */
	u64 size;							/* partition size */
	u64 offset;							/* partition offset within the storage space */
	u32 mask_flags;						/* partition flags */
	u32 flash_type;						/* storage type */
};

extern const char *safe_part_id[];

extern struct storage_partition safety_partitions[MAX_SAFETY_PART_NUM];
extern int safety_partitions_size;

extern struct storage_partition main_partitions[MAX_MAIN_PART_NUM];
extern int main_partitions_size;




typedef enum {
	BOOTMODE_MAIN_NOR = 0,
	BOOTMODE_MAIN_NAND,
	BOOTMODE_MAIN_HYPER,
	BOOTMODE_MAIN_EMMC,
	BOOTMODE_MAIN_MAX,
} BOOTMODE_MAIN_TYPE;
extern BOOTMODE_MAIN_TYPE g_main_bootmode;

extern int g_flag_dual_medium;


struct part_dev_info {
    char name[MAX_LEN_PARTITION_NAME];
    boolean on_second_flash;
    u32  flash_type;
    u64  part_start;
    u64  part_size;
};

int get_safe_part_id_count(void);

int parse_main_nand_type(char *nand_type_str);
int parse_main_nand_para_sample_delay(int sample_delay);
int parse_main_nand_type_from_config(void);
int parse_main_nand_para_sample_delay_from_config(void);

int find_dev_info_by_part_name(char *name, struct part_dev_info *dev_info);
int find_offset_by_part_name(char *name, u32 *part_offset);
int find_size_by_part_name(char *name, u32 *part_size);

struct part_map {
	u8 name[MAX_LEN_PARTITION_NAME];
	u32 nBlock;
	u32 phy_start;
	u32 len;
};
#endif
