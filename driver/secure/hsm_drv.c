#include "cmn.h"
#include "hsm_drv.h"
#include "chip_reg.h"
#include "printf.h"

#define HSM_REG_BASE (0x680000)
#define HSM_MAILBOX_IN_BASE (HSM_REG_BASE)
#define HSM_MAILBOX_OUT_BASE                 0x0000
#define HSM_MAILBOX_SPACING_BYTES            0x0400  // Actual mailbox size independent
#define HSM_FIRMWARE_RAM_BASE                (0x4000 + HSM_REG_BASE)
#define HSM_MAILBOX_STAT (0x3F00 + HSM_REG_BASE)
#define HSM_MAILBOX_CTRL (0x3F00 + HSM_REG_BASE)
#define HSM_MAILBOX_LOCKOUT (0x3f10 + HSM_REG_BASE)
#define HSM_MODULE_STATUS (0x3FE0 + HSM_REG_BASE)
#define HSM_CRC24_BUSY                       (1 << 8)
#define HSM_CRC24_OK                         (1 << 9)
#define HSM_FIRMWARE_WRITTEN                 (1 << 20)
#define HSM_FIRMWARE_CHECKS_DONE             (1 << 22)
#define HSM_FIRMWARE_ACCEPTED                (1 << 23)
#define HSM_FATAL_ERROR                      (1 << 31)
#define HSM_WAIT_TIMEOUT         (200000)
#define HSM_RAM_SIZE             (0x19100 - 0x4000)
#define HSM_MAILBOX_NR                       (1)

static unsigned int result_token[64];

enum ce_clk {
    CE_CLK_400M = 0,
    CE_CLK_600M = 1,
};

static int hsm_mailbox_link(const u8 mailbox_nr)
{
    unsigned int set_value;
    unsigned int get_value;

    if (mailbox_nr < 1 || mailbox_nr > 4) {
        return HSM_PARAM_FAIL;
    }

    set_value = 4 << ((mailbox_nr - 1) * 4);
    writel(set_value, HSM_MAILBOX_CTRL);

    get_value = readl(HSM_MAILBOX_STAT);
    if ((get_value & set_value) != set_value) {
        return HSM_LINK_FAIL;    // Link failed
    }
    return HSM_SUCCESS;
}

static int hsm_mailbox_unlink(const u8 mailbox_nr)
{
    unsigned int set_value;
    unsigned int get_value;

    if (mailbox_nr < 1 || mailbox_nr > 4) {
        return HSM_PARAM_FAIL;
    }
    set_value = 8 << ((mailbox_nr - 1) * 4);
    writel(set_value, HSM_MAILBOX_CTRL);
    get_value = readl(HSM_MAILBOX_STAT);
    set_value >>= 1;
    if ((get_value & set_value) != 0) {
        return HSM_UNLINK_FAIL;    // UNLink failed
    }
    return HSM_SUCCESS;
}

static int hsm_mailbox_can_write_token(int mailbox_nr)
{
    int val;
    unsigned int bit;
    if (mailbox_nr < 1 || mailbox_nr > 8) {
        return HSM_PARAM_FAIL;
    }
    bit = 1 << ((mailbox_nr - 1) * 4);
    val = readl(HSM_MAILBOX_STAT);
    if ((val & bit) == 0) {
        return 1;
    }
    return 0;
}

static int hsm_mailbox_can_read_token(int mailbox_nr)
{
    int val;
    int bit;
    bit = 2 << ((mailbox_nr - 1) * 4);
    val = readl(HSM_MAILBOX_STAT);
    if ((val & bit) == 0) {
        return 0;
    }
    return 1;
}

static void hsm_write_array(u32 addr, unsigned int *data, unsigned int cnt)
{
    unsigned int *ptr = (unsigned int *)addr;
    int i;
    for (i = 0; i < cnt; i++) {
        ptr[i] = data[i];
    }
}

