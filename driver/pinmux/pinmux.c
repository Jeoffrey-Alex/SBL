/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "pinmux.h"
#include "printf.h"

#if defined(PRODUCT_SBL)
#include "sbl/pinmux_demo.h"
#elif defined(PRODUCT_BARE_DEMO)
#include "bare_demo/pinmux_demo.h"
#elif defined(PRODUCT_CAMERA)
#include "camera/pinmux_demo.h"
#endif

static PIN_NAME_ADDR_INDX pin_name_addr_table[PIN_NAME_INDEX_MAX] = {
	//G0
	{PIN_MUX_G0_BASE, 0x0c},  //mcu_rstn_in
	{PIN_MUX_G0_BASE, 0x18},  //ptest
	{PIN_MUX_G0_BASE, 0x24},  //safty_x24m_xin
	//G1
	{PIN_MUX_G1_BASE, 0x0c},  //gpio1_a00
	{PIN_MUX_G1_BASE, 0x18},  //gpio1_a01
	{PIN_MUX_G1_BASE, 0x24},  //gpio1_a02
	{PIN_MUX_G1_BASE, 0x30},  //gpio1_a03
	{PIN_MUX_G1_BASE, 0x3C},  //gpio1_a04
	{PIN_MUX_G1_BASE, 0x48},  //gpio1_a05
	{PIN_MUX_G1_BASE, 0x54},  //gpio1_a06
	{PIN_MUX_G1_BASE, 0x60},  //gpio1_a07
	{PIN_MUX_G1_BASE, 0x6C},  //gpio1_a08
	{PIN_MUX_G1_BASE, 0x78},  //gpio1_a09
	{PIN_MUX_G1_BASE, 0x84},  //gpio1_a10
	{PIN_MUX_G1_BASE, 0x90},  //gpio1_a11
	{PIN_MUX_G1_BASE, 0x9C},  //gpio1_a12
	{PIN_MUX_G1_BASE, 0xA8},  //gpio1_a13
	{PIN_MUX_G1_BASE, 0xB4},  //gpio1_a14
	{PIN_MUX_G1_BASE, 0xC0},  //gpio1_a15
	//G2
	{PIN_MUX_G2_BASE, 0x0c},  //gpio1_a16
	{PIN_MUX_G2_BASE, 0x18},  //gpio1_a20
	{PIN_MUX_G2_BASE, 0x24},  //gpio1_a18
	{PIN_MUX_G2_BASE, 0x30},  //gpio1_a19
	{PIN_MUX_G2_BASE, 0x3C},  //gpio1_a17
	{PIN_MUX_G2_BASE, 0x48},  //gpio1_a21
	//G3
	{PIN_MUX_G3_BASE, 0x0c},  //gpio1_a22
	{PIN_MUX_G3_BASE, 0x18},  //gpio1_a23
	{PIN_MUX_G3_BASE, 0x24},  //gpio1_a27
	{PIN_MUX_G3_BASE, 0x30},  //gpio1_a25
	{PIN_MUX_G3_BASE, 0x3C},  //gpio1_a28
	{PIN_MUX_G3_BASE, 0x48},  //gpio1_a29
	{PIN_MUX_G3_BASE, 0x54},  //gpio1_a26
	{PIN_MUX_G3_BASE, 0x60},  //gpio1_a30
	{PIN_MUX_G3_BASE, 0x6C},  //gpio1_a31
	{PIN_MUX_G3_BASE, 0x78},  //gpio2_a00
	{PIN_MUX_G3_BASE, 0x84},  //gpio2_a01
	{PIN_MUX_G3_BASE, 0x90},  //gpio1_a24
	//G4
	{PIN_MUX_G4_BASE, 0x0c},  //bootmode0
	{PIN_MUX_G4_BASE, 0x18},  //gpio2_a28
	{PIN_MUX_G4_BASE, 0x24},  //bootmode2
	{PIN_MUX_G4_BASE, 0x30},  //bootmode3
	{PIN_MUX_G4_BASE, 0x3C},  //bootmode1
	{PIN_MUX_G4_BASE, 0x48},  //bootmode4
	{PIN_MUX_G4_BASE, 0x54},  //tdo
	{PIN_MUX_G4_BASE, 0x60},  //trstn
	{PIN_MUX_G4_BASE, 0x6C},  //tdi
	{PIN_MUX_G4_BASE, 0x78},  //tck
	{PIN_MUX_G4_BASE, 0x84},  //tms
	//G5
	{PIN_MUX_G5_BASE, 0x0c},  //gpio2_a23
	{PIN_MUX_G5_BASE, 0x18},  //gpio2_a27
	{PIN_MUX_G5_BASE, 0x24},  //gpio3_a01
	{PIN_MUX_G5_BASE, 0x30},  //gpio2_a26
	{PIN_MUX_G5_BASE, 0x3C},  //gpio3_a02
	{PIN_MUX_G5_BASE, 0x48},  //gpio2_a25
	{PIN_MUX_G5_BASE, 0x54},  //gpio2_a22
	{PIN_MUX_G5_BASE, 0x60},  //gpio2_a29
	{PIN_MUX_G5_BASE, 0x6C},  //gpio2_a30
	{PIN_MUX_G5_BASE, 0x78},  //gpio2_a04
	{PIN_MUX_G5_BASE, 0x84},  //gpio2_a24
	{PIN_MUX_G5_BASE, 0x90},  //gpio2_a05
	{PIN_MUX_G5_BASE, 0x9c},  //gpio2_a02
	{PIN_MUX_G5_BASE, 0xa8},  //gpio2_a03
	{PIN_MUX_G5_BASE, 0xb4},  //gpio2_a21
	{PIN_MUX_G5_BASE, 0xc0},  //gpio2_a06
	{PIN_MUX_G5_BASE, 0xcc},  //gpio3_a00
	{PIN_MUX_G5_BASE, 0xd8},  //gpio2_a07
	{PIN_MUX_G5_BASE, 0xe4},  //gpio2_a31
	{PIN_MUX_G5_BASE, 0xf0},  //gpio2_a20
	{PIN_MUX_G5_BASE, 0xfc},  //gpio2_a09
	{PIN_MUX_G5_BASE, 0x108}, //gpio2_a08
	//G6
	{PIN_MUX_G6_BASE, 0x0c},  //gpio3_a19
	{PIN_MUX_G6_BASE, 0x18},  //mcu_rstn_out
	{PIN_MUX_G6_BASE, 0x24},  //gpio3_a17
	{PIN_MUX_G6_BASE, 0x30},  //gpio3_a18
	{PIN_MUX_G6_BASE, 0x3C},  //gpio3_a15
	{PIN_MUX_G6_BASE, 0x48},  //gpio3_a16
	{PIN_MUX_G6_BASE, 0x54},  //gpio3_a14
	{PIN_MUX_G6_BASE, 0x60},  //gpio3_a13
	{PIN_MUX_G6_BASE, 0x6C},  //gpio3_a12
	{PIN_MUX_G6_BASE, 0x78},  //gpio3_a11
	{PIN_MUX_G6_BASE, 0x84},  //gpio3_a10
	{PIN_MUX_G6_BASE, 0x90},  //gpio3_a09
	{PIN_MUX_G6_BASE, 0x9c},  //gpio3_a08
	{PIN_MUX_G6_BASE, 0xa8},  //gpio3_a07
	{PIN_MUX_G6_BASE, 0xb4},  //gpio3_a06
	{PIN_MUX_G6_BASE, 0xc0},  //gpio3_a05
	{PIN_MUX_G6_BASE, 0xcc},  //gpio3_a04
	{PIN_MUX_G6_BASE, 0xd8},  //gpio3_a03
	//G7
	{PIN_MUX_G7_BASE, 0x0c},  //gpio4_a15
	{PIN_MUX_G7_BASE, 0x18},  //gpio4_a12
	{PIN_MUX_G7_BASE, 0x24},  //gpio4_a01
	{PIN_MUX_G7_BASE, 0x30},  //gpio4_a05
	{PIN_MUX_G7_BASE, 0x3C},  //gpio4_a03
	{PIN_MUX_G7_BASE, 0x48},  //gpio4_a04
	{PIN_MUX_G7_BASE, 0x54},  //gpio4_a02
	{PIN_MUX_G7_BASE, 0x60},  //gpio4_a00
	{PIN_MUX_G7_BASE, 0x6C},  //gpio4_a06
	{PIN_MUX_G7_BASE, 0x78},  //gpio4_a07
	{PIN_MUX_G7_BASE, 0x84},  //gpio4_a09
	{PIN_MUX_G7_BASE, 0x90},  //gpio4_a11
	{PIN_MUX_G7_BASE, 0x9c},  //gpio4_a16
	{PIN_MUX_G7_BASE, 0xa8},  //gpio4_a10
	{PIN_MUX_G7_BASE, 0xb4},  //gpio4_a13
	{PIN_MUX_G7_BASE, 0xc0},  //gpio4_a08
	{PIN_MUX_G7_BASE, 0xcc},  //gpio4_a17
	{PIN_MUX_G7_BASE, 0xd8},  //gpio4_a14
	//G8
	{PIN_MUX_G8_BASE, 0x0c},  //sd_dat0
	{PIN_MUX_G8_BASE, 0x18},  //sd_dat1
	{PIN_MUX_G8_BASE, 0x24},  //sd_cmd
	{PIN_MUX_G8_BASE, 0x30},  //sd_clk
	{PIN_MUX_G8_BASE, 0x3C},  //sd_dat3
	{PIN_MUX_G8_BASE, 0x48},  //sd_dat2
	//G9
	{PIN_MUX_G9_BASE, 0x0c},  //emmc_dat7
	{PIN_MUX_G9_BASE, 0x18},  //emmc_ds
	{PIN_MUX_G9_BASE, 0x24},  //emmc_dat6
	{PIN_MUX_G9_BASE, 0x30},  //emmc_dat5
	{PIN_MUX_G9_BASE, 0x3C},  //emmc_reset_n
	{PIN_MUX_G9_BASE, 0x48},  //emmc_dat4
	{PIN_MUX_G9_BASE, 0x54},  //emmc_dat2
	{PIN_MUX_G9_BASE, 0x60},  //emmc_cmd
	{PIN_MUX_G9_BASE, 0x6C},  //emmc_clk
	{PIN_MUX_G9_BASE, 0x78},  //emmc_dat1
	{PIN_MUX_G9_BASE, 0x84},  //emmc_dat3
	{PIN_MUX_G9_BASE, 0x90},  //emmc_dat0
	//G10
	{PIN_MUX_G10_BASE, 0x0c}, //gpio0_a07
	{PIN_MUX_G10_BASE, 0x18}, //gpio0_a08
	{PIN_MUX_G10_BASE, 0x24}, //gpio0_a02
	{PIN_MUX_G10_BASE, 0x30}, //gpio0_a09
	{PIN_MUX_G10_BASE, 0x3C}, //gpio0_a03
	{PIN_MUX_G10_BASE, 0x48}, //gpio0_a04
	{PIN_MUX_G10_BASE, 0x54}, //gpio0_a00
	{PIN_MUX_G10_BASE, 0x60}, //gpio0_a01
	{PIN_MUX_G10_BASE, 0x6C}, //gpio0_a11
	{PIN_MUX_G10_BASE, 0x78}, //gpio0_a13
	{PIN_MUX_G10_BASE, 0x84}, //gpio0_a10
	{PIN_MUX_G10_BASE, 0x90}, //gpio0_a06
	{PIN_MUX_G10_BASE, 0x9c}, //gpio0_a14
	{PIN_MUX_G10_BASE, 0xa8}, //gpio0_a12
	{PIN_MUX_G10_BASE, 0xb4}, //gpio0_a05
	//G11
	{PIN_MUX_G11_BASE, 0x0c}, //gpio5_a00
	{PIN_MUX_G11_BASE, 0x18}, //gpio5_a12
	{PIN_MUX_G11_BASE, 0x24}, //gpio5_a01
	{PIN_MUX_G11_BASE, 0x30}, //gpio5_a13
	{PIN_MUX_G11_BASE, 0x3C}, //gpio5_a09
	{PIN_MUX_G11_BASE, 0x48}, //gpio5_a08
	{PIN_MUX_G11_BASE, 0x54}, //gpio5_a04
	{PIN_MUX_G11_BASE, 0x60}, //gpio5_a03
	{PIN_MUX_G11_BASE, 0x6C}, //gpio5_a02
	{PIN_MUX_G11_BASE, 0x78}, //gpio5_a06
	{PIN_MUX_G11_BASE, 0x84}, //main_rstn_out
	{PIN_MUX_G11_BASE, 0x90}, //gpio5_a11
	{PIN_MUX_G11_BASE, 0x9c}, //gpio5_a05
	{PIN_MUX_G11_BASE, 0xa8}, //gpio5_a07
	{PIN_MUX_G11_BASE, 0xb4}, //gpio5_a10
	//G12
	{PIN_MUX_G12_BASE, 0x0c}, //main_rstn_in
	{PIN_MUX_G12_BASE, 0x18}  //main_x24m_xin
};


