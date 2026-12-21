// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2018-2019 NXP
 */
#if defined(PRODUCT_SBL)
#include "timer.h"
#else
#include <common.h>
#include <linux/delay.h>
#endif
#include "ddr/ddr_init_config.h"
#include "ddr/dpll_ctrl_glb.h"

#include "ddrmc_init.h"
#include "ddrmc_common.h"
#if defined(DDR_DETECT_BOARD_ID)
#include "board.h"
#endif

#ifdef DRAM_CFG_TYPE
u64 ddr_total_size = 0;
int jedec_lp4x_index = -1;
DDR_JEDEC_INFO_T jedec_lp4x[7] = {
	{TYPE_LPDDR4X_1CS_2CH_X32_4GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS0_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR29,RF_ROW_MODE_14,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_1CS_2CH_X32_8GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS0_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR30,RF_ROW_MODE_15,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_1CS_2CH_X32_16GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS0_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR31,RF_ROW_MODE_16,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_1CS_2CH_X32_32GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS0_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR32,RF_ROW_MODE_17,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_2CS_2CH_X32_8GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS1_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR29,RF_ROW_MODE_14,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_2CS_2CH_X32_16GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS1_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR30,RF_ROW_MODE_15,RF_COLUMN_MODE_10},
	{TYPE_LPDDR4X_2CS_2CH_X32_32GBIT,RF_DATA_WIDTH_X32,RF_DBURST_LENGTH_16,RF_CS_MODE_CS1_CS0,RF_BANK_MODE_8,RF_CS_POSITION_ADDR31,RF_ROW_MODE_16,RF_COLUMN_MODE_10},
};
#ifdef DDR_DETECT_BOARD_ID
int ddr_detect_board_id = -1;
u32 ddr_board_id_info[][DDR_BOARD_ID_INFO_COLS] = {
#if defined(DDR_FORCE_FIXED_BOARD_ID)
	{AX_FORCE_DUMMY_BOARD, DRAM_CFG_TYPE,
#if defined(DRAM_TYPE_LPDDR4)
        DRAM_LP4,
#else
        DRAM_LP4X,
#endif
#if defined(AX637_DDR_CONFIG_3733) || defined(AXM57_DDR_CONFIG_3733)
        DDR_CLK_1866M,
#else
        DDR_CLK_2133M,
#endif
#if defined(DDR_WDQS)
        1,
#else
        0,
#endif
#if defined(DDR_WR_CLKWR_SHIFT)
        1
#else
        0
#endif
	},
#endif
    {AX_EVB_BOARD,TYPE_LPDDR4X_2CS_2CH_X32_32GBIT,DRAM_LP4X,DDR_CLK_2133M, 1, 1},
    {AX_DEMO_BOARD,TYPE_LPDDR4X_2CS_2CH_X32_32GBIT,DRAM_LP4X,DDR_CLK_2133M, 0, 0},
    {AX_637_DEMO_BOARD,TYPE_LPDDR4X_2CS_2CH_X32_32GBIT,DRAM_LP4X,DDR_CLK_1866M, 1, 1},
    {AX_637A_DEMO_BOARD,TYPE_LPDDR4X_1CS_2CH_X32_8GBIT,DRAM_LP4,DDR_CLK_1866M, 1, 1},
};
#endif
#endif
int boot_freq_point = BOOT_FREQ_POINT;

#if defined (DDR_WR_CLKWR_SHIFT)
int clkwr_need_shift = 1;
#else
int clkwr_need_shift = 0;
#endif

#if defined (DDR_WDQS)
int wdqs_en = 1;
#else
int wdqs_en = 0;
#endif

int caeye_fail = 0;
int rdeye_fail = 0;
int wreye_fail = 0;
u8 lpddr4_rf_io_vrefi_se_adj = 0x1A;
u8 lpddr4x_rf_io_vrefi_se_adj = 0x2A;
#ifdef DDR_EARLY_INIT_LOW_CLK
int clk_can_switch_to_high = 0;
#endif
#if defined (DDR_INIT_PERFORMACE_PRINT)
int glb_init_index = 0;
uint64_t ddr_init_ticks, ddr_init_elapsed = 0;
uint64_t phy_zqc_ticks, phy_zqc_elapsed = 0;
uint64_t wrlvl_ticks, wrlvl_elapsed = 0;
uint64_t glb_init_ticks[2] = {0};
uint64_t glb_init_elapsed[2] = {0};
uint64_t caeye_ticks[2] = {0};
uint64_t caeye_elapsed[2] = {0};
uint64_t rdgate_ticks[2] = {0};
uint64_t rdgate_elapsed[2] = {0};
uint64_t rdeye_ticks[2] = {0};
uint64_t rdeye_elapsed[2] = {0};
uint64_t wreye_ticks[2] = {0};
uint64_t wreye_elapsed[2] = {0};
#endif

#if 0//def DDR_ENV_EDA
u8 lpddr4_ca_odt_en = 0;
u8 lpddr4_ca_train_en = 1;
static u8 ddrphy_timing_count = 30;

u32 ddr_types = TYPE_LPDDR4_1CS_2CH_X32_16GBIT; //used for chosing ddr types by board id
u32 ddr_freqs = DDR_CLK_1600;

#ifdef D_DDRMC_INLINE_ECC_EN
u16 rf_block_addr_start0 = 0;
u16 rf_block_addr_start1 = 0;
u8 rf_block_space0 = 0;
u8 rf_block_space1 = 0;
u8 rf_blk_chnl_idle_time = 0x1;
u8 rf_blk_cmd_num_port[8] = {0};
#endif

static const u32 lpddr4_freqs[7][2] = {
	{LPDDR4_CONFIG_1600, DDR_CLK_1600},
	{LPDDR4_CONFIG_2133, DDR_CLK_2133},
	{LPDDR4_CONFIG_2400, DDR_CLK_2400},
	{LPDDR4_CONFIG_2666, DDR_CLK_2666},
	{LPDDR4_CONFIG_3200, DDR_CLK_3200},
	{LPDDR4_CONFIG_3733, DDR_CLK_3733},
	{LPDDR4_CONFIG_4266, DDR_CLK_4266}};

void ddr_writel(u32 addr, u32 value)
{
	*(volatile u32 *)(uintptr_t)addr = value;
}

void reg_bit_set(u32 addr, u32 start_bit, u32 bits_num, u32 val)
{
	u32 reg_data, bit_mask = ((1 << bits_num) - 1);
	reg_data = readl((uintptr_t)addr);
	reg_data &= ~(bit_mask << start_bit);
	reg_data |= ((val & bit_mask) << start_bit);
	ddr_writel(addr, reg_data);
}

void reg_mask_set(u32 addr, u32 mask_data, u32 bits_set)
{
	u32 reg_data;
	reg_data = __raw_readl(addr);
	reg_data &= ~(mask_data);
	reg_data |= bits_set;
	ddr_writel(addr, reg_data);
}

