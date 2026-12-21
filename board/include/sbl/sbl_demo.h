#ifndef __CONFIG_SBL_DEMO_H
#define __CONFIG_SBL_DEMO_H


/************************* Config: boot ***************************/
#define CONFIG_ROM_BASE             0xffff0000
#define CONFIG_ROM_MAX_SIZE         0x10000

#define CONFIG_CORE0_SPL_TEXT_BASE        0x200600
#define CONFIG_CORE0_SPL_MAX_SIZE          0x19800

#define CONFIG_CORE0_SPL_BSS_START_ADDR   0x21AE00
#define CONFIG_CORE0_SPL_BSS_MAX_SIZE       0x3200

#define CONFIG_BOOT_CORE1_VECT_ENTRY_ADDR 0x220600
#define CONFIG_BOOT_CORE1_VECT_TABLE_SIZE       64



/************************* Config: mpu/cache **************************/
#define ENABLE_GLOBAL_ICACHE               0
#define ENABLE_GLOBAL_DCACHE               0

#define ENABLE_CACHEABLE_FOR_SAFETY_OCM    0
#define ENABLE_CACHEABLE_FOR_SAFETY_IRAM   0
#define ENABLE_CACHEABLE_FOR_NPU_OCM       0
#define ENABLE_CACHEABLE_FOR_REMAP_DDR     0



/************************* Config: basic driver *******************/
//#define CONFIG_SUPPORT_INTERRUPT

/* FDL1 download init baudrate must flow ROM(115200 on !HAPS platform) */
#define UART_BAUDATE      921600

#define SAFE_SER_CLK      200000000  /*For UART MAX Baud*/
#define UART_BASE_CLK     SAFE_SER_CLK

#define DELAY_USE_TIMER
#define DELAY_TMR32       4

#define SYSTICK_TMR32     5
#define SYSTICK_HZ        1 //1000

/*** Axera WDT ***/
#define WWDT_BASE                       WWDT4_BASE

/*** Axera Spi ***/
#define SPI_BASE                        SPI1_BASE

/*** Axera Hwspinlock ***/
#define HWSPINLOCK_BASE                 SAFETY_HWSPINLOCK_BASE

#define HSM_CLK_RST_ENABLE              1
#define SUPPORT_HSM_FW_LOAD             1

#define MBOX_CLK_RST_ENABLE             1

/************************* Config: Storage partition layout **************************/
#define CONFIG_PARTITION_FROM_STORAGE   1
#define CONFIG_PARTITION_FROM_BUILD     0

/* SBL slot size and emmc gpt size is determined by ROM  */
#define SLOT_SIZE_NOR_SBL               (128*1024)
#define SLOT_SIZE_NAND_SBL              (768*1024)
#define SLOT_SIZE_HYPER_SBL             (256*1024)
#define SLOT_SIZE_EMMC_SBL              (128*1024)
#define EMMC_GPT_SIZE                   (0x100000) /* 1M */

/* metadata size/base addr/offset is fixed  */
#define SLOT_SIZE_NOR_METADATA          (128*1024)
#define SLOT_SIZE_NAND_METADATA         (768*1024)
#define SLOT_SIZE_HYPER_METADATA        (256*1024)
#define SLOT_SIZE_EMMC_METADATA         (128*1024)

#ifdef CONFIG_MANAGE_AB
#define FLASH_BASE_ADDR_NOR_METADATA    (0x0 + 4*SLOT_SIZE_NOR_SBL)
#define FLASH_BASE_ADDR_NAND_METADATA   (0x0 + 2*SLOT_SIZE_NAND_SBL)
#define FLASH_BASE_ADDR_HYPER_METADATA  (0x0 + 4*SLOT_SIZE_HYPER_SBL)
#define FLASH_BASE_ADDR_EMMC_METADATA   (EMMC_GPT_SIZE + 4*SLOT_SIZE_EMMC_SBL)
#else
#define FLASH_BASE_ADDR_NOR_METADATA    (0x0 + 2*SLOT_SIZE_NOR_SBL)
#define FLASH_BASE_ADDR_NAND_METADATA   (0x0 + 1*SLOT_SIZE_NAND_SBL)
#define FLASH_BASE_ADDR_HYPER_METADATA  (0x0 + 2*SLOT_SIZE_HYPER_SBL)
#define FLASH_BASE_ADDR_EMMC_METADATA   (EMMC_GPT_SIZE + 2*SLOT_SIZE_EMMC_SBL)
#endif
#define METADATA_OFFSET_MTDPARTS         (0x0)
#define METADATA_OFFSET_ANTIROLLBACK     (1*1024)
#define METADATA_OFFSET_SECUREDEBUG      (2*1024)
#define METADATA_OFFSET_BOOTDIGAINFO     (3*1024)