int pin_pinmux_config(PIN_NAME_INDEX pin_name, PIN_FUNC_SEL func_sel, PIN_PULL_TYPE pull_type, PIN_SCHMIT_CTRL schmit_enable, PIN_DRIVE_STRENGTH drive_strength)
{
	u32 reg_base = 0, reg_offset = 0;
	u32 pull_config = 0, value = 0;

	if (pin_name < 0 || pin_name >= PIN_NAME_INDEX_MAX ) {
		//printf("func:%s  params pin_name error: %d\n", __FUNCTION__, pin_name);
		return -EINVAL;
	}
	if (func_sel < 0 || func_sel >= PIN_FUNC_SEL_MAX) {
		//printf("func:%s  params func_sel error: %d\n", __FUNCTION__, func_sel);
		return -EINVAL;
	}
	if (pull_type < 0 || pull_type >= PIN_PULL_TYPE_MAX) {
		//printf("func:%s  params pull_type error: %d\n", __FUNCTION__, pull_type);
		return -EINVAL;
	}
	if (schmit_enable < 0 || schmit_enable >= PIN_SCHMIT_CTRL_MAX) {
		//printf("func:%s  params schmit_enable error: %d\n", __FUNCTION__, schmit_enable);
		return -EINVAL;
	}
	if (drive_strength < 0 || drive_strength >= PIN_DRIVE_STRENGTH_MAX) {
		//printf("func:%s  params drive_strength error: %d\n", __FUNCTION__, drive_strength);
		return -EINVAL;
	}

	reg_base   = pin_name_addr_table[pin_name].pin_reg_base;
	reg_offset = pin_name_addr_table[pin_name].pin_reg_offset;

	if( (PIN_MUX_G0_BASE == reg_base || PIN_MUX_G1_BASE == reg_base || PIN_MUX_G12_BASE == reg_base) && (PIN_PULL_TYPE_NO_PULL != pull_type) ) {
		if(PIN_PULL_TYPE_PULL_DOWN == pull_type) {
			pull_config = 0x1;
		} else {
			pull_config = 0x3;
		}
	} else {
		pull_config = pull_type;
	}

	value = (func_sel<<16) | (pull_config<<6) | (schmit_enable<<4) | (drive_strength<<0);
	writel(value, reg_base + reg_offset);

	//printf("Debug: func:%s pin_name:%d [0x%x] = 0x%x\n", __FUNCTION__, pin_name, reg_base + reg_offset, value);
	return 0;
}

