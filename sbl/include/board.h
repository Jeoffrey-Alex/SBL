#ifndef __BOARD_H__
#define __BOARD_H__

#include "m57_chip_reg.h"

#define FLS_RAM_LOCK_ADDR            (0x40e000U)

#define PANIC_DUMMY_REG_ADDR		(0x006C4000)
#define PANIC_REG_OFFSET			(0x0c)
#define PANIC_CHECK_BIT_MASK		(0x1)

void wait_main_sys_ready(void);
void wait_main_core_ready(void);
int main_core_release(int boot_addr);
int safety_slave_core_boot(u32 vect_entry_addr, u32 vect_table_size);
void jump_to_execute(u32 start_addr);
void wait_ocm_ready(void);
u32 get_chip_mode(void);
u32 flash_sd_or_dl_mode(u32 chip_mode);
u32 get_boot_mode(u32 chip_mode);
u32 get_boot_voltage(void);
int cpu_clk_config(void);
u32 get_emmc_voltage(void);
void set_swdate_info(u32 val, u32 shift, u32 mask);
u32 get_boot_stat(void);
void set_boot_stat(u32 val);
void set_r5f_stat(u32 val);
u32 get_slot(void);
void set_slot(u32 val);
u32 get_boot_err_times(void);
void boot_err_times_inc(void);

void set_spi_stat(u32 val);
u32 get_spi_stat(void);
void set_download_info(u32);
u32 get_download_info(void);
int transfer_abort_info(void);
void clear_abort_info(void);
void safety_vdet_config(void);
void main_vdet_config(void);
u32 get_efuse_opt(void);

int ck_rst_global_init(void);
int pinmux_global_init(void);
int pmu_global_init(void);
void flash_lock_init(void);
void boot_diag_acore_transfer_rtos_init(void);

#ifdef PRODUCT_SBL_BOOT
#if CONFIG_BOOT_ERROR_ALARM_ENABLE
#if CONFIG_BOOT_ERROR_ALARM_TO_IO
int boot_alarm_io(void);
#endif
#if CONFIG_BOOT_ERROR_ALARM_TO_SPI
int boot_alarm_spi(void);
#endif
#endif

#if CONFIG_BOOT_BIST_CHECK
int boot_bist_check(void);
#endif

#if CONFIG_BOOT_FUSA_ENABLE
int boot_fusa_enable_check(u32 is_lockstep_mode);
#endif
#endif

boolean axera_panic_happend_check(void);

/* chip_mode[4] boot[0]*/
#define DOWNLOAD_MASK		(0x1 << 4)
#define DOWNLOAD_MODE		(0)
/* chip_mode[3:0][boot1:boot4] */
#define FLASH_BOOT_MASK		(0xF)

#define OPT0_JTAG_DISABLE_MASK			(0x1 << 7)
#define OPT0_USB_DISABLE_MASK			(0x1 << 10)
#define OPT0_EMAC0_DISABLE_MASK			(0x1 << 11)
#define OPT0_EMAC1_DISABLE_MASK			(0x1 << 12)
#define OPT0_UART0_DISABLE_MASK			(0x1 << 13)
#define OPT1_UART1_DISABLE_MASK			(0x1 << 3)
#define OPT1_CAN6_DISABLE_MASK			(0x1 << 4)
#define OPT1_CPU_CLK_UP_DIS_MASK		(0x1 << 5)

#define OPT1_CAN6_DOWNLOAD_DISABLE_MASK		(0x1 << 6)
#define OPT1_UART0_DOWNLOAD_DISABLE_MASK	(0x1 << 7)
#define OPT1_SD_DOWNLOAD_DISABLE_MASK		(0x1 << 8)
#define OPT1_USB_DOWNLOAD_DISABLE_MASK		(0x1 << 9)

#define OPT0_SPLIT_MODE_MASK				(0x1 << 16)

#define SYS_BOOT_PARA_ADDR					(SYS_NPU_OCM_BASE)

#if defined(SAFETY_DEBUG)
#define SYS_BOOT_PARA_RCORE_ADDR			(SYS_OCM_BASE + 0x40000)
#else
#define SYS_BOOT_PARA_RCORE_ADDR			(SYS_OCM_BASE + 0x20000)
#endif
#define BOOT_PARAMS_RCORE_MAGIC				(0x55543324)

/**
* bit0:
*	efuse opt0 bit 10, 1 is disable usb
*	efuse opt1 bit 9, 1 is disable usb download
* bit1:
*	efuse opt0 bit 13, 1 is disable safety uart0
* bit2:
*	efuse opt1 bit 7, 1 is disable safety uart0 download
* bit3:
*	efuse opt1 bit 4, 1 is disable safety can6
*	efuse opt1 bit 6, 1 is disable safety can6 download
* bit4:
*	efuse opt1 bit 8, 1 is disable SD download
* bit5:
*	efuse opt1 bit 5, 1 is cpu clk up disable

* bit6:
*	efuse opt0 bit 16, 1 is at split mode
*/
enum {
	USB_DOWNLOAD_DISABLE = 0,
	UART0_DISABLE,
	UART0_DOWNLOAD_DISABLE,
	CAN6_DOWNLOAD_DISABLE,
	SD_DOWNLOAD_DISABLE,
	CPU_CLK_UP_DIS,
	SPLIT_MODE_ENABLE,
};

