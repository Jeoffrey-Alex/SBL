/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "mtdparts.h"
#include "printf.h"
#include "boot.h"


int validate_mtdparts(mtdparts_t *mpr)
{
	u32 crc32_backup = 0;
	u32 calc_crc32 = 0;

	if (NULL == mpr) {
		return -EINVAL;
	}

	/* Check the mtdparts signature */
	if (le64_to_cpu((mpr->signature) != MTDPARTS_SIGNATURE_UBOOT)) {
		printf("%s signature is wrong: 0x%x%x != 0x%x%x\n", "MTDPARTS",
			(u32)((mpr->signature&0xffffffff00000000)>>32), (u32)(mpr->signature&0xffffffff), (u32)((MTDPARTS_SIGNATURE_UBOOT&0xffffffff00000000)>>32), (u32)(MTDPARTS_SIGNATURE_UBOOT&0xffffffff));
		return -EINVAL;
	}

	/* Check the mtdparts header CRC */
	memcpy(&crc32_backup, &mpr->header_crc32, sizeof(crc32_backup));
	memset(&mpr->header_crc32, 0, sizeof(mpr->header_crc32));
	calc_crc32 = crc32(0, (const unsigned char *)mpr, le32_to_cpu(mpr->header_size));
	memcpy(&mpr->header_crc32, &crc32_backup, sizeof(crc32_backup));
	if (calc_crc32 != le32_to_cpu(crc32_backup)) {
		printf("%s CRC is wrong: 0x%x != 0x%x\n", "MTDPARTS Header", le32_to_cpu(crc32_backup), calc_crc32);
		return -EINVAL;
	}

	/* Check the mtdparts string CRC */
	calc_crc32 = crc32(0, (void *)mpr->mtdparts_str, le32_to_cpu(mpr->sizeof_mtdparts));
	if (calc_crc32 != le32_to_cpu(mpr->mtdparts_crc32)) {
		printf("%s CRC is wrong: 0x%x != 0x%x\n", "MTDPARTS String", le32_to_cpu(mpr->mtdparts_crc32), calc_crc32);
		return -EINVAL;
	}

	return 0;
}

static int mtdpart_name_check(const char *name, const char **part_id, int len)
{
	int i = 0;

	for (i = 0; i < len; i++)
		if (strcmp(part_id[i], name) == 0)
			return i;

	return -1;
}