static void hsm_enable(int clk)
{
    if (clk == CE_CLK_600M) {
        // clk_safe_ce_bus mux select 600m
        writel(BIT(4), SAFETY_WRAP_CLK_MUX_0_CLR);
        writel(BIT(5), SAFETY_WRAP_CLK_MUX_0_SET);
    } else {
        // clk_safe_ce_bus mux select 400m
        writel(BIT(4), SAFETY_WRAP_CLK_MUX_0_SET);
        writel(BIT(5), SAFETY_WRAP_CLK_MUX_0_CLR);
    }
    // enalbe ce clks
    //pclk_safe_ce,clk_safe_ce_cnt,clk_safe_ce
    writel(BIT(9)|BIT(10)|BIT(11), SAFETY_WRAP_CLK_G_EB_3_SET);
    // release ce rst
    // man_rst
    writel(BIT(7), SAFETY_WRAP_SW_RST_0_CLR);
    //sw_prst, cnt_sw_rst, sw_rst, soft_sw_rst
    writel((BIT(4)|BIT(5)|BIT(6)|BIT(8)), SAFETY_WRAP_SW_RST_0_CLR);

    // cpuid remap
    writel(0x0, SAFETY_SEC_GLB_CPUUID0_REMAP);
}

static void HSM_RegisterWriteMailboxControl(unsigned int value,
        int mailbox_nr)
{
    writel(value, HSM_MAILBOX_CTRL);
}

static int hsm_mailbox_write_and_submit_token(unsigned int *command_token_p,
        int mailbox_nr, int size)
{
    u32 mailbox_addr = HSM_MAILBOX_IN_BASE;
    if (mailbox_nr < 1 || mailbox_nr > 8) {
        return HSM_PARAM_FAIL;
    }

    mailbox_addr += (HSM_MAILBOX_SPACING_BYTES * (mailbox_nr - 1));
    hsm_write_array(mailbox_addr, command_token_p, size);
    HSM_RegisterWriteMailboxControl(1, 1);
    return HSM_SUCCESS;
}

static void hsm_write_module_status(unsigned int value)
{
    writel(value, HSM_MODULE_STATUS);
}

static unsigned int hsm_read_modulestatus()
{
    return readl(HSM_MODULE_STATUS);
}

static int hsm_register_write_mailbox_lockout(unsigned int value)
{
    writel(value, HSM_MAILBOX_LOCKOUT);
    return HSM_SUCCESS;
}

static int hsm_mailbox_read_token(unsigned int *result_token_p, int mailbox_nr, int size)
{
    if (!hsm_mailbox_can_read_token(mailbox_nr)) {
        return -3;
    }
    hsm_write_array((u32)result_token_p,
                       (unsigned int *)HSM_MAILBOX_IN_BASE, size);
    HSM_RegisterWriteMailboxControl(2, 1);

    return 0;       // Success
}

static int hsm_waitfor_result_token(int mailbox_nr)
{
    int i = 0;
    // Poll for output token available with sleep
    while (i < HSM_WAIT_TIMEOUT) {
        if (hsm_mailbox_can_read_token(mailbox_nr)) {
            return HSM_SUCCESS;
        }
        i++;
    }

    return HSM_TIMEOUT_FAIL;
}

static int hsm_physical_token_exchange(HsmToken_Command_t *command,
                                   HsmToken_Result_t *result,
                                   u32 mailbox_nr)
{
    int funcres;
    hsm_mailbox_write_and_submit_token(command->command_token, mailbox_nr, command->token_len);
    do {
        // Wait for the result token to be available
        funcres = hsm_waitfor_result_token(mailbox_nr);
        if (funcres != 0) {
            return HSM_HW_FAIL;
        }
        // Read the result token from the OUT mailbox
        funcres = hsm_mailbox_read_token(result->result_token, mailbox_nr, result->token_len);
        if (funcres != 0) {
            return HSM_HW_FAIL;
        }
    } while ((command->command_token[0] & 0xffff) != (result->result_token[0] & 0xffff));
    return 0;
}

static int hsm_firmware_check(void)
{
    int value;

    value = hsm_read_modulestatus();
    if ((value & HSM_FIRMWARE_ACCEPTED) == HSM_FIRMWARE_ACCEPTED) {
        return 0;
    }
    return -1;
}

int hsm_sha256(const u64 data, char *output, int size)
{
    unsigned int hash_token[] = {
        0x02009e4d, 0x00000000, 0x00000004, 0x00100000,
        0x00000000, 0x00000004, 0x00000003, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000,
    };
    char *ptr;
    int i;
    int ret;
    u16 token_id;
    token_id = (hash_token[0]&0xFFFF) + 1;
    hash_token[0] = (hash_token[0]&0xFFFF0000) + token_id;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    hash_token[2] = size;
    hash_token[5] = size;
    hash_token[24] = size;
    hash_token[3] = (u32)(data & 0xffffffff);
    hash_token[4] = (u32)((data>>32)&0xffffffff);
    hash_token[6] = 3;
    for (i = 0; i < 8; i++) {
        hash_token[8 + i] = 0;
    }

    command.command_token = hash_token;
    command.token_len = sizeof(hash_token)/4;
    result.result_token = result_token;
    result.token_len = HASH_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_HASH_COMPUTE_FAIL;
    }
    ptr = (char *)&result_token[2];
    for (i = 0; i < 32; i++) {
        output[i] = ptr[i];
    }
    return HSM_SUCCESS;
}

