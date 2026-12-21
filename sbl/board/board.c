#include "common_spl.h"
#include "cmn.h"
#include "board.h"
#include "boot.h"
#include "wdt.h"
#include "trace.h"
#include "fdl_channel.h"
#include "printf.h"
#include "pinmux.h"
#include "gpio.h"
#include "dw_apb_spi.h"
#include "core.h"
#include "timer.h"
#include "remap.h"
#include "efuse_drv.h"
#include "secure.h"

#ifdef SUPPORT_COMMON_ADC_DRIVER
#include "ax_adc.h"
#endif
#include "rollback.h"
#if SUPPORT_SECURE_DEBUG
#include "secure_debug.h"
#endif

u32 g_efuse_opt;
boot_params_t *g_boot_params = (boot_params_t *)SYS_BOOT_PARA_ADDR;
boot_params_rcore_t *g_boot_params_rcore = (boot_params_rcore_t *)SYS_BOOT_PARA_RCORE_ADDR;

u32 g_reset_boot_flag = 0;

u32 g_rtos_rollback_version = 0;

u8 board_id = 0;

u32 get_chip_mode(void)
{
#if 1  /* default get method */
	return readl(TOP_CHIPMODE_GLB_SW);
#else  /* force mode for debug on haps */
	//return 0x0;                            //download
	//return ((1u<<4) | FLASH_SAFETY_NOR);   //boot  safety_nor W25Q
	//return ((1u<<4) | FLASH_NAND_4K);      //boot  main_nand  W35N
	return ((1u<<4) | FLASH_EMMC);           //boot  emmc_uda
	//return ((1u<<4) | FLASH_EMMC_BOOT);    //boot  emmc_boot
#endif
}

u32 flash_sd_or_dl_mode(u32 chip_mode)
{
	if ((chip_mode & DOWNLOAD_MASK) == DOWNLOAD_MODE)
		return FLASH_SD_OR_DL;
	return 0;
}

u32 get_boot_mode(u32 chip_mode)
{
	return  (chip_mode & FLASH_BOOT_MASK);
}

u32 get_efuse_opt(void)
{
	u32 opt = 0;

	if ((readl(BOND_OPT0) & OPT0_USB_DISABLE_MASK) ||
		((readl(BOND_OPT1) & OPT1_USB_DOWNLOAD_DISABLE_MASK))) {
		opt |= BIT(USB_DOWNLOAD_DISABLE);
	}

	if (readl(BOND_OPT0) & OPT0_UART0_DISABLE_MASK) {
		opt |= (BIT(UART0_DISABLE) | BIT(UART0_DOWNLOAD_DISABLE));
	}

	if (readl(BOND_OPT1) & OPT1_UART0_DOWNLOAD_DISABLE_MASK) {
		opt |= BIT(UART0_DOWNLOAD_DISABLE);
	}

	if ((readl(BOND_OPT1) & OPT1_CAN6_DISABLE_MASK) ||
		((readl(BOND_OPT1) & OPT1_CAN6_DOWNLOAD_DISABLE_MASK))) {
		opt |= BIT(CAN6_DOWNLOAD_DISABLE);
	}

	if (readl(BOND_OPT1) & OPT1_SD_DOWNLOAD_DISABLE_MASK) {
		opt |= BIT(SD_DOWNLOAD_DISABLE);
	}

	if ((readl(BOND_OPT1) & OPT1_CPU_CLK_UP_DIS_MASK)) {
		opt |= BIT(CPU_CLK_UP_DIS);
	}

	if (readl(BOND_OPT0) & OPT0_SPLIT_MODE_MASK) {
		opt |= BIT(SPLIT_MODE_ENABLE);
	}

	return opt;
}

void wait_main_sys_ready(void)
{
	u32 old_stat = 0;

	if (readl(MAIN_READY)) {
		main_vdet_config();
		return ;
	}
	if(0 == g_reset_boot_flag) {
		old_stat = readl(WWDT_BASE);
		wdt_setup(WWDT_BASE, 0, 1);
	}
	while (!(readl(MAIN_READY)));
	if(0 == g_reset_boot_flag) {
		wdt_setup(WWDT_BASE, 0, old_stat);
	}
	main_vdet_config();
}

void wait_main_core_ready(void)
{
	u32 old_stat = 0, data = 0;

	wait_main_sys_ready();

	/* other check for A core: common_sys pmu's pwr_state(cpu) to STATE_IDLE  */
	data = readl(COMMON_SYS_PMU_GLB_BASE + COMMON_SYS_PMU_PWR_STATE);
	if (0 == (data&0xf)) {
		return ;
	}

	if(0 == g_reset_boot_flag) {
		old_stat = readl(WWDT_BASE);
		wdt_setup(WWDT_BASE, 0, 1);
	}
	while(0 != (data&0xf)) {
		data = readl(COMMON_SYS_PMU_GLB_BASE + COMMON_SYS_PMU_PWR_STATE);
	}
	if(0 == g_reset_boot_flag) {
		wdt_setup(WWDT_BASE, 0, old_stat);
	}
}

void init_boot_params_Acore(void)
{
	memset((void *)g_boot_params, 0, sizeof(boot_params_t));
}

