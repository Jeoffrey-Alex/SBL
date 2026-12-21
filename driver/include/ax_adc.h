/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __AX_ADC_H__
#define __AX_ADC_H__

#include "cmn.h"

u32 step2vol(u32 step, u32 vref_step);
int ax_adc_hw_init(unsigned int base_addr);
int ax_adc_single_mode_simple_get(u32 channel);
uint8_t ax_adc_board_get(void);

#if defined(PRODUCT_BARE_DEMO) || defined(PRODUCT_CAMERA)
int step2temp(int step, int vref_step);
void ax_adc_monitor_mode_channel_config(u32 channel);
void ax_adc_monitor_mode_calculate_config(boolean enable);
int ax_adc_monitor_mode_simple_get(u32 channel);
void ax_adc_init(unsigned int base_addr);
int ax_thermal_rpmsg_process(void);
#endif

#endif //__AX_ADC_H__
