/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 * Android AB-specific Bootloader Message Management
 *
 **************************************************************************************************/

#include "printf.h"
#include "boot.h"
#include "android_bootloader_message.h"


typedef struct bootloader_message_ab bl_msg_ab_t;

static void *get_android_ab_load_ram1(void)
{
	return (void *)ANDROID_AB_RAM1_BASE;
}
static void *get_android_ab_load_ram2(void)
{
	return (void *)ANDROID_AB_RAM2_BASE;
}

const char *bootloader_message_ab_get_blk_dev_part(int copy)
{
#ifdef CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT
	if (copy)
		return (const char *)CONFIG_BOOTLOADER_MESSAGE_AB_DEV_PART_REDUND;
#endif

	return (const char *)CONFIG_BOOTLOADER_MESSAGE_AB_DEV_PART;
}

#if defined(CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT)
/* Value for AB-specific bootloader message validity */
enum bootloader_message_ab_valid {
	BOOTLOADER_MESSAGE_AB_INVALID,	/* No valid AB-specific bootloader message */
	BOOTLOADER_MESSAGE_AB_VALID,	/* First or only AB-specific bootloader message is valid */
	BOOTLOADER_MESSAGE_AB_REDUND,	/* Redundant AB-specific bootloader message is valid */
};

static unsigned long bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_INVALID;
static uint8_t bootloader_message_ab_flags = 0;

static int check_redund(const char *buf1, int buf1_read_fail,
		     const char *buf2, int buf2_read_fail)
{
	int crc1_ok = 0, crc2_ok = 0;
	uint32_t crc1, crc2;
	bl_msg_ab_t *tmp1, *tmp2;

	tmp1 = (bl_msg_ab_t *)buf1;
	tmp2 = (bl_msg_ab_t *)buf2;

	if (buf1_read_fail && buf2_read_fail) {
		printf("*** Error - No Valid AB-specific Bootloader Message Area found\n");
		return -EIO;
	} else if (buf1_read_fail || buf2_read_fail) {
		printf("*** Warning - some problems detected ");
		printf("reading AB-specific bootloader message; recovered successfully\n");
	}

	if (!buf1_read_fail) {
		crc1 = tmp1->crc32_le;
		debug("%s: CRC1 = 0x%08x\n", __func__, crc1);

		tmp1->crc32_le = 0; /* clear CRC for calculation */
		crc1_ok = crc32(0, (void *)tmp1,
		            offsetof(bl_msg_ab_t, crc32_le)) == crc1;
	}

	if (!buf2_read_fail) {
		crc2 = tmp2->crc32_le;
		debug("%s: CRC2 = 0x%08x\n", __func__, crc2);

		tmp2->crc32_le = 0; /* clear CRC for calculation */
		crc2_ok = crc32(0, (void *)tmp2,
		            offsetof(bl_msg_ab_t, crc32_le)) == crc2;
	}

	if (crc1_ok && !crc2_ok) {
		bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_VALID;
	} else if (!crc1_ok && crc2_ok) {
		bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_REDUND;
	} else {
		/* both ok or not okay - check serial */
		if (tmp1->flags == 255 && tmp2->flags == 0)
			bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_REDUND;
		else if (tmp2->flags == 255 && tmp1->flags == 0)
			bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_VALID;
		else if (tmp1->flags > tmp2->flags)
			bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_VALID;
		else if (tmp2->flags > tmp1->flags)
			bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_REDUND;
		else /* flags are equal - almost impossible */
			bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_VALID;
	}

	return 0;
}

static bl_msg_ab_t *load_redund(const char *buf1, int buf1_read_fail,
                         const char *buf2, int buf2_read_fail)
{
	bl_msg_ab_t *ep;
	int ret;

	ret = check_redund(buf1, buf1_read_fail, buf2, buf2_read_fail);
	if (ret < 0) {
		return NULL;
	}

	if (bootloader_message_ab_valid == BOOTLOADER_MESSAGE_AB_VALID)
		ep = (bl_msg_ab_t *)buf1;
	else
		ep = (bl_msg_ab_t *)buf2;

	bootloader_message_ab_flags = ep->flags;

	return ep;
}
#endif /* CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT */


static inline int
read_bootloader_control(const char *part_str, void *buffer, unsigned long size)
{
	int ret = 0;
	struct part_dev_info part_dev_info = {0};
	enum boot_medium medium;

	ret = find_dev_info_by_part_name((char *)part_str, &part_dev_info);
	if(ret < 0) {
		printf("find dev info by part_name %s failed, ret %d\n", part_str, ret);
		return -EIO;
	}
	medium = part_dev_info.on_second_flash? BOOT_MEDIUM_SECONDARY: BOOT_MEDIUM_PRIMARY;
	ret = part_read(part_dev_info.flash_type, (u8*)part_str, (u8*)buffer, 0, size, medium);

	return (ret < 0) ? -EIO : 0;
}


