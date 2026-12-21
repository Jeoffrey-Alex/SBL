#ifndef _SECURE_H_
#define _SECURE_H_

#define HASH_BLK_NUM 8
#define RTK_BLK_START 15
#define APKH_BLK_START 23
#define FEK_BLK_START 65
#define PKH0_BLK_START 75
#define PKH1_BLK_START 83
#define BONDOPT0_BLK 14
#define BONDOPT1_BLK 64
// #define EFUSE_TEST

#define DERIVE_ASSOCIATED_DATA_SIZE 80

typedef enum {
	SECURE_SUCCESS = 0,
	SECURE_EFUSE_INIT_FAIL = -1,
	SECURE_EFUSE_READ_FAIL = -2,
	SECURE_HSM_INIT_FAIL = -3,
	SECURE_HASH_COMPUTE_FAIL = -4,
	SECURE_PUBLIC_KEY_CHECK_FAIL = -5,
	SECURE_RSA_COMPUTE_FAIL = -6,
	SECURE_IMG_VERIFY_FAIL = -7,
} SECURE_STAUS_T;

struct rsa2048_key {
	u32 key_n_header;
	u32 rsa_key_n[64];
	u32 key_e_header;
	u32 rsa_key_e;
	u32 reserved[32];
};
struct rsa3072_key {
	u32 key_n_header;
	u32 rsa_key_n[96];
	u32 key_e_header;
	u32 rsa_key_e;
};

extern int hash_digest[];
extern const u8 aes_ecb_derive_associated_data[DERIVE_ASSOCIATED_DATA_SIZE];
extern const u8 hmac_derive_associated_data[DERIVE_ASSOCIATED_DATA_SIZE];

int is_hsm_fw_ready();
int hsm_fw_load(u32 fw_addr, u32 size);
int *get_aes_wrapkey(void);
int *get_rootkey(void);
int is_secure_enable();
int is_cipher_enable();
SECURE_STAUS_T secure_init(void);
int secure_deinit(void);
SECURE_STAUS_T public_key_verify(u64 key_addr, int size);
int cipher_sha256(const u64 data, char *output, int size);
int cipher_rsa_verify(u64 public_key, u64 signature, int *hash, int key_bits);
int cipher_aes_ecb_wrapkey_decrypto(int *key, int *wrap_key, u64 src_addr, u64 dst_addr, int size);
int cipher_aes_key_derive(u8 *aad_p, u16 aad_sz, u32 *key_id);
int cipher_hmac_key_derive(u8 *aad_p, u16 aad_sz, u32 *key_id);
int cipher_aes_assetkey_encrypt(u32 as_id, u64 src_addr, u64 dst_addr, int size);
int cipher_aes_assetkey_decrypt(u32 as_id, u64 src_addr, u64 dst_addr, int size);
int cipher_hmac_assetkey_sha256(u32 as_id, u64 data_addr, char *output, int size);
#endif
