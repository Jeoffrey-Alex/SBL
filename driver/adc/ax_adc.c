//PRQA S 3200, 3332 EOF

/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "ax_adc.h"
#include "ax_adc_hw.h"
#include "efuse_drv.h"
#include "timer.h"
#include "cmn.h"
#include "m57_chip_reg.h"
#include "printf.h"
#include "Thermal_Cfg.h"
#ifdef PRODUCT_SBL
#include "board.h"
#endif

#if (CONFIG_ADC_AXERA_STL == STD_ON) && defined(PRODUCT_BARE_DEMO)
#include "Adc_stl.h"
#endif

/* Structure to hold ADC hardware information */
static struct adc_hw_info adc_info;

/**
 * adc_writel - Writes a 32-bit value to a specific ADC register offset.
 *
 * @value: The 32-bit value to be written to the register.
 * @offset: The offset from the base address of the ADC register.
 *
 */
static inline void adc_writel(u32 value, u32 offset)
{
#if (CONFIG_ADC_AXERA_STL == STD_ON) && defined(PRODUCT_BARE_DEMO)
	adc_stl_rback_written_config(adc_info.reg_base + offset, value);
#else
	writel(value, adc_info.reg_base + offset);
#endif
}

/**
 * adc_readl - Reads a 32-bit value from the ADC register at the specified offset.
 * @offset: The offset from the base address of the ADC register to read from.
 *
 * Returns:
 * The 32-bit value read from the specified ADC register offset.
 */
static inline u32 adc_readl(u32 offset)
{
	return readl(adc_info.reg_base + offset);
}

/**
 * @brief Converts an ADC step value to a corresponding voltage value.
 *
 * @param step The ADC step value to be converted to voltage.
 * @return The calculated voltage value in millivolts (mV).
 *
 * @note Ensure that `adc_info.vref_vol` is properly initialized with the
 *       reference voltage in millivolts before calling this function.
 */
u32 step2vol(u32 step, u32 vref_step)
{
	double vol = 0;

	/* vol(mv) = step_meas/step_bg * 900 */
	vol = ((double)step / (double)vref_step) * 900.0;

	return (u32)vol;
}

/**
 * @brief Configures and enables the ADC clock, reset, and release reset.
 *
 * Registers used:
 * - SAFETY_WRAP_CLK_G_EB_3_SET: Clock enable register for ADC.
 * - SAFETY_WRAP_SW_RST_3_SET: Reset enable register for ADC.
 * - SAFETY_WRAP_SW_RST_3_CLR: Reset clear register for ADC.
 */
static void adc_clk_rst_eb_set(void)
{
	/*en adc clk eb*/
	writel(CLK_G_EB_3_CLK_SAFE_THM_ADC_EB_MASK_U32 | CLK_G_EB_3_PCLK_SAFE_THM_ADC_EB_MASK_U32, SAFETY_WRAP_CLK_G_EB_3_SET);

	/*en adc en rst eb*/
	writel(SW_RST_3_THM_ADC_SW_RST_MASK_U32 | SW_RST_3_THM_ADC_SW_PRST_MASK_U32, SAFETY_WRAP_SW_RST_3_SET);

	udelay(10);

	/*en adc release rst*/
	writel(SW_RST_3_THM_ADC_SW_RST_MASK_U32 | SW_RST_3_THM_ADC_SW_PRST_MASK_U32, SAFETY_WRAP_SW_RST_3_CLR);
}

/**
 * ax_adc_hw_init - Initialize the ADC (Analog-to-Digital Converter) module.
 *
 * @base_addr: The base address of the ADC registers.
 *
 * Return:
 *  - 0 on success.
 *  - -1 if there is an error reading the EFUSE data or if the THM_VREF value is invalid.
 */