/* SPL/RTOS slot size and flash base addr is determined by config  */
#if CONFIG_PARTITION_FROM_STORAGE == 0

#if CONFIG_PARTITION_FROM_BUILD
#define SLOT_SIZE_NOR_SPL               CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_NAND_SPL              CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_HYPER_SPL             CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_EMMC_SPL              CONFIG_SIZE_PARTITION_SPL

#define SLOT_SIZE_NOR_AUTOSAR           CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_NAND_AUTOSAR          CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_HYPER_AUTOSAR         CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_EMMC_AUTOSAR          CONFIG_SIZE_PARTITION_RTOS

#else
#define SLOT_SIZE_NOR_SPL               (512*1024)
#define SLOT_SIZE_NOR_AUTOSAR           (2*1024*1024)

#define SLOT_SIZE_NAND_SPL              (1*1024*1024)
#define SLOT_SIZE_NAND_AUTOSAR          (4*1024*1024)

#define SLOT_SIZE_HYPER_SPL             (512*1024)
#define SLOT_SIZE_HYPER_AUTOSAR         (2*1024*1024)

#define SLOT_SIZE_EMMC_SPL              (512*1024)
#define SLOT_SIZE_EMMC_AUTOSAR          (2*1024*1024)
#endif

#define FLASH_BASE_ADDR_NOR_SPL         (FLASH_BASE_ADDR_NOR_METADATA + 2*SLOT_SIZE_NOR_METADATA)
#ifdef CONFIG_MANAGE_AB
#define FLASH_BASE_ADDR_NOR_AUTOSAR     (FLASH_BASE_ADDR_NOR_SPL + 2*SLOT_SIZE_NOR_SPL)
#else
#define FLASH_BASE_ADDR_NOR_AUTOSAR     (FLASH_BASE_ADDR_NOR_SPL + 1*SLOT_SIZE_NOR_SPL)
#endif

#define FLASH_BASE_ADDR_NAND_SPL        (FLASH_BASE_ADDR_NAND_METADATA + 2*SLOT_SIZE_NAND_METADATA)
#ifdef CONFIG_MANAGE_AB
#define FLASH_BASE_ADDR_NAND_AUTOSAR    (FLASH_BASE_ADDR_NAND_SPL + 2*SLOT_SIZE_NAND_SPL)
#else
#define FLASH_BASE_ADDR_NAND_AUTOSAR    (FLASH_BASE_ADDR_NAND_SPL + 1*SLOT_SIZE_NAND_SPL)
#endif

#define FLASH_BASE_ADDR_HYPER_SPL       (FLASH_BASE_ADDR_HYPER_METADATA + 2*SLOT_SIZE_HYPER_METADATA)
#ifdef CONFIG_MANAGE_AB
#define FLASH_BASE_ADDR_HYPER_AUTOSAR   (FLASH_BASE_ADDR_HYPER_SPL + 2*SLOT_SIZE_HYPER_SPL)
#else
#define FLASH_BASE_ADDR_HYPER_AUTOSAR   (FLASH_BASE_ADDR_HYPER_SPL + 1*SLOT_SIZE_HYPER_SPL)
#endif

#define FLASH_BASE_ADDR_EMMC_SPL        (FLASH_BASE_ADDR_EMMC_METADATA + 2*SLOT_SIZE_EMMC_METADATA)
#ifdef CONFIG_MANAGE_AB
#define FLASH_BASE_ADDR_EMMC_AUTOSAR    (FLASH_BASE_ADDR_EMMC_SPL + 2*SLOT_SIZE_EMMC_SPL)
#else
#define FLASH_BASE_ADDR_EMMC_AUTOSAR    (FLASH_BASE_ADDR_EMMC_SPL + 1*SLOT_SIZE_EMMC_SPL)
#endif

#endif


/************************* Config: Boot manage ******************/
#define CONFIG_CLK_FULL_INCREASE   1
#define CONFIG_BOOT_RTOS   1

#define CONFIG_AB_MANAGE_LOOP_LIMIT       255

#define CONFIG_BOOT_WDT_ENABLE     1

#define CONFIG_BOOT_LOG_REDIRECT_TO_BUF   1

#define CONFIG_BOOT_ERROR_ALARM_ENABLE    0
#define CONFIG_BOOT_ERROR_ALARM_TO_IO     1
#define CONFIG_BOOT_ERROR_ALARM_TO_SPI    0

#define CONFIG_BOOT_BIST_CHECK            1
#define CONFIG_BOOT_FUSA_ENABLE                        1
#define CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST             0
#define CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST_FAIL_REBOOT 0