int hsm_rsa_verify(u64 key, u64 signature, int *hash, int key_bits)
{
    unsigned int rsa_verify_cmd[64] = {
        0x1904357f, 0x00000000, 0x01400009, 0x40000020,
        0x00015004, 0x00000000, 0x00000000, 0x01040000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000
    };
    unsigned int rsa_asset_creat[] = {
        0x170016fe, 0x00000000, 0x80000004, 0x00000200,
        0x0000010c, 0x00000000, 0x00000000
    };
    unsigned int rsa_load_asset_cmd[] = {
        0x2704751f, 0x00000000, 0x00015004, 0x0800010c,
        0x0118bd70, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000
    };
    int as_id;
    int ret = 0;
    int i;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    if (key_bits == 3072) {
        rsa_asset_creat[4] = 0x0000018c;
    } else {
        rsa_asset_creat[4] = 0x0000010c;
    }
    command.command_token = rsa_asset_creat;
    command.token_len = sizeof(rsa_asset_creat)/4;
    result.result_token = result_token;
    result.token_len = ASSET_CREATE_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    as_id = result_token[1];
    if (ret != 0) {
        return -1;
    }
    rsa_load_asset_cmd[2] = as_id;
    if (key_bits == 3072) {
        rsa_load_asset_cmd[3] = 0x0800018c;
    } else {
        rsa_load_asset_cmd[3] = 0x0800010c;
    }
    rsa_load_asset_cmd[4] = (u32)(key & 0xffffffff);
    rsa_load_asset_cmd[5] = (u32)((key>>32)&0xffffffff);
    command.command_token = rsa_load_asset_cmd;
    command.token_len = sizeof(rsa_load_asset_cmd)/4;
    result.token_len = ASSET_LOAD_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return -1;
    }

    rsa_verify_cmd[4] = as_id;
    rsa_verify_cmd[10] = (u32)(signature & 0xffffffff);
    rsa_verify_cmd[11] = (u32)((signature>>32)&0xffffffff);
    for (i = 0; i < 8; i++) {
        rsa_verify_cmd[12 + i] = hash[i];
    }
    if (key_bits == 3072) {
        rsa_verify_cmd[2] = 0x01600009;
        rsa_verify_cmd[7] = 0x01840000;
    } else {
        rsa_verify_cmd[2] = 0x01400009;
        rsa_verify_cmd[7] = 0x01040000;
    }
    command.command_token = rsa_verify_cmd;
    command.token_len = sizeof(rsa_verify_cmd)/4;
    result.token_len = PUBLIC_KEY_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return -1;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_RSA_VERIFY_FAIL;
    }
    return HSM_SUCCESS;
}
int hsm_init(void)
{
    int ret;

    hsm_enable(CE_CLK_600M);
    ret = hsm_firmware_check();
    if (ret != 0) {
        return HSM_FW_LOAD_FAIL;
    }
    hsm_register_write_mailbox_lockout(0);
    ret = hsm_mailbox_link(HSM_MAILBOX_NR);
    if (ret != 0) {
        return HSM_LINK_FAIL;
    }
    ret = hsm_mailbox_can_write_token(HSM_MAILBOX_NR);
    if (ret != 1) {
        return HSM_WRITE_FAIL;
    }

    return HSM_SUCCESS;
}

int hsm_deinit(void)
{
    int ret;

    ret = hsm_mailbox_unlink(HSM_MAILBOX_NR);
    if (ret != 0) {
        return ret;
    }
    return HSM_SUCCESS;
}

int is_hsm_fw_ready(void)
{
    int ret;

    ret = hsm_firmware_check();
    if (ret != 0) {
        return HSM_FW_LOAD_FAIL;
    }
    return HSM_SUCCESS;
}

