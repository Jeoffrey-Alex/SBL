#include "cmn.h"
#include "hsm_drv.h"
#include "efuse_drv.h"
#include "chip_reg.h"
#include "secure.h"
#include "printf.h"

#define SECURE_BOOT_EN (1 << 0)
#define CRYPTO_FW_EN   (1 << 1)
#define APKH_EN        (1 << 14)
#define PKH1_EN        (1 << 2)
#define BONDOPT_RTK_EN (1 << 15)

#define RTK_KEY_SIZE                       32
#define RTK_DERIVE_AES_KEY_SIZE            32
#define RTK_DERIVE_HMAC_KEY_SIZE           32

static int efuse_hash_val[HASH_BLK_NUM];
static int hw_key_hash[HASH_BLK_NUM];
int hash_digest[8];

const u8 aes_ecb_derive_associated_data[DERIVE_ASSOCIATED_DATA_SIZE] = {
    0x9c, 0xee, 0x8a, 0xc3, 0xec, 0xc5, 0x02, 0xdc, 0x5a, 0xb8, 0x82, 0x4e, 0xdc, 0x64, 0x1f, 0x9e,
    0x8f, 0xf8, 0x77, 0x94, 0xdf, 0xe9, 0x6a, 0x6d, 0xbc, 0x57, 0x52, 0x96, 0x00, 0x91, 0x2d, 0x20,
    0x68, 0x88, 0xf8, 0xa6, 0xe8, 0x47, 0x89, 0x64, 0xbf, 0x3b, 0x7f, 0x2a, 0xf2, 0xe1, 0x6f, 0xec,
    0xcb, 0xfd, 0x9f, 0x5b, 0x06, 0x4e, 0xa9, 0x0b, 0x93, 0xa8, 0x21, 0x36, 0x85, 0x30, 0xb5, 0xa4,
    0xdc, 0xd5, 0xb5, 0x2f, 0x64, 0x80, 0x82, 0x91, 0x04, 0x3b, 0xf7, 0x1f, 0xd6, 0xde, 0x70, 0x37,
};

const u8 hmac_derive_associated_data[DERIVE_ASSOCIATED_DATA_SIZE] = {
    0x54, 0xc7, 0x09, 0x1e, 0x0d, 0x73, 0xc2, 0xc4, 0xae, 0xff, 0xb8, 0x6c, 0x6a, 0x34, 0x1d, 0x62,
    0xf4, 0x94, 0xf6, 0x49, 0x80, 0x79, 0xbe, 0xf3, 0x87, 0x53, 0xe2, 0xeb, 0xc3, 0x1c, 0x93, 0x21,
    0x2b, 0xd1, 0xd2, 0xba, 0x96, 0xd2, 0xca, 0x5f, 0xc1, 0x74, 0x10, 0x84, 0x41, 0xf6, 0x02, 0xbd,
    0xce, 0xbe, 0x2c, 0xe1, 0xf4, 0xab, 0x5e, 0x55, 0xc0, 0x49, 0x58, 0x99, 0x51, 0xce, 0x85, 0x9c,
    0x16, 0x27, 0x3d, 0xbc, 0xf0, 0x30, 0x80, 0x67, 0xa9, 0xed, 0xb1, 0x71, 0x5d, 0x78, 0x7a, 0x33
};

static int is_APKH_enable()
{
    int val;

    val = readl(BOND_OPT0);
    if (val & APKH_EN) {
        return 1;
    }
    return 0;
}

static int is_PKH1_enable()
{
    int val;

    val = readl(BOND_OPT1);
    if (val & PKH1_EN) {
        return 1;
    }
    return 0;
}

int is_secure_enable()
{
    int val;

    val = readl(BOND_OPT1);
    if (val & SECURE_BOOT_EN) {
        return 1;
    }
    return 0;
}

int is_cipher_enable()
{
    int val;

    val = readl(BOND_OPT1);
    if (val & CRYPTO_FW_EN) {
        return 1;
    }
    return 0;
}