int parse_mtdparts(char *full_mtdparts, u32 flash_type)
{
	char *p = NULL;
	char *prefix_ch = NULL;
	int prefix_len = 0;

	char *comma = NULL, *bracket = NULL, *name = NULL;
	int mtdpart_len = 0;
	int  len = 0;
	char buf[24] = {0};
	char *buf_p = NULL;
	int  i = 0, part_idx = 0, ret = 0;
	int part_index_safety = -1, part_index_main = -1;
	char flag_end_parse = 0;
	u64 main_bootmode = 0;

	if (NULL == full_mtdparts) {
		return -EINVAL;
	}

	p = full_mtdparts;
	prefix_ch = strchr(p, '#');
	if (NULL != prefix_ch) {
		prefix_len = prefix_ch - p + 1;

		bracket = strchr(p, '*');
		name = ++bracket;
		len = prefix_ch - name;
		memcpy(buf, name, len);
		buf[len] = '\0';
		main_bootmode = (u64)simple_strtoull(buf, NULL, 10);
		if(main_bootmode == BOOTMODE_MAIN_NAND || main_bootmode == BOOTMODE_MAIN_EMMC) {
			g_flag_dual_medium = 1;
			g_main_bootmode = main_bootmode;
		}
	}
	p += prefix_len;

	/* parse safety/main partitions[].name/size/mask_flags  */
	while ((comma = strchr(p, ',')) != NULL || (comma = strchr(p, ')')) != NULL) {
		if(1 == flag_end_parse) {
			break;
		}
		if(strchr(p, ',') == NULL && strchr(p, ')') != NULL) {
			comma = p + ax_strlen(p);
			flag_end_parse = 1;
		}

		mtdpart_len = comma - p + 1;

		bracket = strchr(p, '(');
		name = ++bracket;
		bracket = strchr(name, ')');
		len = bracket - name;
		memcpy(buf, name, len);
		buf[len] = '\0';

		ret = mtdpart_name_check(buf, safe_part_id, get_safe_part_id_count());
		if (ret >= 0) {
			part_index_safety++;
			if(part_index_safety > (MAX_SAFETY_PART_NUM - 1)) {
				return -ENOMEM;
			}
			strncpy(safety_partitions[part_index_safety].name, buf, MAX_LEN_PARTITION_NAME);

			bracket = strchr(p, '(');
			len = bracket - p;
			memcpy(buf, p, len);
			buf[len] = '\0';
			buf_p = buf;
			safety_partitions[part_index_safety].size = ustrtoull(buf_p, (char **)&buf_p, 0);
		} else {
			part_index_main++;
			if(part_index_main > (MAX_MAIN_PART_NUM - 1)) {
				return -ENOMEM;
			}
			strncpy(main_partitions[part_index_main].name, buf, MAX_LEN_PARTITION_NAME);

			bracket = strchr(p, '(');
			len = bracket - p;
			memcpy(buf, p, len);
			buf[len] = '\0';
			buf_p = buf;
			main_partitions[part_index_main].size = ustrtoull(buf_p, (char **)&buf_p, 0);

			bracket = strchr(p, ')');
			name = ++bracket;
			len = comma - name;
			if(len > 0) {
				memcpy(buf, name, len);
				buf[len] = '\0';
				if (strncmp(buf, "ro", 2) == 0) {
					main_partitions[part_index_main].mask_flags |= PARTITION_FLAGS_READONLY;
				} else if (strncmp(buf, "bootable", 8) == 0) {
					main_partitions[part_index_main].mask_flags |= PARTITION_FLAGS_BOOTABLE;
				}
			}
		}

		p += mtdpart_len;
	}

	safety_partitions_size = part_index_safety + 1;
	main_partitions_size   = part_index_main + 1;

	/* parse safety partitions[].flash_type/offset  */
	part_idx = 0;
	for (i = 0; i < safety_partitions_size; i++) {
		if(flash_type == FLASH_NAND_4K || flash_type == FLASH_NAND_4KMP || flash_type == FLASH_SAFETY_NAND_4K || flash_type == FLASH_SAFETY_NAND_4KMP
			|| flash_type == FLASH_NAND_2K || flash_type == FLASH_NAND_2KMP || flash_type == FLASH_SAFETY_NAND_2K || flash_type == FLASH_SAFETY_NAND_2KMP) {
			if (!strncmp(safety_partitions[i].name, "hsm", sizeof("hsm") - 1)) {
				safety_partitions[i].offset = safety_partitions[i-1].offset + safety_partitions[i-1].size;
				continue;
			}
		}

		if(0 == safety_partitions[i].size) {
			if (!strncmp(safety_partitions[i].name, "appdata", sizeof("appdata") - 1)) {
				safety_partitions[i].offset = safety_partitions[i-1].offset + safety_partitions[i-1].size;
				continue;
			}
			printf("parse partitions failed: [%d]: name=%s size=0x%x mask_flags=0x%x\n",
					i, safety_partitions[i].name, (u32)safety_partitions[i].size, safety_partitions[i].mask_flags);
			return -EINVAL;
		}
		if(i > 0) {
			safety_partitions[i].offset = safety_partitions[i-1].offset + safety_partitions[i-1].size;
		} else {
			if(flash_type == FLASH_EMMC) {
				safety_partitions[i].offset = EMMC_GPT_SIZE;
			} else {
				safety_partitions[i].offset = 0x0;
			}
		}
		safety_partitions[i].flash_type = flash_type;

		if(0 == i) {
			debug("safety_partitions[]:\n");
			debug("[.], name,  offset,     size,   mask_flags, flash_type\n");
		}
		debug("[%d]: %s  0x%08x  0x%08x   0x%x 0x%x\n",
				part_idx, safety_partitions[i].name, (u32)safety_partitions[i].offset, (u32)safety_partitions[i].size,
				safety_partitions[i].mask_flags, safety_partitions[i].flash_type);
		part_idx++;
	}

	/* parse main partitions[].flash_type/offset  */
	if(!(1 == g_flag_dual_medium && g_main_bootmode == BOOTMODE_MAIN_EMMC)) {
		part_idx = 0;
		for (i = 0; i < main_partitions_size; i++) {
			if(0 == main_partitions[i].size) {
				debug("Notice: parsed main partition[%s] size is 0\n", main_partitions[i].name);
				main_partitions[i].offset = main_partitions[i-1].offset + main_partitions[i-1].size;
				continue;
			}
			if(i > 0) {
				main_partitions[i].offset = main_partitions[i-1].offset + main_partitions[i-1].size;
			} else {
				if(1 == g_flag_dual_medium) {
					main_partitions[i].offset = 0x0;
				} else {
					main_partitions[i].offset = safety_partitions[safety_partitions_size-1].offset + safety_partitions[safety_partitions_size-1].size;
				}
			}
			if(1 == g_flag_dual_medium) {
				main_partitions[i].flash_type = g_main_bootmode;
			} else {
				main_partitions[i].flash_type = flash_type;
			}

			if(0 == i) {
				debug("main_partitions[]:\n");
				debug("[.], name,  offset,     size,   mask_flags, flash_type\n");
			}
			debug("[%d]: %s  0x%08x  0x%08x   0x%x 0x%x\n",
					part_idx, main_partitions[i].name, (u32)main_partitions[i].offset, (u32)main_partitions[i].size,
					main_partitions[i].mask_flags, main_partitions[i].flash_type);
			part_idx++;
		}
	}

	/* parse dual medium scene global manage */
	if(g_flag_dual_medium) {
		debug("Boot in dual medium scene, main_bootmode is %d\n", g_main_bootmode);
	}

	return 0;
}