void ddrphy_zqc_seq(int phy_index)
{
	u32 zqcal_flag, zqcal_val_a = 0, zqcal_val_b = 0;
	u32 zq_ncal = 0, zq_pcal = 0;
	reg_bit_set(D_DDRPHY_GEN_TMG10_F0_ADDR + phy_index * DDR_PHY_OFFSET, 0, 8, 0x40);	//Adjust value of Internal VREF
	reg_bit_set(D_DDRPHY_GEN_TMG10_F0_ADDR + phy_index * DDR_PHY_OFFSET, 24, 2, 0x0);	//Power down of Internal VREF
	reg_bit_set(D_DDRPHY_GEN_TMG9_F0_ADDR + phy_index * DDR_PHY_OFFSET, 26, 1, 0);	//Enables lpddr4x IO of DQS			---disable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 2, 1, 0x1);		//Shutdown ZQ calibration circuit	---close
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 0, 1, 0x0);		//Enables NMOS ZQ calibration		---disable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 16, 1, 0x0);	//Enables PMOS ZQ calibration		---disable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 20, 6, 0x0);	//PMOS IO setting for calibration	---reset
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 4, 6, 0x0);		//NMOS IO setting for calibration	---reset
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 2, 1, 0x0);		//Shutdown ZQ calibration circuit	---enable

	//	/***start pmos zq calibration****/
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 16, 1, 0x1);	//Enables PMOS ZQ calibration  ---enable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 20, 6, 0xf);	//reset PMOS IO setting for calibration to f
	udelay(20);
	zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 17) & 0x1;	//Status of PMOS compare result
	if (zqcal_flag == 0x1) {
		while (1) {
			zqcal_val_a = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 20) & 0x3f;
			zqcal_val_a -= 1;
			reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 20, 6, zqcal_val_a);//rf_zq_cal_pu_sel
			udelay(200);
			zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 17) & 0x1;
			if (zqcal_flag == 0) {
				break;
			}
			if (zqcal_val_a == 0x0) {
				//zq cal fail
				DDR_DBG_PRINT("\r\nD P fail");//Dec PCAL fail
				break;
			}
		}
	}
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 16, 1, 0x0); //Enables PMOS ZQ calibration  ---disable

	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 16, 1, 0x1);//rf_zq_cal_pcal_en
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 20, 6, 0x0);//rf_zq_cal_pu_sel
	udelay(20);
	zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 17) & 0x1;//pcomp
	if (zqcal_flag == 0x0) {
		while (1) {
			zqcal_val_b = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 20) & 0x3f;
			zqcal_val_b += 1;
			reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 20, 6, zqcal_val_b);//rf_zq_cal_pu_sel
			udelay(20);
			zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 17) & 0x1;
			if (zqcal_flag == 1) {
				break;
			}
			if (zqcal_val_b == 0xf) {
				//zq cal fail
				DDR_DBG_PRINT("\r\nI P fail");//Inc PCAL fail
			}
		}
	}
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 16, 1, 0x0);//rf_zq_cal_pcal_en

	if (zqcal_val_a > zqcal_val_b) {
		if ((zqcal_val_a - zqcal_val_b) <= 3) {
			zq_pcal = (zqcal_val_a + zqcal_val_b) / 2;
		} else {
			DDR_DBG_PRINT("\r\nD P > 4");//delat P > 4
			while (1);
		}
	} else {
		if ((zqcal_val_b - zqcal_val_a) <= 3) {
			zq_pcal = (zqcal_val_a + zqcal_val_b) / 2;
		} else {
			DDR_DBG_PRINT("\r\nD N > 4");//delat N > 4
			while (1);
		}
	}

	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 26, 6, zq_pcal);//set zq_pcal

	/***start NMOS zq calibration****/
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 0, 1, 0x1);//Enables NMOS ZQ calibration		---enable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 4, 6, 0x0);//reset NMOS IO setting for calibration to 0
	udelay(20);
	zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 1) & 0x1;	//Status of NMOS compare result
	if (zqcal_flag == 0x1) {
		while (1) {
			zqcal_val_a = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 4) & 0x3f;//read out NMOS IO setting for calibration
			zqcal_val_a += 1;
			reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 4, 6, zqcal_val_a);		//write in NMOS IO setting for calibration
			udelay(20);
			zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 1) & 0x1;	//Status of NMOS compare result
			if (zqcal_flag == 0) {
				break;
			}
			if (zqcal_val_a == 0xf) {
				//zq cal fail
				DDR_DBG_PRINT("\r\nI N fail");//Inc NCAL fail
			}
		}
	}
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 0, 1, 0x0);	//Enables NMOS ZQ calibration		---disable

	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 0, 1, 0x1);//Enables NMOS ZQ calibration		---enable
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 4, 6, 0xf);//NMOS IO setting for calibration	---reset to f
	udelay(20);
	zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 1) & 0x1;//ncomp
	if (zqcal_flag == 0x0) {
		while (1) {
			zqcal_val_b = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET)) >> 4) & 0x3f;
			zqcal_val_b -= 1;
			reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 4, 6, zqcal_val_b);//rf_zq_cal_pd_sel
			udelay(20);
			zqcal_flag = (readl((uintptr_t)(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET) >> 1)) & 0x1;//ncomp
			if (zqcal_flag == 1) {
				break;
			}
			if (zqcal_val_b == 0x0) {
				//zq cal fail
				DDR_DBG_PRINT("\r\nD N fail");//Dec NCAL fail
			}
		}
	}
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 0, 1, 0x0);//rf_zq_cal_ncal_en

	if (zqcal_val_a > zqcal_val_b) {
		if ((zqcal_val_a - zqcal_val_b) <= 3) {
			zq_ncal = (zqcal_val_a + zqcal_val_b) / 2;
		} else {
			DDR_DBG_PRINT("\r\nD N > 4");//delta N > 4
			while (1);
		}
	} else {
		if ((zqcal_val_b - zqcal_val_a) <= 3) {
			zq_ncal = (zqcal_val_a + zqcal_val_b) / 2;
		} else {
			DDR_DBG_PRINT("\r\nD P > 4");//delta P > 4
			while (1);
		}
	}

	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 10, 6, zq_ncal);//set zq_ncal

	/***finish n/pmos zq calibration****/
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 4, 6, 0x0);	//rf_zq_cal_pd_sel
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 20, 6, 0x0);//rf_zq_cal_pu_sel
	reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + phy_index * DDR_PHY_OFFSET, 2, 1, 0x1);	//Shutdown ZQ calibration circuit
	if ((zq_ncal <= 0x0) || (zq_ncal >= 0xf)) {
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR, 10, 6, 0x5);//rf_zq_cal_pdio_sel
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 10, 6, 0x5);//rf_zq_cal_pdio_sel
	} else {
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR, 10, 6, zq_ncal);//rf_zq_cal_pdio_sel
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 10, 6, zq_ncal);//rf_zq_cal_pdio_sel
	}
	if ((zq_pcal <= 0x0) || (zq_pcal >= 0xf)) {
		//	if (zq_pcal >= 0xe) {
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR, 26, 6, 0x6);//rf_zq_cal_puio_sel
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 26, 6, 0x6);//rf_zq_cal_puio_sel
	} else {
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR, 26, 6, zq_pcal);//rf_zq_cal_puio_sel
		reg_bit_set(D_DDRPHY_GEN_CFG1_ADDR + DDR_PHY_OFFSET, 26, 6, zq_pcal);//rf_zq_cal_puio_sel
	}
}

void ddrphy_timing_init(u32 offset_addr, const u32 ddrphy_timing[][31])
{
	u32 i,j = 0;
	u32 base_addr;

	for (i = 0, j = 0; i <= ddrphy_timing_count; i++, j++) {//i = 0, j = 0; i <= 30; i++, j++
		if (i < 14) {
			base_addr = D_DDRPHY_GEN_TMG0_F0_ADDR;
		} else if (i >= 14 && i <= (ddrphy_timing_count - 14)) {//i >= 14 && i <= 16
			base_addr = D_DDRPHY_AC_TMG0_F0_ADDR;
		} else if (i >= (ddrphy_timing_count - 13) && i <= (ddrphy_timing_count - 7)){//i >= 17 && i <= 23
			base_addr = D_DDRPHY_DS0_TMG0_F0_ADDR;
		} else {
			base_addr = D_DDRPHY_DS1_TMG0_F0_ADDR;
		}
		if (i == 14 || i == (ddrphy_timing_count - 13) || i == (ddrphy_timing_count - 6)) j = 0;//(i == 14 || i == (17) || i == 24)
		ddr_writel(offset_addr + base_addr + j * 4, ddrphy_timing[0][i]);
	}
	ddrphy_timing_count = 30;
}
#endif

void ddrmc_sys_glb_init(void)
{
	u32 bit_shift;
#if defined (DDR_INIT_PERFORMACE_PRINT)
	glb_init_ticks[glb_init_index] = getCurrTime(USEC);
#endif

	__raw_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_SW_RST_0_CLR_ADDR, (1 << DDR_CK_RST_CFG_SW_RST_0_CLR_DDR_PLL_SW_PRST_CLR_LSB));
	__raw_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_SW_RST_1_CLR_ADDR, (1 << DDR_CK_RST_CFG_SW_RST_1_CLR_DDRC_SW_PRST_CLR_LSB));
	#if 0
	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_SW_RST_0_CLR_ADDR,
		(1 << DDR_CK_RST_CFG_SW_RST_0_CLR_DDRMC_SW_RST_CLR_LSB) | (1 << DDR_CK_RST_CFG_SW_RST_0_CLR_DDRPHY_SW_RST_CLR_LSB));
	#endif
	//__raw_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_SW_RST_1_CLR_ADDR, (1 << DDR_CK_RST_CFG_SW_RST_1_CLR_DDRMC_REF_SW_RST_CLR_LSB));
	__raw_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR,
		(1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_PCLK_DDR_PLL_EB_SET_LSB) | (1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_PCLK_DDRC_EB_SET_LSB));
	//__raw_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR, (1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_REF_EB_SET_LSB));

	// Config ON
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR, 0x1, 0);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR, 0, 2, 0);
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_ON_CFG_ADDR, 0x1, 0);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_ON_CFG_ADDR, 0, 1, 0);

	// Config PRE_DIV
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG1_ADDR, 0xf, 0x2);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG1_ADDR, 0, 4, 0x2);

	// Config FBK_INT
	switch (boot_freq_point) {
	case DDR_CLK_2133M:
#ifdef DDR_EARLY_INIT_LOW_CLK
		if (0 == clk_can_switch_to_high)
			bit_shift = 0xb1;
		else
#endif
			bit_shift = 0x163; // 4260
		break;

	case DDR_CLK_1866M:
#ifdef DDR_EARLY_INIT_LOW_CLK
		if (0 == clk_can_switch_to_high)
			bit_shift = 0xb1;
		else
#endif
			bit_shift = 0x137; // 3732
		break;

	case DDR_CLK_1600M:
#ifdef DDR_EARLY_INIT_LOW_CLK
		if (0 == clk_can_switch_to_high)
			bit_shift = 0xb1;
		else
#endif
			bit_shift = 0x10a; // 3192
		break;
	case DDR_CLK_800M:
		bit_shift = 0x10a; // 3192
		break;

	case DDR_CLK_1333M:
		bit_shift = 0xde;  // 2664
		break;

	case DDR_CLK_1200M:
		bit_shift = 0xc8;  // 2400
		break;

	case DDR_CLK_1066M:
		bit_shift = 0xb1;  // 2124
		break;

	default:
		bit_shift = 0x163; // 4260
		break;
	}
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG2_ADDR, 0x1ff, bit_shift);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG2_ADDR, 0, 9, bit_shift);

	// Config FBK_FRA
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG3_ADDR, 0xffffff, 0);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG3_ADDR, 0, 24, 0);

	// Config FN_MODE
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG0_ADDR, 0x4, 0);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG0_ADDR, 2, 1, 0);

    udelay(100);

	// Config ON
	//reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_ON_CFG_ADDR, 0, 0x1);
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_ON_CFG_ADDR, 0, 1, 0x1);

	// Wait locked
	while((__raw_readl(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_STS_ADDR) & 0x10) != 0x10);

	// Wait ready
	while((__raw_readl(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RDY_STS_ADDR) & 0x1) != 0x1);

	#if 0
	reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR, 0x3, 0x1);
	if (DDR_CLK_1600 == freq) {
		reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR, 0x1, 0);
		reg_mask_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR, 0x2, 0x2);
	}
	#endif

	//hardware turnoff clock automatically when sleep
	__raw_writel(DDR_SYS_GLB__BASE_ADDR + DDR_SYS_GLB_AXICLK_OFF_SET_ADDR, 1 << 0);
	__raw_writel(DDR_SYS_GLB__BASE_ADDR + DDR_SYS_GLB_CORECLK_OFF_SET_ADDR, 1 << 0);
	//set to 1, clear to 0, to make a pulse
	__raw_writel(DDR_SYS_GLB__BASE_ADDR + DDR_SYS_GLB_DDR_DEEP_SLEEP_LATCH_CLR_SET_ADDR, 1 << 0);
	__raw_writel(DDR_SYS_GLB__BASE_ADDR + DDR_SYS_GLB_DDR_DEEP_SLEEP_LATCH_CLR_CLR_ADDR, 1 << 0);
	#ifdef DDR_PLL_RG_SSC_EN
	reg_bit_set(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG0_ADDR, 2, 1, 1);
	__raw_writel(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG5_ADDR, 0x48b4065);
	#endif
