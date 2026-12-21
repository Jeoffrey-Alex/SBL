#include "cmn.h"
#include "chip_reg.h"
#include "timer.h"
#include "trace.h"
#include "board.h"
#include "efuse_drv.h"
#include "uart.h"
#include "printf.h"
#include "wdt.h"
#include "board.h"
#include "remap.h"

#ifdef SUPPORT_COMMON_ADC_DRIVER
#include "ax_adc.h"
#include "ax_adc_hw.h"
#endif

#ifdef PRODUCT_SBL_BOOT
#include "boot.h"
#ifdef FLASH_TYPE_EMMC
#include "sdhci_cdns.h"
#endif
#ifdef SUPPORT_MBIST_SW
#include "mbist.h"
#endif
#endif
#ifdef PRODUCT_SBL_DL
#include "fdl_channel.h"
#include "fdl_engine.h"
#endif

extern u32 g_efuse_opt;
#ifdef SUPPORT_COMMON_ADC_DRIVER
extern u8 board_id;
#endif

#ifdef FLASH_TYPE_SD
static void sd_boot()
{
	int start_addr = 0;

	if (g_efuse_opt & BIT(SD_DOWNLOAD_DISABLE))
		return ;
	start_addr = flash_boot(FLASH_SD);
	if(start_addr > 0) {
		main_core_release(start_addr);
		while(1);
	}
	return ;
}
#endif

#ifdef PRODUCT_SBL_DL
/* this function should never return in normal case */
static void download(dl_channel_t chan, u32 timeout_ms)
{
	int ret;
	switch (chan) {
	case DL_CHAN_CAN:
		if (g_efuse_opt & BIT(CAN6_DOWNLOAD_DISABLE))
			return ;
		break;
	case DL_CHAN_USB:
		if (g_efuse_opt & BIT(USB_DOWNLOAD_DISABLE))
			return ;
		break;
	case DL_CHAN_UART:
		if (g_efuse_opt & BIT(UART0_DOWNLOAD_DISABLE))
			return ;
		break;
	default:
		;
	}

	/* try handshake */
	ret = fdl_channel_init(chan, timeout_ms);
	if (!ret)
		fw_load_and_exec();
	return ;
}

static void download_boot(u32 download_info)
{
	switch (download_info) {
		case DL_CHAN_CAN:
			download(DL_CHAN_CAN, 60);
			break;
		case DL_CHAN_UART:
			download(DL_CHAN_UART, 60);
			break;
		case DL_CHAN_USB:
			download(DL_CHAN_USB, 10000);
			break;
		default:
			break;
	}
	return;
}
#endif

#ifdef DDRMC_INIT_EN
#include "ddr_init_config.h"

extern void m57h_ddr_init(void);
#endif

#ifdef PRODUCT_SBL_BOOT
extern uint32_t __bss_start[];
extern uint32_t __bss_end[];
extern uint32_t __data_start[];
extern uint32_t __data_end[];
extern int main(void);

