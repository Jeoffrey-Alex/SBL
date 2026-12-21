/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __AX_ADC_HW_H__
#define __AX_ADC_HW_H__
#include "cmn.h"

/**
 * struct adc_hw_info - Hardware information for ADC (Analog-to-Digital Converter).
 * @reg_base: Base address of the ADC hardware registers.
 * @vref_vol: Reference voltage value for the ADC in millivolts.
 */
struct adc_hw_info {
	u32 reg_base;
	u32 vref_vol;
};

/**
* @brief Return code for failure/error.
* @implements SymbolDefinitions_enumeration
*/
#define E_NOT_OK    0x01

/**
* @brief Success return code
*/
#define E_OK      0x00

/**
* @brief ON State.
* @implements SymbolDefinitions_enumeration
*/
#define STD_ON      0x01

/**
* @brief OFF state.
* @implements SymbolDefinitions_enumeration
*/
#define STD_OFF     0x00

typedef uint8 Std_ReturnType;

#define AX_ADC_CALCULATE_TIMEOUT	(2000000)
#define AX_THM_CHANNEL_MAX_NUM		(23U)
#define AX_THM_MA_TEM_EN			0x0U
#define AX_THM_MA_ADC_EN			0x4U
#define AX_THM_MA_TEM_CTRL			0x8U
#define AX_THM_MA_ADC_CTRL			0xCU
#define AX_THM_CTRL					0x10U
#define AX_THM_DIV_CLK_EN			0x14U
#define AX_THM_ADC_DIV_CLK			0x18U
#define AX_THM_ADC_RSTN				0x1CU
#define AX_THM_FILTER				0x20U
#define AX_THM_FILTER_TRIG_EN		0x24U
#define AX_THM_STAP_TEMP			0x28U
#define AX_THM_MSR_ONE_EN			0x2CU
#define AX_THM_MSR_STATE			0x30U
#define AX_THM_MSR_RSLT_TEMP0		0x94U
#define AX_THM_MSR_RSLT_TEMP1		0x98U
#define AX_THM_MSR_RSLT_AIN0		0xA4U
#define AX_THM_MSR_RSLT_VREF		0xF4U
#define AX_THM_MSR_FILTER_RSLT_AIN0	0xF8U
#define AX_ADC_MON_CH				0x148U
#define AX_THM_MON_EN				0x14CU
#define AX_THM_MON_INTERVAL			0x150U
#define AX_THM_TEMP_HIGH			0x154U
#define AX_THM_TEMP_MEDIAN			0x158U
#define AX_THM_TEMP_LOW				0x15CU
#define AX_THM_INT_OTHER_MASK		0x220U
#define AX_THM_INT_OTHER_CLR		0x224U
#define AX_THM_INT_RAW_STS			0x228U
#define AX_THM_INT_STS_OTHER		0x22CU
#define AX_THM_INT_STS_MASK			0xFFFFFFFFU
#define ADC_VPTATSEL_MASK			(0x1FU)

#define EFSC0_BLK_ID(x)				(x)
#define ADC_DIV_CLK_EN_MASK			(0x1U)
#define THM_DIV_CLK_EN_MASK			(0x2U)
#define ADC_RST_EN_MASK				(0x1U)
#define FILTER_VOL_TRIGGER_EN_MASK	(0x1U)
#define FILTER_VOL_NUM				(0x0U)
#define MON_INTERVAL_MASK			(0x3CU)
#define MSR_ONE_VREF_SHIFT			(4U)
#define MSR_ONE_VREF_EN				((unsigned int)(((unsigned int)(1)) << MSR_ONE_VREF_SHIFT))
#define MSR_ONE_AIN_SHIFT			(3U)
#define MSR_ONE_AIN_EN(x)			BIT(x)
#define MSR_ONE_RAW_INT_STS			(0x100U)
#define AX_THM_MSR_RSLT_AIN_OFFSET	(4U)
#define AX_THM_CPU_TEMP_HW_CHN		(0)
#define AX_THM_NPU_TEMP_HW_CHN		(1)
#define AX_THM_VREF_CHN				(4)
#define AX_THM_BOARD_ID_CHN			(17)
#define AX_THM_VSS_VOL_HW_CHN		(18)
#define AX_THM_VDD_SAF_VOL_HW_CHN	(19)
#define AX_THM_VDD_MAIN_VOL_HW_CHN	(20)
#define AX_THM_VDD_NPU_VOL_HW_CHN	(21)
#define AX_THM_VREF_HW_CHN			(22)

#define CLK_G_EB_3_CLK_SAFE_THM_ADC_EB_MASK_U32			((uint32)0x00000080UL)
#define CLK_G_EB_3_PCLK_SAFE_THM_ADC_EB_MASK_U32		((uint32)0x00000100UL)
#define SW_RST_3_THM_ADC_SW_RST_MASK_U32				((uint32)0x00040000UL)
#define SW_RST_3_THM_ADC_SW_PRST_MASK_U32				((uint32)0x00080000UL)

#define AXERA_CRTL                    (AX_THM_CTRL_BASE + AX_THM_CTRL)
#define AXERA_DIV_CLK_EN              (AX_THM_CTRL_BASE + AX_THM_DIV_CLK_EN)
#define AXERA_ADC_RSTN                (AX_THM_CTRL_BASE + AX_THM_ADC_RSTN)
#define AXERA_FILTER_VOL_TRIGGER_EN   (AX_THM_CTRL_BASE + AX_THM_FILTER_TRIG_EN)
#define AXERA_STAP_TEMP               (AX_THM_CTRL_BASE + AX_THM_STAP_TEMP)
#define AXERA_THM_MON_CH              (AX_THM_CTRL_BASE + AX_ADC_MON_CH)
#define AXERA_THM_TEMP_HIGH           (AX_THM_CTRL_BASE + AX_THM_TEMP_HIGH)
#define AXERA_THM_TEMP_MEDIAN         (AX_THM_CTRL_BASE + AX_THM_TEMP_MEDIAN)
#define AXERA_THM_TEMP_LOW            (AX_THM_CTRL_BASE + AX_THM_TEMP_LOW)

#define ABORT_THM_EN                  BIT(12)
#define SAFETY_RST_CTRL_SET           (SAFETY_GLB_AON_BASE + 0x10U)

#define AX_EVB_BOARD_ID			(4U)
#define AX_DEMO_BOARD_ID		(6U)
#define AX_637_DEMO_BOARD_ID	(13U)
#define AX_637A_DEMO_BOARD_ID	(14U)

int ax_adc_hw_init(unsigned int base_addr);
int ax_adc_single_mode_simple_get(u32 channel);

#if defined(PRODUCT_BARE_DEMO) || defined(PRODUCT_CAMERA)
int step2temp(int step, int vref_step);
void ax_adc_monitor_mode_channel_config(u32 channel);
void ax_adc_monitor_mode_calculate_config(boolean enable);
int ax_adc_monitor_mode_simple_get(u32 channel);
void ax_adc_init(unsigned int base_addr);
void thm_virt_init(void);
#endif

#endif //__AX_ADC_HW_H__