#if TEST_DEBUG_LOG_LEVEL>1
	DDR_DBG_PRINT("\r\nReg ");
	print_hex(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG2_ADDR);
	DDR_DBG_PRINT(", Val ");
	print_hex(__raw_readl(DDR_SYS_PLL_CTRL_2__BASE_ADDR + DDR_PLLC_GLB_DDR_PLL_CFG2_ADDR));
#endif
#if defined (DDR_INIT_PERFORMACE_PRINT)
	glb_init_elapsed[glb_init_index] = getCurrTime(USEC) - glb_init_ticks[glb_init_index];
	glb_init_index++;
#endif
}

#if 0
void ddrmc_mrw(u8 mr_cs, u16 mr_ad, u8 mr_op)
{
	u32 reg_data;

	reg_mask_set(D_DDRMC_CFG30_ADDR, 0xf00ffff, (1 << 24) | mr_ad);
	reg_mask_set(D_DDRMC_CFG31_ADDR, 0xff, mr_op);

	//core0
	reg_data = readl(D_DDRMC_CFG32_ADDR);
	if(mr_cs & (1 << 1)) {
		reg_data &= ~(1 << 24);
		reg_data &= ~(1 << 28);
		if(mr_cs & (1 << 0)) {
			reg_data |= 0x1 << 28;
		}
	} else {
		reg_data |= (1 << 24);//allcs
		reg_data &= ~(1 << 28);
	}
	reg_data |= (1 << 1);//mrw
	ddr_writel(D_DDRMC_CFG32_ADDR, reg_data);

	for (int poll_num = 0; poll_num < 10000; poll_num++) {
		reg_data = readl(D_DDRMC_CFG32_ADDR);
		if(0 == (reg_data & (1 << 29))) {
			break;
		}
		if(poll_num == 9999) {
			DDR_DBG_PRINT("[debug] POLL MRW NUM = 999");
		}
	}
}