void hsm_firmware_copy(u32 dst, u32 src, u32 n)
{
    __asm__ __volatile__(
        "push {r0-r6, lr}\n"
        "loop:\n"
        "ldmia r1!, {r3-r6}\n"
        "stmia r0!, {r3-r6}\n"
        "subs r2, r2, #16\n"
        "bne loop\n"
        "pop {r0-r6, lr}\n"
    );
}

int hsm_fw_load(u32 fw_addr, u32 size)
{
    int ret;
    int value;
    int padding = 0;

    do {
        value = hsm_read_modulestatus();
        if ((value & HSM_CRC24_BUSY) != HSM_CRC24_BUSY) {
            break;
        }
    } while (1);
    value = hsm_read_modulestatus();
    if ((value & HSM_CRC24_OK) != HSM_CRC24_OK) {
        printf("hsm crc error\n");
        return -1;
    }
    if ((value & HSM_FIRMWARE_ACCEPTED) == HSM_FIRMWARE_ACCEPTED) {
        return 0;
    }
    hsm_register_write_mailbox_lockout(0);
    ret = hsm_mailbox_link(HSM_MAILBOX_NR);
    if (ret != 0) {
        return HSM_LINK_FAIL;
    }
    if (hsm_mailbox_can_write_token(HSM_MAILBOX_NR) != 1) {
        hsm_mailbox_unlink(HSM_MAILBOX_NR);
        return HSM_WRITE_FAIL;
    }
    ret = hsm_mailbox_write_and_submit_token((unsigned int *)fw_addr, HSM_MAILBOX_NR, 64);
    hsm_mailbox_unlink(HSM_MAILBOX_NR);
    if (ret != 0) {
        printf("hsm fw load fail\n");
        return HSM_HW_FAIL;
    }
    padding = (size - 256) % 16;
    hsm_firmware_copy(HSM_FIRMWARE_RAM_BASE, fw_addr + 256, (size - 256 - padding));
    if (padding) {
        hsm_write_array(HSM_FIRMWARE_RAM_BASE + size - 256 - padding,
                         (unsigned int *)(fw_addr + size - padding), padding / 4);
    }
    hsm_write_module_status(HSM_FIRMWARE_WRITTEN);

    return 0;
}

void asset_delete(unsigned int asset_id)
{
    unsigned int asset_delete_cmd[] = {
        0x37000000, 0x00000000, 0x00000000
    };
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    asset_delete_cmd[2] = asset_id;
    command.command_token = asset_delete_cmd;
    command.token_len = sizeof(asset_delete_cmd)/4;
    result.result_token = result_token;
    result.token_len = ASSET_DELETE_OUTPUT_TOKEN_W_SIZE;
    hsm_physical_token_exchange(&command, &result, 1);
}

static int aes_key_unwrap_load(int *key, int *wrap_key, int wrap_key_sz, unsigned int *asset_id)
{
    unsigned int aes_wrap_asset_creat[] = {
        0x17000000, 0x00000000, 0x30000000, 0x00000020,
        0x00000020, 0x00000000, 0x00000000
    };
    unsigned int plaintext_load_asset_cmd[] = {
        0x27000000, 0x00000000, 0x00000000, 0x08000020,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000
    };
    unsigned int aes_ecb_asset_creat[] = {
        0x17000000, 0x00000000, 0x30010100, 0x00000000,
        0x00000020, 0x00000000, 0x00000000
    };
    unsigned int aes_unwarp_load_asset_cmd[] = {
        0x27000000, 0x00000000, 0x00000000, 0x10000028,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000
    };
    int ret;
    unsigned int as_id = 0;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    command.command_token = aes_wrap_asset_creat;
    command.token_len = sizeof(aes_wrap_asset_creat)/4;
    result.result_token = result_token;
    result.token_len = ASSET_CREATE_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_AES_WRAP_FAIL;
    }
    as_id = result_token[1];
    plaintext_load_asset_cmd[2] = as_id;
    plaintext_load_asset_cmd[3] = 0x08000020;
    plaintext_load_asset_cmd[4] = (u32)key;
    plaintext_load_asset_cmd[5] = 0;
    command.command_token = plaintext_load_asset_cmd;
    command.token_len = sizeof(plaintext_load_asset_cmd)/4;
    result.token_len = ASSET_LOAD_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_AES_WRAP_FAIL;
    }
    command.command_token = aes_ecb_asset_creat;
    command.token_len = sizeof(aes_ecb_asset_creat)/4;
    result.token_len = ASSET_CREATE_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_AES_WRAP_FAIL;
    }
    *asset_id = result_token[1];
    aes_unwarp_load_asset_cmd[2] = *asset_id;
    aes_unwarp_load_asset_cmd[3] = 0x10000000 | wrap_key_sz;
    aes_unwarp_load_asset_cmd[4] = (u32)wrap_key;
    aes_unwarp_load_asset_cmd[5] = 0;
    aes_unwarp_load_asset_cmd[9] = as_id;
    command.command_token = aes_unwarp_load_asset_cmd;
    command.token_len = sizeof(aes_unwarp_load_asset_cmd)/4;
    result.token_len = ASSET_LOAD_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        asset_delete(*asset_id);
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        asset_delete(*asset_id);
        return HSM_AES_WRAP_FAIL;
    }
    asset_delete(as_id);

    return 0;
}