int ax_adc_hw_init(unsigned int base_addr)
{
	u32 thm_vref = 0, vptatsel = 0;
	int  efuse_data = 0;
	int ret = (int)EFUSE_SUCCESS;

	adc_info.reg_base = base_addr;

	/*enable clk & rst*/
	adc_clk_rst_eb_set();

	/*read thm_vref from efuse blk2 bit0-bit6*/
	ret = (int)efuse_read(EFSC0_BLK_ID(2), &efuse_data);
	if(ret != (int)EFUSE_SUCCESS) {
		return -1;
	}

	thm_vref = ((u32)efuse_data & 0x7FU) << 5U;
	if(0U == thm_vref) {
#ifdef PRODUCT_SBL_BOOT
		debug("thm_vref init failed, Use Default\n");
#endif
	}

	/*1. holding adc phy rst, low active*/
	adc_writel(0, AX_THM_ADC_RSTN);

	/*2. set thm_vref*/
	if(thm_vref != 0U) {
		vptatsel = adc_readl(AX_THM_CTRL);
		vptatsel &= ADC_VPTATSEL_MASK;
		thm_vref |= vptatsel;
		adc_writel(thm_vref, AX_THM_CTRL);
	}

	/*3. set adc filter*/
	adc_writel(FILTER_VOL_NUM, AX_THM_FILTER);
	adc_writel(FILTER_VOL_TRIGGER_EN_MASK, AX_THM_FILTER_TRIG_EN);

	/*Set the time consumption of a single loop sampling, (MON_INTERVAL << 6) * 41.666 = us*/
	writel(MON_INTERVAL_MASK, AX_THM_MON_INTERVAL);

	/*4. Enable the Internal clocks related to the THM controller*/
	adc_writel(ADC_DIV_CLK_EN_MASK | THM_DIV_CLK_EN_MASK, AX_THM_DIV_CLK_EN);

	/*5. release adc phy rst*/
	adc_writel(ADC_RST_EN_MASK, AX_THM_ADC_RSTN);

	/*6. enable single measure*/
	/*clr interrupt flag & mask*/
	adc_writel(0, AX_THM_INT_OTHER_MASK);
	writel(AX_THM_INT_STS_MASK, AX_THM_INT_OTHER_CLR);

	return 0;
}

/**
 * ax_adc_single_mode_simple_get - Perform a single ADC measurement for a specific channel.
 *
 * @channel: The ADC channel to measure. Must be less than or equal to AX_THM_CHANNEL_MAX_NUM.
 *
 * Return:
 *  - The ADC step value for the specified channel on success.
 *  - -1 if the channel number is invalid or if the measurement times out.
 */
int ax_adc_single_mode_simple_get(u32 channel)
{
	u32 step = 0;
	int timeout = 0;

	/* Check if the channel number is valid */
	if (channel > AX_THM_CHANNEL_MAX_NUM) {
		return -1;
	}

	/* 1. Clear interrupt status */
	adc_writel(AX_THM_INT_STS_MASK, AX_THM_INT_OTHER_CLR);

	/* 2. Select ADC channel and trigger single measurement */
	if (channel < 2U) {
		adc_writel((u32)MSR_ONE_AIN_EN(channel), AX_THM_MSR_ONE_EN);
	} else {
		adc_writel((u32)(MSR_ONE_AIN_EN(channel) << MSR_ONE_AIN_SHIFT), AX_THM_MSR_ONE_EN);
	}

	/* 3. Wait for single measurement to complete */
	timeout = AX_ADC_CALCULATE_TIMEOUT;
	while (1) {
		if (MSR_ONE_RAW_INT_STS == (adc_readl(AX_THM_INT_RAW_STS) & MSR_ONE_RAW_INT_STS)) {
			if (channel < 2U) {
				step = adc_readl(AX_THM_MSR_RSLT_TEMP0 + (channel * AX_THM_MSR_RSLT_AIN_OFFSET));
			} else {
				if((u32)AX_THM_VREF_HW_CHN == channel) {
					step = adc_readl(AX_THM_MSR_RSLT_VREF);
				} else {
					step = adc_readl(AX_THM_MSR_RSLT_AIN0 + ((channel - 2U) * AX_THM_MSR_RSLT_AIN_OFFSET));
				}
			}
			break;
		}
		if (timeout-- <= 0) {
			break;
		}

		udelay(10);
	}

	/* Check if the measurement timed out */
	if (timeout <= 0) {
		return -1;
	}

	return (int)step;
}