void ddrmc_retrain_cfg(u8 data_width, u8 train_cs)//0:8bit;1:16bit;2:32bit;3:64bit
{
	u32 reg_data;

	reg_data = readl(D_DDRMC_CFG16_ADDR);
	reg_data &= ~(1 << 24); //rf_auto_gate_port8_en
	ddr_writel(D_DDRMC_CFG16_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TRAIN_CTRL1_ADDR);
	reg_data &= ~0xff07000;
	reg_data |= (0x2 << 20); //rf_phy_update_cnt
	reg_data |= (0x0 << 12); //rf_train_addr_34_32
	ddr_writel(D_DDRMC_TRAIN_CTRL1_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TRAIN_CTRL3_ADDR);
	reg_data &= ~0xff0ff3ff;
	reg_data |= (0x1 << 24); //rf_train_dqeye_pass_window_min
	reg_data |= (0x0 << 12); //rf_train_eye_base_value
	reg_data |= (0x80 << 0);//rf_train_eye_max_value
	ddr_writel(D_DDRMC_TRAIN_CTRL3_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TRAIN_CTRL5_ADDR);
	reg_data &= ~0xff0ff;
	reg_data |= (0x2 << 12); //rf_phy_resync2_cnt
	reg_data |= (0x2 << 0); //rf_phy_resync1_cnt
	ddr_writel(D_DDRMC_TRAIN_CTRL5_ADDR, reg_data);

	#if D_BL16_X16
		reg_data = readl(D_DDRMC_BIST_CTRL0_ADDR);
		reg_data &= ~0x3070f000;
		reg_data |= (0x0 << 28); //rf_bist_datawidth
		reg_data |= (0x5 << 20); //rf_bist_data_size
		reg_data |= (0x0 << 12); //rf_bist_burst_length
		ddr_writel(D_DDRMC_BIST_CTRL0_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TRAIN_CTRL7_ADDR);
		#if D_LP4_USER_PINMUX
		reg_data &= ~0xf0f;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 8); //swap
		#elif D_LP4_T12_FINAL_PINMUX_H
		reg_data &= ~0xf00f;
		reg_data |= (0x0 << 0);
		reg_data |= (0x1 << 12); //swap
		#elif D_LP4_T12_FINAL_PINMUX_OP2
		reg_data &= ~0xf0f;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 8); //swap
		#elif D_LP4_T12_FINAL_PINMUX_OP5
		reg_data &= ~0xf0f;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 8); //swap
		#else
		reg_data &= ~0xf00;
		reg_data |= (0x1 << 8); //swap
		#endif
		ddr_writel(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_0_ADDR);
		reg_data = 0x0fffffff;
		ddr_writel(D_DDRMC_TRAIN_STRB_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP1_0_ADDR);
		reg_data = 0x00ffffff;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP1_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP2_0_ADDR);
		reg_data = 0xffffff00;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP2_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP3_0_ADDR);
		reg_data = 0xffff00ff;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP3_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_0_ADDR);
		reg_data = 0xf0000000;
		ddr_writel(D_DDRMC_TRAIN_MASK_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP1_0_ADDR);
		reg_data = 0xff000000;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP1_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP2_0_ADDR);
		reg_data = 0x000000ff;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP2_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP3_0_ADDR);
		reg_data = 0x0000ff00;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP3_0_ADDR, reg_data);

		ddr_writel(D_DDRMC_BIST_DATA0_ADDR, 0x5a5a5aa5);
		ddr_writel(D_DDRMC_BIST_DATA1_ADDR, 0xa55aa5a5);
		ddr_writel(D_DDRMC_BIST_DATA2_ADDR, 0x5aa55a5a);
		ddr_writel(D_DDRMC_BIST_DATA3_ADDR, 0xa5a5a55a);
		ddr_writel(D_DDRMC_BIST_DATA4_ADDR, 0xaa5555aa);
		ddr_writel(D_DDRMC_BIST_DATA5_ADDR, 0x55aaaa55);
		ddr_writel(D_DDRMC_BIST_DATA6_ADDR, 0x5555aaaa);
		ddr_writel(D_DDRMC_BIST_DATA7_ADDR, 0xaaaa5555);

		ddr_writel(D_DDRMC_BIST_DATA8_ADDR, 0x5a5a5aa5);
		ddr_writel(D_DDRMC_BIST_DATA9_ADDR, 0xa55aa5a5);
		ddr_writel(D_DDRMC_BIST_DATA10_ADDR, 0x5aa55a5a);
		ddr_writel(D_DDRMC_BIST_DATA11_ADDR, 0xa5a5a55a);
		ddr_writel(D_DDRMC_BIST_DATA12_ADDR, 0xaa5555aa);
		ddr_writel(D_DDRMC_BIST_DATA13_ADDR, 0x55aaaa55);
		ddr_writel(D_DDRMC_BIST_DATA14_ADDR, 0x5555aaaa);
		ddr_writel(D_DDRMC_BIST_DATA15_ADDR, 0xaaaa5555);

		reg_data = readl(D_DDRMC_TRAIN_CTRL2_ADDR, reg_data);
		reg_data |= ((train_cs & 0x1) << 31);//rf_train_addr_31_0
		ddr_writel(D_DDRMC_TRAIN_CTRL2_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TRAIN_CTRL0_ADDR);
		reg_data &= ~0xff100000;
		#if D_LP4_T12_FINAL_PINMUX_H
		reg_data |= (0x9 << 24);
		#elif D_LP4_T12_FINAL_PINMUX_OP2
		reg_data |= (0x5 << 24);
		#else
		reg_data |= (0x5 << 24);
		#endif
		reg_data |= ((train_cs & 0x1) << 20); //rf_train_cs_sel
		ddr_writel(D_DDRMC_TRAIN_CTRL0_ADDR, reg_data);

	#else
		reg_data = readl(D_DDRMC_BIST_CTRL0_ADDR);
		reg_data &= ~0x3070f000;
		reg_data |= (0x1 << 28); //rf_bist_datawidth
		reg_data |= (0x5 << 20); //rf_bist_data_size
		reg_data |= (0x1 << 12); //rf_bist_burst_length
		ddr_writel(D_DDRMC_BIST_CTRL0_ADDR, reg_data);

		#if D_LP4_T12_FINAL_PINMUX_K
		reg_data = readl(D_DDRMC_TRAIN_CTRL7_ADDR);
		reg_data &= ~0xff;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 4);
		ddr_writel(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TRAIN_CTRL8_ADDR);
		reg_data |= (1 << 28);
		ddr_writel(D_DDRMC_TRAIN_CTRL8_ADDR, reg_data);

		#elif D_LP4_T12_FINAL_PINMUX_J

		reg_data = readl(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);
		reg_data &= ~0xff;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 4);
		ddr_writel(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TRAIN_CTRL8_ADDR);
		reg_data |= (1 << 28);
		ddr_writel(D_DDRMC_TRAIN_CTRL8_ADDR, reg_data);

		#elif D_LP4_T12_FINAL_PINMUX_OP3
		reg_data = readl(D_DDRMC_TRAIN_CTRL7_ADDR);
		reg_data &= ~0xffff;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 8); //swap
		reg_data |= (0x3 << 4);
		reg_data |= (0x2 << 12);
		ddr_writel(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);
		#elif D_LP4_T12_FINAL_PINMUX_OP6
		reg_data = readl(D_DDRMC_TRAIN_CTRL7_ADDR);
		reg_data &= ~0xffff;
		reg_data |= (0x1 << 0);
		reg_data |= (0x0 << 8); //swap
		reg_data |= (0x3 << 4);
		reg_data |= (0x2 << 12);
		ddr_writel(D_DDRMC_TRAIN_CTRL7_ADDR, reg_data);
		#endif

		//reg_data = readl(D_DDRMC_TRAIN_STRB_0_ADDR);
		reg_data = 0xfffffff0;
		ddr_writel(D_DDRMC_TRAIN_STRB_0_ADDR, reg_data);
		//reg_data = readl(D_DDRMC_TRAIN_STRB_1_ADDR);
		reg_data = 0x0fffffff;
		ddr_writel(D_DDRMC_TRAIN_STRB_1_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP1_0_ADDR);
		reg_data = 0x00ffffff;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP1_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP2_0_ADDR);
		reg_data = 0xffffff00;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP2_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_STRB_STP3_0_ADDR);
		reg_data = 0xffff00ff;
		ddr_writel(D_DDRMC_TRAIN_STRB_STP3_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_0_ADDR);
		reg_data = 0x0000000f;
		ddr_writel(D_DDRMC_TRAIN_MASK_0_ADDR, reg_data);
		//reg_data = readl(D_DDRMC_TRAIN_MASK_1_ADDR);
		reg_data = 0xf0000000;
		ddr_writel(D_DDRMC_TRAIN_MASK_1_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP1_0_ADDR);
		reg_data = 0xff000000;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP1_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP2_0_ADDR);
		reg_data = 0x000000ff;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP2_0_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_TRAIN_MASK_STP3_0_ADDR);
		reg_data = 0x0000ff00;
		ddr_writel(D_DDRMC_TRAIN_MASK_STP3_0_ADDR, reg_data);

		ddr_writel(D_DDRMC_BIST_DATA0_ADDR, 0x5a5a5aa5);
		ddr_writel(D_DDRMC_BIST_DATA1_ADDR, 0xa55aa5a5);
		ddr_writel(D_DDRMC_BIST_DATA2_ADDR, 0x5aa55a5a);
		ddr_writel(D_DDRMC_BIST_DATA3_ADDR, 0xa5a5a55a);
		ddr_writel(D_DDRMC_BIST_DATA4_ADDR, 0xaa5555aa);
		ddr_writel(D_DDRMC_BIST_DATA5_ADDR, 0x55aaaa55);
		ddr_writel(D_DDRMC_BIST_DATA6_ADDR, 0x5555aaaa);
		ddr_writel(D_DDRMC_BIST_DATA7_ADDR, 0xaaaa5555);

		ddr_writel(D_DDRMC_BIST_DATA8_ADDR, 0x5a5a5aa5);
		ddr_writel(D_DDRMC_BIST_DATA9_ADDR, 0xa55aa5a5);
		ddr_writel(D_DDRMC_BIST_DATA10_ADDR, 0x5aa55a5a);
		ddr_writel(D_DDRMC_BIST_DATA11_ADDR, 0xa5a5a55a);
		ddr_writel(D_DDRMC_BIST_DATA12_ADDR, 0xaa5555aa);
		ddr_writel(D_DDRMC_BIST_DATA13_ADDR, 0x55aaaa55);
		ddr_writel(D_DDRMC_BIST_DATA14_ADDR, 0x5555aaaa);
		ddr_writel(D_DDRMC_BIST_DATA15_ADDR, 0xaaaa5555);

		reg_data = readl(D_DDRMC_TRAIN_CTRL2_ADDR);
		reg_data |= ((train_cs & 0x1) << 31);//rf_train_addr_31_0
		ddr_writel(D_DDRMC_TRAIN_CTRL2_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TRAIN_CTRL0_ADDR);
		reg_data &= ~0xff100000;
		#if D_LP4_T12_FINAL_PINMUX_K
		reg_data |= (0xf << 24);
		#else
		reg_data |= (0xf << 24);
		#endif
		reg_data |= ((train_cs & 0x1) << 20); //rf_train_cs_sel
		ddr_writel(D_DDRMC_TRAIN_CTRL0_ADDR, reg_data);
	#endif

	//reg_data = readl(D_DDRMC_RETRAIN_BASE0_F0_ADDR);
	reg_data = 0x56565656; //rf_retrain_base0
	ddr_writel(D_DDRMC_RETRAIN_BASE0_F0_ADDR, reg_data);

	//reg_data = readl(D_DDRMC_RETRAIN_DQEYE0_F0_ADDR);
	reg_data = 0x34343434; //rf_retrain_dqeye0
	ddr_writel(D_DDRMC_RETRAIN_DQEYE0_F0_ADDR, reg_data);

	//reg_data = readl(D_DDRMC_RETRAIN_BASE0_F1_ADDR);//ddr_clk 2133
	reg_data = 0x2e2e2e2e; //rf_retrain_base0
	ddr_writel(D_DDRMC_RETRAIN_BASE0_F1_ADDR, reg_data);

	//reg_data = readl(D_DDRMC_RETRAIN_DQEYE0_F1_ADDR);
	reg_data = 0x16161616; //rf_retrain_dqeye0
	ddr_writel(D_DDRMC_RETRAIN_DQEYE0_F1_ADDR, reg_data);

	udelay(1);

	#if D_RETRAIN
	//set_retrain_dly();

	reg_data = readl(D_DDRMC_RETRAIN_CTRL0_ADDR);
	reg_data |= (1 << 13); //rf_retrain_fail_enable
	ddr_writel(D_DDRMC_RETRAIN_CTRL0_ADDR, reg_data);

	reg_data = 0;//readl(D_DDRMC_RETRAIN_CFG0_ADDR);
	reg_data |= (0x15 << 24); //rf_retrain_offset
	reg_data |= (0xa0 << 0); //rf_retrain_cnt
	ddr_writel(D_DDRMC_RETRAIN_CFG0_ADDR, reg_data);
	#else
	reg_data = 0;//readl(D_DDRMC_RETRAIN_CFG0_ADDR);
	reg_data |= (0x0 << 24); //rf_retrain_offset
	reg_data |= (0x0 << 0); //rf_retrain_cnt
	ddr_writel(D_DDRMC_RETRAIN_CFG0_ADDR, reg_data);
	#endif

	reg_data = readl(D_DDRMC_TMG16_F0_ADDR);
	reg_data |= (1 << 30);
	ddr_writel(D_DDRMC_TMG16_F0_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TMG16_F1_ADDR);
	reg_data |= (1 << 30);
	ddr_writel(D_DDRMC_TMG16_F1_ADDR, reg_data);

	reg_data = readl(D_DDRMC_CFG16_ADDR);
	reg_data |= (1 << 24); //rf_auto_gate_port8_en
	ddr_writel(D_DDRMC_CFG16_ADDR, reg_data);
}

