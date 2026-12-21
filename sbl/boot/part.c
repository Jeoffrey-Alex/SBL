/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "part.h"
#include "printf.h"
#include "boot.h"

const char *safe_part_id[] = { /* Supported partition identifier for safety */
	"sbl",
	"sbl_a",
	"sbl_b",
	"hsm",
	"hsm_a",
	"hsm_b",
	"metadata",
	"metadata_bak",
	"spl",
	"spl_a",
	"spl_b",
	"rtos",
	"rtos_a",
	"rtos_b",
	"appdata",
};

struct storage_partition safety_partitions[MAX_SAFETY_PART_NUM] = {0};
int safety_partitions_size = 0;

struct storage_partition main_partitions[MAX_MAIN_PART_NUM] = {0};
int main_partitions_size = 0;

int get_safe_part_id_count(void)
{
	return (int)ARRAY_SIZE(safe_part_id);
}

/******** Global dual storage manage ************************************************/
int g_flag_dual_medium = 0;
BOOTMODE_MAIN_TYPE g_main_bootmode = BOOTMODE_MAIN_MAX;


int parse_main_nand_type(char *nand_type_str)
{
	int flash_type = 0;

	if(NULL == nand_type_str) {
		printf("parse_main_nand_type, input is NULL\n", nand_type_str);
		return -1;
	}

	if(0 == strcmp(nand_type_str, "2K")) {
		flash_type = FLASH_NAND_2K;
	} else if(0 == strcmp(nand_type_str, "2KMP")) {
		flash_type = FLASH_NAND_2KMP;
	} else if(0 == strcmp(nand_type_str, "4K")) {
		flash_type = FLASH_NAND_4K;
	} else if(0 == strcmp(nand_type_str, "4KMP")) {
		flash_type = FLASH_NAND_4KMP;
	} else {
		printf("parse_main_nand_type, input nand_type_str %s error\n", nand_type_str);
		return -1;
	}

	return flash_type;
}

int parse_main_nand_para_sample_delay(int sample_delay)
{
	if(sample_delay < 0 || sample_delay > 127) {
		printf("parse_main_nand_para_sample_delay, input sample_delay %d error\n", sample_delay);
		return -1;
	}
	return sample_delay;
}

int parse_main_nand_type_from_config(void)
{
#ifdef MAIN_NAND_FLASH_TYPE
	int flash_type = -1;
	flash_type = parse_main_nand_type(MAIN_NAND_FLASH_TYPE);
	if(flash_type < 0) {
		printf("parse_main_nand_type_from_config failed, Please correct SBL_MAIN_NAND_FLASH_TYPE on config.mak first\n");
		return -1;
	}
	return flash_type;
#else
	printf("parse_main_nand_type_from_config failed, Please add SBL_MAIN_NAND_FLASH_TYPE on config.mak first\n");
	return -1;
#endif
}

int parse_main_nand_para_sample_delay_from_config(void)
{
#ifdef MAIN_NAND_FLASH_SAMPLE_DELAY
	int sample_delay = -1;
	sample_delay = parse_main_nand_para_sample_delay(MAIN_NAND_FLASH_SAMPLE_DELAY);
	if(sample_delay < 0) {
		printf("parse_main_nand_para_sample_delay failed, Please correct MAIN_NAND_FLASH_SAMPLE_DELAY on config.mak first\n");
		return -1;
	}
	return sample_delay;
#else
	printf("parse_main_nand_para_sample_delay failed, Please add MAIN_NAND_FLASH_SAMPLE_DELAY on config.mak first\n");
	return -1;
#endif
}


int find_dev_info_by_part_name(char *name, struct part_dev_info *dev_info)
{
	int flash_type = -1;
	int i = 0;

	if(NULL == name || NULL == dev_info) {
		printf("find dev info by part_name, input name or dev_info is NULL\n");
		return -1;
	}

	if(g_flag_dual_medium == 0) {
		//single medium:
		for(i = 0; i < safety_partitions_size; i++) {
			if(strcmp(name, safety_partitions[i].name) == 0) {
				strcpy(dev_info->name, safety_partitions[i].name);
				dev_info->on_second_flash = FALSE;
				dev_info->flash_type = safety_partitions[i].flash_type;
				dev_info->part_start = safety_partitions[i].offset;
				dev_info->part_size  = safety_partitions[i].size;
				return 0;
			}
		}
		for(i = 0; i < main_partitions_size; i++) {
			if(strcmp(name, main_partitions[i].name) == 0) {
				strcpy(dev_info->name, main_partitions[i].name);
				dev_info->on_second_flash = FALSE;
				dev_info->flash_type = main_partitions[i].flash_type;
				dev_info->part_start = main_partitions[i].offset;
				dev_info->part_size  = main_partitions[i].size;
				return 0;
			}
		}
	} else {
		//dual medium
		for(i = 0; i < safety_partitions_size; i++) {
			if(strcmp(name, safety_partitions[i].name) == 0) {
				strcpy(dev_info->name, safety_partitions[i].name);
				dev_info->on_second_flash = FALSE;
				dev_info->flash_type = safety_partitions[i].flash_type;
				dev_info->part_start = safety_partitions[i].offset;
				dev_info->part_size  = safety_partitions[i].size;
				return 0;
			}
		}
		for(i = 0; i < main_partitions_size; i++) {
			if(strcmp(name, main_partitions[i].name) == 0) {
				if(BOOTMODE_MAIN_EMMC == g_main_bootmode) {
					flash_type = FLASH_EMMC;
				} else {
					flash_type = parse_main_nand_type_from_config();
					if(flash_type < 0) {
						printf("parse_main_nand_type_from_config get %d failed\n", flash_type);
						return -1;
					}
				}
				strcpy(dev_info->name, main_partitions[i].name);
				dev_info->on_second_flash = TRUE;
				dev_info->flash_type = flash_type;
				dev_info->part_start = main_partitions[i].offset;
				dev_info->part_size  = main_partitions[i].size;
				return 0;
			}
		}
	}

	printf("find dev info by part_name, match %s failed\n", name);
	return -1;
}


int find_offset_by_part_name(char *name, u32 *part_offset)
{
	int i = 0;

	if(NULL == name || NULL == part_offset) {
		printf("find offset by part_name, input name or *part_offset is NULL\n");
		return -1;
	}

	for(i = 0; i < safety_partitions_size; i++) {
		if(strcmp(name, safety_partitions[i].name) == 0) {
			*part_offset = (u32)safety_partitions[i].offset;
			return 0;
		}
	}
	for(i = 0; i < main_partitions_size; i++) {
		if(strcmp(name, main_partitions[i].name) == 0) {
			*part_offset = (u32)main_partitions[i].offset;
			return 0;
		}
	}

	printf("find offset by part_name, match %s failed\n", name);
	return -1;
}

int find_size_by_part_name(char *name, u32 *part_size)
{
	int i = 0;

	if(NULL == name || NULL == part_size) {
		printf("find size by part_name, input name or *part_size is NULL\n");
		return -1;
	}

	for(i = 0; i < safety_partitions_size; i++) {
		if(strcmp(name, safety_partitions[i].name) == 0) {
			*part_size = (u32)safety_partitions[i].size;
			return 0;
		}
	}
	for(i = 0; i < main_partitions_size; i++) {
		if(strcmp(name, main_partitions[i].name) == 0) {
			*part_size = (u32)main_partitions[i].size;
			return 0;
		}
	}

	printf("find size by part_name, match %s failed\n", name);
	return -1;
}
