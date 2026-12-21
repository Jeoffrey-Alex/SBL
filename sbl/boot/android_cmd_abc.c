/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 * A/B Metadata Management
 *
 **************************************************************************************************/
#include "printf.h"
#include "android_ab.h"
#include "android_ab_manage.h"
#include "android_cmd.h"

#define MAX_SLOTS                    4

static struct bootloader_control    *abc_metadata = NULL;
static struct bootloader_message_ab *bl_msg_ab    = NULL;
static boolean abc_metadata_loaded = FALSE;
static boolean need_stored = FALSE;


static int abc_board_setup(enum ab_slot_mark type, int slot)
{
	int ret = 0;

	if ((slot < 0) || (slot > 1)) {
		printf("Wrong slot (slot = %d)\n", slot);
		return -EINVAL;
	}

	ret = safety_abc_setup((int)type, slot);
	if (ret < 0) {
		printf("Unable to setup safety abc\n");
		return ret;
	}

	return 0;
}

static int abc_validate(struct bootloader_control *abc)
{
	uint32_t crc32_le;
	uint32_t len;

	len = offsetof(typeof(*abc), crc32_le);
	crc32_le = crc32(0, (void *)abc, len);
	if (crc32_le != abc->crc32_le) {
		printf("Invalid CRC32 (expected %.8x, found %.8x)\n",
		       crc32_le, abc->crc32_le);
		return -EINVAL;
	}

	if (abc->magic != BOOT_CTRL_MAGIC) {
		printf("Invalid A/B metadata magic\n");
		return -ENODATA;
	}

	if (abc->version > BOOT_CTRL_VERSION) {
		printf("Unsupported A/B metadata version\n");
		return -ENODATA;
	}

	if (abc->nb_slot > MAX_SLOTS) {
		printf("Invalid number of slots\n");
		return -EINVAL;
	}

	return 0;
}

static int abc_load_from_buffer(void)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("Could not load AB-specific bootloader message.\n");
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		printf("Unable to create A/B metadata from buffer\n");
		return ret;
	}

	ret = abc_validate(abc);
	if (ret < 0) {
		printf("Unable to validate A/B metadata from buffer\n");
		return ret;
	}

	bl_msg_ab = buffer;
	abc_metadata = abc;
	abc_metadata_loaded = TRUE;
	printf("A/B metadata loaded from buffer successfully.\n");
	return 0;
}

int do_abc_load(void)
{
	int ret = 0;

	ret = abc_load_from_buffer();
	if (ret < 0) {
		printf("Failed to load A/B metadata\n");
		return -1;
	}

	return 0;
}


static int abc_store_into_buffer(struct bootloader_message_ab *buffer, struct bootloader_control *abc)
{
	int ret;

	abc->crc32_le = crc32(0, (void *)abc, offsetof(typeof(*abc), crc32_le));
	ret = ab_control_store_into_buffer(buffer, abc);
	if (ret < 0) {
		printf("Unable to store A/B metadata into buffer\n");
		return ret;
	}

	ret = bootloader_message_ab_store(buffer);
	if (ret < 0) {
		printf("Could not store AB-specific bootloader message.\n");
		return ret;
	}

	printf("A/B metadata stored into buffer successfully.\n");
	return 0;
}

int do_abc_store(void)
{
	int ret = 0;

	if (!abc_metadata_loaded) {
		printf("No A/B metadata loaded. Please load it first.\n");
		return -1;
	}

	ret = abc_store_into_buffer(bl_msg_ab, abc_metadata);
	if (ret < 0) {
		printf("Failed to store A/B metadata\n");
		return -1;
	}

	return 0;
}

static int abc_get_active_slot(void)
{
	int i, slot;

	if (!abc_metadata_loaded) {
		printf("\n ** No loaded A/B metadata **\n\n");
		return -ENODATA;
	}

	for (i = 0; i < MAX_SLOTS; i++) {
		if (abc_metadata->slot_suffix[i])
			break;
	}

	if (i == MAX_SLOTS)
		return -EINVAL;

	slot = abc_metadata->slot_suffix[i] - 'a';

	return slot;
}

int do_abc_get_number(void)
{
	if (!abc_metadata_loaded) {
		printf("\n ** No loaded A/B metadata **\n\n");
		return -1;
	}

	printf("%d\n", abc_metadata->nb_slot);
	return (int)abc_metadata->nb_slot;
}

int do_abc_get_current(void)
{
	int slot = 0;

	slot = abc_get_active_slot();
	if (slot < 0)
		return -1;

	printf("Current active slot: %d\n", (slot));
	return slot;
}

