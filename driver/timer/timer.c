#include "timer.h"
#include "printf.h"
#include "irqchip.h"

void delay(u32 s)
{
#if (!defined(BOARD_QEMU)) && (defined(DELAY_USE_TIMER))
	/*Depends on delay_timer_init();  first*/
	u32 start = 0, now = 0, delta = 0;
	u32 base = TIMER_BASE_(DELAY_TMR32);

	start = readl(base + TIMER_CNT_VALUE);
	do {
		now = readl(base + TIMER_CNT_VALUE);
		if(now >= start) {
			delta = now - start;
		} else {
			delta = (0xffffffff - start + 1) + now;
		}
	} while (delta < (s*TMR32_BASE_CLK));
#else
	u64 i = 0;
	if(CONFIG_R5F_CORE_BASE_CLK_M == 10) {
		/* when in 10MHZ Haps*/
		while((++i) <= (u64)s*DELAY_CPU_WAIT_COUNT_IN_10M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 1000) {
		/* to modify  when in 1GHZ ZEBU*/
		while((++i) <= (u64)s*DELAY_CPU_WAIT_COUNT_IN_1000M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 2700) {
		/* when in Qemu */
		while((++i) <= (u64)s*DELAY_CPU_WAIT_COUNT_IN_2700M);
	}
#endif
}

void mdelay(u32 ms)
{
#if (!defined(BOARD_QEMU)) && (defined(DELAY_USE_TIMER))
	/*Depends on delay_timer_init();  first*/
	u32 start = 0, now = 0, delta = 0;
	u32 base = TIMER_BASE_(DELAY_TMR32);

	start = readl(base + TIMER_CNT_VALUE);
	do {
		now = readl(base + TIMER_CNT_VALUE);
		if(now >= start) {
			delta = now - start;
		} else {
			delta = (0xffffffff - start + 1) + now;
		}
	} while (delta < (ms*(TMR32_BASE_CLK/1000)));
#else
	u64 i = 0;
	if(CONFIG_R5F_CORE_BASE_CLK_M == 10) {
		/* when in 10MHZ Haps*/
		while((++i) <= (u64)ms*MDELAY_CPU_WAIT_COUNT_IN_10M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 1000) {
		/* to modify  when in 1GHZ ZEBU*/
		while((++i) <= (u64)ms*MDELAY_CPU_WAIT_COUNT_IN_1000M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 2700) {
		/* when in Qemu */
		while((++i) <= (u64)ms*MDELAY_CPU_WAIT_COUNT_IN_2700M);
	}
#endif
}

void udelay(u32 us)
{
#if (!defined(BOARD_QEMU)) && (defined(DELAY_USE_TIMER))
	/*Depends on delay_timer_init();  first*/
	/* udelay(1) imprecise now!  due to in 10MHZ Haps*/
	u32 start = 0, now = 0, delta = 0;
	u32 base = TIMER_BASE_(DELAY_TMR32);

	start = readl(base + TIMER_CNT_VALUE);
	do {
		now = readl(base + TIMER_CNT_VALUE);
		if(now >= start) {
			delta = now - start;
		} else {
			delta = (0xffffffff - start + 1) + now;
		}
	} while (delta < (us*(TMR32_BASE_CLK/1000000)));
#else
	u64 i = 0;
	if(CONFIG_R5F_CORE_BASE_CLK_M == 10) {
		/* udelay(1) imprecise now!  due to in 10MHZ Haps*/
		while((++i) <= (u64)us*UDELAY_CPU_WAIT_COUNT_IN_10M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 1000) {
		/* to modify  when in 1GHZ ZEBU*/
		while((++i) <= (u64)us*UDELAY_CPU_WAIT_COUNT_IN_1000M);
	} else if(CONFIG_R5F_CORE_BASE_CLK_M == 2700) {
		/* when in Qemu */
		while((++i) <= (u64)us*UDELAY_CPU_WAIT_COUNT_IN_2700M);
	}
#endif
}

#if !defined(BOARD_QEMU)
u32 getCurrTime(UNIT time_unit)
{
	u32 div = 0, time = 0;

	switch (time_unit) {
	case USEC:
		div = TMR32_BASE_CLK/1000000;
		break;
	case MSEC:
		div = TMR32_BASE_CLK/1000;
		break;
	case SEC:
		div = TMR32_BASE_CLK;
		break;
	}
	time = readl(TIMER_BASE_(DELAY_TMR32) + TIMER_CNT_VALUE) / div;

	return time;
}

void delay_timer_init(void)
{
	TMR32_INDEX index = DELAY_TMR32;
	u32 val = 0;

	timer_init(index);
	val = readl(TIMER_BASE_(index) + TIMER_EN);
	if(TIMER_EN_CLR == val) {
		start_timer(index);
	}
}

void timer_reset(TMR32_INDEX index)
{
	u32 temp = 0, addr = 0;

	/* prst_safe_tmr32_n, trst_safe_tmr32_n */
	if(index >= TMR32_4 && index <= TMR32_5) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2;
		temp = readl(addr);
		temp |= BIT(30 + (index - TMR32_4));
		writel(temp, addr);
	}  else if(index >= TMR32_6 && index <= TMR32_11) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
		temp = readl(addr);
		temp |= BIT(0 + (index - TMR32_6));
		writel(temp, addr);
	}

	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
	temp = readl(addr);
	temp |= BIT(6 + (index - TMR32_4));
	writel(temp, addr);
}

void timer_init(TMR32_INDEX index)
{
	u32 temp = 0, addr = 0;
	/* Safety tmr32  clk/rst config  */
	/* 1. Global clock enable */
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_M_EB0;
	temp = readl(addr);
	if(index >= TMR32_4 && index <= TMR32_7) {
		temp = temp | BIT(2);
	} else if(index >= TMR32_8 && index <= TMR32_11) {
		temp = temp | BIT(3);
	}
	writel(temp, addr);

	/* 2. pclk_safe_tmr32 gate enable, tclk_safe_tmr32 gate enable */
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB2;
	temp = readl(addr);
	temp = temp | BIT(19 + (index - TMR32_4));
	writel(temp, addr);

	if(index >= TMR32_4 && index <= TMR32_8) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB2;
		temp = readl(addr);
		temp = temp | BIT(27 + (index - TMR32_4));
		writel(temp, addr);
	} else if(index >= TMR32_9 && index <= TMR32_11) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3;
		temp = readl(addr);
		temp = temp | BIT(0 + (index - TMR32_9));
		writel(temp, addr);
	}

	/* 3. prst_safe_tmr32_n, trst_safe_tmr32_n */
	if(index >= TMR32_4 && index <= TMR32_5) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2;
		temp = readl(addr);
		temp &= ~BIT(30 + (index - TMR32_4));
		writel(temp, addr);
	}  else if(index >= TMR32_6 && index <= TMR32_11) {
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
		temp = readl(addr);
		temp &= ~BIT(0 + (index - TMR32_6));
		writel(temp, addr);
	}

	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
	temp = readl(addr);
	temp &= ~BIT(6 + (index - TMR32_4));
	writel(temp, addr);
}

