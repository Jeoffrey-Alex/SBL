/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "gpio.h"
#include "gpio_reg.h"
#include "printf.h"


static gpio_regs_t *gpio_base[gpio_group_max] = {
    (gpio_regs_t*)GPIO0_BASE,
    (gpio_regs_t*)GPIO1_BASE,
    (gpio_regs_t*)GPIO2_BASE,
    (gpio_regs_t*)GPIO3_BASE,
    (gpio_regs_t*)GPIO4_BASE,
    (gpio_regs_t*)GPIO5_BASE,
    (gpio_regs_t*)GPIO6_BASE,
    (gpio_regs_t*)GPIO7_BASE
};

static u32 gpio_security_enable_addr[gpio_group_max] = {
    MAIN_SEC_GLB_GPIO0,
    SAFETY_SEC_GLB_GPIO1,
    SAFETY_SEC_GLB_GPIO2,
    SAFETY_SEC_GLB_GPIO3,
    MAIN_SEC_GLB_GPIO4,
    MAIN_SEC_GLB_GPIO5,
    MAIN_SEC_GLB_GPIO6,
    MAIN_SEC_GLB_GPIO7
};


int gpio_set_mode(uint32_t gpio_num, gpio_mode_e mode)
{
    if (gpio_num >= GPIO_NUM_MAX) {
        printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;

    gpio_regs_t *gpio_regs = gpio_base[group];
    volatile porta_func_t *portax_func = &gpio_regs->portax_func[pin];

    switch (mode) {
    case gpio_mode_output:
        portax_func->ddr = 1;
        break;
    case gpio_mode_input:
        portax_func->ddr = 0;
        break;
    default:
        printf("func:%s  pin mode %u error\n", __FUNCTION__, mode);
        return -EINVAL;
    }

    //printf("Debug: func:%s  set gpio_num:%d mode:%d  update reg:%x \n", __FUNCTION__, gpio_num, mode, *portax_func);
    return 0;
}

int gpio_set_value(uint32_t gpio_num, gpio_value_e value)
{
    if (gpio_num >= GPIO_NUM_MAX) {
        printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;

    gpio_regs_t *gpio_regs = gpio_base[group];
    volatile porta_func_t *portax_func = &gpio_regs->portax_func[pin];

    portax_func->dr = value;

    //printf("Debug: func:%s  set gpio_num:%d value:%d  update reg:%x \n", __FUNCTION__, gpio_num, value, *portax_func);
    return 0;
}

gpio_value_e gpio_get_value(uint32_t gpio_num)
{
    if (gpio_num >= GPIO_NUM_MAX) {
        printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;
    gpio_regs_t *gpio_regs = gpio_base[group];

    return ((gpio_regs->ext_porta >> pin) & 0x01);
}

int gpio_set_raw_int_mode(uint32_t gpio_num, gpio_int_mode_e int_mode)
{
    if (gpio_num >= GPIO_NUM_MAX) {
        printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;

    gpio_regs_t *gpio_regs = gpio_base[group];
    volatile porta_func_t *portax_func = &gpio_regs->portax_func[pin];

    switch (int_mode) {
    case gpio_int_mode_rising:
        portax_func->inttype_level = 1;
        portax_func->int_polarity = 1;
        portax_func->int_bothedge = 0;
        break;
    case gpio_int_mode_falling:
        portax_func->inttype_level = 1;
        portax_func->int_polarity = 0;
        portax_func->int_bothedge = 0;
        break;
    case gpio_int_mode_rising_falling:
        portax_func->inttype_level = 0;
        portax_func->int_polarity = 0;
        portax_func->int_bothedge = 1;
        break;
    case gpio_int_mode_high_level:
        portax_func->inttype_level = 0;
        portax_func->int_polarity = 1;
        portax_func->int_bothedge = 0;
        break;
    case gpio_int_mode_low_level:
        portax_func->inttype_level = 0;
        portax_func->int_polarity = 0;
        portax_func->int_bothedge = 0;
        break;
    default:
        printf("func:%s  int mode %u error\n", __FUNCTION__, int_mode);
        return -EINVAL;
    }

    portax_func->debounce = 1;
    portax_func->inten = 1;

    //printf("Debug: update gpio%d_%d reg portax_func 0x%x\n", gpio_num/gpio_pin_max, gpio_num%gpio_pin_max, *((u32 *)portax_func));

    return 0;
}

int gpio_get_raw_int_status(uint32_t gpio_num)
{
    int r;
    uint32_t secure_access_en = 0;

    if (gpio_num >= GPIO_NUM_MAX) {
		printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;

    gpio_regs_t *gpio_regs = gpio_base[group];
    uint32_t protect_access = gpio_regs->protect_access;

	/*New add secure_access_en check for m57 paltform */
	secure_access_en = readl(gpio_security_enable_addr[group]) & BIT(0);
	if(secure_access_en && (protect_access & (1 << pin))) {
        r = (gpio_regs->raw_intstatus_s >> pin) & 1;
    } else {
        r= (gpio_regs->raw_instatus_ns >> pin) & 1;
    }

    return r;
}

int gpio_clear_raw_int_status(uint32_t gpio_num)
{
    if (gpio_num >= GPIO_NUM_MAX) {
		printf("func:%s  params error\n", __FUNCTION__);
        return -EINVAL;
    }

    gpio_group_e group = gpio_num / gpio_pin_max;
    gpio_pin_e pin = gpio_num % gpio_pin_max;

    gpio_regs_t *gpio_regs = gpio_base[group];
    volatile porta_func_t *portax_func = &gpio_regs->portax_func[pin];

    portax_func->eoi = 1;
    portax_func->eoi = 0;

    return 0;
}

int gpio_to_irq(uint32_t gpio_num)
{
	gpio_group_e group = 0;
	int irq_num = 0;

	group = gpio_num / gpio_pin_max;
	switch (group) {
	case gpio_group_1:
		irq_num = NSEC_SAFETY_GPIO_1_IRQ;
		break;
	case gpio_group_2:
		irq_num = NSEC_SAFETY_GPIO_2_IRQ;
		break;
	case gpio_group_3:
		irq_num = NSEC_SAFETY_GPIO_3_IRQ;
		break;
	case gpio_group_0:
	case gpio_group_4:
	case gpio_group_5:
	case gpio_group_6:
	case gpio_group_7:
		irq_num = MAIN_INT_GPIO_MERGE_IRQ;
		break;
	default:
		return -EINVAL;
	}

	return irq_num;
}