int fill_boot_params_Acore(BOOT_PARAMS_TYPE boot_params_type, u32 boot_params_data)
{
	int ret = 0;

	switch(boot_params_type) {
		case BOOT_PARAMS_BOARD_ID:
			g_boot_params->board_id = boot_params_data;
			break;
		case BOOT_PARAMS_MCU_SLOT:
			g_boot_params->mcu_slot = boot_params_data;
			break;
		case BOOT_PARAMS_FDL_CHG_BAUD:
			g_boot_params->fdl_chg_baud = boot_params_data;
			break;
		case BOOT_PARAMS_SAFETY_ABORT_ALARM:
			g_boot_params->safety_abort_alarm = boot_params_data;
			break;
		case BOOT_PARAMS_TOP_ABORT_ALARM:
			g_boot_params->top_abort_alarm = boot_params_data;
			break;
		case BOOT_PARAMS_MTDPARTS:
			memcpy(g_boot_params->mtdparts, (void *)boot_params_data, sizeof(g_boot_params->mtdparts));
			break;
		case BOOT_PARAMS_ANTIROLLBACK:
			memcpy(g_boot_params->rollback_buf, (void *)(boot_params_data + ROLLBACK_BUF_MAX_SIZE - sizeof(g_boot_params->rollback_buf)), sizeof(g_boot_params->rollback_buf));
			break;
		case BOOT_PARAMS_DEBUGPOLICY:
			memcpy(g_boot_params->debugpolicy, (void *)boot_params_data, sizeof(g_boot_params->debugpolicy));
			break;
		case BOOT_PARAMS_DDR_INFO:
			memcpy(&(g_boot_params->ddr_info), (void *)boot_params_data, sizeof(g_boot_params->ddr_info));
			break;
		default:
			printf("failed to get input boot_params_type 0x%x boot_params_data 0x%x\n", boot_params_type, boot_params_data);
			ret = -1;
			break;
	}

	return ret;
}

static int transfer_boot_params_Acore(void)
{
	u32 calc_crc32 = 0;
	int ret = 0;

	/* trasfer board_id to main core on boot/donwload stage */
#ifdef SUPPORT_COMMON_ADC_DRIVER
	/* Parse board ID */
	if(0U == board_id) {
		printf("Get board id failed\n");
	} else {
		ret = fill_boot_params_Acore(BOOT_PARAMS_BOARD_ID, (u32)board_id);
		if(ret) {
			printf("failed to fill board id 0x%x to boot params\n", board_id);
		}
	}
#endif

	/* trasfer mcu_slot to main core on boot stage */
#ifdef PRODUCT_SBL_BOOT
#ifdef CONFIG_MANAGE_AB
	ret = fill_boot_params_Acore(BOOT_PARAMS_MCU_SLOT, get_slot());
	if(ret) {
		printf("failed to fill mcu slot to boot params\n");
	}
#endif
#endif

	/* trasfer xx to main core on xx stage */


	/* fill crc32 to trasfer boot params last */
	calc_crc32 = crc32(0, (void *)g_boot_params, sizeof(boot_params_t));
	g_boot_params->crc32 = calc_crc32;

#if 0 //#ifdef DEBUG
	printf("Debug: dump boot params here\n");
	dump_reg((unsigned int)g_boot_params, sizeof(boot_params_t));
#endif

	return 0;
}

int main_core_release(int boot_addr)
{
	u32 addr = 0, data = 0;

	wait_main_core_ready();

	/* SBL transfer boot params to acore last*/
	transfer_boot_params_Acore();

	/* Reconfigure Main core0 reset entry addr */
	data = boot_addr;
	addr = CPU_SYS_GLB_BASE + CPU_GLB_CA55_RVBARADDR0_1;
	writel(data, addr);
	addr = CPU_SYS_GLB_BASE + CPU_GLB_CA55_RVBARADDR1_l;
	writel(data, addr);
	addr = CPU_SYS_GLB_BASE + CPU_GLB_CA55_RVBARADDR2_l;
	writel(data, addr);
	addr = CPU_SYS_GLB_BASE + CPU_GLB_CA55_RVBARADDR3_l;
	writel(data, addr);

	/* Release Main core0 reset */
	addr = CPU_SYS_GLB_BASE + CA55_CORE_SW_RST;
	data = readl(addr);
	data |= BIT(3) | BIT(2) | BIT(1);
	data &= ~BIT(0);
#if defined(PRODUCT_SBL_BOOT) && !defined (SUPPORT_ATF)
	data &= ~(BIT(1) | BIT(2) | BIT(3));
#endif
	writel(data, addr);

	/* Safety software wakes up A55 to address the issue where A55 may fail to start after performing hardware BIST */
	writel(BIT(0), SAFETY_PMU_MCU_WAKEUP_CPU_SET);

	printf("Release Acore\n");
	return 0;
}

void init_boot_params_Rcore(void)
{
	memset((void *)g_boot_params_rcore, 0, sizeof(boot_params_rcore_t));
}

int fill_boot_params_Rcore(BOOT_PARAMS_RCORE_TYPE boot_params_type, u32 boot_params_data)
{
	int ret = 0;

	switch(boot_params_type) {
		case BOOT_PARAMS_RCORE_SAFETY_ABORT_ALARM:
			g_boot_params_rcore->safety_abort_alarm = boot_params_data;
			break;
		case BOOT_PARAMS_RCORE_TOP_ABORT_ALARM:
			g_boot_params_rcore->top_abort_alarm = boot_params_data;
			break;
		case BOOT_PARAMS_RCORE_REMAP_CONFIG:
			memcpy(g_boot_params_rcore->remap_config, (void *)boot_params_data, sizeof(g_boot_params_rcore->remap_config));
			break;
		case BOOT_PARAMS_RCORE_SAFETY_PARTITIONS:
			memcpy(g_boot_params_rcore->safety_partitions, (void *)boot_params_data, safety_partitions_size*sizeof(struct storage_partition));
			break;
		case BOOT_PARAMS_RCORE_RTOS_ROLLBACK_VERSION:
			g_boot_params_rcore->rtos_rollback_version = boot_params_data;
			break;
		default:
			printf("failed to get input rcore boot_params_type 0x%x boot_params_data 0x%x\n", boot_params_type, boot_params_data);
			ret = -1;
			break;
	}

	return ret;
}

int transfer_abort_info_Rcore(void)
{
	int ret = 0;

	/* reset test */
	printf("\nSBL reset\n");

	ret = fill_boot_params_Rcore(BOOT_PARAMS_RCORE_SAFETY_ABORT_ALARM, g_boot_params->safety_abort_alarm);
	if(ret) {
		printf("failed to fill safety abort alarm to rcore boot params rcore\n");
	}

	ret = fill_boot_params_Rcore(BOOT_PARAMS_RCORE_TOP_ABORT_ALARM, g_boot_params->top_abort_alarm);
	if(ret) {
		printf("failed to fill top abort alarm to rcore boot params rcore\n");
	}

	return 0;
}