void ddrmc_pre_init(const u32 ddrmc_timing[][29])
{
	u8 i = 0,j = 0;
	u32 base_addr, reg_data;

	ddr_writel(D_DDRMC_PTY_CTRL1_ADDR, 0x3);

	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_REF_EB_CLR_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_EB_CLR_LSB);

	//stop clock, before reset
	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRPHY_1X_IN_EB_CLR_LSB);

	#ifdef AICHIP_GATESIM
		//reset phy lead to UVM_ERROR in rtl sim, so only do this in gate level sim
		ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_SW_RST_0_SET_ADDR,
			1 << DDR_CK_RST_CFG_SW_RST_0_SET_DDRPHY_SW_RST_SET_LSB);
	#endif

	DDR_DBG_PRINT("ddrmc_pre_init \n");

	base_addr = D_DDRMC_PORT0_CFG0_ADDR;
	for (i = 0; i < 24; i++,j++) {
		ddr_writel(base_addr + j*4, ddrmc_port_data[i]);
		if (0 == (i+1)%3) {
			j++;
		}
	}

	base_addr = D_DDRMC_CFG0_ADDR;
	for (i = 0; i < 31; i++) {
		if (i == 20) base_addr += 0x4;
		ddr_writel(base_addr + i *4, ddrmc_cfg_data[0][i]);
	}

	base_addr = D_DDRMC_TMG0_F0_ADDR;
	for (i = 0; i < 21; i++) {
		ddr_writel(base_addr + i *4, ddrmc_timing[0][i]);
	}

	base_addr = D_DDRMC_TMG24_F0_ADDR;
	for (j = 0; i < 29; i++, j++) {
		ddr_writel(base_addr + j *4, ddrmc_timing[0][i]);
	}

	#ifdef D_HALF_FREQ_MODE
	if (ddr_freqs < DDR_CLK_1600) {
		//force `D_TB_TOP_PATH.half_freq_clk_sel = 1'b1;
		reg_data = readl(D_DDRMC_TMG16_F0_ADDR);
		reg_data &= ~(0x3 << 16);//D_HALF_FREQ_MODE
		ddr_writel(D_DDRMC_TMG16_F0_ADDR, reg_data);
	}
	#endif

	#ifdef D_DDRMC_INLINE_ECC_EN
		ddr_writel(D_DDRMC_CFG33_ADDR, 0x1000);      // 4GB = 4096MB = 2^12 ='b1_0000_0000_0000 = 'h1000

		reg_data = readl(D_DDRMC_CFG19_ADDR);
		reg_data &= ~0xff0200;
		reg_data |= (0x1 << 16); // rf_ecc_ce_threshold
		reg_data |= (1 << 9); // rf_rmw_wr_all
		ddr_writel(D_DDRMC_CFG19_ADDR, reg_data);

		DDR_DBG_PRINT("[debug] rf_blk_chnl_idle_time = ");
		print_hex(rf_blk_chnl_idle_time);
		reg_data = readl(D_DDRMC_CFG20_ADDR);
		reg_data &= ~0x8ff7f1;
		reg_data |= (1 << 23);   // rf_inline_ecc_mode
		reg_data |= (rf_blk_chnl_idle_time << 12);         // blk chnl idle time *32cycle
		reg_data |= (0x7f << 4);                         // selectable protected region
		reg_data |= (1 << 0);     // rf_inline_ecc_en
		ddr_writel(D_DDRMC_CFG20_ADDR, reg_data);

		reg_data = readl(D_DDRMC_CFG20_ADDR);
		reg_data |= (1 << 24);  // rf_blk_cmd_num_en
		ddr_writel(D_DDRMC_CFG20_ADDR, reg_data);

		//reg_data = readl(D_DDRMC_IE_BLK_CFG_ADDR, reg_data);
		reg_data = 0;
		reg_data |= ((rf_blk_cmd_num_port[7] & 0xf) << 28);
		reg_data |= ((rf_blk_cmd_num_port[6] & 0xf) << 24);
		reg_data |= ((rf_blk_cmd_num_port[5] & 0xf) << 20);
		reg_data |= ((rf_blk_cmd_num_port[4] & 0xf) << 16);
		reg_data |= ((rf_blk_cmd_num_port[3] & 0xf) << 12);
		reg_data |= ((rf_blk_cmd_num_port[2] & 0xf) << 8);
		reg_data |= ((rf_blk_cmd_num_port[1] & 0xf) << 4);
		reg_data |= ((rf_blk_cmd_num_port[0] & 0xf) << 0);
		ddr_writel(D_DDRMC_IE_BLK_CFG_ADDR, reg_data);

		reg_data = readl(D_DDRMC_CFG34_ADDR);
		reg_data |= ((rf_block_space1 & 0x3f) << 18);
		reg_data |= ((rf_block_space0 & 0x3f) << 6);  // rf_block_addr_space0
		ddr_writel(D_DDRMC_CFG34_ADDR, reg_data);

		reg_data = readl(D_DDRMC_CFG35_ADDR);
		reg_data |= (rf_block_addr_start1 << 16);  // rf_block_addr_start1
		reg_data |= (rf_block_addr_start0 << 0);  // rf_block_addr_start0
		ddr_writel(D_DDRMC_CFG35_ADDR, reg_data);
	#endif

	#ifdef D_DDRMC_PARITY_EN
		reg_data = readl(D_DDRMC_PTY_CTRL1_ADDR);
		reg_data |= (1 << 0);//rf_parity_gen_en
		ddr_writel(D_DDRMC_PTY_CTRL1_ADDR, reg_data);

		//#200ns;
		udelay(1);

		reg_data = readl(D_DDRMC_PTY_CTRL1_ADDR);
		reg_data |= (1 << 1);//rf_parity_check_en
		ddr_writel(D_DDRMC_PTY_CTRL1_ADDR, reg_data);
	#endif

	#ifdef D_AXI_CLK_SYNC
		reg_data = readl(D_DDRMC_PORT0_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port0
		ddr_writel(D_DDRMC_PORT0_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT1_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port1
		ddr_writel(D_DDRMC_PORT1_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT2_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port2
		ddr_writel(D_DDRMC_PORT2_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT3_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port3
		ddr_writel(D_DDRMC_PORT3_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT4_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port4
		ddr_writel(D_DDRMC_PORT4_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT5_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port5
		ddr_writel(D_DDRMC_PORT5_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT6_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port6
		ddr_writel(D_DDRMC_PORT6_CFG0_ADDR, reg_data);
		reg_data = readl(D_DDRMC_PORT7_CFG0_ADDR);
		reg_data |= (1 << 17); //rf_sync_sel_port7
		ddr_writel(D_DDRMC_PORT7_CFG0_ADDR, reg_data);
	#endif
}

void lpddr4_mrs_config(u8 mr_cs)
{
	u16 mr_ad;
	u8 mr_op;

	//MR2
	mr_ad = 0x2;
	mr_op = 0x0;
	if (ddr_freqs == DDR_CLK_4266) {
		mr_op =	0x3f;
	} else if (ddr_freqs == DDR_CLK_3733) {
		mr_op =	0x36;
	} else if (ddr_freqs == DDR_CLK_3200) {
		mr_op =	0x2d;
	} else if (ddr_freqs == DDR_CLK_2666) {
		mr_op =	0x24;
	} else if (ddr_freqs == DDR_CLK_2133) {
		mr_op =	0x1b;
	} else if (ddr_freqs == DDR_CLK_1600) {
		mr_op =	0x12;
	} else {
		mr_op =	0x00;
	}
	ddrmc_mrw(mr_cs, mr_ad, mr_op);

	//MR1
	mr_ad = 0x1;
	if (ddr_freqs == DDR_CLK_4266) {
		mr_op = 0x74;
	} else if (ddr_freqs == DDR_CLK_3733) {
		mr_op = 0x64;
	} else if (ddr_freqs == DDR_CLK_3200) {
		mr_op = 0x54;
	} else if (ddr_freqs == DDR_CLK_2666) {
		mr_op = 0x44;
	} else if (ddr_freqs == DDR_CLK_2133) {
		mr_op = 0x34;
	} else if (ddr_freqs == DDR_CLK_1600) {
		mr_op = 0x24;
	} else {
		mr_op =	0x04;
	}
	ddrmc_mrw(mr_cs, mr_ad, mr_op);

	//MR3
	mr_ad = 0x3;
	if (ddr_freqs == DDR_CLK_4266) {
		mr_op = 0x33;
	} else if (ddr_freqs == DDR_CLK_3733) {
		mr_op = 0x33;
	} else {
		mr_op =	0x31;
	}

	#if WR_DBI_EN
		mr_op |= (1 << 7);
	#else
		mr_op |= (0 << 7);
	#endif

	#if RD_DBI_EN
		mr_op |= (1 << 6);
	#else
		mr_op |= (0 << 6);
	#endif
	ddrmc_mrw(mr_cs, mr_ad, mr_op);

	//MR11
	mr_ad = 0xb;
	mr_op =	0x0;
	#if WR_ODT_EN
		if (ddr_freqs > DDR_CLK_1600)
			mr_op |= (0x6 << 0);//DQ ODT LP4 40ohm / LP4X 60ohm
	#endif
	if (lpddr4_ca_odt_en)
		mr_op |= (0x2 << 4);//CA ODT 120ohm
	ddrmc_mrw(mr_cs, mr_ad, mr_op);

	//MR22
	#if WR_ODT_EN
		if (ddr_freqs > DDR_CLK_1600) {
			mr_ad = 0x16;
			if (((ddr_types & 0x300) >> 8) == DDR_2CS)
				mr_op =	0x16;
			else
				mr_op =	0x06;
			ddrmc_mrw(mr_cs, mr_ad, mr_op);
		}
	#endif

	if (lpddr4_ca_train_en && lpddr4_ca_odt_en) {
		//MR13 FSP1
		ddrmc_mrw((0x2 | mr_cs), 0xd, 0x48);

		//MR11
		mr_op =	0x0;
		if (lpddr4_ca_odt_en)
			mr_op |= (0x2 << 4);//CA ODT 120ohm
		ddrmc_mrw(mr_cs, 0xb, mr_op);
	}

	//MR13 FSP0
	ddrmc_mrw(mr_cs, 0xd, 0x8);
}

void ddrmc_pos_init(void)
{
	u8 train_bit, train_cs;
	u8 mr_cs, mr_op;
	u16 mr_ad;
	u32 reg_data;

	reg_mask_set(D_DDRMC_CFG22_ADDR, 0, 1 << 1);

	udelay(3); //tINIT3

	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_REF_EB_CLR_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_EB_CLR_LSB);

	reg_mask_set(D_DDRMC_CFG22_ADDR, 0, 1 << 20);

	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_REF_EB_SET_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_EB_SET_LSB);

	udelay(3); //tINIT5

	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_REF_EB_CLR_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_EB_CLR_LSB);

	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR+ DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_REF_EB_SET_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_EB_SET_LSB);

	reg_mask_set(D_DDRMC_CFG0_ADDR, 0xf0000, 0x1 << 16);
	reg_mask_set(D_DDRMC_CFG6_ADDR, 0x70, 0);

	#if D_BL16_X32
		reg_data = readl(D_DDRMC_CFG2_ADDR);
		reg_data &= ~0x33700700;
		reg_data |= (0x3 << 28);//rf_port_pinmux_mode
		reg_data |= (0x1 << 24);//rf_data_width
		reg_data |= (0x4 << 20);//rf_dburst_length
		reg_data |= (0x5 << 8);//rf_cs_position
		ddr_writel(D_DDRMC_CFG2_ADDR, reg_data);

		#if D_DDR_PINMUX
		reg_data = readl(D_DDRMC_TRAIN_CTRL8_ADDR);
		reg_data |= (1 << 28);//rf_train_2byte_fail_sel
		ddr_writel(D_DDRMC_TRAIN_CTRL8_ADDR, reg_data);
		#endif
		#if D_LP4_T12_FINAL_PINMUX_OP3
		reg_data = readl(D_DDRMC_CFG2_ADDR);
		reg_data &= ~(0x3 << 28);
		reg_data |= (0x1 << 28);//rf_port_pinmux_mode
		ddr_writel(D_DDRMC_CFG2_ADDR, reg_data);
		#endif
		#if D_LP4_T12_FINAL_PINMUX_OP6
		reg_data = readl(D_DDRMC_CFG2_ADDR);
		reg_data &= ~(0x3 << 28);
		reg_data |= (0x1 << 28);//rf_port_pinmux_mode
		ddr_writel(D_DDRMC_CFG2_ADDR, reg_data);
		#endif
	#elif D_BL16_X16
		reg_data = readl(D_DDRMC_CFG2_ADDR);
		reg_data &= ~0x33700700;
		#if D_LP4_USER_PINMUX
		reg_data |= (0x2 << 28);//rf_port_pinmux_mode
		#elif D_LP4_T12_FINAL_PINMUX_H
		reg_data |= (0x2 << 28);//rf_port_pinmux_mode
		#elif D_LP4_T12_FINAL_PINMUX_OP2
		reg_data |= (0x2 << 28);//rf_port_pinmux_mode
		#elif D_LP4_T12_FINAL_PINMUX_OP5
		reg_data |= (0x2 << 28);//rf_port_pinmux_mode
		#else
		reg_data |= (0x1 << 28);//rf_port_pinmux_mode
		#endif
		reg_data |= (0x0 << 24);//rf_data_width
		reg_data |= (0x4 << 20);//rf_dburst_length
		reg_data |= (0x4 << 8);//rf_cs_position
		ddr_writel(D_DDRMC_CFG2_ADDR, reg_data);
	#else
		reg_data = (D_DDRMC_CFG2_ADDR);
		reg_data &= ~0x33700700;
		reg_data |= (0x1 << 28);//rf_port_pinmux_mode
		reg_data |= (0x0 << 24);//rf_data_width
		reg_data |= (0x4 << 20);//rf_dburst_length
		reg_data |= (0x5 << 8);//rf_cs_position
		ddr_writel(D_DDRMC_CFG2_ADDR, reg_data);
	#endif

	#if D_LP4_USER_PINMUX_J
		mr_cs =  0x2;
	#else
		mr_cs =  0x0;
	#endif
	lpddr4_mrs_config(mr_cs);
	if (mr_cs && (((ddr_types & 0x300) >> 8) == DDR_2CS))
		lpddr4_mrs_config(mr_cs+1);

	//MR12
	mr_ad = 0xc;
	mr_op = 0x26;
	ddrmc_mrw(mr_cs, mr_ad, mr_op);
	if (mr_cs && (((ddr_types & 0x300) >> 8) == DDR_2CS))
		ddrmc_mrw(mr_cs+1, mr_ad, mr_op);

	//MR14
	mr_ad = 0xe;
	mr_op = 0x16;//DQ Rref 18.8%
	ddrmc_mrw(mr_cs, mr_ad, mr_op);
	if (mr_cs && (((ddr_types & 0x300) >> 8) == DDR_2CS))
		ddrmc_mrw(mr_cs+1, mr_ad, mr_op);

	reg_data = readl(D_DDRMC_TMG16_F0_ADDR);
	//reg_data &= ~0xf1;
	//reg_data |= (0xa << 4);//drf_cpst_wait_cnt
	reg_data |= (1 << 0);//rf_period_cpst_en
	ddr_writel(D_DDRMC_TMG16_F0_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TMG15_F0_ADDR);
	//reg_data |= (1 << 31);//rf_dfi_phyupd_en
	ddr_writel(D_DDRMC_TMG15_F0_ADDR, reg_data);

	reg_data = readl(D_DDRMC_CFG29_ADDR);
	reg_data &= ~0xfff;
	reg_data |=	(0x80 << 0);//drf_t_cpst
	ddr_writel(D_DDRMC_CFG29_ADDR, reg_data);

	reg_data = readl(D_DDRMC_TMG14_F0_ADDR);
	reg_data |= (1 << 24);//drf_auto_ref_en
	//#if D_LP4_T12_FINAL_PINMUX_H
	//reg_data &= ~(1 << 25);//drf_auto_ref_allcs
	//#else
	reg_data |= (1 << 25);//drf_auto_ref_allcs
	//#endif
	ddr_writel(D_DDRMC_TMG14_F0_ADDR, reg_data);

	reg_data = readl(D_DDRMC_CFG16_ADDR);
	reg_data |= (1 << 0);//rf_auto_gate_en
	//reg_data |= (1 << 8);//enable ext clk auto gate
	ddr_writel(D_DDRMC_CFG16_ADDR, reg_data);

	//reg_data = readl(D_DDRMC_CFG7_ADDR);
	//reg_data &= ~0x7fff7fff;
	//reg_data |= (0x0 << 16);//rf_linear_base_core1
	//reg_data |= (0x0 << 0);//rf_linear_base_core0
	//ddr_writel(D_DDRMC_CFG7_ADDR, reg_data);

	reg_data = readl(D_DDRMC_CFG8_ADDR);
	reg_data &= ~0x7fff7fff;
	reg_data |= (0x0 << 16);//rf_linear_base_core3
	reg_data |= (0x0 << 0);//rf_linear_base_core2
	ddr_writel(D_DDRMC_CFG8_ADDR, reg_data);

	//reg_data = readl(D_DDRMC_CFG9_ADDR);
	//reg_data &= ~0x7fff7fff;
	//reg_data |= (0x0 << 16);//rf_interleave_offset
	//reg_data |= (0x0 << 0);//rf_interleave_base
	//ddr_writel(D_DDRMC_CFG9_ADDR, reg_data);

	#if DRAM_LOWPOWER_EN
		reg_data = readl(D_DDRMC_TMG17_F0_ADDR);
		reg_data |= 0x3;//drf_auto_pwr_down_en drf_auto_pwr_down_percs_en
		ddr_writel(D_DDRMC_TMG17_F0_ADDR, reg_data);

		reg_data = readl(D_DDRMC_TMG18_F0_ADDR);
		reg_data |= 0xF000003;
		ddr_writel(D_DDRMC_TMG18_F0_ADDR, reg_data);
	#endif

	#if D_LPDDR4
		#if D_BL16_X32
		train_bit = 0x2;
		#else
		train_bit = 0x1;
		#endif
	#elif D_DDR_64BIT
		train_bit = 0x3;
	#elif D_BL8_X16
		train_bit = 0x1;
	#elif D_BL8_X8
		train_bit = 0x0;
	#else
		train_bit = 0x2;
	#endif

	train_cs = 0x0;

	#if D_RETRAIN
		udelay(1);
		ddrmc_retrain_cfg(train_bit, train_cs);//0:8bit;1:16bit;2:32bit;3:64bit
	#endif

}

void ddrphy_pos_init(void)
{
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR, 0, 1 << 17);
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR + DDR_PHY_OFFSET, 0, 1 << 17);
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR, 1 << 17, 0);
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR + DDR_PHY_OFFSET, 1 << 17, 0);

	if (((ddr_types & 0x30) >> 4) == RF_DATA_WIDTH_X16) {
		#if D_LP4_T12_FINAL_PINMUX_OP5
		ddr_writel(D_DDRPHY_AC_CFG1_ADDR, 0x00104523);
		ddr_writel(D_DDRPHY_AC_CFG2_ADDR, 0x0007DB78);
		ddr_writel(D_DDRPHY_AC_CFG3_ADDR, 0xB18A4410);
		ddr_writel(D_DDRPHY_AC_CFG4_ADDR, 0xFED02A99);
		ddr_writel(D_DDRPHY_AC_CFG5_ADDR, 0xEE0707C0);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR, 0x56842301);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR, 0x86742301);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR, 0x00050007);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR, 0x76543210);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR, 0x76543210);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR, 0xFF18FF18);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR + DDR_PHY_OFFSET, 0x65483210);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR + DDR_PHY_OFFSET, 0x87653210);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR + DDR_PHY_OFFSET, 0x00040007);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR + DDR_PHY_OFFSET, 0x76543210);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR + DDR_PHY_OFFSET, 0x76543210);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR + DDR_PHY_OFFSET, 0xFF18FF18);
		#endif
	} else {
		#if D_LP4_T12_FINAL_PINMUX_OP4
		ddr_writel(D_DDRPHY_AC_CFG1_ADDR, 0x00425310);
		ddr_writel(D_DDRPHY_AC_CFG2_ADDR, 0x10000000);
		ddr_writel(D_DDRPHY_AC_CFG3_ADDR, 0x00000010);
		ddr_writel(D_DDRPHY_AC_CFG4_ADDR, 0xFE000A90);
		ddr_writel(D_DDRPHY_AC_CFG5_ADDR, 0xEE07C7C0);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR, 0x43580617);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR, 0x02576813);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR, 0x00040002);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR, 0x31280567);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR, 0x01287563);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR, 0xFF14FF14);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR + DDR_PHY_OFFSET, 0x34856071);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR + DDR_PHY_OFFSET, 0x13467802);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR + DDR_PHY_OFFSET, 0x00050002);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR + DDR_PHY_OFFSET, 0x31825076);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR + DDR_PHY_OFFSET, 0x10387462);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR + DDR_PHY_OFFSET, 0xFF15FF14);
		#elif D_LP4_T12_FINAL_PINMUX_OP6
		ddr_writel(D_DDRPHY_AC_CFG1_ADDR, 0x00104523);
		ddr_writel(D_DDRPHY_AC_CFG2_ADDR, 0x1107DB78);
		ddr_writel(D_DDRPHY_AC_CFG3_ADDR, 0xB18A4400);
		ddr_writel(D_DDRPHY_AC_CFG4_ADDR, 0xFED02A99);
		ddr_writel(D_DDRPHY_AC_CFG5_ADDR, 0xEE07C7C0);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR, 0x56842301);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR, 0x86742301);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR, 0x00050007);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR, 0x76458312);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR, 0x76452018);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR, 0xFF13FF10);

		ddr_writel(D_DDRPHY_DS0_CFG0_ADDR + DDR_PHY_OFFSET, 0x65483210);
		ddr_writel(D_DDRPHY_DS0_CFG1_ADDR + DDR_PHY_OFFSET, 0x87653210);
		ddr_writel(D_DDRPHY_DS0_CFG2_ADDR + DDR_PHY_OFFSET, 0x00040007);
		ddr_writel(D_DDRPHY_DS1_CFG0_ADDR + DDR_PHY_OFFSET, 0x76548321);
		ddr_writel(D_DDRPHY_DS1_CFG1_ADDR + DDR_PHY_OFFSET, 0x76542108);
		ddr_writel(D_DDRPHY_DS1_CFG2_ADDR + DDR_PHY_OFFSET, 0xFF13FF10);
		#endif
	}
}

