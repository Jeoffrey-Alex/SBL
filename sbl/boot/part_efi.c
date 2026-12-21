/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "part_efi.h"
#include "printf.h"
#include "boot.h"
#include "mmc.h"

/**
 * efi_crc32() - EFI version of crc32 function
 * @buf: buffer to calculate crc32 of
 * @len - length of buf
 *
 * Description: Returns EFI-style CRC32 value for @buf
 */
static inline u32 efi_crc32(const void *buf, u32 len)
{
	return crc32(0, buf, len);
}

/**
 * is_pte_valid(): validates a single Partition Table Entry
 * @gpt_entry - Pointer to a single Partition Table Entry
 *
 * Description: returns 1 if valid,  0 on error.
 */
static int is_pte_valid(gpt_entry * pte)
{
	efi_guid_t unused_guid;

	if (!pte) {
		printf("%s: Invalid Argument(s)\n", __func__);
		return 0;
	}

	/* Only one validation for now:
	 * The GUID Partition Type != Unused Entry (ALL-ZERO)
	 */
	memset(unused_guid.b, 0, sizeof(unused_guid.b));

	if (ax_memcmp(pte->partition_type_guid.b, unused_guid.b,
		sizeof(unused_guid.b)) == 0) {

		//debug("%s: Found an unused PTE GUID at 0x%04x\n", __func__,
		//      (unsigned int)(uintptr_t)pte);

		return 0;
	} else {
		return 1;
	}
}

static char *print_efiname(gpt_entry *pte)
{
	static char name[PARTNAME_SZ + 1];
	int i;
	for (i = 0; i < PARTNAME_SZ; i++) {
		u8 c;
		c = pte->partition_name[i] & 0xff;
		c = (c && !isprint(c)) ? '.' : c;
		name[i] = c;
	}
	name[PARTNAME_SZ] = 0;
	return name;
}

int validate_gpt_header(gpt_header *gpt_h, lbaint_t lba, lbaint_t lastlba)
{
	u32 crc32_backup = 0;
	u32 calc_crc32;

	/* Check the GPT header signature */
	if (le64_to_cpu(gpt_h->signature) != GPT_HEADER_SIGNATURE_UBOOT) {
		printf("%s signature is wrong: 0x%x%x != 0x%x%x\n",
		       "GUID Partition Table Header",
			   (u32)((gpt_h->signature&0xffffffff00000000)>>32), (u32)(gpt_h->signature&0xffffffff),
			   (u32)((GPT_HEADER_SIGNATURE_UBOOT&0xffffffff00000000)>>32), (u32)(GPT_HEADER_SIGNATURE_UBOOT&0xffffffff));
		return -1;
	}

	/* Check the GUID Partition Table CRC */
	memcpy(&crc32_backup, &gpt_h->header_crc32, sizeof(crc32_backup));
	memset(&gpt_h->header_crc32, 0, sizeof(gpt_h->header_crc32));

	calc_crc32 = efi_crc32((const unsigned char *)gpt_h,
		le32_to_cpu(gpt_h->header_size));

	memcpy(&gpt_h->header_crc32, &crc32_backup, sizeof(crc32_backup));

	if (calc_crc32 != le32_to_cpu(crc32_backup)) {
		printf("%s CRC is wrong: 0x%x != 0x%x\n",
		       "GUID Partition Table Header",
		       le32_to_cpu(crc32_backup), calc_crc32);
		return -1;
	}

	/*
	 * Check that the my_lba entry points to the LBA that contains the GPT
	 */
	if (le64_to_cpu(gpt_h->my_lba) != lba) {
		printf("GPT: my_lba incorrect: 0x%x != 0x%x\n",
				(u32)(gpt_h->my_lba), (u32)lba);
		return -1;
	}

#if CONFIG_SUPPPRT_GET_EMMC_BLOCKS_NUM == 1
	/*
	 * Check that the first_usable_lba and that the last_usable_lba are
	 * within the disk.
	 */
	if (le64_to_cpu(gpt_h->first_usable_lba) > lastlba) {
		printf("GPT: first_usable_lba incorrect: %x > 0x%x\n",
		       (u32)le64_to_cpu(gpt_h->first_usable_lba), (u32)lastlba);
		return -1;
	}
	if (le64_to_cpu(gpt_h->last_usable_lba) > lastlba) {
		printf("GPT: last_usable_lba incorrect: %x > 0x%x\n",
		       (u32)le64_to_cpu(gpt_h->last_usable_lba), (u32)lastlba);
		return -1;
	}

	//debug("GPT: first_usable_lba: 0x%x last_usable_lba: 0x%x last lba: 0x%x\n",
	//	  (u32)le64_to_cpu(gpt_h->first_usable_lba), (u32)le64_to_cpu(gpt_h->last_usable_lba), (u32)lastlba);
#endif

	return 0;
}


