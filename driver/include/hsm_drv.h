/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __HSM_DRV_H_
#define __HSM_DRV_H_

typedef int bool;
#define true 1
#define false 0

typedef enum {
    HSM_SUCCESS = 0,
    HSM_PARAM_FAIL = -1,
    HSM_HW_FAIL = -2,
    HSM_TIMEOUT_FAIL = -3,
    HSM_LINK_FAIL = -4,
    HSM_WRITE_FAIL = -5,
    HSM_FW_LOAD_FAIL = -6,
    HSM_LOCKOUT_FAIL = -7,
    HSM_HASH_COMPUTE_FAIL = -8,
    HSM_RSA_VERIFY_FAIL = -9,
    HSM_ROM_FAIL = -10,
    HSM_FIRMWARE_ACCEPTED_FAIL = -11,
    HSM_AES_CRYPT_FAIL = -12,
    HSM_AES_WRAP_FAIL = -13,
    HSM_KEY_IMPORT_FAIL = -14,
    HSM_HMAC_COMPUTE_FAIL = -15,
    HSM_KEY_DERIVE_FAIL = -16,
    HSM_UNLINK_FAIL = -17,
} HSM_STAUS_T;

typedef struct {
	unsigned int *command_token;
	unsigned int token_len;
} HsmToken_Command_t;

typedef struct {
	unsigned int *result_token;
	unsigned int token_len;
} HsmToken_Result_t;

#define HASH_OUTPUT_TOKEN_W_SIZE          18
#define ASSET_CREATE_OUTPUT_TOKEN_W_SIZE  2
#define ASSET_LOAD_OUTPUT_TOKEN_W_SIZE    2
#define ENCRYPTION_OUTPU_TOKEN_W_SIZE     10
#define AES_WRAP_OUTPUT_TOKEN_W_SIZE      2
#define PUBLIC_KEY_OUTPUT_TOKEN_W_SIZE    2
#define ASSET_DELETE_OUTPUT_TOKEN_W_SIZE  2
#define HMAC_OUTPUT_TOKEN_W_SIZE          18

int hsm_init(void);
int hsm_deinit(void);

int aes_wrapkey_decrypt(int *key, int *wrap_key, u64 src_addr, u64 dst_addr, int size);
int hsm_sha256_init(const char *data, char *output, int size);
int hsm_sha256_update(const char *data, char *output, int size, int *digest);
int hsm_sha256_final(const char *data, char *output, int size, int *digest, int all_size);
int hsm_sha256(const u64 data, char *output, int size);
int hsm_rsa_verify(u64 key, u64 signature, int *hash, int key_bits);
void asset_delete(unsigned int asset_id);
int derive_key_import(unsigned char *key, int key_sz, unsigned int *asset_id);
int aes_assetkey_crypto(u32 as_id, u64 src_addr, u64 dst_addr, int size, bool encrypt);
int hmac_assetkey_sha256(u32 as_id, u64 data_addr, char *output, int size);
int aes_key_derive(u32 kdk_id, u32 key_sz, u32 *aad_p, u16 aad_sz, u32 *key_id);
int hmac_key_derive(u32 kdk_id, u32 key_sz, u32 *aad_p, u16 aad_sz, u32 *key_id);
#endif