int pinmux_init(PINMUX_INIT_SEL pinmux_init_sel)
{
	PINMUX_CONFIG_ITEM  *pinmux_config = NULL;
	u32 pinmux_config_item_num = 0;
	int i = 0, ret = 0;

	switch (pinmux_init_sel) {
#if defined(PRODUCT_SBL)
		case PINMUX_INIT_SEL_BASIC:
			pinmux_config = pinmux_config_basic;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_basic);
			break;
		case PINMUX_INIT_SEL_EMMC:
			pinmux_config = pinmux_config_emmc;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_emmc);
			break;
		case PINMUX_INIT_SEL_OSPI:
			pinmux_config = pinmux_config_ospi;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_ospi);
			break;
		case PINMUX_INIT_SEL_QSPI:
			pinmux_config = pinmux_config_qspi;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_qspi);
			break;
#endif
#if defined(PRODUCT_BARE_DEMO)
#if defined(SUPPORT_SLT_PINMUX)
		case PINMUX_INIT_SEL_SLT:
			pinmux_config = pinmux_config_slt;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_slt);
			break;
#endif
#endif
#if defined(PRODUCT_CAMERA)
		case PINMUX_INIT_SEL_CAMERA:
			pinmux_config = pinmux_config_camera;
			pinmux_config_item_num = ARRAY_SIZE(pinmux_config_camera);
			break;
#endif
		default:
			//printf("func:%s  sel:%d error\n", __FUNCTION__, pinmux_init_sel);
			return -EINVAL;
	}

	for (i = 0; i < pinmux_config_item_num; i++) {
		ret = pin_pinmux_config(pinmux_config[i].pin_name,      pinmux_config[i].func_sel, pinmux_config[i].pull_type,
								pinmux_config[i].schmit_enable, pinmux_config[i].drive_strength);
		if(0 != ret) {
			//printf("func:%s  sel:%d pinmux_config:%d error:%d\n", __FUNCTION__, pinmux_init_sel, i, ret);
			return -EINVAL;
		}
	}

	return 0;
}