uint8_t ax_adc_board_get(void)
{
#if defined(DDR_FORCE_FIXED_BOARD_ID)
	return AX_FORCE_DUMMY_BOARD;
#else
	uint8_t board_id = 0;
	int step = 0, ret = 0;

	ret = ax_adc_hw_init(AX_THM_CTRL_BASE);
	if (ret != 0) {
#ifdef PRODUCT_SBL_BOOT
		printf("ADC hardware initialization failed\n");
#endif
		return 0;
	}

	/* Read the board ID channel step from the ADC */
	step = ax_adc_single_mode_simple_get(AX_THM_BOARD_ID_CHN);
	/* m57 thermal_ctrl range is 4096, hardware board ID range is 1024 */
	step = step / 4;

	/* Store the board ID in the adc_info structure */
	if(step > 0xE0 && step < 0x120) {
		board_id = AX_EVB_BOARD_ID;
	} else if(step > 0x160 && step < 0x1A0) {
		board_id = AX_DEMO_BOARD_ID;
	} else if(step > 0x320 && step < 0x360) {
		board_id = AX_637_DEMO_BOARD_ID;
	} else if(step > 0x360 && step < 0x3A0) {
		board_id = AX_637A_DEMO_BOARD_ID;
	} else {
		board_id = (uint8_t)step;
	}

	return board_id;
#endif
}

/* Adc Monitor mode is used in bare-metal environments */
#if defined(PRODUCT_BARE_DEMO) || defined(PRODUCT_CAMERA)
/**
 * @brief Converts a temperature value to an ADC step value.
 *
 * @param temp The temperature in Celsius.
 * @return The calculated ADC step value.
 */
static int temp2step(int temp)
{
	const double factor = (4096.0 * 0.002368492) / 1800.0;
	double step_float = 0.0;

	step_float = ((double)temp + 273000.0) * factor;

	return (int)step_float;
}

/**
 * @brief Converts an ADC step value to a temperature value.
 *
 * @param step The ADC step value.
 * @return The calculated temperature in Celsius.
 */
int step2temp(int step, int vref_step)
{
	/*temp= ((step / step_bg* 0.90)*445.34 – 289.19) * 1000.0 */
	double temp = 0.0;
	temp = ((((double)step / (double)vref_step) * 0.90) * 445.34 - 289.19) * 1000.0;

	return (int)temp;
}

/**
 * ax_adc_monitor_mode_channel_config - Configures the ADC monitor mode for a specific channel.
 *
 * @channel: The ADC channel to configure. Must be a valid channel number.
 *           Valid range is 0 to AX_THM_CHANNEL_MAX_NUM.
 */
void ax_adc_monitor_mode_channel_config(u32 channel)
{
	u32 val = 0;

	if(channel < 2U || channel == (u32)AX_THM_VREF_CHN) {
		val = adc_readl(AX_ADC_MON_CH);
		val |= (u32)MSR_ONE_AIN_EN(channel);
	} else {
		val = adc_readl(AX_ADC_MON_CH);
		val |= (u32)(MSR_ONE_AIN_EN(channel) << MSR_ONE_AIN_SHIFT);
	}

	adc_writel(val, AX_ADC_MON_CH);
}

/**
 * @brief Enables or disables the ADC monitor mode calculation.
 *
 * @param enable A boolean value indicating whether to enable (TRUE) or
 *               disable (FALSE) the monitor mode calculation.
 */
void ax_adc_monitor_mode_calculate_config(boolean enable)
{
	adc_writel(enable, AX_THM_MON_EN);
}

/**
 * ax_adc_monitor_mode_simple_get - Retrieve ADC monitor mode simpling value for a given channel
 *
 * @channel: The ADC channel number to retrieve the value for.
 *           Must be less than or equal to AX_THM_CHANNEL_MAX_NUM.
 *
 * Return: 0 on success, or -1 if the channel number is invalid.
 * @note: This interface requires the user to integrate periodic calls, with a recommended cycle time greater than 20ms.
 */