int transfer_boot_params_Rcore(void)
{
	u32 calc_crc32 = 0;
	int ret = 0;

	/* trasfer remap config to Run core */
	ret = fill_boot_params_Rcore(BOOT_PARAMS_RCORE_REMAP_CONFIG, (u32)(&remap_cfg_mng_transfer));
	if(ret) {
		printf("failed to fill remap config to rcore boot params\n");
	}

	/* trasfer safety partitions to Run core */
	ret = fill_boot_params_Rcore(BOOT_PARAMS_RCORE_SAFETY_PARTITIONS, (u32)(&safety_partitions));
	if(ret) {
		printf("failed to fill safety partitions to rcore boot params\n");
	}
	ret = fill_boot_params_Rcore(BOOT_PARAMS_RCORE_RTOS_ROLLBACK_VERSION, g_rtos_rollback_version);
	if(ret) {
		printf("failed to fill rtos rollback version 0x%x to Rcore\n", g_rtos_rollback_version);
	}

	/* fill magic to trasfer boot params for rcore */
	g_boot_params_rcore->magic = BOOT_PARAMS_RCORE_MAGIC;
	//g_boot_params_rcore->rtos_rollback_version = 123; /* default value */

	/* fill crc32 to trasfer boot params for rcore last */
	calc_crc32 = crc32(0, (void *)g_boot_params_rcore, sizeof(boot_params_rcore_t));
	g_boot_params_rcore->crc32 = calc_crc32;

#if 0 //#ifdef DEBUG
	printf("Debug: dump boot params to rcore here\n");
	dump_reg((unsigned int)g_boot_params_rcore, sizeof(boot_params_rcore_t));
#endif

	return 0;
}

int safety_slave_core_boot(u32 vect_entry_addr, u32 vect_table_size)
{
	u32 data = 0, addr = 0;

	/* 1. release core1's reset(Bit1 r5f1_sw_rst / Bit3 r5f1_dbg_sw_rst) */
	data = readl(CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST0);
	data &= ~BIT(1);
	data &= ~BIT(3);
	writel(data, CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST0);

	/* 2. copy core1's vect to core1's TCMA */
	for(addr = SYS_MCU1_SLV_TCMA_BASE; addr < (SYS_MCU1_SLV_TCMA_BASE + SYS_MCU1_TCMA_SIZE); addr+=4) {
		writel(0x0, addr);
	}
	ax_memcpy((void *)SYS_MCU1_SLV_TCMA_BASE, (void *)vect_entry_addr, vect_table_size);

	debug("Boot safety core1 prepare done\n");

	/* Notice: This step3 need to be done by the OS vendor in AutoSAR slave core boot process */
	/* 3. release core1's Halt(Bit17 nCPUHALT1) */
	#if 0
	data = readl(GLB_AON_BASE + GLB_AON_R5F_F1);
	data |= BIT(17);
	writel(data, GLB_AON_BASE + GLB_AON_R5F_F1);
	#endif

	return 0;
}

void jump_to_execute(u32 start_addr)
{
	jump_ptr_t jump = (jump_ptr_t)(ulong)start_addr;

	printf("Jump Next\n");
	/* comment wtd enabled before jump: considering that RTOS(mcal) cannot guarantee whether mcal wdg is enabled*/
	/* wdt_setup(WWDT_BASE, 0, 1); */

	jump();
}

void wait_ocm_ready(void)
{
	u32 old_stat = 0;

	if (readl(OCM_STAT) & BIT(OCM_INIT_DONE))
		return ;
	if(0 == g_reset_boot_flag) {
		old_stat = readl(WWDT_BASE);
		wdt_setup(WWDT_BASE, 0, 1);
	}
	while (!(readl(OCM_STAT) & BIT(OCM_INIT_DONE)));
	if(0 == g_reset_boot_flag) {
		wdt_setup(WWDT_BASE, 0, old_stat);
	}
}

void set_swdate_info(u32 val, u32 shift, u32 mask)
{
	writel(mask << shift, SW_DATA0_CLR);
	if (val)
		writel(val << shift, SW_DATA0_SET);
}

u32 get_boot_stat(void)
{
	return !!(readl(SW_DATA0) & BIT(BOOT_STAT));
}

void set_boot_stat(u32 val)
{
	set_swdate_info(!!val, BOOT_STAT, 1);
}

void set_r5f_stat(u32 val)
{
	set_swdate_info(!!val, R5F_SUCCESS, 1);
}

u32 get_slot(void)
{
	return !!(readl(SW_DATA0) & BIT(SLOT));
}

void set_slot(u32 val)
{
	set_swdate_info(!!val, SLOT, 1);
}

u32 get_boot_err_times(void)
{
	return ((readl(SW_DATA0) >> BOOT_ERR_TIMES) & 0x3);
}

void boot_err_times_inc(void)
{
	u32 val = (get_boot_err_times() + 1) & 0x3;
	set_swdate_info(val, BOOT_ERR_TIMES, 0x3);
}

/* sync from ROM last commit(50e9daee71ce13f56d5b87041de0d8023efa07fd) */
/* val == 1 is 8-line spi */
void set_spi_stat(u32 val)
{
	writel(1 << SPI_STAT, SAFETY_GLB_AON_SW_INFO_CLR);
	if (val)
		writel(1 << SPI_STAT, SAFETY_GLB_AON_SW_INFO_SET);
}

u32 get_spi_stat(void)
{
	return !!(readl(SAFETY_GLB_AON_SW_INFO) & BIT(SPI_STAT));
}

void set_download_info(u32 val)
{
	val &= 0x7;
	writel(0x7 << DOWNLOAD_CHAN_INFO, SAFETY_GLB_AON_SW_INFO_CLR);
	if (val)
		writel(val << DOWNLOAD_CHAN_INFO, SAFETY_GLB_AON_SW_INFO_SET);
}

u32 get_download_info(void)
{
	return ((readl(SAFETY_GLB_AON_SW_INFO) >> DOWNLOAD_CHAN_INFO) & 0x7);
}

