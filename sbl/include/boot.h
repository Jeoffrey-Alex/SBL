#ifndef __BOOT_H__
#define __BOOT_H__

#include "cmn.h"
#include "chip_reg.h"
#include "spi-mem.h"

#include "mtdparts.h"
#include "part_efi.h"

#include "img_header.h"

typedef enum  {
	IMAGE_SPL = 0,
	IMAGE_RTOS,
} IMAGE_TYPE;

/* AUTOSAR RAM */

#if defined(SAFETY_DEBUG)
#define AUTOSAR_IMG_HEADER_BASE     (SYS_OCM_BASE + 0x40000)
#else
#define AUTOSAR_IMG_HEADER_BASE     (SYS_OCM_BASE + IMG_PKG_SIZE)
#endif

#define AUTOSAR_IMG_DATA_BASE       (AUTOSAR_IMG_HEADER_BASE + AUTOSAR_IMG_HEADER_SIZE)
#define AUTOSAR_IMG_ZIP_BASE        (SYS_NPU_OCM_BASE + 0x1000)

/* MTDPARTS RAM */
#define MTDPARTS_RAM_BASE            AUTOSAR_IMG_HEADER_BASE
/* GPT RAM */
#define GPT_RAM_BASE                 AUTOSAR_IMG_ZIP_BASE
#define RST_BOOT_SCENE_GPT_RAM_BASE  AUTOSAR_IMG_ZIP_BASE
/* ROLLBACK RAM */
#define ROLLBACK_RAM_BASE            AUTOSAR_IMG_HEADER_BASE
/* SECURE DEBUG RAM */
#define SECURE_DEBUG_RAM_BASE        AUTOSAR_IMG_HEADER_BASE
/* Reset Boot Temp Storage RAM */
#define RESET_BOOT_TEMP_RAM_BASE     AUTOSAR_IMG_HEADER_BASE
/* HSM FW RAM */
#define HSM_FW_RAM_BASE              AUTOSAR_IMG_HEADER_BASE
/* Boot Diag Info Temp Storage RAM */
#define BOOT_DIAG_INFO_DUMP_RAM_BASE AUTOSAR_IMG_HEADER_BASE
/* ANDROID_AB RAM1 */
#define ANDROID_AB_RAM1_BASE         (AUTOSAR_IMG_HEADER_BASE + 1024)
/* ANDROID_AB RAM1 */
#define ANDROID_AB_RAM2_BASE         (ANDROID_AB_RAM1_BASE + 4096)

/* AUTOSAR(img with ddr_bin) mem */
#define AUTOSAR_DDR_IMG_LOAD_BASIC_BUF_SIZE   (SZ_6M)
#define AUTOSAR_DDR_IMG_LOAD_ZIP_BUF_SIZE     (SZ_4M)

#define AUTOSAR_DDR_IMG_HEADER_BASE           (CONFIG_REMAP_CORE0_LOAD_IMG_VIRT_ADDR)
#define AUTOSAR_DDR_IMG_DATA_BASE             (AUTOSAR_DDR_IMG_HEADER_BASE + AUTOSAR_IMG_HEADER_SIZE)
#define AUTOSAR_DDR_IMG_ZIP_BASE              (CONFIG_REMAP_CORE0_LOAD_IMG_VIRT_ADDR + AUTOSAR_DDR_IMG_LOAD_BASIC_BUF_SIZE)

#define AUTOSAR_DDR_IMG_RELOCATE_DDR_BIN_BASE (CONFIG_REMAP_CORE0_RUN_IMG_VIRT_ADDR)
#define AUTOSAR_DDR_IMG_RELOCATE_OCM_BIN_BASE (AUTOSAR_IMG_DATA_BASE)


/* SPL RAM */
#define SPL_IMG_HEADER_BASE         (SYS_NPU_OCM_BASE + 0xA00)
#define SPL_IMG_DATA_BASE           (SPL_IMG_HEADER_BASE + SPL_IMG_HEADER_SIZE)
#define SPL_IMG_ZIP_BASE            (SYS_NPU_OCM_BASE + 0x100000)


