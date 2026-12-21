#include "cmn.h"
#include "chip_reg.h"
#include "timer.h"
#include "wdt.h"

#define AX_WDT_WINDOW_SUPPORT			1
/* reg: wdt_en */
#define WWDOG_REG_WDT_EN				0x00
#define WWDOG_REG_WDT_EN_ON				BIT(0)
#define WWDOG_REG_WDT_EN_OFF			(~BIT(0))
/* reg: torr,timeout range high 16bit,low 16bit is tied to 0xffff,default 22s when 24Mhz clk */
#define WWDOG_REG_TORR					0x0c
/* reg: torr_start,write 1,delay >40us,then write 0,and then torr is valid */
#define WWDOG_REG_TORR_START			0x18
#define WWDOG_REG_TORR_START_ON			BIT(0)
#define WWDOG_REG_TORR_START_OFF		(~BIT(0))
/* reg: ccvr,current count value,read only */
#define WWDOG_REG_CCVR					0x24
/* reg: kick,write 0x61696370 kick the dog,delay >40us, then write 0 */
#define WWDOG_REG_KICK					0x28
/* reg: window_en */
#define WWDOG_REG_WINDOW_EN				0x34
#define WWDOG_REG_WINDOW_EN_ON			BIT(0)
#define WWDOG_REG_WINDOW_EN_OFF			(~BIT(0))
/* reg: window_max */
#define WWDOG_REG_WINDOW_MAX			0x40
/* reg: window_min */
#define WWDOG_REG_WINDOW_MIN			0x4c
/* reg: intr_eoi,clear irq */
#define WWDOG_REG_INTR_EOI				0x58
#define WWDOG_REG_INTR_EOI_CLR			BIT(0)
/* reg: intr_mask,mask irq */
#define WWDOG_REG_INTR_MASK				0x5c
/* reg: intr_en,enable irq */
#define WWDOG_REG_INTR_EN				0x68
#define WWDOG_REG_INTR_EN_ON			BIT(0)
#define WWDOG_REG_INTR_EN_OFF			(~BIT(0))
/* reg: intr_status,status of irq */
#define WWDOG_REG_INTR_RAW_STATUS		0x74
#define WWDOG_REG_INTR_STATUS			0x78

#define WDOG_COUNTER_RESTART_KICK_VALUE	0x61696370

#define AX_MAX_COUNT					0xFFFFFFFF
#define AX_PING_DELAY_US				40
#define AX_WDT_CLK_32K					32000
#define AX_WDT_CLK_24M					24000000

#define AX_WDT5_RST_EN					BIT(11)

static inline void wdt_settimeout(int base, unsigned int timeout_ms)
{
	unsigned int reg;
	unsigned long long count_val = 0;

	count_val = timeout_ms / 1000 * AX_WDT_CLK_24M;
	count_val = count_val < AX_MAX_COUNT ? count_val >> 16 : AX_MAX_COUNT >> 16;
	writel(count_val, base + WWDOG_REG_TORR);
	reg = readl(base + WWDOG_REG_TORR_START);
	reg |= WWDOG_REG_TORR_START_ON;
	writel(reg, base + WWDOG_REG_TORR_START);
	reg &= WWDOG_REG_TORR_START_OFF;
	udelay(AX_PING_DELAY_US);
	writel(reg, base + WWDOG_REG_TORR_START);
}

static inline void wdt_enable(int base)
{
	unsigned int reg;
	reg = readl(base + WWDOG_REG_WDT_EN);
	reg |= WWDOG_REG_WDT_EN_ON;
	writel(reg, base + WWDOG_REG_WDT_EN);
}

void wdt_disable(int base)
{
	unsigned int reg;

	reg = readl(base + WWDOG_REG_WDT_EN);
	reg &= WWDOG_REG_WDT_EN_OFF;
	writel(reg, base + WWDOG_REG_WDT_EN);
}

static inline u32 wdt_is_enabled(int base)
{
    return readl(base + WWDOG_REG_WDT_EN) & WWDOG_REG_WDT_EN_ON;
}

void wdt_reset(int base)
{
    if (wdt_is_enabled(base) != 0U) {
        /* restart the watchdog counter */
        writel(WDOG_COUNTER_RESTART_KICK_VALUE, base + WWDOG_REG_KICK);
        udelay(AX_PING_DELAY_US);
        writel(0, base + WWDOG_REG_KICK);
    }
}

void wdt_setup(int base, u64 timeout_ms, u32 enable)
{
#if CONFIG_BOOT_WDT_ENABLE
	if (enable == 0) {
		wdt_disable(base);
		return;
	}

	if (WWDT5_BASE == base) {
		/* enable reboot func when wdt timeout 2 times */
		if (0 == (readl(GLB_AON_BASE + 0xc) & AX_WDT5_RST_EN)) {
			writel(AX_WDT5_RST_EN, GLB_AON_BASE + 0x10);
		}
	}
	wdt_disable(base);
	/* set timer in miliseconds */
	if(timeout_ms != 0U) {
		wdt_settimeout(base, timeout_ms);
	}

	wdt_enable(base);

	/* reset the watchdog */
	wdt_reset(base);
#endif
}

void wdt_reboot(int base)
{
#if CONFIG_BOOT_WDT_ENABLE
	wdt_enable(base);
    /* trigger the watchdog reboot */
    writel(0, base + WWDOG_REG_TORR);
    writel(1, base + WWDOG_REG_TORR_START);
    udelay(10000);
    writel(0, base + WWDOG_REG_TORR_START);
    mdelay(1000);
#endif
}

#ifdef AXERA_WDT_TEST
void wdt_test(int base)
{
	writel(BIT(4) | BIT(6), SAFETY_WRAP_CLK_G_EB_3_SET);
	writel(BIT(15) | BIT(17), SAFETY_WRAP_SW_RST_3_CLR);

	wdt_setup(base, 0, 1);
	udelay(10000000);
	wdt_reset(base);
	udelay(1000000);
	wdt_setup(base, 0, 0);
}
#endif