void enable_timer_int(TMR32_INDEX index, u32 compare_value)
{
	u32 base = TIMER_BASE_(index);

	writel(compare_value, base + TIMER_CFG_VALUE);
	writel(TIMER_CFG_UPDATE_SET, base + TIMER_CFG_UPDATE);

	writel(TIMER_INT_EN_SET, base + TIMER_INT_EN);
	writel(TIMER_INT_MASK_CLR, base + TIMER_INT_MASK);
}

void disable_timer_int(TMR32_INDEX index)
{
	u32 base = TIMER_BASE_(index);

	writel(TIMER_INT_MASK_SET, base + TIMER_INT_MASK);
	writel(TIMER_INT_EN_CLR, base + TIMER_INT_EN);
}

void start_timer(TMR32_INDEX index)
{
	u32 base = TIMER_BASE_(index);

	writel(TIMER_EN_SET, base + TIMER_EN);
}

void stop_timer(TMR32_INDEX index)
{
	u32 base = TIMER_BASE_(index);

	writel(TIMER_EN_CLR, base + TIMER_EN);
}

#else

u32 tick_cnt = 0;

u32 getCurrTime(UNIT time_unit)
{
	u32 div = 0, mul = 0, time = 0;
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(SYSTICK_TMR32);

	switch (time_unit) {
	case USEC:
		div = 1000;
		mul = 1000000 / SYSTICK_HZ;
		break;
	case MSEC:
		div = 1000000;
		mul = 1000 / SYSTICK_HZ;
		break;
	case SEC:
		div = 1000000000;
		mul = 1 / SYSTICK_HZ;
		break;
	}
	time = readl((u32)&regs->counter_val1);
	time = time * (1000000000 / (TMR32_BASE_CLK / PRESCALE)) / div;

	return time + tick_cnt * mul;
}

void delay_timer_init(void)
{
	TMR32_INDEX index = DELAY_TMR32;

	timer_init(index);
	start_timer(index);
}

void timer_init(TMR32_INDEX index)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(index);

	/* Disable interrupts for sure */
	writel(0, (u32)&regs->interrupt_enable1);
	writel(0, (u32)&regs->interrupt_enable2);
	writel(0, (u32)&regs->interrupt_enable3);

	/* Make sure that clocks are configured properly without prescaller */
	writel(((PRESCALE_EXPONENT - 1) << 1) | CLK_CNTRL_PRESCALE_EN, (u32)&regs->clk_cntrl1);
	writel(0, (u32)&regs->clk_cntrl2);
	writel(0, (u32)&regs->clk_cntrl3);
}

void timer_reset(TMR32_INDEX index)
{
	return;
}

void enable_timer_int(TMR32_INDEX index, u32 compare_value)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(index);

	/* stop counter */
	writel(TTC_CNT_CNTRL_DISABLE_MASK, (u32)&regs->counter_cntrl1);
	writel(TTC_CNT_CNTRL_DISABLE_MASK, (u32)&regs->counter_cntrl2);
	/* Enable interrupts for sure */
	writel(0x1, (u32)&regs->interrupt_enable1);
	/* set interval val */
	writel(compare_value / PRESCALE, (u32)&regs->interval_val1);
}

void disable_timer_int(TMR32_INDEX index)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(index);
	/* stop counter */
	writel(TTC_CNT_CNTRL_DISABLE_MASK, (u32)&regs->counter_cntrl1);
	writel(TTC_CNT_CNTRL_DISABLE_MASK, (u32)&regs->counter_cntrl2);
	/* Disable interrupts for sure */
	writel(0x0, (u32)&regs->interrupt_enable1);
}

void start_timer(TMR32_INDEX index)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(index);
	u32 data_cntrl1 = readl((u32)&regs->counter_cntrl1);

	/* Reset and enable this counter */
	writel(data_cntrl1 | CNT_CNTRL_RESET, (u32)&regs->counter_cntrl1);
	data_cntrl1 &= ~TTC_CNT_CNTRL_DISABLE_MASK ;
	writel(data_cntrl1 | 0x2, (u32)&regs->counter_cntrl1);
}

void stop_timer(TMR32_INDEX index)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(index);
	u32 data = readl((u32)&regs->counter_cntrl1);

	data &= ~TTC_CNT_CNTRL_DISABLE_MASK ;
	writel(data, (u32)&regs->counter_cntrl1);
}
#endif
