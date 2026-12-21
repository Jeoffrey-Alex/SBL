/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __DRV_PINMUX_H__
#define __DRV_PINMUX_H__


#include "common_spl.h"
#include "cmn.h"

typedef enum  {
	//G0
	pin_mcu_rstn_in = 0,
	pin_ptest,
	pin_safty_x24m_xin,
	//G1
	pin_gpio1_a00,
	pin_gpio1_a01,
	pin_gpio1_a02,
	pin_gpio1_a03,
	pin_gpio1_a04,
	pin_gpio1_a05,
	pin_gpio1_a06,
	pin_gpio1_a07,
	pin_gpio1_a08,
	pin_gpio1_a09,
	pin_gpio1_a10,
	pin_gpio1_a11,
	pin_gpio1_a12,
	pin_gpio1_a13,
	pin_gpio1_a14,
	pin_gpio1_a15,
	//G2
	pin_gpio1_a16,
	pin_gpio1_a20,
	pin_gpio1_a18,
	pin_gpio1_a19,
	pin_gpio1_a17,
	pin_gpio1_a21,
	//G3
	pin_gpio1_a22,
	pin_gpio1_a23,
	pin_gpio1_a27,
	pin_gpio1_a25,
	pin_gpio1_a28,
	pin_gpio1_a29,
	pin_gpio1_a26,
	pin_gpio1_a30,
	pin_gpio1_a31,
	pin_gpio2_a00,
	pin_gpio2_a01,
	pin_gpio1_a24,
	//G4
	pin_bootmode0,
	pin_gpio2_a28,
	pin_bootmode2,
	pin_bootmode3,
	pin_bootmode1,
	pin_bootmode4,
	pin_tdo,
	pin_trstn,
	pin_tdi,
	pin_tck,
	pin_tms,
	//G5
	pin_gpio2_a23,
	pin_gpio2_a27,
	pin_gpio3_a01,
	pin_gpio2_a26,
	pin_gpio3_a02,
	pin_gpio2_a25,
	pin_gpio2_a22,
	pin_gpio2_a29,
	pin_gpio2_a30,
	pin_gpio2_a04,
	pin_gpio2_a24,
	pin_gpio2_a05,
	pin_gpio2_a02,
	pin_gpio2_a03,
	pin_gpio2_a21,
	pin_gpio2_a06,
	pin_gpio3_a00,
	pin_gpio2_a07,
	pin_gpio2_a31,
	pin_gpio2_a20,
	pin_gpio2_a09,
	pin_gpio2_a08,
	//G6
	pin_gpio3_a19,
	pin_mcu_rstn_out,
	pin_gpio3_a17,
	pin_gpio3_a18,
	pin_gpio3_a15,
	pin_gpio3_a16,
	pin_gpio3_a14,
	pin_gpio3_a13,
	pin_gpio3_a12,
	pin_gpio3_a11,
	pin_gpio3_a10,
	pin_gpio3_a09,
	pin_gpio3_a08,
	pin_gpio3_a07,
	pin_gpio3_a06,
	pin_gpio3_a05,
	pin_gpio3_a04,
	pin_gpio3_a03,
	//G7
	pin_gpio4_a15,
	pin_gpio4_a12,
	pin_gpio4_a01,
	pin_gpio4_a05,
	pin_gpio4_a03,
	pin_gpio4_a04,
	pin_gpio4_a02,
	pin_gpio4_a00,
	pin_gpio4_a06,
	pin_gpio4_a07,
	pin_gpio4_a09,
	pin_gpio4_a11,
	pin_gpio4_a16,
	pin_gpio4_a10,
	pin_gpio4_a13,
	pin_gpio4_a08,
	pin_gpio4_a17,
	pin_gpio4_a14,
	//G8
	pin_sd_dat0,
	pin_sd_dat1,
	pin_sd_cmd,
	pin_sd_clk,
	pin_sd_dat3,
	pin_sd_dat2,
	//G9
	pin_emmc_dat7,
	pin_emmc_ds,
	pin_emmc_dat6,
	pin_emmc_dat5,
	pin_emmc_reset_n,
	pin_emmc_dat4,
	pin_emmc_dat2,
	pin_emmc_cmd,
	pin_emmc_clk,
	pin_emmc_dat1,
	pin_emmc_dat3,
	pin_emmc_dat0,
	//G10
	pin_gpio0_a07,
	pin_gpio0_a08,
	pin_gpio0_a02,
	pin_gpio0_a09,
	pin_gpio0_a03,
	pin_gpio0_a04,
	pin_gpio0_a00,
	pin_gpio0_a01,
	pin_gpio0_a11,
	pin_gpio0_a13,
	pin_gpio0_a10,
	pin_gpio0_a06,
	pin_gpio0_a14,
	pin_gpio0_a12,
	pin_gpio0_a05,
	//G11
	pin_gpio5_a00,
	pin_gpio5_a12,
	pin_gpio5_a01,
	pin_gpio5_a13,
	pin_gpio5_a09,
	pin_gpio5_a08,
	pin_gpio5_a04,
	pin_gpio5_a03,
	pin_gpio5_a02,
	pin_gpio5_a06,
	pin_main_rstn_out,
	pin_gpio5_a11,
	pin_gpio5_a05,
	pin_gpio5_a07,
	pin_gpio5_a10,
	//G12
	pin_main_rstn_in,
	pin_main_x24m_xin,
	//
	PIN_NAME_INDEX_MAX
} PIN_NAME_INDEX;

