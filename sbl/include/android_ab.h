/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (C) 2017 The Android Open Source Project
 */

#ifndef __ANDROID_AB_H
#define __ANDROID_AB_H

/*
 * Identifiers for the AB slot marking.
 */
enum ab_slot_mark {
	AB_MARK_SUCCESSFUL,
	AB_MARK_UNBOOTABLE,
	AB_MARK_ACTIVE
};

/* Android standard boot slot names are 'a', 'b', 'c', ... */
#define BOOT_SLOT_NAME(slot_num) ('a' + (slot_num))
/* printing boot slot names are 'A', 'B', 'C', ... */
#define SLOT_NAME(slot_num) ('A' + (slot_num))

/* Number of slots */
#define NUM_SLOTS 2

#include "android_bootloader_message.h"

int ab_control_create_from_buffer(struct bootloader_message_ab *buffer,
				     struct bootloader_control **abc);
int ab_control_store_into_buffer(struct bootloader_message_ab *buffer,
				      struct bootloader_control *abc);

/**
 * Select the slot where to boot from using a buffer.
 *
 * This function is similar to ab_select_slot(), but it loads the A/B metadata
 * from storage into a temporary buffer and operates on that. It selects which
 * slot should be used to boot from and registers the boot attempt. This is
 * used by the new A/B update model where one slot is updated in the
 * background while running from the other slot. If the selected slot did not
 * successfully boot in the past, a boot attempt is registered before returning
 * from this function so it isn't selected indefinitely.
 *
 * The A/B metadata is loaded from and stored back to the default bootloader
 * message partition.
 *
 * @return The slot number (>= 0) on success, or a negative value on error.
 */
int ab_select_slot_from_buffer(void);

/**
 * Compare two slots metadata and check if they are equal.
 */
int ab_control_is_equal(void);

/**
 * Mark a slot unbootable
 */
int ab_control_mark_unbootable(int slot);

/**
 * Decrease the remaining tries for a slot
 */
int ab_control_decrease_remaining_tries(int slot);

/**
 * Get the remaining tries for a slot
 */
int ab_control_get_remaining_tries(int slot);

/**
 * Check if the slot is successful
 */
int ab_control_is_successful(int slot);

/*
 * Check whether this is the first attempt to switch slot
 */
int ab_control_is_first_try(void);
int ab_control_set_first_try(boolean okay);

#endif /* __ANDROID_AB_H */