void reset_boot_prepare(void)
{
	if(get_reset_jump_notify_flag()) {  /* reset boot occur */
		/* 1. copy relocate .data */
		ax_memcpy((void *)__data_start, (void *)CONFIG_RESET_BOOT_RELOCATE_DATA_ADDR, (u32)__data_end - (u32)__data_start);

		/* 2.1. temp stor remap_cfg_mng_boot/remap_cfg_mng_transfer before clear .bss */
		ax_memcpy((void *)RESET_BOOT_TEMP_RAM_BASE, (void *)(&remap_cfg_mng_boot), sizeof(REMAP_CFG_MNG));
		ax_memcpy((void *)(RESET_BOOT_TEMP_RAM_BASE + sizeof(REMAP_CFG_MNG)), (void *)(&remap_cfg_mng_transfer), sizeof(REMAP_CFG_MNG));
#ifdef SUPPORT_COMMON_ADC_DRIVER
		ax_memcpy((void *)(RESET_BOOT_TEMP_RAM_BASE + 2 * sizeof(REMAP_CFG_MNG)), (void *)(&board_id), sizeof(u8));
#endif
		/* 2.2. clear .bss */
		ax_memset((void *)__bss_start, 0, (u32)__bss_end - (u32)__bss_start);

		/* 2.3. recover remap_cfg_mng_boot/remap_cfg_mng_transfer after clear .bss due to cann't do remap on reset boot process */
		ax_memcpy((void *)(&remap_cfg_mng_boot), (void *)RESET_BOOT_TEMP_RAM_BASE, sizeof(REMAP_CFG_MNG));
		ax_memcpy((void *)(&remap_cfg_mng_transfer), (void *)(RESET_BOOT_TEMP_RAM_BASE + sizeof(REMAP_CFG_MNG)), sizeof(REMAP_CFG_MNG));
#ifdef SUPPORT_COMMON_ADC_DRIVER
		ax_memcpy((void *)(&board_id), (void *)(RESET_BOOT_TEMP_RAM_BASE + 2 * sizeof(REMAP_CFG_MNG)), sizeof(u8));
#endif
		/* 3. get reset jump addr */
		g_reset_boot_flag = 1;
		//debug("\n[SBL reset boot line %d]: g_reset_boot_flag 0x%x, get dummy reg val 0x%x\n", __LINE__, g_reset_boot_flag, readl(RESET_JUMP_NOTIFY_ADDR));

		/* 4. reinit jump addr for rtos to sbl to support reset boot again */
		set_reset_jump_notify_addr((u32)(void *)main);
		set_reset_jump_notify_flag(0);
		//debug("[SBL reset boot line %d]: update dummy reg val 0x%x\n", __LINE__, readl(RESET_JUMP_NOTIFY_ADDR));

		/* 5. reset boot dependency: need reinit tmr32_4 to keep use xdelay() */
		timer_reset(DELAY_TMR32);
		delay_timer_init();
	} else {                          /* defalut boot */
		/* 1. relocate .data */
		ax_memcpy((void *)CONFIG_RESET_BOOT_RELOCATE_DATA_ADDR, (void *)__data_start, (u32)__data_end - (u32)__data_start);
		/* 2. init jump addr for rtos to sbl */
		set_reset_jump_notify_addr((u32)(void *)main);
		set_reset_jump_notify_flag(0);
		//debug("\n[SBL normal boot line %d]: update dummy reg val 0x%x\n", __LINE__, readl(RESET_JUMP_NOTIFY_ADDR));
	}
}
#endif

int boot_mbist_sw_init(void)
{
#ifdef SUPPORT_MBIST_SW
	if(0 == g_reset_boot_flag) {
		if(0 != mbist_sw()) {
			return BOOT_SW_MBIST_FAIL;
		}
		cpu_clk_config();
		wait_main_sys_ready();
	}
#endif
	return 0;
}

int boot_delay_init(void)
{
#ifdef SUPPORT_COMMON_ADC_DRIVER
	/* Parse board ID */
	if(0 == g_reset_boot_flag) {
		board_id = ax_adc_board_get();
	}
#endif
#ifdef DDRMC_INIT_EN
	wdt_protect_zone_lock();
	m57h_ddr_init();
	wdt_protect_zone_unlock();
#endif

	/* SBL init boot params to acore */
	init_boot_params_Acore();

#ifdef DDRMC_INIT_EN
	/* SBL transfer boot ddr info */
	struct ddr_ecc_info ddr_info;
	ddr_info_get(&ddr_info);
	transfer_boot_ddr_info((void *)&ddr_info);
#endif

	/* SBL transfer abort alarm status */
	transfer_abort_info();

	/* SBL clr abort alarm status */
	clear_abort_info();

	return 0;
}