/**
* bit0: 0 slota. 1 slotb
* bit1: boot stat, set 1,when wdt en, set 0 when boot successful in sbl
* bit[2-3]: 1: last boot stat boot fail, switch slot
* bit[24-30]: save last abort info
* bit31: 0 r5f ota fail. 1 success
*/
enum {
	SLOT = 0,
	BOOT_STAT,
	BOOT_ERR_TIMES,
	DUMMY_BOOT_ERR_TIMES,
	ABORT_INFO=24,
	R5F_SUCCESS=31,
};

/**
* bit0: 0: spi 1/4 line, 1: spi 8 line
* bit[1-3]: download info
*/
enum {
	SPI_STAT = 0,
	DOWNLOAD_CHAN_INFO,
	DOWNLOAD_CHAN_INFO_DUMMY1,
	DOWNLOAD_CHAN_INFO_DUMMY2,
};

typedef enum dl_channel {
	DL_CHAN_UNKNOWN   = 0x0,
	DL_CHAN_CAN       = 0x1,
	DL_CHAN_UART      = 0x2,
	DL_CHAN_SD        = 0x3,
	DL_CHAN_USB       = 0x4,
} dl_channel_t;


/* reset boot scene */
#define  RESET_JUMP_NOTIFY_ADDR             (SAFETY_GLB_DUMMY1)
#define  RESET_JUMP_NOTIFY_SET_ADDR         (SAFETY_GLB_DUMMY1_SET)
#define  RESET_JUMP_NOTIFY_CLR_ADDR         (SAFETY_GLB_DUMMY1_CLR)
/* BIT31: 1 - reset jump scene, 0 - nothing */
#define  RESET_JUMP_NOTIFY_FLAG_MASK          (0x80000000U)
#define  RESET_JUMP_NOTIFY_FLAG_SHIFT         (31U)
/* BIT30~0: jump addr */
#define  RESET_JUMP_NOTIFY_ADDR_MASK          (0x7FFFFFFFU)   //0x14000000 0x200000  0x40000000
#define  RESET_JUMP_NOTIFY_ADDR_SHIFT         (0U)


/** SW_DATA1 Bits Definition
* bit0: sysdump
* bit[1-15]:  Reserved
* bit[16-31]: AB manage Boot scene
*/
enum {
	SW_DATA1_SHIFT_SYSDUMP = 0,
	SW_DATA1_SHIFT_AB_MANAGE_LOOP_CNT = 16,
};

typedef struct ddr_boot_info
{
	uint64_t total_size;
	uint64_t ecc_block_0_offset;
	uint64_t ecc_block_1_offset;
	uint64_t ecc_block_0_physic_size;
	uint64_t ecc_block_1_physic_size;
	uint64_t ecc_block_0_valid_size;
	uint64_t ecc_block_1_valid_size;
}DDR_BOOT_INFO_T;

typedef struct boot_params {
	union {
		uint8_t reserved[3072];
		uint32_t crc32;

		struct {
			union {
				struct {
					uint32_t magic;
					uint32_t board_id;
					/**
					* @brief The mcu slot information passed from MCU to Acore
					* BIT0:    0 for slot A, 1 for slot B.
					* BIT1~31: Reserved for future use.
					*/
					uint32_t mcu_slot;
					/**
					* @brief The axdl download change baud information passed from MCU to Acore
					*        This field is valid when fdl_chg_baud != 0
					*/
					uint32_t fdl_chg_baud;
					/**
					* @brief The safety sys abort information passed from MCU to Acore
					*        This field corresponds to the "safety_rst_alarm" register of the safety_island_glb_aon
					*/
					uint32_t safety_abort_alarm;
					/**
					* @brief The top sys abort information passed from MCU to Acore
					*        This field corresponds to the "abort_alarm" register of the top_glb
					*/
					uint32_t top_abort_alarm;
					/**
					* @brief The ddr driver boot information passed from MCU to Acore when ddr init on SBL
					*        This ddr_info includes capacity information and ecc configuration information
					*/
					DDR_BOOT_INFO_T ddr_info;
				};

				uint8_t reserved0[512];
			};
			uint8_t ddr_param[512];
			/* MTD partition table */
			uint8_t mtdparts[896];
			/* Anti-rollback data */
			union {
				struct {
					uint32_t sbl_cur_version;
					uint32_t sbl_rollback_version;
					uint32_t rtos_cur_version;
					uint32_t rtos_rollback_version;
					uint32_t spl_cur_version;
					uint32_t spl_rollback_version;
					uint32_t atf_cur_version;
					uint32_t atf_rollback_version;
					uint32_t optee_cur_version;
					uint32_t optee_rollback_version;
					uint32_t uboot_cur_version;
					uint32_t uboot_rollback_version;
					uint32_t kernel_cur_version;
					uint32_t kernel_rollback_version;
					uint32_t rootfs_cur_version;
					uint32_t rootfs_rollback_version;
					uint32_t reserve[50];
					uint8_t rollback_buf[256];
				};
				uint8_t antirollback[512];
			};
			/* Debug policy */
			uint8_t debugpolicy[512];
		};
	};
} boot_params_t;

