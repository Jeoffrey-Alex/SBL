#ifndef __WDT_H
#define __WDT_H

#include "cmn.h"

//#define AXERA_WDT_TEST	1

/* wdt_disable: disable watchdog */
void wdt_disable(int base);

/* wdt_reset: kick watchdog */
void wdt_reset(int base);

/* wdt_setup: setup watchdog
 * enable or disable watchdog
 * do not setup timeout when timeout_ms is 0 */
void wdt_setup(int base, u64 timeout_ms, u32 enable);

/* wdt_reboot: setup wdt timeout 0s, then trigger reboot signal */
void wdt_reboot(int base);

#ifdef AXERA_WDT_TEST
void wdt_test(int base);
#endif

#endif