/* SBL RAM */
#define IMG_HEADER_BASE	            (SYS_OCM_BASE)
#define IMG_DATA_OCM_BASE           (IMG_HEADER_BASE + IMG_HEADER_SIZE)
#define EMMC_BOOT_BASE              (SYS_OCM_BASE + MAX_BLK__SIZE - ((IMG_PKG_SIZE) * 2)) /* 2M - 128K *2 */
#define CE_FW_LOAD_ADDR             (IMG_HEADER_BASE + MAX_BLK__SIZE - 0x16000)  /* 2M - 88KB */


/* Depends on starp pin */
#define FLASH_SAFETY_NOR            0
#define FLASH_SAFETY_NAND_2K        1
#define FLASH_SAFETY_NAND_4K        2
#define FLASH_SAFETY_NAND_2KMP      3
#define FLASH_SAFETY_NAND_4KMP      4
#define FLASH_EMMC_DUAL_BOOT        7
#define FLASH_NOR                   8
#define FLASH_NAND_2K               9
#define FLASH_NAND_4K               10
#define FLASH_NAND_2KMP             11
#define FLASH_NAND_4KMP             12
#define FLASH_EMMC_BOOT	            13
#define FLASH_EMMC                  14
#define FLASH_HYPER                 15
#define FLASH_SD_OR_DL                 16
#define FLASH_SD                       17


#define BUS_WIDTH_1 				1
#define BUS_WIDTH_4 				4
#define BUS_WIDTH_8 				8

enum {
	BOOT_READ_HEADER_FAIL = -1,
	BOOT_EMMC_READ_FAIL = -2,
	BOOT_FLASH_INIT_FAIL = -3,
	BOOT_IMG_READ_FAIL = -4,
	BOOT_EIP_INIT_FAIL = -5,
	BOOT_SHA_INIT_FAIL = -6,
	BOOT_SHA_UPDATE_FAIL = -7,
	BOOT_SHA_FAINAL_FAIL = -8,
	BOOT_SHA_FAIL = -9,
	BOOT_AES_FAIL = -10,
	BOOT_RSA_FAIL = -11,
	BOOT_IMG_CHECK_FAIL = -12,
	BOOT_AUTOSAR_READ_FAIL = -13,
	BOOT_GZIPD_FAIL = -14,
	BOOT_HEADER_CHECK_FAIL = -15,
	BOOT_ROLLBACK_CHECK_FAIL = -16,
	BOOT_PARTITION_INIT_FAIL = -17,
	BOOT_HSM_FW_INIT_FAIL    = -18,
	BOOT_CONFIG_REMAP_FAIL   = -19,
	BOOT_DMA_MEMCPY_FAIL     = -20,
	BOOT_SECURE_BOOT_FAIL	 = -21,
	BOOT_PART_READ_FAIL      = -22,
	BOOT_PART_WRITE_FAIL     = -23,
	BOOT_AB_MANAGE_FAIL      = -24,
    BOOT_SW_MBIST_FAIL       = -25,
};


/* Define for global cur_boot_cnt_info */
typedef enum  {
	CUR_BOOT_CNT_INFO_FAIL_TYPE = 0,
	CUR_BOOT_CNT_INFO_FAIL_IMAGE,
	CUR_BOOT_CNT_INFO_FAIL_SLOT,
} CUR_BOOT_CNT_INFO;

#define CUR_BOOT_CNT_INFO_FAIL_PARTITION_INIT_MASK BIT(0)
#define CUR_BOOT_CNT_INFO_FAIL_HSM_FW_INIT_MASK    BIT(1)
#define CUR_BOOT_CNT_INFO_FAIL_ROLLBACK_CHECK_MASK BIT(2)
#define CUR_BOOT_CNT_INFO_FAIL_IMG_READ_MASK       BIT(3)
#define CUR_BOOT_CNT_INFO_FAIL_HEADER_CHECK_MASK   BIT(4)
#define CUR_BOOT_CNT_INFO_FAIL_CONFIG_REMAP_MASK   BIT(5)
#define CUR_BOOT_CNT_INFO_FAIL_DMA_MEMCPY_MASK     BIT(6)
#define CUR_BOOT_CNT_INFO_FAIL_SECURE_BOOT_MASK    BIT(7)
#define CUR_BOOT_CNT_INFO_FAIL_GZIPD_MASK          BIT(8)
#define CUR_BOOT_CNT_INFO_FAIL_IMG_CHECK_MASK      BIT(9)
/* Reserved for future use */
#define CUR_BOOT_CNT_INFO_FAIL_BOOT_IMG_TYPE_SHIFT (30U)
#define CUR_BOOT_CNT_INFO_FAIL_BOOT_IMG_TYPE_MASK  BIT(30)
#define CUR_BOOT_CNT_INFO_FAIL_BOOT_SLOT_SHIFT     (31U)
#define CUR_BOOT_CNT_INFO_FAIL_BOOT_SLOT_MASK      BIT(31)