int aes_wrapkey_decrypt(int *key, int *wrap_key, u64 src_addr, u64 dst_addr, int size)
{
    unsigned int aes_token[] = {
        0x01009e4d, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
    };
    int ret;
    unsigned int as_id = 0;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    ret = aes_key_unwrap_load(key, wrap_key, 0x28, &as_id);
    if (ret != 0) {
        return ret;
    }
    aes_token[2] = size;
    aes_token[3] = (u32)(src_addr & 0xffffffff);
    aes_token[4] = (u32)((src_addr>>32)&0xffffffff);
    aes_token[5] = size;
    aes_token[6] = dst_addr & 0xffffffff;
    aes_token[7] = (u32)((dst_addr>>32)&0xffffffff);
    aes_token[8] = size;
    aes_token[11] = (1 << 8) | (3 << 16);//256bit
    aes_token[17] = as_id;
    command.command_token = aes_token;
    command.token_len = sizeof(aes_token)/4;
    result.result_token = result_token;
    result.token_len = ENCRYPTION_OUTPU_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        asset_delete(as_id);
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        asset_delete(as_id);
        return HSM_AES_CRYPT_FAIL;
    }
    asset_delete(as_id);
    return 0;
}

int derive_key_import(unsigned char *key, int key_sz, unsigned int *asset_id)
{
    unsigned int asset_creat_cmd[] = {
        0x17000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000020, 0x00000000, 0x00000000
    };
    unsigned int plaintext_load_asset_cmd[] = {
        0x27000000, 0x00000000, 0x00000000, 0x08000020,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000
    };
    int ret;
    unsigned int as_id = 0;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    asset_creat_cmd[2] = 0x4;
    asset_creat_cmd[3] = 0x8;
    asset_creat_cmd[4] = key_sz;
    command.command_token = asset_creat_cmd;
    command.token_len = sizeof(asset_creat_cmd)/4;
    result.result_token = result_token;
    result.token_len = ASSET_CREATE_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_KEY_IMPORT_FAIL;
    }
    as_id = result_token[1];
    plaintext_load_asset_cmd[2] = as_id;
    plaintext_load_asset_cmd[3] = 0x08000000 | key_sz;
    plaintext_load_asset_cmd[4] = (u32)key;
    plaintext_load_asset_cmd[5] = 0;
    command.command_token = plaintext_load_asset_cmd;
    command.token_len = sizeof(plaintext_load_asset_cmd)/4;
    result.token_len = ASSET_LOAD_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        asset_delete(as_id);
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        asset_delete(as_id);
        return HSM_KEY_IMPORT_FAIL;
    }
    *asset_id = as_id;
    return 0;
}

int aes_assetkey_crypto(u32 as_id, u64 src_addr, u64 dst_addr, int size, bool encrypt)
{
    unsigned int aes_token[] = {
        0x01009e4d, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
    };
    int ret;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    aes_token[2] = size;
    aes_token[3] = (u32)(src_addr & 0xffffffff);
    aes_token[4] = (u32)((src_addr>>32)&0xffffffff);
    aes_token[5] = size;
    aes_token[6] = dst_addr & 0xffffffff;
    aes_token[7] = (u32)((dst_addr>>32)&0xffffffff);
    aes_token[8] = size;
    aes_token[11] = (1 << 8) | (3 << 16);//256bit
    aes_token[17] = as_id;
    if (encrypt) {
        aes_token[11] |= (1 << 15);
    }
    command.command_token = aes_token;
    command.token_len = sizeof(aes_token)/4;
    result.result_token = result_token;
    result.token_len = ENCRYPTION_OUTPU_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_AES_CRYPT_FAIL;
    }
    return HSM_SUCCESS;
}