u32 get_reset_jump_notify_flag(void)
{
	return (readl(RESET_JUMP_NOTIFY_ADDR) & RESET_JUMP_NOTIFY_FLAG_MASK) >> RESET_JUMP_NOTIFY_FLAG_SHIFT;
}
void set_reset_jump_notify_flag(u32 val)
{
	val &= 0x1;
	writel(RESET_JUMP_NOTIFY_FLAG_MASK, RESET_JUMP_NOTIFY_CLR_ADDR);
	if (val)
		writel(val << RESET_JUMP_NOTIFY_FLAG_SHIFT, RESET_JUMP_NOTIFY_SET_ADDR);
}
u32 get_reset_jump_notify_addr(void)
{
	return (readl(RESET_JUMP_NOTIFY_ADDR) & RESET_JUMP_NOTIFY_ADDR_MASK) >> RESET_JUMP_NOTIFY_ADDR_SHIFT;
}
void set_reset_jump_notify_addr(u32 val)
{
	val &= RESET_JUMP_NOTIFY_ADDR_MASK;
	writel(RESET_JUMP_NOTIFY_ADDR_MASK, RESET_JUMP_NOTIFY_CLR_ADDR);
	if (val)
		writel(val << RESET_JUMP_NOTIFY_ADDR_SHIFT, RESET_JUMP_NOTIFY_SET_ADDR);
}

u32 get_boot_ab_manage_loop_cnt(void)
{
	return ((readl(SW_DATA1) >> SW_DATA1_SHIFT_AB_MANAGE_LOOP_CNT) & 0xffff);
}

void boot_ab_manage_loop_cnt_inc(void)
{
	u32 val = (get_boot_ab_manage_loop_cnt() + 1) & 0xffff;
	writel(0xffff << SW_DATA1_SHIFT_AB_MANAGE_LOOP_CNT, SW_DATA1_CLR);
	if (val)
		writel(val << SW_DATA1_SHIFT_AB_MANAGE_LOOP_CNT, SW_DATA1_SET);
}

int transfer_boot_ddr_info(void *boot_ddr_info)
{
	int ret = 0;

	ret = fill_boot_params_Acore(BOOT_PARAMS_DDR_INFO, (u32)boot_ddr_info);
	if(ret) {
		printf("failed to fill boot ddr info to boot params\n");
	}
	return 0;
}

static u32 get_last_abort_info(void)
{
	return ((readl(SW_DATA0) >> ABORT_INFO) & 0x7f);
}

static void set_last_abort_info(u32 data)
{
	set_swdate_info(data, ABORT_INFO, 0x3f);
}

static u32 get_safety_abort_info(void)
{
	u32 data = 0;
	u32 last_data = 0;

	last_data = get_last_abort_info();
	data = readl(SAFETY_GLB_AON_SAFETY_RST_ALARM);
	if (last_data == data) {
		// last_data == 0  -> 冷启动
		// last_data != 0 -> 这一次复位和上一次复位原因一样
		return data;
	} else {
		if (last_data == 0) {
			// 第一次非冷启动复位
			set_last_abort_info(data);
		}
		// last_data == 0 -> 不存在这种情况
		// last_data != 0 -> data & ~last_data = data 清除上一次的 bit
		return data & ~last_data;
	}
}

static void clear_safety_abort_info(void)
{
	u32 last_data = get_last_abort_info();

	// last_data == 0 -> 全清
	// last_data != 0 -> 除上一次置位的bit全清
	last_data = ~last_data & 0x7f;

	writel(last_data, SAFETY_GLB_AON_SAFETY_RST_CTRL_SET);
	writel(last_data, SAFETY_GLB_AON_SAFETY_RST_CTRL_CLR);
}

int transfer_abort_info(void)
{
	int ret = 0;
	u32 data = 0;

	data = get_safety_abort_info();
	ret = fill_boot_params_Acore(BOOT_PARAMS_SAFETY_ABORT_ALARM, data);
	if(ret) {
		printf("failed to fill safety abort alarm 0x%x to boot params\n", data);
	}
	debug("transfer safety abort info 0x%x\n", data);

	data = readl(TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_ABORT_ALARM);
	ret = fill_boot_params_Acore(BOOT_PARAMS_TOP_ABORT_ALARM, data);
	if(ret) {
		printf("failed to fill top abort alarm 0x%x to boot params\n", data);
	}
	debug("transfer top abort info 0x%x\n", data);

	return 0;
}

void clear_abort_info(void)
{
	u32 data_top_clr = 0;

	data_top_clr = TOP_ABORT_WDT3_CLR | TOP_ABORT_WDT2_CLR | TOP_ABORT_WDT1_CLR | TOP_ABORT_WDT0_CLR | TOP_ABORT_SAFETY_HW_CLR | TOP_ABORT_SAFETY_SW_CLR | TOP_ABORT_MAIN_SW_CLR;
	clear_safety_abort_info();

	writel(data_top_clr, TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_ABORT_CFG_SET);
	writel(BIT(0), TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_FAULT_TOP_POR_CTRL_SET);

	writel(data_top_clr, TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_ABORT_CFG_CLR);
	writel(BIT(0), TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_FAULT_TOP_POR_CTRL_CLR);
}