int validate_gpt_entries(gpt_header *gpt_h, gpt_entry *gpt_e)
{
	u32 calc_crc32;

	/* Check the GUID Partition Table Entry Array CRC */
	calc_crc32 = efi_crc32((const unsigned char *)gpt_e,
		le32_to_cpu(gpt_h->num_partition_entries) *
		le32_to_cpu(gpt_h->sizeof_partition_entry));

	if (calc_crc32 != le32_to_cpu(gpt_h->partition_entry_array_crc32)) {
		printf("%s: 0x%x != 0x%x\n",
		       "GUID Partition Table Entry Array CRC is wrong",
		       le32_to_cpu(gpt_h->partition_entry_array_crc32),
		       calc_crc32);
		return -1;
	}

	return 0;
}



static void print_gpt_entries(gpt_entry *gpt_pte, gpt_header *gpt_head)
{
#ifdef DEBUG
	int i = 0;
	unsigned char *uuid;

	printf("\nPart\tStart LBA\tEnd LBA\t\tName\n");
	printf("\tAttributes\n");
	printf("\tType GUID\n");
	printf("\tPartition GUID\n");

	for (i = 0; i < le32_to_cpu(gpt_head->num_partition_entries); i++) {
		/* Skip invalid PTE */
		if (!is_pte_valid(&gpt_pte[i]))
			continue;

		printf("%d\t0x%08x\t0x%08x\t\"%s\"\n",
				(i + 1), (u32)le64_to_cpu(gpt_pte[i].starting_lba), (u32)le64_to_cpu(gpt_pte[i].ending_lba), print_efiname(&gpt_pte[i]));

		printf("\tattrs:\t0x%08x%08x\n",  (u32)((gpt_pte[i].attributes.raw&0xffffffff00000000)>>32), (u32)(gpt_pte[i].attributes.raw&0xffffffff));

		uuid = (unsigned char *)gpt_pte[i].partition_type_guid.b;
		printf("\ttype:\t");
		printf("%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
				*(u32 *)(uuid), *(u16 *)(uuid+4), *(u16 *)(uuid+6),  *(u8 *)(uuid+8), *(u8 *)(uuid+9),  *(u8 *)(uuid+10), *(u8 *)(uuid+11),
				*(u8 *)(uuid+12), *(u8 *)(uuid+13), *(u8 *)(uuid+14), *(u8 *)(uuid+15));
		printf("\n");

		uuid = (unsigned char *)gpt_pte[i].unique_partition_guid.b;
		printf("\tguid:\t");
		printf("%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
				*(u32 *)(uuid), *(u16 *)(uuid+4), *(u16 *)(uuid+6),  *(u8 *)(uuid+8), *(u8 *)(uuid+9),  *(u8 *)(uuid+10), *(u8 *)(uuid+11),
				*(u8 *)(uuid+12), *(u8 *)(uuid+13), *(u8 *)(uuid+14), *(u8 *)(uuid+15));
		printf("\n");
	}
#endif
	return;
}

static int gpt_part_name_check(const char *name, const char **part_id, int len)
{
	int i = 0;

	for (i = 0; i < len; i++)
		if (strcmp(part_id[i], name) == 0)
			return i;

	return -1;
}