#if SPINOR_DEBUG_ENABLE || SPINAND_DEBUG_ENABLE
/* This API just for test */
int write_mtdparts(mtdparts_t *mpr, u32 blksz, u32 slot_size, u32 slot_base_addr)
{
	u32 calc_crc32 = 0;
	u64 offset = 0, lba = 0;

#if SPINOR_DEBUG_ENABLE
	char str[] = "nand*1#128K(sbl_a),128K(sbl_b),128K(metadata),128K(metadata_bak),512K(spl_a),512K(spl_b),768K(misc),768K(misc_bak),4096K(uboot_a),4096K(uboot_b),51200K(kernel_a),51200K(kernel_b)";
	//char str[] = "nand*1#128K(sbl_a),128K(sbl_b),128K(metadata),128K(metadata_bak),512K(spl_a),512K(spl_b),2048K(rtos_a),2048K(rtos_b),768K(misc),768K(misc_bak),4096K(uboot_a),4096K(uboot_b),51200K(kernel_a),51200K(kernel_b)";
	#endif
#if SPINAND_DEBUG_ENABLE
	char str[] = "768K(sbl_a),768K(sbl_b),768K(metadata),768K(metadata_bak),1024K(spl_a),1024K(spl_b),512K(misc),512K(misc_bak),4096K(uboot_a),4096K(uboot_b),51200K(kernel_a),51200K(kernel_b)";
	//char str[] = "768K(sbl_a),768K(sbl_b),768K(metadata),768K(metadata_bak),1024K(spl_a),1024K(spl_b),4096K(rtos_a),4096K(rtos_b),512K(misc),512K(misc_bak),4096K(uboot_a),4096K(uboot_b),51200K(kernel_a),51200K(kernel_b)";
#endif

	if (NULL == mpr) {
		return -EINVAL;
	}
	memset((void *)mpr, 0, MTDPARTS_SIZE);

	mpr->signature   = cpu_to_le64(MTDPARTS_SIGNATURE_UBOOT);
	mpr->revision    = cpu_to_le32(MTDPARTS_REVISION_V1);
	mpr->header_size = cpu_to_le32(sizeof(*mpr));
	mpr->total_size  = cpu_to_le32(MTDPARTS_SIZE);

	offset = slot_base_addr;
	lba = offset / blksz;
	mpr->my_lba    = cpu_to_le64(lba);
	mpr->my_offset = cpu_to_le32(offset - lba * blksz);

	offset = slot_base_addr + slot_size;
	lba = offset / blksz;
	mpr->alternate_lba    = cpu_to_le64(lba);
	mpr->alternate_offset = cpu_to_le32(offset - lba * blksz);

	mpr->header_crc32   = 0;
	mpr->mtdparts_crc32 = 0;

	strncpy(mpr->mtdparts_str, str, ax_strlen(str) + 1);
	mpr->sizeof_mtdparts = ax_strlen(str) + 1;

	/* Generate CRC for the mtdparts_str */
	calc_crc32 = crc32(0, (void *)mpr->mtdparts_str, le32_to_cpu(mpr->sizeof_mtdparts));
	mpr->mtdparts_crc32 = cpu_to_le32(calc_crc32);
	calc_crc32 = crc32(0, (void *)mpr, le32_to_cpu(mpr->header_size));
	mpr->header_crc32 = cpu_to_le32(calc_crc32);

	debug("write_mtdparts papare 1k mpr\n");
	debug("mtdparts_str: %s\n", mpr->mtdparts_str);
	#ifdef DEBUG
	dump_reg((unsigned int)mpr, 128);
	#endif

	return 0;
}

int write_mtdparts_continue_backup(mtdparts_t *mpr)
{
	u64 val = 0;
	u32 calc_crc32 = 0;

	if (NULL == mpr) {
		return -EINVAL;
	}

	/* recalculate the values for the backup mtdparts */
	val = le64_to_cpu(mpr->my_lba);
	mpr->my_lba = mpr->alternate_lba;
	mpr->alternate_lba = cpu_to_le64(val);
	mpr->header_crc32 = 0;

	calc_crc32 = crc32(0, (void *)mpr, le32_to_cpu(mpr->header_size));
	mpr->header_crc32 = cpu_to_le32(calc_crc32);

	debug("write_mtdparts papare 1k mpr\n");
	debug("mtdparts_str: %s\n", mpr->mtdparts_str);
	#ifdef DEBUG
	dump_reg((unsigned int)mpr, 128);
	#endif

	return 0;
}
#endif