int cpu_clk_config(void)
{
#if CONFIG_CLK_FULL_INCREASE
	/* safety sys:  clk_safe_r5f_sel: safe_fab_pll_600m(ROM) --> safe_rpll_996m(SBL) */
	writel(CLK_SAFE_R5F_SEL_MASK,            SAFETY_WRAP_CLK_MUX_0_CLR);
	writel((CLK_SAFE_R5F_SEL_SAFE_RPLL_996M << CLK_SAFE_R5F_SEL_OFFSET), SAFETY_WRAP_CLK_MUX_0_SET);

#if UART_BASE_CLK == 200000000
	uart_base_clk_adjust_wait(CONSOLE_BASE);
	/* safety sys:  clk_safe_ser_sel: safe_fab_pll_24m(ROM) --> safe_fab_pll_200m(SBL clk_safe_ser: uart/i2c/spi) */
	writel(CLK_SAFE_SER_SEL_MASK,            SAFETY_WRAP_CLK_MUX_0_CLR);
	writel((CLK_SAFE_SER_SEL_SAFE_FAB_PLL_200M << CLK_SAFE_SER_SEL_OFFSET), SAFETY_WRAP_CLK_MUX_0_SET);
#endif

	/* top sys:     pclk_top_sel: fab_pll_100m(ROM)          --> fab_pll_200m(SBL) */
	writel(PCLK_TOP_SEL_MASK,            COMM_CLK_RST_CFG_CLK_MUX_0_CLR);
	writel((PCLK_TOP_SEL_FAB_PLL_200M << PCLK_TOP_SEL_OFFSET), COMM_CLK_RST_CFG_CLK_MUX_0_SET);

	/* top sys:     aclk_top2_sel: epll_500m(ROM)            --> fab_pll_600m(SBL) */
	writel(ACLK_TOP2_SEL_MASK,            COMM_CLK_RST_CFG_CLK_MUX_0_CLR);
	writel((ACLK_TOP2_SEL_FAB_PLL_600M << ACLK_TOP2_SEL_OFFSET), COMM_CLK_RST_CFG_CLK_MUX_0_SET);

	/* top sys:     aclk_top1_sel: fab_pll_24m(default)            --> fab_pll_800m(SBL) */
	writel(ACLK_TOP1_SEL_MASK,            COMM_CLK_RST_CFG_CLK_MUX_0_CLR);
	writel((ACLK_TOP1_SEL_FAB_PLL_800M << ACLK_TOP1_SEL_OFFSET), COMM_CLK_RST_CFG_CLK_MUX_0_SET);

	/* top sys:     aclk_top0_sel: epll_500m(ROM)            --> fab_pll_600m(SBL) */
	writel(ACLK_TOP0_SEL_MASK,            COMM_CLK_RST_CFG_CLK_MUX_0_CLR);
	writel((ACLK_TOP0_SEL_FAB_PLL_600M << ACLK_TOP0_SEL_OFFSET), COMM_CLK_RST_CFG_CLK_MUX_0_SET);

	/* periph sys:  clk_periph_glb_sel: fab_pll_300m(ROM)    --> fab_pll_400m(SBL) */
	writel(CLK_PERIPH_GLB_SEL_MASK,            PERIPH_SYS_CK_RST_CLK_MUX_0_CLR);
	writel((CLK_PERIPH_GLB_SEL_FAB_PLL_400M << CLK_PERIPH_GLB_SEL_OFFSET), PERIPH_SYS_CK_RST_CLK_MUX_0_SET);

	/* flash sys:   clk_flash_glb_sel:  fab_pll_300m(ROM)    --> fab_pll_400m(SBL) */
	writel(CLK_FLASH_GLB_SEL_MASK,            FLASH_SYS_CK_RST_MUX0_CLR);
	writel((CLK_FLASH_GLB_SEL_FAB_PLL_400M << CLK_FLASH_GLB_SEL_OFFSET), FLASH_SYS_CK_RST_MUX0_SET);

	/* NPU sys:  clk_nn_glb_sel: fab_pll_24m -> fab_pll_200m, clk_nn_ocm_sel: fab_pll_24m -> fab_pll_800m, clk_nn_fab_sel: fab_pll_24m -> npu_pll_996m */
	writel(CLK_NN_GLB_SEL_MASK,            NPU_SYS_CLK_RST_CLK_MUX0_CLR);
	writel((CLK_NN_GLB_SEL_FAB_PLL_200M << CLK_NN_GLB_SEL_OFFSET), NPU_SYS_CLK_RST_CLK_MUX0_SET);

	writel(CLK_NN_OCM_SEL_MASK,            NPU_SYS_CLK_RST_CLK_MUX0_CLR);
	writel((CLK_NN_OCM_SEL_FAB_PLL_800M << CLK_NN_OCM_SEL_OFFSET), NPU_SYS_CLK_RST_CLK_MUX0_SET);

	writel(CLK_NN_FAB_SEL_MASK,            NPU_SYS_CLK_RST_CLK_MUX0_CLR);
	writel((CLK_NN_FAB_SEL_NPU_PLL_996M << CLK_NN_FAB_SEL_OFFSET), NPU_SYS_CLK_RST_CLK_MUX0_SET);
#if HSM_CLK_RST_ENABLE
	/* clk_safe_ce_sel: safe_fab_pll_600m */
	writel(CLK_SAFE_CE_SEL_MASK,            SAFETY_WRAP_CLK_MUX_0_CLR);
	writel((CLK_SAFE_CE_SEL_SAFE_FAB_PLL_600M << CLK_SAFE_CE_SEL_OFFSET), SAFETY_WRAP_CLK_MUX_0_SET);
#endif
#endif

	return 0;
}

u32 get_emmc_voltage(void)
{
	u32 val;

	val = readl(PIN_MUX_G9_VDET_RO0);
	/* 0: 3.3V   1: 1.8V */
	if (val & BIT(0)) { //3.3v
		return 0;
	} else { //1.8v
		return 1;
	}
}

void safety_vdet_config(void)
{
	u32 val;

	/* safety pinreg sw reset clr */
	writel(BIT(SAFETY_TOP_PINREG_SHIIT), SAFETY_TOP_PINREG_PRESET_CLR);
	/* safety pinreg clk eb set */
	writel(BIT(SAFETY_TOP_PINREG_SHIIT), SAFETY_TOP_PINREG_EB_SET);

	val = readl(PIN_MUX_G2_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G2_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G2_PINCTRL_SET);
	}

	val = readl(PIN_MUX_G3_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G3_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G3_PINCTRL_SET);
	}

	val = readl(PIN_MUX_G5_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G5_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G5_PINCTRL_SET);
	}

	val = readl(PIN_MUX_G6_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G6_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G6_PINCTRL_SET);
	}

	trace(EDA, EDA_SAFETY_VDET_DONE);
	return;
}

