
#include "printf.h"
#include "wdt.h"
#include "boot.h"
#include "board.h"
#include "android_ab.h"
#include "android_ab_manage.h"


int safety_abc_setup(int mark_type, int slot)
{
	uint32_t val = 0;

	if ((slot < 0) || (slot > 1)) {
		printf("Invalid slot: %d\n", (slot));
		return -EINVAL;
	}

	val = readl(SW_DATA0);

	switch (mark_type) {
	case AB_MARK_SUCCESSFUL:
		val &= ~(uint32_t)BIT(1);
		break;
	case AB_MARK_UNBOOTABLE:
		val &= ~(uint32_t)BIT(0);
		val |= (uint32_t)slot;
		val |= (uint32_t)BIT(1);
		val &= (~0xCU);  /* clear boot err times */
		break;
	case AB_MARK_ACTIVE:
		val &= ~(uint32_t)BIT(0);
		val |= (uint32_t)slot;
		val &= ~(uint32_t)BIT(1);
		val &= (~0xCU);  /* clear boot err times */
		break;
	default:
		/* All cases have been handled, no action required. */
		break;
	}

	writel(val, SW_DATA0);
	return 0;
}



static void verify_bootslot(int rom_slot, int *storage_slot)
{
	int slot = -1, ret = 0;
	boolean equal_ab_slot = 0;
	int remaining_tries = 0;

	slot = ab_select_slot_from_buffer();
	if (slot < 0 || slot >= 2) {
		printf("Wrong slot (ret = %d)\n", slot);
		return;
	}

	ret = ab_control_is_equal();
	if (ret < 0) {
		printf("Unable to compare two slots (A & B)\n");
		return;
	}
	equal_ab_slot = (ret != 0);

	*storage_slot = slot;
	if ((uint32_t)slot != rom_slot) {
		printf("\nMisaligned slot choice between Main and Safety (expected '%d', found '%d')\n", (slot), (rom_slot));

		if (equal_ab_slot) {
			safety_abc_setup((int)AB_MARK_ACTIVE, (int)rom_slot);
			printf("Do not switch Safety abc. Rebooting...\n");
		} else {
			if (rom_slot == 0 && ab_control_is_first_try() == 1) {
				safety_abc_setup((int)AB_MARK_ACTIVE, slot);
				printf("Firstly try to switch safety abc from %d to %d. Rebooting...\n", (rom_slot), (slot));
				ab_control_set_first_try(FALSE);
				goto restart;
			}

			if (ab_control_is_successful(slot) == 1) {
				if(ab_control_is_successful(!slot) == 1) {
					ab_control_decrease_remaining_tries(slot);
				} else {
					if(get_boot_ab_manage_loop_cnt() >= CONFIG_AB_MANAGE_LOOP_LIMIT) {
						*storage_slot = -1;
						printf("Loop slot%d to limit %d, so stop boot and wait for troubleshooting\n", slot, get_boot_ab_manage_loop_cnt());
						return;
					}
					boot_ab_manage_loop_cnt_inc();
					printf("Loop slot %d, current cnt %d\n", slot, get_boot_ab_manage_loop_cnt());
				}
				remaining_tries = ab_control_get_remaining_tries(slot);
				printf("Remaining tries for Slot %d: %d\n", (slot), remaining_tries);
				if (remaining_tries == 0) {
					printf("Slot %d corrupted and marked as unbootable. Rebooting...\n", (slot));
					ab_control_mark_unbootable(slot);
					safety_abc_setup((int)AB_MARK_ACTIVE, (int)rom_slot);
				} else {
					printf("Decrement the remaining tries (%d --> %d) for Slot %d. Rebooting...\n", remaining_tries, remaining_tries - 1, (slot));
					safety_abc_setup((int)AB_MARK_ACTIVE, slot);
				}
			} else {
				remaining_tries = ab_control_get_remaining_tries(slot);
				if (remaining_tries == 0) {
					safety_abc_setup((int)AB_MARK_ACTIVE, (int)rom_slot);
					printf("Slot %d corrupted and marked as unbootable. Rebooting...\n", (slot));
					ab_control_mark_unbootable(slot);
				} else {
					safety_abc_setup((int)AB_MARK_ACTIVE, slot);
					printf("Forcefully switch safety abc from %d to %d. Rebooting...\n", (rom_slot), (slot));
				}
			}
		}

restart:
		mdelay(10);
		wdt_reboot(WWDT_BASE);
		while(1);
	}
}



int android_ab_manage(int rom_slot)
{
	int storage_slot = -1;

	verify_bootslot(rom_slot, &storage_slot);
	if (storage_slot >=0 && storage_slot < 2) {
		printf("Boot Slot%d\n", storage_slot);
	} else {
		printf("Boot Slot: Unknown\n");
		return BOOT_AB_MANAGE_FAIL;
	}

	return 0;
}