// SPDX-License-Identifier: BSD-2-Clause
/*
 * Copyright (C) 2017 The Android Open Source Project
 */

#include "printf.h"
#include "android_ab.h"


/**
 * Compute the CRC-32 of the bootloader control struct.
 *
 * Only the bytes up to the crc32_le field are considered for the CRC-32
 * calculation.
 *
 * @param[in] abc bootloader control block
 *
 * Return: crc32 sum
 */
static uint32_t ab_control_compute_crc(struct bootloader_control *abc)
{
	return crc32(0, (void *)abc, offsetof(typeof(*abc), crc32_le));
}

/**
 * Initialize bootloader_control to the default value.
 *
 * It allows us to boot all slots in order from the first one. This value
 * should be used when the bootloader message is corrupted, but not when
 * a valid message indicates that all slots are unbootable.
 *
 * @param[in] abc bootloader control block
 *
 * Return: 0 on success and a negative on error
 */
static int ab_control_default(struct bootloader_control *abc)
{
	int i;
	const struct slot_metadata metadata = {
		.priority = 15,
		.tries_remaining = 7,
		.successful_boot = 0,
		.verity_corrupted = 0,
		.reserved = 0
	};

	if (!abc)
		return -EFAULT;

	memcpy(abc->slot_suffix, "a\0\0\0", 4);
	abc->magic = BOOT_CTRL_MAGIC;
	abc->version = BOOT_CTRL_VERSION;
	abc->nb_slot = NUM_SLOTS;
	memset(abc->reserved0, 0, sizeof(abc->reserved0));
	for (i = 0; i < abc->nb_slot; ++i)
		abc->slot_info[i] = metadata;

	memset(abc->reserved1, 0, sizeof(abc->reserved1));
	abc->crc32_le = ab_control_compute_crc(abc);

	return 0;
}


int ab_control_create_from_buffer(struct bootloader_message_ab *buffer,
                       struct bootloader_control **abc)
{
	uint64_t offset;

	if (!buffer || !abc) {
		printf("ANDROID: Invalid arguments\n");
		return -EINVAL;
	}

	offset = offsetof(struct bootloader_message_ab, slot_suffix);
	*abc = (void *)buffer + offset;

	return 0;
}


int ab_control_store_into_buffer(struct bootloader_message_ab *buffer,
                        struct bootloader_control *abc)
{
	//uint64_t offset;

	if (!buffer || !abc) {
		printf("ANDROID: Invalid arguments\n");
		return -EINVAL;
	}

	//offset = offsetof(struct bootloader_message_ab, slot_suffix);
	//memcpy((void *)buffer + offset, abc, sizeof(struct bootloader_control));

	return 0;
}

/**
 * Compare two slots.
 *
 * The function determines slot which is should we boot from among the two.
 *
 * @param[in] a The first bootable slot metadata
 * @param[in] b The second bootable slot metadata
 * Return: Negative if the slot "a" is better, positive of the slot "b" is
 *         better or 0 if they are equally good.
 */
static int ab_compare_slots(const struct slot_metadata *a,
                            const struct slot_metadata *b)
{
	/* Higher priority is better */
	if (a->priority != b->priority)
		return b->priority - a->priority;

	/* Higher successful_boot value is better, in case of same priority */
	if (a->successful_boot != b->successful_boot)
		return b->successful_boot - a->successful_boot;

	/* Higher tries_remaining is better to ensure round-robin */
	if (a->tries_remaining != b->tries_remaining)
		return b->tries_remaining - a->tries_remaining;

	return 0;
}