void ddrphy_pre_init(void)
{
	u32 reg_data;

#if DDRPHY_ZQC_CONFIG
	ddrphy_zqc_seq(0);
#endif
	//CA pattern
	ddr_writel(D_DDRPHY_AC_CFG1_ADDR, 0x76543210);
	ddr_writel(D_DDRPHY_AC_CFG2_ADDR, 0x76543211);
	ddr_writel(D_DDRPHY_AC_CFG3_ADDR, 0x76500210);
	ddr_writel(D_DDRPHY_AC_CFG4_ADDR, 0xfedc1a98);
	ddr_writel(D_DDRPHY_AC_CFG5_ADDR, 0xffff0000);
	ddr_writel(D_DDRPHY_AC_CFG1_ADDR + DDR_PHY_OFFSET, 0x76543543);
	ddr_writel(D_DDRPHY_AC_CFG2_ADDR + DDR_PHY_OFFSET, 0x76543210);
	ddr_writel(D_DDRPHY_AC_CFG3_ADDR + DDR_PHY_OFFSET, 0x76543210);
	ddr_writel(D_DDRPHY_AC_CFG4_ADDR + DDR_PHY_OFFSET, 0xfedcba98);
	ddr_writel(D_DDRPHY_AC_CFG5_ADDR + DDR_PHY_OFFSET, 0xffff0000);
	ddr_writel(D_DDRPHY_AC_CFG19_ADDR, 0x000000ff);

	//LPDDR4 mode
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR, 0, 1 << 1);
	reg_mask_set(D_DDRPHY_GEN_CFG0_ADDR + DDR_PHY_OFFSET, 0, 1 << 1);

	ddrphy_timing_init(0x0, lpddr4phy_timing); //phya
	ddrphy_timing_init(DDR_PHY_OFFSET, lpddr4phy_timing); //phyb

	//turn on clock
	//ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_M_EB_0_SET_ADDR,1<<DDR_CK_RST_CFG_CLK_M_EB_0_SET_CLK_DDR_4X_EB_SET_LSB, core_n
	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR,
		1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRPHY_1X_IN_EB_SET_LSB);
	ddr_writel(DDR_SYS_CK_RST__BASE_ADDR + DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR,
		1<<DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_REF_EB_SET_LSB | 1 << DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_EB_SET_LSB);

	#ifdef D_POST_SIM
		u16 temp;
		reg_data = readl(D_DDRPHY_GEN_TMG6_F0_ADDR);
		reg_data &= ~0xffff;
		reg_data |= (0x7f & 0xffff);                   //rf_dqs_gate_sel_f0
		ddr_writel(D_DDRPHY_GEN_TMG6_F0_ADDR, reg_data);
		reg_data = readl(D_DDRPHY_GEN_TMG6_F0_ADDR + DDR_PHY_OFFSET);
		reg_data &= ~0xffff;
		reg_data |= (0x7f & 0xffff);                   //rf_dqs_gate_sel_f0
		ddr_writel(D_DDRPHY_GEN_TMG6_F0_ADDR + DDR_PHY_OFFSET, reg_data);
		reg_data = readl(D_DDRMC_TMG12_F0_ADDR);
		reg_data |= (1 << 20); //rf_dfi_init_start
		ddr_writel(D_DDRMC_TMG12_F0_ADDR, reg_data);

		ddr_writel(D_DDRPHY_GEN_TMG2_F0_ADDR, P_DDRPHY_GEN_TMG2_F0_DATA << 2  | P_DDRPHY_GEN_TMG2_F0_DATA); // DATA OE
		ddr_writel(D_DDRPHY_GEN_TMG3_F0_ADDR, P_DDRPHY_GEN_TMG3_F0_DATA << 2  | P_DDRPHY_GEN_TMG3_F0_DATA); // DQS  OE
		ddr_writel(D_DDRPHY_GEN_TMG2_F0_ADDR + DDR_PHY_OFFSET, P_DDRPHY_GEN_TMG2_F0_DATA << 2  | P_DDRPHY_GEN_TMG2_F0_DATA); // DATA OE
		ddr_writel(D_DDRPHY_GEN_TMG3_F0_ADDR + DDR_PHY_OFFSET, P_DDRPHY_GEN_TMG3_F0_DATA << 2  | P_DDRPHY_GEN_TMG3_F0_DATA); // DQS  OE
		reg_data = readl(D_DDRPHY_GEN_TMG7_F0_ADDR);
		temp = reg_data & 0xffff;
		reg_data &= ~0xffff;
		reg_data |= ((temp << 2) & 0xffff);                   //rf_rd_en_sel_f0
		ddr_writel(D_DDRPHY_GEN_TMG7_F0_ADDR, reg_data);
		reg_data = readl(D_DDRPHY_GEN_TMG7_F0_ADDR + DDR_PHY_OFFSET);
		temp = reg_data & 0xffff;
		reg_data &= ~0xffff;
		reg_data |= ((temp << 2) & 0xffff);                   //rf_rd_en_sel_f0
		ddr_writel(D_DDRPHY_GEN_TMG7_F0_ADDR + DDR_PHY_OFFSET, reg_data);
	#endif

	reg_mask_set(D_DDRMC_CFG0_ADDR, 0xf, 0x3);//rf_dfi_init_start

	for (int poll_num = 0; poll_num < 1000; poll_num++) {
		reg_data = readl(D_DDRMC_CFG0_ADDR);
		if(reg_data & (0x1 << 8) ) {
			break;
		}
		if(poll_num == 999) {
			DDR_DBG_PRINT("POLL DFI NUM = 999\n");
		}
	}

	reg_mask_set(D_DDRMC_CFG0_ADDR, 0xf, 0);
	reg_mask_set(D_DDRMC_CFG22_ADDR, 1 << 21, 0);//ddr_rst
	udelay(21); // tINIT1
	reg_mask_set(D_DDRMC_CFG22_ADDR, 0, 1 << 21);//ddr_rst

	#ifdef D_DDRMC_PARITY_EN
		reg_data = readl(D_DDRPHY_PTY_CTRL_ADDR);
		reg_data |= (1 << 8);   //dfi_pty_en
		ddr_writel(D_DDRPHY_PTY_CTRL_ADDR, reg_data);

		reg_data = readl(D_DDRPHY_PTY_CTRL_ADDR + DDR_PHY_OFFSET);
		reg_data |= (1 << 8);   //dfi_pty_en
		ddr_writel(D_DDRPHY_PTY_CTRL_ADDR + DDR_PHY_OFFSET, reg_data);
	#endif

	ddrphy_pos_init();
}