void main_vdet_config(void)
{
	u32 val;
	/* periph pinreg sw reset clr */
	writel(BIT(PCLK_PERIPH_PINREG_RST_SHIFT), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
	/* periph pinreg clk eb set */
	writel(BIT(PCLK_PERIPH_PINREG_EB_SHIFT), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);

	/* flash pinmux sw reset clr */
	writel(BIT(PCLK_FLASH_PINMUX_RST_SHIFT), FLASH_SYS_CK_RST_SW_RST0_CLR);
	/* flash pinmux clk eb set */
	writel(BIT(PCLK_FLASH_PINMUX_EB_SHIFT), FLASH_SYS_CK_RST_G_EB_SET);

	// /* isp pinmux clk eb set */
	#ifndef BOARD_HAPS
	/* isp pinmux sw reset clr */
	writel(BIT(SEN_PINMUX_RST_SHIFT), SEN_CK_RST_CFG_SW_RST_0_CLR);
	/* isp pinmux clk eb set */
	writel(BIT(SEN_PINMUX_EB_SHIFT), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
	#endif

	val = readl(PIN_MUX_G7_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G7_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G7_PINCTRL_SET);
	}

	val = readl(PIN_MUX_G8_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G8_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G8_PINCTRL_SET);
	}

	val = readl(PIN_MUX_G9_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G9_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G9_PINCTRL_SET);
	}
	#ifndef BOARD_HAPS
	val = readl(PIN_MUX_G10_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G10_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G10_PINCTRL_SET);
	}
	#endif
	val = readl(PIN_MUX_G11_VDET_RO0);
	if (val & BIT(0)) { //3.3v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G11_PINCTRL_CLR);
	} else { //1.8v
		writel(PIM_MUX_PIN_CTRL_VDET_MASK, PIN_MUX_G11_PINCTRL_SET);
	}
	trace(EDA, EDA_MAIN_VDET_DONE);
	return;
}