static int ab_select(struct bootloader_control *abc, int *slotp)
{
	u32 crc32_le;
	int slot, i, ret;
	boolean store_needed = FALSE;
	char slot_suffix[4];

	crc32_le = ab_control_compute_crc(abc);
	if (abc->crc32_le != crc32_le) {
		debug("Invalid CRC-32 (expected %08x, found %08x),", crc32_le, abc->crc32_le);
		printf("re-initializing A/B metadata.\n");

		ret = ab_control_default(abc);
		if (ret < 0) {
			return -ENODATA;
		}
		store_needed = TRUE;
	}

	if (abc->magic != BOOT_CTRL_MAGIC) {
		printf("Unknown A/B metadata: %.8x\n", abc->magic);
		return -ENODATA;
	}

	if (abc->version > BOOT_CTRL_VERSION) {
		printf("Unsupported A/B metadata version: %.8x\n", abc->version);
		return -ENODATA;
	}

	/*
	 * At this point a valid boot control metadata is stored in abc,
	 * followed by other reserved data in the same block. We select a with
	 * the higher priority slot that
	 *  - is not marked as corrupted and
	 *  - either has tries_remaining > 0 or successful_boot is true.
	 * If the selected slot has a false successful_boot, we also decrement
	 * the tries_remaining until it eventually becomes unbootable because
	 * tries_remaining reaches 0. This mechanism produces a bootloader
	 * induced rollback, typically right after a failed update.
	 */

	/* Safety check: limit the number of slots. */
	if (abc->nb_slot > ARRAY_SIZE(abc->slot_info)) {
		abc->nb_slot = ARRAY_SIZE(abc->slot_info);
		store_needed = TRUE;
	}

	slot = -1;
	for (i = 0; i < abc->nb_slot; ++i) {
		if (abc->slot_info[i].verity_corrupted ||
		    !abc->slot_info[i].tries_remaining) {
			printf("unbootable slot %d tries: %d, ", i, abc->slot_info[i].tries_remaining);
			printf("corrupt: %d\n", abc->slot_info[i].verity_corrupted);
			continue;
		}
		debug("bootable slot %d pri: %d, tries: %d, ", i, abc->slot_info[i].priority, abc->slot_info[i].tries_remaining);
		debug("corrupt: %d, successful: %d\n", abc->slot_info[i].verity_corrupted, abc->slot_info[i].successful_boot);

		if (slot < 0 ||
		    ab_compare_slots(&abc->slot_info[i], &abc->slot_info[slot]) < 0) {
			slot = i;
		}
	}

	if (slot >= 0 && !abc->slot_info[slot].successful_boot) {
		debug("Attempting slot %d, tries remaining %d\n", slot, abc->slot_info[slot].tries_remaining);
		abc->slot_info[slot].tries_remaining--;
		store_needed = TRUE;
	}

	if (slot >= 0) {
		/*
		 * Legacy user-space requires this field to be set in the BCB.
		 * Newer releases load this slot suffix from the command line
		 * or the device tree.
		 */
		memset(slot_suffix, 0, sizeof(slot_suffix));
		slot_suffix[0] = BOOT_SLOT_NAME(slot);
		if (ax_memcmp(abc->slot_suffix, slot_suffix,
			   sizeof(slot_suffix))) {
			memcpy(abc->slot_suffix, slot_suffix,
			       sizeof(slot_suffix));
			store_needed = TRUE;
		}
	}

	*slotp = slot;

	return store_needed ? 1: 0;
}

int ab_select_slot_from_buffer(void)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;

	int slot = 0, ret = 0;
	boolean store_needed = FALSE;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	ret = ab_select(abc, &slot);
	if (ret < 0) {
		printf("Unable to select slot\n");
		return ret;
	}
	store_needed = !!ret;

	if (store_needed) {
		abc->crc32_le = ab_control_compute_crc(abc);
		ab_control_store_into_buffer(buffer, abc);
		ret = bootloader_message_ab_store(buffer);
		if (ret < 0) {
			printf("Failed to store AB-specific bootloader message from buffer.\n");
			return ret;
		}
	}

	debug("%s: selected slot = %d\n", __func__, slot);
	if (slot < 0)
		return -EINVAL;

	return slot;
}

int ab_control_is_equal(void)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	int ret = 0;
	boolean equality = FALSE;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	equality = (ax_memcmp(&abc->slot_info[0], &abc->slot_info[1],
	       sizeof(struct slot_metadata)) == 0);

	return equality ? 1 : 0;
}

int ab_control_mark_unbootable(int slot)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	slotp = &abc->slot_info[slot];
	slotp->successful_boot = 0;
	slotp->priority = 0;
	slotp->tries_remaining = 0;

	abc->crc32_le = ab_control_compute_crc(abc);
	ab_control_store_into_buffer(buffer, abc);
	ret = bootloader_message_ab_store(buffer);
	if (ret < 0) {
		printf("%s: Failed to store AB-specific bootloader message from buffer.\n", __func__);
		return ret;
	}

	return 0;
}

int ab_control_get_remaining_tries(int slot)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	slotp = &abc->slot_info[slot];
	return slotp->tries_remaining;
}

int ab_control_decrease_remaining_tries(int slot)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	slotp = &abc->slot_info[slot];
	if (slotp->tries_remaining > 0)
		slotp->tries_remaining--;

	abc->crc32_le = ab_control_compute_crc(abc);
	ab_control_store_into_buffer(buffer, abc);
	ret = bootloader_message_ab_store(buffer);
	if (ret < 0) {
		printf("%s: Failed to store AB-specific bootloader message from buffer.\n", __func__);
		return ret;
	}

	return 0;
}

int ab_control_is_successful(int slot)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	struct slot_metadata *slotp = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	slotp = &abc->slot_info[slot];

	return slotp->successful_boot ? 1 : 0;
}

int ab_control_is_first_try(void)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	debug("%s: reserved1[0] = %d\n", __func__, abc->reserved1[0]);

	return abc->reserved1[0] == 0 ? 1 : 0;
}

int ab_control_set_first_try(boolean okay)
{
	struct bootloader_message_ab *buffer = NULL;
	struct bootloader_control *abc = NULL;
	int ret = 0;

	ret = bootloader_message_ab_load(&buffer);
	if (ret < 0) {
		printf("%s: Could not load AB-specific bootloader message.\n", __func__);
		return ret;
	}

	ret = ab_control_create_from_buffer(buffer, &abc);
	if (ret < 0) {
		return ret;
	}

	abc->reserved1[0] = okay ? 0 : 1;

	abc->crc32_le = ab_control_compute_crc(abc);
	ab_control_store_into_buffer(buffer, abc);
	ret |= bootloader_message_ab_store(buffer);
	ret |= bootloader_message_ab_store(buffer);
	if (ret < 0) {
		printf("%s: Failed to store AB-specific bootloader message from buffer.\n", __func__);
		return ret;
	}

	return 0;
}