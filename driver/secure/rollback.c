/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "cmn.h"
#include "hsm_drv.h"
#include "secure.h"
#include "efuse_drv.h"
#include "printf.h"
#include "rollback.h"
#include "remap.h"

#define IMAGE_NAME_SIZE                    12
#define ROLLBACK_SBL_EFUSE_ID             6
#define ROLLBACK_RTOS_EFUSE_ID            7

struct rollback_header {
	uint32_t magic;
	uint32_t size;
	uint32_t res[2];
};

#define ROLLBACK_HEADER_MAGIC			0x4B434142

struct rollback_version {
    char image_name[IMAGE_NAME_SIZE];
    u32 version;
};

static int aes_rollback_decrypt(u8 *src, u32 size, u8 *dst)
{
    u32 key_id = 0;
    int ret;

    ret = cipher_aes_key_derive((u8 *)aes_ecb_derive_associated_data, sizeof(aes_ecb_derive_associated_data), &key_id);
    if (ret != 0) {
        printf("cipher_aes_key_derive fail\n");
        return ret;
    }
    ret = cipher_aes_assetkey_decrypt(key_id, remap_virt_to_phy_boot((u32)src), remap_virt_to_phy_boot((u32)dst), size);
    if (ret != 0) {
        asset_delete(key_id);
        printf("cipher_aes_assetkey_decrypt fail\n");
        return ret;
    }
    asset_delete(key_id);

    return 0;
}

static int hmac_rollback_verify(u8 *src, u32 size, u8 *mac, u32 mac_sz)
{
    u8 digest[ROLLBACK_MAC_SIZE];
    u32 key_id = 0;
    int ret;

    ret = cipher_hmac_key_derive((u8 *)hmac_derive_associated_data, sizeof(hmac_derive_associated_data), &key_id);
    if (ret != 0) {
        printf("cipher_hmac_key_derive fail\n");
        return ret;
    }
    ret = cipher_hmac_assetkey_sha256(key_id, remap_virt_to_phy_boot((u32)src), (char *)digest, size);
    if (ret != 0) {
        asset_delete(key_id);
        printf("cipher_hmac_assetkey_sha256 fail\n");
        return ret;
    }
    if (ax_memcmp(digest, mac, mac_sz) != 0) {
        asset_delete(key_id);
        return -1;
    }
    asset_delete(key_id);

    return 0;
}

int rollback_upgrade_version_get(u8 *buf, u32 len, const char *name, u32 *version)
{
    struct rollback_header *header;
    u8 *tmp = NULL;
    u8 *mac = NULL;
    struct rollback_version *version_ptr = NULL;
    u8 version_data[ROLLBACK_BUF_MAX_SIZE];
    u32 version_n;
    int ret;
    int i;

    if (NULL == buf || NULL == name)
        return -1;

    ret = secure_init();
    if (ret) {
        printf("secure_init fail\n");
        return ret;
    }
    memcpy(version_data, buf, len);
    tmp = version_data + len - sizeof(struct rollback_header);
    header = (struct rollback_header *)tmp;
    if (header->magic != ROLLBACK_HEADER_MAGIC
        || header->size > (ROLLBACK_BUF_MAX_SIZE - sizeof(struct rollback_header))
        || header->size <= ROLLBACK_MAC_SIZE) {
        ret = -1;
        printf("input buf not right\n");
        goto exit;
    }
    mac = version_data + len - sizeof(struct rollback_header) - header->size;
    tmp = mac + ROLLBACK_MAC_SIZE;
    version_ptr = (struct rollback_version *)tmp;
    ret = aes_rollback_decrypt((u8 *)version_ptr, header->size - ROLLBACK_MAC_SIZE, (u8 *)version_ptr);
    if (ret) {
        printf("%s, aes rollback decrypt failed\n", __func__);
        goto exit;
    }
    ret = hmac_rollback_verify((u8 *)version_ptr, header->size - ROLLBACK_MAC_SIZE + sizeof(struct rollback_header), mac, ROLLBACK_MAC_SIZE);
    if (ret) {
        printf("%s, mac verify failed\n", __func__);
        goto exit;
    }
    version_n = (header->size - ROLLBACK_MAC_SIZE) / sizeof(struct rollback_version);
    for (i = 0; i < version_n; i++) {
        if (!strcmp(version_ptr[i].image_name, name)) {
            *version = version_ptr[i].version;
            break;
        }
    }
    if (i == version_n) {
        printf("Not find %s version", name);
        ret = -1;
        goto exit;
    }
    ret = 0;
exit:
    return ret;
}

int is_rollback_upgrade_version_enable(void)
{
    int val;

    val = readl(BOND_OPT1);
    if (val & ROLLBACK_BOND_EN) {
        return 1;
    }
    return 0;
}

int rollback_base_version_get(const char *name, uint32_t *version)
{
    int efuse_id;

    if (!strcmp(name, "sbl")) {
        efuse_id = ROLLBACK_SBL_EFUSE_ID;
    } else if (!strcmp(name, "rtos")) {
        efuse_id = ROLLBACK_RTOS_EFUSE_ID;
    } else {
        return -1;
    }

    return efuse_read(efuse_id, (int *)version);
}