typedef enum  {
	BOOT_PARAMS_BOARD_ID = 0,
	BOOT_PARAMS_MCU_SLOT,
	BOOT_PARAMS_FDL_CHG_BAUD,
	BOOT_PARAMS_SAFETY_ABORT_ALARM,
	BOOT_PARAMS_TOP_ABORT_ALARM,
	BOOT_PARAMS_MTDPARTS,
	BOOT_PARAMS_ANTIROLLBACK,
	BOOT_PARAMS_DEBUGPOLICY,
	BOOT_PARAMS_DDR_INFO,
} BOOT_PARAMS_TYPE;

void init_boot_params_Acore(void);
int fill_boot_params_Acore(BOOT_PARAMS_TYPE boot_params_type, u32 boot_params_data);
int transfer_boot_ddr_info(void *boot_ddr_info);


typedef struct boot_params_rcore {
	union {
		uint8_t reserved[768];
		struct {
			union {
				struct {
					uint32_t magic;
					uint32_t crc32;
					/**
					* @brief The safety sys abort information passed from MCU to RTOS
					*        This field corresponds to the "safety_rst_alarm" register of the safety_island_glb_aon
					*/
					uint32_t safety_abort_alarm;
					/**
					* @brief The top sys abort information passed from MCU to RTOS
					*        This field corresponds to the "abort_alarm" register of the top_glb
					*/
					uint32_t top_abort_alarm;
					/**
					* @brief The RTOS rollback version passed from MCU to RTOS
					*/
					uint32_t rtos_rollback_version;
					/* to add */
				};
				uint8_t reserved0[128];
			};
			uint8_t remap_config[128];
			uint8_t safety_partitions[11*40];
			/* to add */
		};
	};
} boot_params_rcore_t;

typedef enum  {
	BOOT_PARAMS_RCORE_SAFETY_ABORT_ALARM = 0,
	BOOT_PARAMS_RCORE_TOP_ABORT_ALARM,
	BOOT_PARAMS_RCORE_REMAP_CONFIG,
	BOOT_PARAMS_RCORE_SAFETY_PARTITIONS,
	BOOT_PARAMS_RCORE_RTOS_ROLLBACK_VERSION,
	/* to add */
} BOOT_PARAMS_RCORE_TYPE;

typedef enum  {
	BOOT_PARAMS_SBL_CUR_VERSION = 0,
	BOOT_PARAMS_SBL_ROLLBACK_VERSION,
	BOOT_PARAMS_RTOS_CUR_VERSION,
	BOOT_PARAMS_RTOS_ROLLBACK_VERSION,
	/* to add */
} BOOT_PARAMS_SW_VERSION_TYPE;
int fill_boot_params_sw_version(BOOT_PARAMS_SW_VERSION_TYPE type, u32 version);
int fill_boot_params_Rcore(BOOT_PARAMS_RCORE_TYPE boot_params_type, u32 boot_params_data);
void init_boot_params_Rcore(void);
int transfer_abort_info_Rcore(void);
int transfer_boot_params_Rcore(void);

void hwspinlock_reboot_process(void);

typedef void (*jump_ptr_t)(void);

int is_uart_enable(void);


/* reset boot scene */
extern u32 g_reset_boot_flag;
u32 get_reset_jump_notify_flag(void);
void set_reset_jump_notify_flag(u32 val);
u32 get_reset_jump_notify_addr(void);
void set_reset_jump_notify_addr(u32 val);

#if CONFIG_SBL_ENABLE_R5F_SPLIT_MODE
int r5f_split_mode_enable(void);
#endif

#if CONFIG_SBL_ENABLE_SECURE_MODE
int secure_mode_enable(void);
#endif

/* boot ab manage loop scene*/
u32 get_boot_ab_manage_loop_cnt(void);
void boot_ab_manage_loop_cnt_inc(void);

/* wdt protect zone scene */
void wdt_protect_zone_lock(void);
void wdt_protect_zone_unlock(void);

typedef enum  {
	AX_FORCE_DUMMY_BOARD = 255,
	AX_EVB_BOARD = 4,
	AX_DEMO_BOARD = 6,
	AX_637_DEMO_BOARD = 13,
	AX_637A_DEMO_BOARD = 14
} BOARD_ID_TYPE;

/* get board id */
u8 get_board_id(void);
#endif