#if defined(CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT)
int bootloader_message_ab_load(struct bootloader_message_ab **buffer)
{
	bl_msg_ab_t *tmp1 = (bl_msg_ab_t *)get_android_ab_load_ram1();
	bl_msg_ab_t *tmp2 = (bl_msg_ab_t *)get_android_ab_load_ram2();
	bl_msg_ab_t *ep = NULL;
	const char *dev_part_str = NULL;
	int copy= 0;
	int read1_fail = 0, read2_fail = 0;

	if (NULL == buffer) {
		printf("bootloader_message_ab_load  Invalid buffer pointer\n");
		return -EINVAL;
	}

	dev_part_str = bootloader_message_ab_get_blk_dev_part(copy);
	debug("Loading AB-specific bootloader message from '%s'\n", dev_part_str);
	read1_fail = read_bootloader_control(dev_part_str, tmp1, sizeof(bl_msg_ab_t));

	copy = 1; /* load redundant copy */
	dev_part_str = bootloader_message_ab_get_blk_dev_part(copy);
	debug("Loading redundant AB-specific bootloader message from '%s'\n", dev_part_str);
	read2_fail = read_bootloader_control(dev_part_str, tmp2, sizeof(bl_msg_ab_t));

	ep = load_redund((char *)tmp1, read1_fail, (char *)tmp2, read2_fail);
	if (NULL == ep) {
		printf("Could not load redundant AB-specific bootloader message from '%s'\n", dev_part_str);
		return -ENODEV;
	}

	*buffer = ep;
	return 0;
}
#else
int bootloader_message_ab_load(struct bootloader_message_ab **buffer)
{
	bl_msg_ab_t *tmp = get_android_ab_load_ram1(); 
	const char *dev_part_str = NULL;
	int ret, copy= 0;

	if (NULL == buffer) {
		printf("bootloader_message_ab_load  Invalid buffer pointer\n");
		return -EINVAL;
	}

	dev_part_str = bootloader_message_ab_get_blk_dev_part(copy);
	debug("Loading AB-specific bootloader message from '%s'\n", dev_part_str);
	ret = read_bootloader_control(dev_part_str, tmp, sizeof(bl_msg_ab_t));
	if (ret < 0) {
		printf("Could not read AB-specific bootloader message from '%s'\n", dev_part_str);
		return ret;
	}

	*buffer = tmp;
	return 0;
}
#endif /* CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT */


static inline int
write_bootloader_control(const char *part_str, void *buffer, unsigned long size)
{
	int ret = 0;
	struct part_dev_info part_dev_info = {0};
	enum boot_medium medium; 
	ret = find_dev_info_by_part_name((char *)part_str, &part_dev_info);
	if(ret < 0) {
		printf("find dev info by part_name %s failed, ret %d\n", part_str, ret);
		return -EIO;
	}

	/* Limit: "misc/misc_bak" part must reserve get_erase_size  only for android AB manage  on nor_nand/only_nand scene*/

	medium = part_dev_info.on_second_flash? BOOT_MEDIUM_SECONDARY: BOOT_MEDIUM_PRIMARY;
	ret = part_write(part_dev_info.flash_type, (u8*)part_str, (u8*)buffer, 0, size, medium);

	return (ret < 0) ? -EIO : 0;
}


int bootloader_message_ab_store(struct bootloader_message_ab *buffer)
{
	const char *dev_part_str = NULL;
	bl_msg_ab_t *ab_msg_new = NULL;
	int ret = 0, copy = 0;

	ab_msg_new = buffer;
#ifdef CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT
	ab_msg_new->crc32_le = 0;
	ab_msg_new->flags = ++bootloader_message_ab_flags; /* increase the serial */
	ab_msg_new->crc32_le = crc32(0, (void *)ab_msg_new, offsetof(bl_msg_ab_t, crc32_le));
	if (bootloader_message_ab_valid == BOOTLOADER_MESSAGE_AB_VALID)
		copy = 1;
#endif

	dev_part_str = bootloader_message_ab_get_blk_dev_part(copy);
	debug("Storing bootloader metadata into '%s'\n", dev_part_str);

	ret = write_bootloader_control(dev_part_str, ab_msg_new, sizeof(bl_msg_ab_t));
	if (ret) {
		printf("Could not write AB-specific bootloader message into '%s' (ret = %d)\n", dev_part_str, ret);
		return ret;
	}

#ifdef CONFIG_BOOTLOADER_MESSAGE_AB_REDUNDANT
	if (bootloader_message_ab_valid == BOOTLOADER_MESSAGE_AB_REDUND)
		bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_VALID;
	else
		bootloader_message_ab_valid = BOOTLOADER_MESSAGE_AB_REDUND;
#endif

	return 0;
}