int ax_adc_monitor_mode_simple_get(u32 channel)
{
	u32 step = 0;

	/* Check if the channel number is valid */
	if (channel > AX_THM_CHANNEL_MAX_NUM) {
		return -1;
	}

	if (channel < 2U) {
		step = adc_readl(AX_THM_MSR_RSLT_TEMP0 + (channel * AX_THM_MSR_RSLT_AIN_OFFSET));
	} else {
		if((u32)AX_THM_VREF_HW_CHN == channel) {
			step = adc_readl(AX_THM_MSR_RSLT_VREF);
		} else {
			step = adc_readl(AX_THM_MSR_FILTER_RSLT_AIN0 + ((channel - 2U) * AX_THM_MSR_RSLT_AIN_OFFSET));
		}
	}

	return (int)step;
}

/**
 * @brief Configures the thermal abort settings.
 * @details This function sets or clears the thermal abort enable bit in the safety reset control register
 *          based on the THERMAL_ABORT_EN configuration macro.
 */
static void adc_thm_abort_config(void)
{
	uint32 val = 0U;

	/*low temp*/
	val = (uint32)temp2step(THERMAL_TEMP_LOW) & 0xFFF; // Ensure the value fits within 12 bits
	adc_writel(val, AX_THM_TEMP_LOW);

	/*median temp*/
	val = (uint32)temp2step(THERMAL_TEMP_MEDIAN) & 0xFFF; // Ensure the value fits within 12 bits
	adc_writel(val, AX_THM_TEMP_MEDIAN);

	/*default high temp*/
	adc_writel(0xFFF, AX_THM_TEMP_HIGH);

	/*en thm abort*/
#if (THERMAL_ABORT_EN == STD_ON)
	/*high temp*/
	val = (uint32)temp2step(THERMAL_TEMP_HIGH) & 0xFFF; // Ensure the value fits within 12 bits
	adc_writel(val, AX_THM_TEMP_HIGH);
	writel(ABORT_THM_EN, SAFETY_RST_CTRL_SET);
#endif
}

/**
 * @brief Initializes the ADC (Analog-to-Digital Converter) hardware and configures
 *        the monitoring mode for specific ADC channels.
 *
 * @param base_addr The base address of the ADC hardware to initialize.
 *
 * @note The function assumes that the ADC channel identifiers (e.g.,
 *       AX_THM_CPU_TEMP_HW_CHN) and the macro ARRAY_SIZE are defined elsewhere
 *       in the codebase.
 */
void ax_adc_init(unsigned int base_addr)
{
	int ret = 0, i = 0;
	int adc_channel_group[] = {AX_THM_VREF_CHN, AX_THM_CPU_TEMP_HW_CHN, AX_THM_NPU_TEMP_HW_CHN, AX_THM_VSS_VOL_HW_CHN,
		AX_THM_VDD_SAF_VOL_HW_CHN, AX_THM_VDD_MAIN_VOL_HW_CHN, AX_THM_VDD_NPU_VOL_HW_CHN};

	/* Hardware resource initialization */
	ret = ax_adc_hw_init(base_addr);
	if (0 == ret) {
		adc_writel(0, AX_THM_ADC_RSTN);
		for(i = 0; i < (int)ARRAY_SIZE(adc_channel_group); i++) {
			ax_adc_monitor_mode_channel_config((u32)adc_channel_group[i]);
		}

		adc_writel(ADC_RST_EN_MASK, AX_THM_ADC_RSTN);
		udelay(100);
		ax_adc_monitor_mode_calculate_config(TRUE);
	} else {
		printf("ADC init failed\n");
	}

	/* High-temperature restart function configuration */
	adc_thm_abort_config();

#if (CONFIG_ADC_AXERA_STL == STD_ON)
	ret = (int)Adc_Cycle_Stl_Init();
	if (ret != E_OK) {
		printf("Adc_Cycle_Stl_Init failed\n");
	}
#endif
}
#endif