/* ck/rst global init for sbl */
int ck_rst_global_init(void)
{
	/*  safety sys ck/rst init:
			rtl default done:       uart_0, tmr32_4, wwdt_4, can_6, pinreg(pin_reg_g0/1/2/3/4/5/6), axera_gpio_1/2/3
									qspi, axera_dma_per_2, axera_dma_1, gzip,    efs_ctrl_0/1
			sw(in driver) to init:  ce(CE has timing requirements, should be controled in ce driver)
			sw(here)      to init:  adc, spi_m_1/2/3/4/6
		flash sys ck/rst init:
			rtl default done:       pinmux(pin_reg_g8/9), axera_gpio_6
									ospi, axera_dma_per_0,    emmc,sd
		periph sys ck/rst init
			rtl default done:       pinreg(pin_reg_g7/11), axera_gpio_4/5,    usb2_phy
			sw(in driver) to init:  usb2_ctrl(usb has timing requirements, should be controled in usb driver)
	*/
	int ret = 0;

	/* safety sys: adc  clock gate enable / reset ctrl*/
	writel(BIT(7) | BIT(8), SAFETY_WRAP_CLK_G_EB_3_SET);
	writel(BIT(18) | BIT(19), SAFETY_WRAP_SW_RST_3_CLR);

#ifdef SPI_BASE
	/* safety sys: spi_m  clock gate enable / reset ctrl*/
	switch (SPI_BASE) {
	case SPI1_BASE:
		writel(BIT(7) | BIT(6), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(17) | BIT(16), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case SPI2_BASE:
		writel(BIT(9) | BIT(8), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(19) | BIT(18), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case SPI3_BASE:
		writel(BIT(11) | BIT(10), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(21) | BIT(20), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case SPI4_BASE:
		writel(BIT(13) | BIT(12), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(23) | BIT(22), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case SPI6_BASE:
		writel(BIT(15) | BIT(14), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(25) | BIT(24), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	default:
		ret = -1;
		break;
	}
#endif

#if (WWDT_BASE == WWDT5_BASE)
	writel(BIT(4) | BIT(6), SAFETY_WRAP_CLK_G_EB_3_SET);
	writel(BIT(15) | BIT(17), SAFETY_WRAP_SW_RST_3_CLR);
#endif

#ifdef HWSPINLOCK_BASE
	writel(BIT(20), SAFETY_WRAP_SW_RST_2_CLR);
	writel(BIT(10), SAFETY_WRAP_CLK_G_EB_2_SET);
#endif

#if HSM_CLK_RST_ENABLE
	//pclk_safe_ce,clk_safe_ce_cnt,clk_safe_ce
	writel(BIT(9)|BIT(10)|BIT(11), SAFETY_WRAP_CLK_G_EB_3_SET);
	// main_rst
	writel(BIT(7), SAFETY_WRAP_SW_RST_0_CLR);
	udelay(1);
	//sw_prst, cnt_sw_rst, sw_rst, soft_sw_rst
	writel((BIT(4)|BIT(5)|BIT(6)|BIT(8)), SAFETY_WRAP_SW_RST_0_CLR);
#endif

#if MBOX_CLK_RST_ENABLE
	writel(BIT(19), SAFETY_WRAP_SW_RST_2_CLR);
	writel(BIT(9), SAFETY_WRAP_CLK_G_EB_2_SET);
#endif

	return ret;
}

void hwspinlock_reboot_process(void) {
	writel(BIT(20), SAFETY_WRAP_SW_RST_2_SET);
	writel(BIT(20), SAFETY_WRAP_SW_RST_2_CLR);
}

/* pinmux global init for sbl */
int pinmux_global_init(void)
{
	int ret = 0;
	char flash_type = 0;

	ret = pinmux_init(PINMUX_INIT_SEL_BASIC);
	if (ret < 0) {
		return ret;
	}

	if(DL_CHAN_UNKNOWN == get_download_info()) {
		flash_type = get_boot_mode(get_chip_mode());
		switch (flash_type) {
			case FLASH_EMMC:
			case FLASH_EMMC_BOOT:
			case FLASH_EMMC_DUAL_BOOT:
				ret = pinmux_init(PINMUX_INIT_SEL_EMMC);  /* PIN notice: Either ospi or emmc (emmc here) */
				if (ret < 0) {
					return ret;
				}
				break;
			case FLASH_NOR:
			case FLASH_NAND_2K:
			case FLASH_NAND_4K:
			case FLASH_NAND_2KMP:
			case FLASH_NAND_4KMP:
			case FLASH_HYPER:
				ret = pinmux_init(PINMUX_INIT_SEL_OSPI);   /* PIN notice: Either ospi or emmc (ospi here) */
				if (ret < 0) {
					return ret;
				}
				break;
			case FLASH_SAFETY_NOR:
			case FLASH_SAFETY_NAND_2K:
			case FLASH_SAFETY_NAND_4K:
			case FLASH_SAFETY_NAND_2KMP:
			case FLASH_SAFETY_NAND_4KMP:
				 ret = pinmux_init(PINMUX_INIT_SEL_QSPI);
				 if (ret < 0) {
					return ret;
				}
				break;
			default:
				break;
		}
	}

	return 0;
}

int pmu_global_init(void)
{
	/* mark to do: wait IP(PMU) owner to complete */

	return 0;
}

void flash_lock_init(void)
{
	writel(0x0U, FLS_RAM_LOCK_ADDR);
}

void boot_diag_acore_transfer_rtos_init(void)
{
	writel(0x0U, SW_DATA5);
	writel(0x0U, SW_DATA6);
}

#ifdef PRODUCT_SBL_BOOT

#if CONFIG_BOOT_ERROR_ALARM_ENABLE
#if CONFIG_BOOT_ERROR_ALARM_TO_IO
int boot_alarm_io(void)
{
	u8  io_data = gpio_low;
	int ret = 0;

	ret = gpio_set_mode(GPIO(3,18), gpio_mode_output);
	if(ret) {
		return ret;
	}
	ret = gpio_set_value(GPIO(3,18), io_data);
	if(ret) {
		return ret;
	}

	debug("boot alarm io, set %d\n", io_data);
	return 0;
}
#endif

#if CONFIG_BOOT_ERROR_ALARM_TO_SPI
int boot_alarm_spi(void)
{
	u32 spi_base  = 0;
	u8  send_data = 0;
	u8  recv_data = 0;
	int ret = 0;
	struct spi_transfer_info usr_ts;

	spi_base = SPI_BASE;
	send_data = 0x55;
	recv_data = 0;

	usr_ts.tx_buf = &send_data;
	usr_ts.rx_buf = &recv_data;
	usr_ts.length = 1;

	ret = dw_apb_spi_init(spi_base, GPIO(1,24)/32, GPIO(1,24)%32);
	if(ret) {
		return ret;
	}
	ret = dw_apb_spi_set_mode(spi_base, 0, 8);
	if(ret) {
		return ret;
	}
	ret = dw_apb_spi_set_speed(spi_base, 1000000);
	if(ret) {
		return ret;
	}
	ret = dw_apb_spi_xfer(spi_base, &usr_ts);
	if(ret) {
		printf("dw_apb_spi_xfer failed ret %d\n", ret);
		return ret;
	}

	debug("boot alarm spi, send 0x%x\n", send_data);
	return 0;
}
#endif
#endif


#if CONFIG_BOOT_BIST_CHECK
int boot_bist_check(void)
{
	u32 safety_lbist_fail_cnt = 0, safety_mbist_fail_cnt = 0, safety_mbist_fail_status = 0;
	u32 main_lbist_fail_cnt = 0, main_mbist_fail_cnt = 0, main_mbist_fail_status = 0;

	safety_lbist_fail_cnt = (readl(SAFETY_LBIST_CNT) & SAFETY_LBIST_FAIL_CNT_MASK) >> SAFETY_LBIST_FAIL_CNT_OFFSET;
	safety_mbist_fail_cnt = (readl(SAFETY_MBIST_STS) & SAFETY_MBIST_STS_FAIL_CNT_MASK) >> SAFETY_MBIST_STS_FAIL_CNT_OFFSET;
	if((0 != safety_lbist_fail_cnt) || (0 != safety_mbist_fail_cnt)) {
		safety_mbist_fail_status = (readl(SAFETY_MBIST_STS) & SAFETY_MBIST_STS_CTRL_FAIL_MASK) >> SAFETY_MBIST_STS_CTRL_FAIL_OFFSET;
		printf("boot safety bist error: lbist_fail_cnt %d, mbist_fail_cnt %d, mbist_fail_status 0x%x\n", safety_lbist_fail_cnt, safety_mbist_fail_cnt, safety_mbist_fail_status);
		return -1;
	}

	main_lbist_fail_cnt = (readl(MAIN_LBIST_CNT) & MAIN_LBIST_FAIL_CNT_MASK) >> MAIN_LBIST_FAIL_CNT_OFFSET;
	main_mbist_fail_cnt = (readl(MAIN_MBIST_STS) & MAIN_MBIST_STS_FAIL_CNT_MASK) >> MAIN_MBIST_STS_FAIL_CNT_OFFSET;
	if((0 != main_lbist_fail_cnt) || (0 != main_mbist_fail_cnt)) {
		main_mbist_fail_status = (readl(MAIN_MBIST_STS) & MAIN_MBIST_STS_CTRL_FAIL_MASK) >> MAIN_MBIST_STS_CTRL_FAIL_OFFSET;
		printf("boot main bist error: lbist_fail_cnt %d, mbist_fail_cnt %d, mbist_fail_status 0x%x\n", main_lbist_fail_cnt, main_mbist_fail_cnt, main_mbist_fail_status);
		return -1;
	}

	return 0;
}
#endif

#if CONFIG_BOOT_FUSA_ENABLE
int boot_fusa_enable_check(u32 is_lockstep_mode)
{
	#if 0  /* Don't need do these here */
	u32 addr = 0;
	#if CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST
	u32 data1 = 0, data2 = 0;
	#endif

	if(is_lockstep_mode) {
		/* enable GIC comapre  */
		addr = GLB_BASE + GLB_LOCKSTEP_GIC400;
		writel(BIT(0), addr);

		/* enable lockstep compare */
		addr = GLB_AON_BASE + GLB_AON_R5F_LOCKSTEP_CTRL_SET;
		writel(BIT(0) | BIT(0)<<8U, addr);

		/* do lockstep selftest */
		#if CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST
		writel(BIT(7) | BIT(7)<<8U, addr);
		data1 = readl(GLB_AON_BASE + GLB_AON_R5F_LOCKSTEP_OBJS);
		//debug("after fault inject  lockstep_obs=0x%x\n", data1);
		writel(BIT(0) | BIT(8), GLB_AON_BASE + GLB_AON_R5F_LOCKSTEP_CTRL_CLR);
		data2 = readl(GLB_AON_BASE + GLB_AON_R5F_LOCKSTEP_OBJS);
		//debug("after fault clear   lockstep_obs=0x%x\n", data2);
		if(!(0x101 == data1 && 0 == data2)) {
			printf("boot lockstep selftest failed: 0x%x 0x%x\n", data1, data2);
			#if CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST_FAIL_REBOOT
			wdt_reboot(WWDT_BASE);
			#else
			return -1;
			#endif
		}
		#endif
	}
	#endif

	/* enable ECC in i-cache and D-cache */
	armR5CacheEnableEcc();
	/* enable ECC in TCM :                 default enable by R5F IP */
	/* enable ECC in SRAM :                default enable by chip efuse */
	/* enable ECC/parity in safety bus :   default enable by chip bus design*/

	return 0;
}
#endif

#endif


boolean axera_panic_happend_check(void){
#if CONFIG_AXERA_DUMP
	u32 val = 0;

	val = readl(PANIC_DUMMY_REG_ADDR + PANIC_REG_OFFSET);
	if (val & PANIC_CHECK_BIT_MASK) {
		return TRUE;
	}
	return FALSE;
#else
	return FALSE;
#endif
}

int is_uart_enable(void)
{
	if ((g_efuse_opt & BIT(UART0_DISABLE))) {
		return 0;
	}
#if SUPPORT_SECURE_DEBUG
	SECURE_DEBUG_STATUS status;

	if (secure_debug_get_status(SECURE_DEBUG_DEV_UART0, &status) != 0) {
		return 1;
	}
	if (status == DEBUG_ENABLE) {
		return 1;
	}
	return 0;
#else
	return 1;
#endif
}

int fill_boot_params_sw_version(BOOT_PARAMS_SW_VERSION_TYPE type, u32 version)
{
	int ret = 0;

	switch(type) {
		case BOOT_PARAMS_SBL_CUR_VERSION:
			g_boot_params->sbl_cur_version = version;
			break;
		case BOOT_PARAMS_SBL_ROLLBACK_VERSION:
			g_boot_params->sbl_rollback_version = version;
			break;
		case BOOT_PARAMS_RTOS_CUR_VERSION:
			g_boot_params->rtos_cur_version = version;
			break;
		case BOOT_PARAMS_RTOS_ROLLBACK_VERSION:
			g_boot_params->rtos_rollback_version = version;
			break;
		default:
			printf("failed to get input sw version type 0x%x version 0x%x\n", type, version);
			ret = -1;
			break;
	}

	return ret;
}

#if CONFIG_SBL_ENABLE_R5F_SPLIT_MODE
int r5f_split_mode_enable(void)
{
	int ret;

	if (readl(BOND_OPT0) & OPT0_SPLIT_MODE_MASK) {
		return 0;
	}
	ret = efuse_init();
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	ret = efuse_write(BONDOPT0_BLK, OPT0_SPLIT_MODE_MASK);
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	ret = efuse_write(BONDOPT1_BLK, OPT0_SPLIT_MODE_MASK);
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	printf("R5F split mode enabled, need to reboot\n");
	set_boot_stat(0);
	wdt_reboot(WWDT_BASE);

	return 0;
}
#endif

#define OPT0_SECURE_MODE_MASK  (1 << 21)

#if CONFIG_SBL_ENABLE_SECURE_MODE
int secure_mode_enable(void)
{
	int ret;
	u32 bond_opt0 = 0;
	u32 bond_opt1 = 0;

	ret = efuse_init();
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	ret = efuse_read(BONDOPT0_BLK, (int *)&bond_opt0);
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	ret = efuse_read(BONDOPT1_BLK, (int *)&bond_opt1);
	if (ret != EFUSE_SUCCESS) {
		return -1;
	}
	if ((bond_opt0 & OPT0_SECURE_MODE_MASK) &&
		(bond_opt1 & OPT0_SECURE_MODE_MASK)) {
		return 0;
	}

	if (!(bond_opt0 & OPT0_SECURE_MODE_MASK)) {
		ret = efuse_write(BONDOPT0_BLK, OPT0_SECURE_MODE_MASK);
		if (ret != EFUSE_SUCCESS) {
			return -1;
		}
	}

	if (!(bond_opt1 & OPT0_SECURE_MODE_MASK)) {
		ret = efuse_write(BONDOPT1_BLK, OPT0_SECURE_MODE_MASK);
		if (ret != EFUSE_SUCCESS) {
			return -1;
		}
	}

	printf("Secure mode enabled, need to reboot\n");
	set_boot_stat(0);
	wdt_reboot(WWDT_BASE);

	return 0;
}
#endif

void wdt_protect_zone_lock(void)
{
#if defined(PRODUCT_SBL_BOOT) && (!defined(SAFETY_DEBUG))
	if(0 == g_reset_boot_flag) {
		wdt_setup(WWDT_BASE, 0, 1);
	}
#endif
}

void wdt_protect_zone_unlock(void)
{
#if defined(PRODUCT_SBL_BOOT) && (!defined(SAFETY_DEBUG))
	if(0 == g_reset_boot_flag) {
		wdt_setup(WWDT_BASE, 0, 0);
	}
#endif
}

u8 get_board_id(void)
{
#if defined(DDR_FORCE_FIXED_BOARD_ID)
	return AX_FORCE_DUMMY_BOARD;
#else
	return board_id;
#endif
}