static u32 ddr_freq_search(const u32 ddr_freqs[][2], u32 ddr_freqs_len)
{
	u8 i = 0;
	u32 ddr_freq_temp = 0;
	for(i = 0; i < ddr_freqs_len; i++) {
		if (1 == ddr_freqs[i][0]) {
			ddr_freq_temp = ddr_freqs[i][1];
			break;
		}
	}
	return ddr_freq_temp;
}

void ddr_freqs_get(void)
{
	ddr_freqs = ddr_freq_search(lpddr4_freqs, sizeof(lpddr4_freqs) / sizeof(lpddr4_freqs[0]));
	DDR_DBG_PRINT("ddr_freqs=");
	print_dec(ddr_freqs);
}
#endif

extern void sdram_init(void);
#ifdef DDR_OFFLINE_SCAN
extern void ddr_scan_result_proc(DRAM_TYPE_E ddr_type, DRAM_CS_TYPE_E cs);
#endif

void ddr_info_get(void * data)
{
	int i;
	DDR_ECC_INFO_T *ecc_info = (DDR_ECC_INFO_T *)data;

	if (-1 == jedec_lp4x_index) {
		DDR_DBG_PRINT("\r\njedec_lp4x_index not found\n");
		return;
	}

	switch (jedec_lp4x[jedec_lp4x_index].ddr_type & 0xf) {
	case DDR_CAPACITY_2GBIT:
		ecc_info->total_size = 0x10000000;
		break;

	case DDR_CAPACITY_4GBIT:
		ecc_info->total_size = 0x20000000;
		break;

	case DDR_CAPACITY_8GBIT:
		ecc_info->total_size = 0x40000000;
		break;

	case DDR_CAPACITY_16GBIT:
		ecc_info->total_size = 0x80000000;
		break;

	case DDR_CAPACITY_32GBIT:
		ecc_info->total_size = 0x100000000;
		break;

	default:
		break;
	}

	#ifdef DDRMC_INLINE_ECC_EN
	DDR_DBG_PRINT("\r\nddr inline ecc on, ddr info:");
	#if INLINE_ECC_BLOCK_0_SPACE > 0
	ecc_info->ecc_block_0_offset = (INLINE_ECC_BLOCK_0_START << 20);
	ecc_info->ecc_block_0_physic_size = (1 << INLINE_ECC_BLOCK_0_SPACE);
	ecc_info->ecc_block_0_valid_size = (ecc_info->ecc_block_0_physic_size >> 3) * 7;
	#endif
	#if INLINE_ECC_BLOCK_1_SPACE > 0
	ecc_info->ecc_block_1_offset = (INLINE_ECC_BLOCK_1_START << 20);
	ecc_info->ecc_block_1_physic_size = (1 << INLINE_ECC_BLOCK_1_SPACE);
	ecc_info->ecc_block_1_valid_size = (ecc_info->ecc_block_1_physic_size >> 3) * 7;
	#endif
	#else
	DDR_DBG_PRINT("\r\nddr inline ecc off, ddr info:");
	ecc_info->ecc_block_0_offset = 0;
	ecc_info->ecc_block_0_physic_size = 0;
	ecc_info->ecc_block_0_valid_size = 0;
	ecc_info->ecc_block_1_offset = 0;
	ecc_info->ecc_block_1_physic_size = 0;
	ecc_info->ecc_block_1_valid_size = 0;
	#endif

	for (i = 0; i < 8; i++) {
		if (i % 4 == 0) {
			DDR_DBG_PRINT("\r\n");
			print_hex((u64)data + i * 4);
			DDR_DBG_PRINT(":");
		}
		print_hex(__raw_readl((u64)data + i * 4));
	}
}