int hmac_assetkey_sha256(u32 as_id, u64 data_addr, char *output, int size)
{
    unsigned int hmac_token[] = {
        0x03000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00200103, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000
    };
    char *ptr;
    int i;
    int ret;
    HsmToken_Command_t command;
    HsmToken_Result_t result;

    hmac_token[2] = size;
    hmac_token[5] = size;
    hmac_token[24] = size;
    hmac_token[3] = (u32)(data_addr & 0xffffffff);
    hmac_token[4] = (u32)((data_addr>>32)&0xffffffff);
    for (i = 0; i < 8; i++) {
        hmac_token[8 + i] = 0;
    }
    hmac_token[28] = as_id;

    command.command_token = hmac_token;
    command.token_len = sizeof(hmac_token)/4;
    result.result_token = result_token;
    result.token_len = HMAC_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        return HSM_HMAC_COMPUTE_FAIL;
    }
    ptr = (char *)&result_token[2];
    for (i = 0; i < 32; i++) {
        output[i] = ptr[i];
    }
    return HSM_SUCCESS;
}

static int key_derive(u32 asset_policy, u32 kdk_id, u32 key_sz, u32 *aad_p,
                      u16 aad_sz, u32 *key_id)
{
    unsigned int asset_creat_cmd[] = {
        0x17000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000020, 0x00000000, 0x00000000
    };
    unsigned int asset_derive_cmd[] = {
        0x27000000, 0x00000000, 0x00000000, 0x01000020,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000, 0x00000000, 0x00000000,
        0x00000000, 0x00000000
    };
    int ret;
    unsigned int as_id = 0;
    int i;
    HsmToken_Command_t command;
    HsmToken_Result_t result;
    u32 aad_max = (sizeof(asset_derive_cmd) / sizeof(asset_derive_cmd[0]) - 10) * sizeof(asset_derive_cmd[0]);

    if ((aad_sz != 0U) && (aad_p == NULL)) {
        return HSM_PARAM_FAIL;
    }
    if (aad_sz > aad_max) {
        return HSM_PARAM_FAIL;
    }
    asset_creat_cmd[2] = asset_policy;
    asset_creat_cmd[3] = 0x0;
    asset_creat_cmd[4] = key_sz;
    command.command_token = asset_creat_cmd;
    command.token_len = sizeof(asset_creat_cmd)/4;
    result.result_token = result_token;
    result.token_len = ASSET_CREATE_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        printf("==%d, result_token:0x%x\n", __LINE__, result_token[0]);
        return HSM_KEY_DERIVE_FAIL;
    }
    as_id = result_token[1];
    asset_derive_cmd[2] = as_id;
    asset_derive_cmd[3] = ((u32)1U << 24U) | ((u32)aad_sz << 16U);
    asset_derive_cmd[4] = 0;
    asset_derive_cmd[5] = 0;
    asset_derive_cmd[9] = kdk_id;
    for (i = 0; i < aad_sz/4; i++) {
        asset_derive_cmd[10 + i] = aad_p[i];
    }
    if (aad_sz % 4) {
        asset_derive_cmd[10 + i] = 0;
        memcpy((char *)&asset_derive_cmd[10 + i], (char *)&aad_p[i], aad_sz % 4);
    }
    command.command_token = asset_derive_cmd;
    command.token_len = sizeof(asset_derive_cmd)/4;
    result.token_len = ASSET_LOAD_OUTPUT_TOKEN_W_SIZE;
    ret = hsm_physical_token_exchange(&command, &result, 1);
    if (ret != 0) {
        asset_delete(as_id);
        return ret;
    }
    if (result_token[0] & (1 << 31)) {
        printf("==%d, result_token:0x%x\n", __LINE__, result_token[0]);
        asset_delete(as_id);
        return HSM_KEY_DERIVE_FAIL;
    }
    *key_id = as_id;
    return HSM_SUCCESS;
}

int aes_key_derive(u32 kdk_id, u32 key_sz, u32 *aad_p, u16 aad_sz, u32 *key_id)
{
    return key_derive(0x30010100, kdk_id, key_sz, aad_p, aad_sz, key_id);
}

int hmac_key_derive(u32 kdk_id, u32 key_sz, u32 *aad_p, u16 aad_sz, u32 *key_id)
{
    return key_derive(0x4000004, kdk_id, key_sz, aad_p, aad_sz, key_id);
}