/* Define for struct boot_diag_info */
typedef struct sbl_boot_cnt_info {
    /* Rcore SBL boot cnt info */
    union {
        uint8_t reserved0[128];
        struct {
            /**
            * @brief  Various failure count of boot failed
            */
            uint32_t fail_cnt_partition_init;
            uint32_t fail_cnt_hsm_fw_init;
            uint32_t fail_cnt_rollback_check;
            uint32_t fail_cnt_img_read;
            uint32_t fail_cnt_header_check;
            uint32_t fail_cnt_config_remap;
            uint32_t fail_cnt_dma_memcpy;
            uint32_t fail_cnt_secure_boot;
            uint32_t fail_cnt_gzipd;
            uint32_t fail_cnt_img_check;
        };
    };
} sbl_boot_cnt_info_t;

typedef struct a55_boot_cnt_info {
    uint8_t reserved0[128];
} a55_boot_cnt_info_t;

typedef struct boot_fail_reason {
    union {
        uint8_t reserved0[64];
        struct {
            /**
            * @brief Which boot stage failed; meanings are as follows:
            * BIT(0) - SBL
            * BIT(1) - SPL
            * BIT(2) - RTOS
            * BIT(3) - ATF
            * BIT(4) - OPTEE
            * BIT(5) - UBOOT
            * BIT(6) - KERNEL
            * BIT(7:31) - Reserved for future use.
            *
            */
            uint32_t fail_boot_stage;
            /**
            * @brief Which boot slot was used when the boot failed; meanings are as follows:
            * BIT(0) - 0 - slot A,      1 - slot B
            * BIT(1:31) - Reserved for future use.
            */
            uint32_t fail_boot_slot;

            /**
            * @brief  The image type handled when SBL or SPL or U-Boot boot failed
            * BIT(0) - SPL handled by SBL
            * BIT(1) - RTOS handled by SBL
            * BIT(2) - ATF handled by SPL
            * BIT(3) - OPTEE handled by SPL
            * BIT(4) - U-Boot handled by SPL
            * BIT(5) - Kernel handled by U-Boot
            * BIT(6) - ROOTFS handled by U-Boot
            * BIT(7:31) - Reserved for future use.
            */
            uint32_t fail_handle_img_type;
        };
    };
} boot_fail_reason_t;

typedef struct boot_diag_info {
    union {
        uint8_t reserved0[1024];
        struct {
            uint64_t magic;
            uint32_t crc32;
            boot_fail_reason_t last_reason_info;
            sbl_boot_cnt_info_t sbl_boot_cnt;
            a55_boot_cnt_info_t a55_boot_cnt;
            uint64_t boot_okay_cnt;
        };
    };
} boot_diag_info_t;

#define BOOT_DIAG_INFO_MAGIC 0x424F4F5444494147ULL

extern int last_jump_addr;

extern char g_flash_emmc_type;

/*
 * Two storage media on the device:
 * - PRIMARY: the first/boot medium
 * - SECONDARY: the other medium (non-primary)
 */
enum boot_medium {
	BOOT_MEDIUM_PRIMARY = 0,
	BOOT_MEDIUM_SECONDARY = 1,
};
extern enum boot_medium current_flash;

int part_read(u32 flash_type, u8* part_name, u8* pbuf, u32 offset, u32 nbytes, enum boot_medium medium);
int part_write(u32 flash_type, u8* part_name, u8* pbuf, u32 offset, u32 nbytes, enum boot_medium medium);


struct img_header *get_img_header(void);
int flash_boot(u32 flash_type);

int read_image(u32 flash_type, IMAGE_TYPE img_type, u32 slot);
//int read_image_data(u32 flash_type, struct img_header *header, u32 slot);

#endif