int parse_gpt_entries(gpt_entry *gpt_pte, gpt_header *gpt_head, u32 flash_type)
{
	int i = 0, ret = 0, part_index_safety = -1, part_index_main = -1;;
	char *buf = NULL;

	print_gpt_entries(gpt_pte, gpt_head);

	/* parse partitions[].name/offset/size/mask_flags  */
	for (i = 0; i < le32_to_cpu(gpt_head->num_partition_entries); i++) {
		/* Skip invalid PTE */
		if (!is_pte_valid(&gpt_pte[i]))
			continue;

		buf = print_efiname(&gpt_pte[i]);
		ret = gpt_part_name_check(buf, safe_part_id, get_safe_part_id_count());
		if (ret >= 0) {
			part_index_safety++;
			if(part_index_safety > (MAX_SAFETY_PART_NUM - 1)) {
				return -ENOMEM;
			}
			strncpy(safety_partitions[part_index_safety].name, buf, MAX_LEN_PARTITION_NAME);

			safety_partitions[part_index_safety].offset = le64_to_cpu(gpt_pte[i].starting_lba) * MMC_MAX_BLOCK_LEN;
			safety_partitions[part_index_safety].size  = (le64_to_cpu(gpt_pte[i].ending_lba) - le64_to_cpu(gpt_pte[i].starting_lba) + 1) * MMC_MAX_BLOCK_LEN;
		} else {
			part_index_main++;
			if(part_index_main > (MAX_MAIN_PART_NUM - 1)) {
				return -ENOMEM;
			}
			strncpy(main_partitions[part_index_main].name, buf, MAX_LEN_PARTITION_NAME);

			main_partitions[part_index_main].offset = le64_to_cpu(gpt_pte[i].starting_lba) * MMC_MAX_BLOCK_LEN;
			main_partitions[part_index_main].size  = (le64_to_cpu(gpt_pte[i].ending_lba) - le64_to_cpu(gpt_pte[i].starting_lba) + 1) * MMC_MAX_BLOCK_LEN;
			if(1 == gpt_pte[i].attributes.fields.legacy_bios_bootable) {
				main_partitions[part_index_main].mask_flags |= PARTITION_FLAGS_BOOTABLE;
			}
		}
	}

	if(0 == safety_partitions_size) {
		safety_partitions_size = part_index_safety + 1;
	}
	main_partitions_size = part_index_main + 1;

	/* parse safety partitions[].flash_type  */
	for (i = 0; (-1 != part_index_safety)&&(i < safety_partitions_size); i++) {
		if(0 == safety_partitions[i].offset) {
			printf("parse partitions failed: [%d]: name=%s offset=0x%x size=0x%x mask_flags=0x%x\n",
					i, safety_partitions[i].name, (u32)safety_partitions[i].offset, (u32)safety_partitions[i].size, safety_partitions[i].mask_flags);
			return -EINVAL;
		}
		safety_partitions[i].flash_type = flash_type;

		if(0 == i) {
			debug("safety_partitions[]:\n");
			debug("[.], name,  offset,     size,   mask_flags, flash_type\n");
		}
		debug("[%d]: %s  0x%08x  0x%08x   0x%x 0x%x\n",
				i, safety_partitions[i].name, (u32)safety_partitions[i].offset, (u32)safety_partitions[i].size,
				safety_partitions[i].mask_flags, safety_partitions[i].flash_type);
	}

	/* parse main partitions[].flash_type  */
	for (i = 0; i < main_partitions_size; i++) {
		if(0 == main_partitions[i].offset) {
			debug("Notice: parsed main partition[%s] offset is 0\n", main_partitions[i].name);
			continue;
		}
		main_partitions[i].flash_type = flash_type;

		if(0 == i) {
			debug("main_partitions[]:\n");
			debug("[.], name,  offset,     size,   mask_flags, flash_type\n");
		}
		debug("[%d]: %s  0x%08x  0x%08x   0x%x 0x%x\n",
				i, main_partitions[i].name, (u32)main_partitions[i].offset, (u32)main_partitions[i].size,
				main_partitions[i].mask_flags, main_partitions[i].flash_type);
	}

	return 0;
}