int do_abc_dump(void)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;
	int i = 0;

	if (!abc_metadata_loaded) {
		printf("\n ** No loaded A/B metadata **\n\n");
		return -ENODATA;
	}

	printf("Slot Info:\n");
	for (i = 0; i < abc_metadata->nb_slot; i++) {
		slotp = &metadata->slot_info[i];
		printf("  Slot %d:\n", (i));
		printf("    Priority: %d\n", slotp->priority);
		printf("    Tries Remaining: %d\n", slotp->tries_remaining);
		printf("    Successful Boot: %d\n", slotp->successful_boot);
	}

	return 0;
}

int do_abc_mark_successful(int slot)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -1;
	}

	slotp = &metadata->slot_info[slot];
	slotp->successful_boot = 1;
	slotp->tries_remaining = 7;

	abc_board_setup(AB_MARK_SUCCESSFUL, slot);

	need_stored = TRUE;
	printf("Slot %d marked as successful\n", (slot));

	if (need_stored && abc_metadata_loaded) {
		/* Store the metadata if it has been modified */
		ret = abc_store_into_buffer(bl_msg_ab, abc_metadata);
		if (ret < 0) {
			printf("Unable to store A/B metadata\n");
			return -1;
		}
		need_stored = FALSE;
	}
	
	return 0;
}

int do_abc_mark_active(int slot)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;
	int slot1 = 0;
	int ret = 0;

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -1;
	}

	slotp = &metadata->slot_info[slot];
	slotp->priority = 15;
	slotp->tries_remaining = 7;
	slotp->successful_boot = 0;

	slot1 = slot ? 0 : 1;
	slotp = &metadata->slot_info[slot1];
	if(slotp->priority == 15)
		slotp->priority = 15 - 1;

	abc_board_setup(AB_MARK_ACTIVE, slot);

	need_stored = TRUE;
	printf("Slot %d marked as next active \n", (slot));

	if (need_stored && abc_metadata_loaded) {
		/* Store the metadata if it has been modified */
		ret = abc_store_into_buffer(bl_msg_ab, abc_metadata);
		if (ret < 0) {
			printf("Unable to store A/B metadata\n");
			return -1;
		}
		need_stored = FALSE;
	}

	return 0;
}

int do_abc_mark_unbootable(int slot)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -1;
	}

	slotp = &metadata->slot_info[slot];
	slotp->successful_boot = 0;
	slotp->priority = 0;
	slotp->tries_remaining = 0;

	abc_board_setup(AB_MARK_UNBOOTABLE, slot);

	need_stored = TRUE;
	printf("Slot %d marked as unbootable\n", (slot));

	if (need_stored && abc_metadata_loaded) {
		/* Store the metadata if it has been modified */
		ret = abc_store_into_buffer(bl_msg_ab, abc_metadata);
		if (ret < 0) {
			printf("Unable to store A/B metadata\n");
			return -1;
		}
		need_stored = FALSE;
	}

	return 0;
}

boolean abc_is_bootable(int slot)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;
	boolean bootable = FALSE;

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -1;
	}

	slotp = &metadata->slot_info[slot];

	if (slotp->priority != 0 && slotp->tries_remaining != 0)
		bootable = TRUE;

	printf("Slot %d marked as %s\n", (slot),
	            bootable ? "bootable" : "unbootable");
	return bootable;
}

boolean abc_is_successful(int slot)
{
	struct bootloader_control *metadata = abc_metadata;
	struct slot_metadata *slotp = NULL;

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -1;
	}

	slotp = &metadata->slot_info[slot];

	printf("Slot %d marked as %s\n", (slot),
	       slotp->successful_boot ? "suceessful" : "unsuccessful");
	return ( slotp->successful_boot ? TRUE : FALSE);
}

int do_abc_get_suffix(int slot)
{
	static const char* suffix[2] = {"_a", "_b"};

	if (slot < 0 || slot >= 2) {
		printf("Wrong SLOT\n");
		return -EINVAL;
	}

	printf("%s\n", suffix[slot]);
	return 0;
}


/* Help Introduction about abc cmd equivalent APIs to Manage A/B metadata:
	"abc load  -> load A/B metadata"
				API: do_abc_load
	"abc store -> store A/B metadata"
				API: do_abc_store
	"abc dump  -> dump A/B metadata"
				API: do_abc_dump
	"abc get-number  -> print and return number of slots"
				API: do_abc_get_number
	"abc get-current -> print and return currently running SLOT"
				API: do_abc_get_current
	"abc get-suffix [SLOT] -> prints suffix for SLOT"
				API: do_abc_get_suffix
	"abc mark-successful [SLOT] ->  mark SLOT as GOOD"
				API: do_abc_mark_successful
	"abc mark-active [SLOT] -> On next boot, load and execute SLOT"
				API: do_abc_mark_active
	"abc mark-unbootable [SLOT] -> mark SLOT as invalid"
				API: do_abc_mark_unbootable
	"abc is-bootable [SLOT] ->  print and return if SLOT is bootable"
				API: abc_is_bootable
	"abc is-successful [SLOT] -> print and return if SLOT is marked GOOD"
				API: abc_is_successful
*/
