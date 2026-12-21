#ifndef __TIMER_H__
#define __TIMER_H__

#include "common_spl.h"
#include "cmn.h"


#define TIMER_BASE_(index)				(TMR32_BASE + (index-4)*0x1000)

typedef enum  {
	TMR32_4 = 4,
	TMR32_5,
	TMR32_6,
	TMR32_7,
	TMR32_8,
	TMR32_9,
	TMR32_10,
	TMR32_11
} TMR32_INDEX;

typedef enum {
	SEC,
	USEC,
	MSEC
} UNIT;


#if !defined(BOARD_QEMU)

#define TIMER_IRQ_(index)				(TMR32_IRQ + (index-4))

/* TIMER regs offset */
#define TIMER_CNT_VALUE				(0x00)
#define TIMER_CFG_VALUE				(0x04)
#define TIMER_CFG_UPDATE			(0x10)

#define TIMER_EN					(0x14)

#define TIMER_INT_EN				(0x20)
#define TIMER_INT_MASK				(0x2c)

#define TIMER_INT_CLR				(0x38)
#define TIMER_INT_RAW				(0x3c)
#define TIMER_INT_STS				(0x48)


/* TIMER_CFG_UPDATE reg bit field */
#define TIMER_CFG_UPDATE_SET		(1 << 0)

/* TIMER_EN reg bit field */
#define TIMER_EN_SET				(1 << 0)
#define TIMER_EN_CLR				(0 << 0)

/* TIMER_INT_ reg bit field */
#define TIMER_INT_EN_SET			(1 << 0)
#define TIMER_INT_EN_CLR			(0 << 0)

#define TIMER_INT_MASK_SET			(1 << 0)
#define TIMER_INT_MASK_CLR			(0 << 0)

#define TIMER_INT_CLR_SET			(1 << 0)

#define TIMER_INT_RAW_GET			(1 << 0)
#define TIMER_INT_STS_GET			(1 << 0)

#else

#define TTC_TIMER_IRQ_(index)				(100 + (index-4) * 3)

/*
 * Setup the timers to use pre-scaling, using a fixed value for now that will
 * work across most input frequency, but it may need to be more dynamic
 */
#define PRESCALE_EXPONENT	11	/* 2 ^ PRESCALE_EXPONENT = PRESCALE */
#define PRESCALE		2048	/* The exponent must match this */
#define CLK_CNTRL_PRESCALE	((PRESCALE_EXPONENT - 1) << 1)
#define CLK_CNTRL_PRESCALE_EN	1
#define CNT_CNTRL_RESET		(1 << 4)

#define TTC_CNT_CNTRL_DISABLE_MASK	0x1

struct cadence_ttc_regs {
	u32 clk_cntrl1; /* 0x0 - Clock Control 1 */
	u32 clk_cntrl2; /* 0x4 - Clock Control 2 */
	u32 clk_cntrl3; /* 0x8 - Clock Control 3 */
	u32 counter_cntrl1; /* 0xC - Counter Control 1 */
	u32 counter_cntrl2; /* 0x10 - Counter Control 2 */
	u32 counter_cntrl3; /* 0x14 - Counter Control 3 */
	u32 counter_val1; /* 0x18 - Counter Control 1 */
	u32 counter_val2; /* 0x1C - Counter Control 2 */
	u32 counter_val3; /* 0x20 - Counter Control 3 */
	u32 interval_val1; /* 0x24 - Interval Count Reg, RW */
	u32 interval_val2; /* 0x24 - Interval Count Reg, RW */
	u32 interval_val3; /* 0x24 - Interval Count Reg, RW */
	u32 reserved[9];
	u32 interrupt_status1; /* 0x54 - Interrupt Status Reg */
	u32 interrupt_status2; /* 0x58 - Interrupt Status Reg */
	u32 interrupt_status3; /* 0x5C - Interrupt Status Reg */
	u32 interrupt_enable1; /* 0x60 - Interrupt Enable 1 */
	u32 interrupt_enable2; /* 0x64 - Interrupt Enable 2 */
	u32 interrupt_enable3; /* 0x68 - Interrupt Enable 3 */
};

extern u32 tick_cnt;
#endif


void timer_init(TMR32_INDEX index);
void timer_reset(TMR32_INDEX index);
void enable_timer_int(TMR32_INDEX index, u32 compare_value);
void disable_timer_int(TMR32_INDEX index);
void start_timer(TMR32_INDEX index);
void stop_timer(TMR32_INDEX index);

void delay_timer_init(void);
u32 getCurrTime(UNIT time_unit);



#define DELAY_CPU_WAIT_COUNT_IN_10M     (119051)
#define DELAY_CPU_WAIT_COUNT_IN_1000M   (119051*62)
#define DELAY_CPU_WAIT_COUNT_IN_2700M   (119051*676)

#define MDELAY_CPU_WAIT_COUNT_IN_10M    (94)
#define MDELAY_CPU_WAIT_COUNT_IN_1000M  (94*78)
#define MDELAY_CPU_WAIT_COUNT_IN_2700M  (94*845)

#define UDELAY_CPU_WAIT_COUNT_IN_10M    (1)
#define UDELAY_CPU_WAIT_COUNT_IN_1000M  (5)
#define UDELAY_CPU_WAIT_COUNT_IN_2700M  (70)

void delay(u32 s);
void mdelay(u32 ms);
void udelay(u32 us);


#endif