int main(void)
{
	u32 download_info = 0;
#ifdef PRODUCT_SBL_BOOT
	char flash_type, chip_mode;
	int start_addr = 0;
	int ret_reset_boot = 0;
#endif
	int ret = 0;

#ifdef PRODUCT_SBL_BOOT
	reset_boot_prepare();
#endif

	ret = ck_rst_global_init();
	if(ret) {
		goto exit_basic_init;
	}
#ifndef BOARD_HAPS
	ret = cpu_clk_config();
	if(ret) {
		goto exit_basic_init;
	}
	ret = pinmux_global_init();
	if(ret) {
		goto exit_basic_init;
	}
#endif

	g_efuse_opt = get_efuse_opt();
	if (!(g_efuse_opt & BIT(UART0_DISABLE))) {
		console_init();
	}
	boot_log_buf_init();

	/* CFLUX: custom marker to confirm this SBL build is the one flashed */
	printf("\n\n******** NHRSL SBL (built %s %s) ********\n", __DATE__, __TIME__);

#ifdef DEBUG
	printf("\n\n========SBL============\n");
	printf("Compilation date: %s\n", __DATE__);
	printf("Compilation time: %s\n", __TIME__);
	if(1 == g_reset_boot_flag) {
		printf("========Reset Boot Process\n");
	}
#endif

	if(0 == g_reset_boot_flag) {
		/* make sure wdt resume to disabled after rom jump to sbl */
		wdt_disable(WWDT_BASE);
#if CONFIG_SBL_ENABLE_R5F_SPLIT_MODE
		if (r5f_split_mode_enable() != 0) {
			printf("Failed to enable R5F split mode\n");
		}
#endif

#if CONFIG_SBL_ENABLE_SECURE_MODE
		if(secure_mode_enable() != 0) {
			printf("Failed to enable secure mode\n");
		}
#endif

#ifdef PRODUCT_SBL_BOOT
#if CONFIG_BOOT_BIST_CHECK   /* check HW LBIST/MBIST */
		if(0 != boot_bist_check()) {
			goto exit_boot_bist_err;
		}
#endif

#if CONFIG_BOOT_FUSA_ENABLE   /* boot fusa enable/check*/
		if(0 != boot_fusa_enable_check(0 == (g_efuse_opt & BIT(SPLIT_MODE_ENABLE)))) {
			goto exit_boot_fusa_err;
		}
#endif
#endif
	}
#ifdef PRODUCT_SBL_DL
	boot_delay_init();
#endif

	flash_lock_init();

	boot_diag_acore_transfer_rtos_init();

	download_info = get_download_info();
#ifdef PRODUCT_SBL_BOOT
	if(DL_CHAN_UNKNOWN == download_info) {
	/* when ROM jump to SBL  in boot mode */
		/* SBL clr spi stat(0:1/4line, 1:8line) first when sbl flash boot */
		set_spi_stat(0);
		#ifdef CONFIG_MANAGE_AB
		/* SBL currently AB manages reuses ROM's AB, boot_stat flag will be updated when both Acore and autosar booted */
		#else
		/* SBL clr slot boot stat first  when rom->sbl successful*/
		set_boot_stat(0);
		#endif
		/* SBL clr ota r5f state when rom->sbl successful*/
		set_r5f_stat(0);
		/* SBL get boot mode from CHIPMODE register */
		chip_mode  = get_chip_mode();
		flash_type = get_boot_mode(chip_mode);
			/**
			FLASH_SAFETY_NOR			0
			FLASH_SAFETY_NAND_2K		1
			FLASH_SAFETY_NAND_4K		2
			FLASH_SAFETY_NAND_2KMP		3
			FLASH_SAFETY_NAND_4KMP		4
			FLASH_EMMC_DUAL_BOOT		7
			FLASH_NOR					8
			FLASH_NAND_2K				9
			FLASH_NAND_4K				10
			FLASH_NAND_2KMP				11
			FLASH_NAND_4KMP				12
			FLASH_EMMC_BOOT				13
			FLASH_EMMC					14
			FLASH_HYPER					15
			*/
#ifdef FLASH_TYPE_EMMC
		/* try optimize only_emmc_uda boot time */
		if ((FLASH_EMMC == flash_type) && (0 == g_reset_boot_flag))
			backup_emmc_host_regs();
#endif
		if((FLASH_EMMC_BOOT == flash_type) || (FLASH_EMMC_DUAL_BOOT == flash_type)) {
			g_flash_emmc_type = flash_type;
			flash_type = FLASH_EMMC;
		}
		start_addr = flash_boot(flash_type);
		if(start_addr > 0) {
			debug("flash boot successed: start_addr 0x%x, flash_type 0x%x, slot 0x%x\n", start_addr, flash_type, get_slot());

			/* Prepare transfer boot params to Run Rcore after finished flash_boot */
			init_boot_params_Rcore();
			transfer_abort_info_Rcore();

			/* Rcore release A core */
			main_core_release(start_addr);

			/* Rcore jump to autosar/baremetal/rtos */
			if(0 != last_jump_addr) {
				if(0 == g_reset_boot_flag) {
					if (g_efuse_opt & BIT(SPLIT_MODE_ENABLE)) {
						safety_slave_core_boot(CONFIG_BOOT_CORE1_VECT_ENTRY_ADDR, CONFIG_BOOT_CORE1_VECT_TABLE_SIZE);
					}
					config_remap_func(REMAP_FUNC_IPC_RUN, 0, CONFIG_REMAP_CORE0_IPC_PHY_ADDR, CONFIG_REMAP_CORE0_IPC_SIZE);
					if (g_efuse_opt & BIT(SPLIT_MODE_ENABLE)) {
						config_remap_func(REMAP_FUNC_IPC_RUN, 1, CONFIG_REMAP_CORE1_IPC_PHY_ADDR, CONFIG_REMAP_CORE1_IPC_SIZE);
					}
				}
				/* SBL transfer boot params to rcore last*/
				transfer_boot_params_Rcore();

				if(0 == g_reset_boot_flag) {
					jump_to_execute(last_jump_addr);
				} else {
					printf("Jump Reset Back\n\n");
					ret_reset_boot = 0;
					goto exit_reset_boot;
				}
			}
		} else {
			if(1 == g_reset_boot_flag) {
				ret_reset_boot = start_addr;
				goto exit_reset_boot;
			}
			#ifdef SUPPORT_MBIST_SW
			if(start_addr == BOOT_SW_MBIST_FAIL) {
				goto exit_boot_mbist_sw_err;
			}
			#endif
			#ifdef CONFIG_MANAGE_AB
			if(BOOT_AB_MANAGE_FAIL != start_addr) {
				wdt_reboot(WWDT_BASE);
			}
			#endif
		}
	}
#ifdef FLASH_TYPE_SD
	if((DL_CHAN_UNKNOWN != download_info) && (DL_CHAN_SD == download_info)) {
		wdt_setup(WWDT_BASE, 0, 0);
		sd_boot();
		wdt_setup(WWDT_BASE, 0, 1);
	}
#endif
#endif

#ifdef PRODUCT_SBL_DL
	if((DL_CHAN_UNKNOWN != download_info) && (DL_CHAN_SD != download_info)) {
	/* when ROM jump to SBL  in download mode */
		wdt_setup(WWDT_BASE, 0, 0);
		download_boot(download_info); /* this function should never return in normal case */
		wdt_setup(WWDT_BASE, 0, 1);
	}
#endif

#ifdef PRODUCT_SBL_BOOT
#if CONFIG_BOOT_BIST_CHECK
exit_boot_bist_err:
#endif
#ifdef SUPPORT_MBIST_SW
exit_boot_mbist_sw_err:
#endif
#if CONFIG_BOOT_FUSA_ENABLE
exit_boot_fusa_err:
#endif
	#if CONFIG_BOOT_ERROR_ALARM_ENABLE
	/* Output alarm message to console / IO / SPI here */
	#if CONFIG_BOOT_ERROR_ALARM_TO_IO
	boot_alarm_io();
	#endif
	#if CONFIG_BOOT_ERROR_ALARM_TO_SPI
	boot_alarm_spi();
	#endif
	#endif
#endif
exit_basic_init:
	while(1);

#ifdef PRODUCT_SBL_BOOT
exit_reset_boot:
	return ret_reset_boot;
#endif
}