/* core0 remap region0 (for rtos ipc):                  ddr 0x106000000 <--1M-- reserve 0x40000000 */
#define CONFIG_REMAP_CORE0_IPC_REGION        REMAP_REGION_0
#define CONFIG_REMAP_CORE0_IPC_PHY_ADDR      (0x106000000 + 0x0)
#define CONFIG_REMAP_CORE0_IPC_SIZE          (SZ_1M)
#define CONFIG_REMAP_CORE0_IPC_VIRT_ADDR     (0x40000000)

/* core1 remap region0 (for rtos ipc):                  ddr (0x106000000 + 1M) <--1M-- reserve 0x40000000 */
#define CONFIG_REMAP_CORE1_IPC_REGION        REMAP1_REGION_0
#define CONFIG_REMAP_CORE1_IPC_PHY_ADDR      (0x106000000 + SZ_1M)
#define CONFIG_REMAP_CORE1_IPC_SIZE          (SZ_1M)
#define CONFIG_REMAP_CORE1_IPC_VIRT_ADDR     (0x40000000)

/* core0 remap region1 (for rtos ddr_bin):              ddr (0x106000000 + 2M) <--4M-- reserve (0x40000000 + 1M) */
#define CONFIG_REMAP_CORE0_RUN_IMG_REGION    REMAP_REGION_1
#define CONFIG_REMAP_CORE0_RUN_IMG_PHY_ADDR  (0x106000000 + SZ_2M)
#define CONFIG_REMAP_CORE0_RUN_IMG_SIZE      (SZ_4M)
#define CONFIG_REMAP_CORE0_RUN_IMG_VIRT_ADDR (0x40000000  + SZ_1M)

/* core1 remap region1 (for rtos ddr_bin):              ddr (0x106000000 + 2M) <--4M-- reserve (0x40000000 + 1M) */
#define CONFIG_REMAP_CORE1_RUN_IMG_REGION    REMAP1_REGION_1
#define CONFIG_REMAP_CORE1_RUN_IMG_PHY_ADDR  (0x106000000 + SZ_2M)
#define CONFIG_REMAP_CORE1_RUN_IMG_SIZE      (SZ_4M)
#define CONFIG_REMAP_CORE1_RUN_IMG_VIRT_ADDR (0x40000000 + SZ_1M)

/* core0 remap region2 (for sbl load img with ddr_bin): ddr (0x106000000 + 6M) <--10M-- reserve (0x40000000 + 5M) */
#define CONFIG_REMAP_CORE0_LOAD_IMG_REGION    REMAP_REGION_2
#define CONFIG_REMAP_CORE0_LOAD_IMG_PHY_ADDR  (0x106000000 + SZ_6M)
#define CONFIG_REMAP_CORE0_LOAD_IMG_SIZE      (SZ_10M)
#define CONFIG_REMAP_CORE0_LOAD_IMG_VIRT_ADDR (0x40000000  + SZ_5M)

/* core1 remap region2 (for sbl load img with ddr_bin): ddr (0x106000000 + 6M) <--10M-- reserve (0x40000000 + 5M) */
#define CONFIG_REMAP_CORE1_LOAD_IMG_REGION    REMAP1_REGION_2
#define CONFIG_REMAP_CORE1_LOAD_IMG_PHY_ADDR  (0x106000000 + SZ_6M)
#define CONFIG_REMAP_CORE1_LOAD_IMG_SIZE      (SZ_10M)
#define CONFIG_REMAP_CORE1_LOAD_IMG_VIRT_ADDR (0x40000000  + SZ_5M)

#define CONFIG_AXERA_DUMP            1

/************************* Config: reset boot manage ***************/
#define CONFIG_RESET_BOOT_RELOCATE_DATA_ADDR     (0x21e000)
#define CONFIG_RESET_BOOT_RELOCATE_DATA_SIZE_MAX (0x2000)

/************************* Config: Secure Debug ******************/
#if SUPPORT_SECURE_DEBUG
#define USB_DEBUG_ENABLE             1
#define EMAC0_DEBUG_ENABLE           1
#define EMAC1_DEBUG_ENABLE           1
#define UART0_DEBUG_ENABLE           1
#define UART1_DEBUG_ENABLE           1
#define CAN6_DEBUG_ENABLE            1
#define JTAG_DEBUG_ENABLE            0
#endif

/***************** Config: enable r5f split mode *****************/
#define CONFIG_SBL_ENABLE_R5F_SPLIT_MODE    0

/***************** Config: enable secure mode ********************/
#define CONFIG_SBL_ENABLE_SECURE_MODE  0

/************************* Config: xxx **************************/



#endif /* __CONFIG_SBL_DEMO_H */