#if defined (DDR_INIT_PERFORMACE_PRINT)
void m57_ddr_init_time_print(void)
{
	DDR_DBG_PRINT("\r\nddr init start: ");
	print_dec(ddr_init_ticks);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(ddr_init_elapsed);
	DDR_DBG_PRINT("ms\r\n");

	DDR_DBG_PRINT("\r\n1st ddrmc_sys_glb_init start: ");
	print_dec(glb_init_ticks[0]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(glb_init_elapsed[0]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\nddrphy_zqc_seq start: ");
	print_dec(phy_zqc_ticks);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(phy_zqc_elapsed);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\n2nd ddrmc_sys_glb_init start: ");
	print_dec(glb_init_ticks[1]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(glb_init_elapsed[1]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs0 caeye start: ");
	print_dec(caeye_ticks[0]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(caeye_elapsed[0]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs1 caeye start: ");
	print_dec(caeye_ticks[1]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(caeye_elapsed[1]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs0 rdgate start: ");
	print_dec(rdgate_ticks[0]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(rdgate_elapsed[0]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs0 rdeye start: ");
	print_dec(rdeye_ticks[0]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(rdeye_elapsed[0]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs1 rdgate start: ");
	print_dec(rdgate_ticks[1]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(rdgate_elapsed[1]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs1 rdeye start: ");
	print_dec(rdeye_ticks[1]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(rdeye_elapsed[1]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\nwrlvl start: ");
	print_dec(wrlvl_ticks);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(wrlvl_elapsed);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs0 wreye start: ");
	print_dec(wreye_ticks[0]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(wreye_elapsed[0]);
	DDR_DBG_PRINT("us\r\n");

	DDR_DBG_PRINT("\r\ncs1 wreye start: ");
	print_dec(wreye_ticks[1]);
	DDR_DBG_PRINT("us, cost: ");
	print_dec(wreye_elapsed[1]);
	DDR_DBG_PRINT("us\r\n");
}
#endif

#ifdef DDR_DETECT_BOARD_ID
static void ddr_board_id_detect(void)
{
	u8 adc_board_id;
	int i, board_info_num;

	adc_board_id = get_board_id();
#if TEST_DEBUG_LOG_LEVEL>0
	DDR_DBG_PRINT("\r\nadc_board_id=");
	print_dec(adc_board_id);
#endif

	board_info_num = sizeof(ddr_board_id_info) / sizeof(ddr_board_id_info[0]);
#if TEST_DEBUG_LOG_LEVEL>0
	DDR_DBG_PRINT("\r\nboard_info_num=");
	print_dec(board_info_num);
#endif
	for (i = 0; i < board_info_num; i++) {
		if (adc_board_id == ddr_board_id_info[i][0])
			break;
	}
	if (i >= board_info_num) {
		DDR_DBG_PRINT("\r\nunsupported board id: ");
		print_dec(adc_board_id);
		DDR_DBG_PRINT("\n");
		while (1);
	}
	ddr_detect_board_id = i;
#if TEST_DEBUG_LOG_LEVEL>0
	DDR_DBG_PRINT("\r\nddr_detect_board_id=");
	print_dec(ddr_detect_board_id);
#endif
	boot_freq_point = ddr_board_id_info[ddr_detect_board_id][3];
#if defined (AX637_DDR_CONFIG_3733) || defined(AXM57_DDR_CONFIG_3733)
	if (boot_freq_point > DDR_CLK_1866M)
		boot_freq_point = DDR_CLK_1866M;
#endif
	wdqs_en = ddr_board_id_info[ddr_detect_board_id][4];
	clkwr_need_shift = ddr_board_id_info[ddr_detect_board_id][5];
	DDR_DBG_PRINT("\r\nboard id :");
	print_dec(ddr_detect_board_id);
	DDR_DBG_PRINT(", dram_clk=");
	print_dec(boot_freq_point);
	DDR_DBG_PRINT(", wdqs_en=");
	print_dec(wdqs_en);
	DDR_DBG_PRINT(", clkwr_need_shift=");
	print_dec(clkwr_need_shift);
}
#endif

void m57h_ddr_init(void)
{
#if defined (DDR_INIT_PERFORMACE_PRINT)
	ddr_init_ticks = getCurrTime(USEC);
#endif
#ifdef DDR_DETECT_BOARD_ID
	ddr_board_id_detect();
#else
#if TEST_DEBUG_LOG_LEVEL>0
	DDR_DBG_PRINT("dram_clk=");
	print_dec(boot_freq_point);
#endif
#endif
	ddrmc_sys_glb_init();
	sdram_init();
	__raw_writel(DDR_SYS_GLB__BASE_ADDR + DDR_SYS_GLB_ABORT_RST_CLR_ADDR, 1 << 13);
#if defined (DDR_INIT_PERFORMACE_PRINT)
	ddr_init_elapsed = getCurrTime(USEC) - ddr_init_ticks;
	m57_ddr_init_time_print();
#endif
	#ifdef DDR_OFFLINE_SCAN
	ddr_scan_result_proc(DRAM_LP4, DRAM_CS_0);
	#ifdef M57_LPDDR4_DUAL_RANK
	ddr_scan_result_proc(DRAM_LP4, DRAM_CS_1);
	#endif
	#endif
}