SECURE_STAUS_T public_key_verify(u64 key_addr, int size)
{
    int ret;
    int i;
    int pkh_blk_start = PKH0_BLK_START;

    ret = efuse_init();
    if (ret != 0) {
        return SECURE_EFUSE_INIT_FAIL;
    }
    if (is_APKH_enable()) {
        pkh_blk_start = APKH_BLK_START;
    } else if (is_PKH1_enable()) {
        pkh_blk_start = PKH1_BLK_START;
    } else {
        pkh_blk_start = PKH0_BLK_START;
    }
    for (i = 0; i < HASH_BLK_NUM; i++) {
        ret = efuse_read(pkh_blk_start + i, &efuse_hash_val[i]);
        if (ret != SECURE_SUCCESS) {
            return SECURE_EFUSE_READ_FAIL;
        }
    }
    ret = hsm_sha256((u64)key_addr, (char *)hw_key_hash, size);
    if (ret != 0) {
        return SECURE_HASH_COMPUTE_FAIL;
    }
    if (is_secure_enable()) {
        for (i = 0; i < HASH_BLK_NUM; i++) {
            if (hw_key_hash[i] != efuse_hash_val[i]) {
                return SECURE_PUBLIC_KEY_CHECK_FAIL;
            }
        }
    }

    return SECURE_SUCCESS;
}

int *get_aes_wrapkey(void)
{
    return (int *)efuse_blk_addr(FEK_BLK_START);
}

int *get_rootkey(void)
{
    return (int *)efuse_blk_addr(RTK_BLK_START);
}


SECURE_STAUS_T secure_init(void)
{
    int ret;
    ret = hsm_init();
    if (ret != 0) {
        return SECURE_HSM_INIT_FAIL;
    }
    return SECURE_SUCCESS;
}

int secure_deinit(void)
{
    return hsm_deinit();
}

int cipher_aes_ecb_wrapkey_decrypto(int *key, int *wrap_key, u64 src_addr, u64 dst_addr, int size)
{
	return aes_wrapkey_decrypt(key, wrap_key, src_addr, dst_addr, size);
}

int cipher_sha256(const u64 data, char *output, int size)
{
	return hsm_sha256(data, output, size);
}

int cipher_rsa_verify(u64 public_key, u64 signature, int *hash, int key_bits)
{
	return hsm_rsa_verify(public_key, signature, hash, key_bits);
}

int cipher_aes_key_derive(u8 *aad_p, u16 aad_sz, u32 *key_id)
{
    int ret;
    unsigned char *kdk = NULL;
    unsigned int kdk_id = 0;

    kdk = (unsigned char *)get_rootkey();
    ret = derive_key_import(kdk, RTK_KEY_SIZE, &kdk_id);
    if (ret) {
        printf("derive_key_import fail\n");
        return ret;
    }
    ret = aes_key_derive(kdk_id, RTK_DERIVE_AES_KEY_SIZE, (u32 *)aad_p, aad_sz, key_id);
    if (ret) {
        asset_delete(kdk_id);
        printf("aes_key_derive fail\n");
        return ret;
    }
    asset_delete(kdk_id);

    return 0;
}

int cipher_hmac_key_derive(u8 *aad_p, u16 aad_sz, u32 *key_id)
{
    int ret;
    unsigned char *kdk = NULL;
    unsigned int kdk_id = 0;

    kdk = (unsigned char *)get_rootkey();
    ret = derive_key_import(kdk, RTK_KEY_SIZE, &kdk_id);
    if (ret) {
        printf("derive_key_import fail\n");
        return ret;
    }
    ret = hmac_key_derive(kdk_id, RTK_DERIVE_AES_KEY_SIZE, (u32 *)aad_p, aad_sz, key_id);
    if (ret) {
        asset_delete(kdk_id);
        printf("hmac_key_derive fail\n");
        return ret;
    }
    asset_delete(kdk_id);

    return 0;
}

int cipher_aes_assetkey_encrypt(u32 as_id, u64 src_addr, u64 dst_addr, int size)
{
    return aes_assetkey_crypto(as_id, src_addr, dst_addr, size, true);
}

int cipher_aes_assetkey_decrypt(u32 as_id, u64 src_addr, u64 dst_addr, int size)
{
    return aes_assetkey_crypto(as_id, src_addr, dst_addr, size, false);
}

int cipher_hmac_assetkey_sha256(u32 as_id, u64 data_addr, char *output, int size)
{
    return hmac_assetkey_sha256(as_id, data_addr, output, size);
}