typedef struct {
	u32       pin_reg_base;
	u32       pin_reg_offset;
} PIN_NAME_ADDR_INDX;


typedef enum
{
	PIN_FUNC_SEL_MODE0 = 0,
	PIN_FUNC_SEL_MODE1,
	PIN_FUNC_SEL_MODE2,
	PIN_FUNC_SEL_MODE3,
	PIN_FUNC_SEL_MODE4,
	PIN_FUNC_SEL_MODE5,
	PIN_FUNC_SEL_MODE6,
	PIN_FUNC_SEL_MODE7,
	PIN_FUNC_SEL_MAX
} PIN_FUNC_SEL;

typedef enum
{
	PIN_PULL_TYPE_NO_PULL = 0,
	PIN_PULL_TYPE_PULL_DOWN,
	PIN_PULL_TYPE_PULL_UP,
	PIN_PULL_TYPE_MAX
} PIN_PULL_TYPE;

typedef enum
{
	PIN_SCHMIT_DISABLE = 0,
	PIN_SCHMIT_ENABLE,
	PIN_SCHMIT_CTRL_MAX
} PIN_SCHMIT_CTRL;

typedef enum
{
	PIN_DRIVE_STRENGTH_0 = 0,
	PIN_DRIVE_STRENGTH_1,
	PIN_DRIVE_STRENGTH_2,
	PIN_DRIVE_STRENGTH_3,
	PIN_DRIVE_STRENGTH_4,
	PIN_DRIVE_STRENGTH_5,
	PIN_DRIVE_STRENGTH_6,
	PIN_DRIVE_STRENGTH_7,
	PIN_DRIVE_STRENGTH_8,
	PIN_DRIVE_STRENGTH_9,
	PIN_DRIVE_STRENGTH_10,
	PIN_DRIVE_STRENGTH_11,
	PIN_DRIVE_STRENGTH_12,
	PIN_DRIVE_STRENGTH_13,
	PIN_DRIVE_STRENGTH_14,
	PIN_DRIVE_STRENGTH_15,
	PIN_DRIVE_STRENGTH_MAX
} PIN_DRIVE_STRENGTH;

typedef struct {
	PIN_NAME_INDEX         pin_name;
	PIN_FUNC_SEL           func_sel;
	PIN_PULL_TYPE          pull_type;
	PIN_SCHMIT_CTRL        schmit_enable;
	PIN_DRIVE_STRENGTH     drive_strength;
} PINMUX_CONFIG_ITEM;

typedef enum
{
	PINMUX_INIT_SEL_BASIC = 0,
	PINMUX_INIT_SEL_EMMC,
	PINMUX_INIT_SEL_OSPI,
	PINMUX_INIT_SEL_QSPI,
	PINMUX_INIT_SEL_SLT,
	PINMUX_INIT_SEL_CAMERA
} PINMUX_INIT_SEL;


int pin_pinmux_config(PIN_NAME_INDEX pin_name, PIN_FUNC_SEL func_sel, PIN_PULL_TYPE pull_type, PIN_SCHMIT_CTRL schmit_enable, PIN_DRIVE_STRENGTH drive_strength);
int pinmux_init(PINMUX_INIT_SEL pinmux_init_sel);


#endif //__DRV_PINMUX_H__
