#ifndef __PRINT_H_
#define __PRINT_H_

#include "uart.h"

#ifdef SUPPORT_RPMSG_TTY_FUNCTION
//#include "rpmsg_tty.h"
#include "ipc_log.h"
#endif

#if defined(PRODUCT_SBL)
#include "trace.h"
#include "timer.h"
#endif

#if CONSOLE_UART == 0
#define CONSOLE_BASE         UART0_BASE
#define CONSOLE_IRQ          UART0_IRQ
#elif CONSOLE_UART == 1
#define CONSOLE_BASE         UART1_BASE
#endif

static inline void print_init(void)
{
    uart_init(CONSOLE_BASE, UART_BAUDATE);
}

static inline void output_char(char c)
{
#if defined(PRODUCT_SBL)  /* Start-up phase */
    if (is_allowed_boot_print_uart()) {
        // udelay(60);
        uart_putc(CONSOLE_BASE, c, 5000);
    }
	boot_log_buf_put(c);
#else                     /* Run phase */
    uart_putc(CONSOLE_BASE, c, 5000);

#ifdef SUPPORT_RPMSG_TTY_FUNCTION
    RemoteLogInput(c);
#endif
#endif
}

int printf_tb(const char *fmt, ...);
void ax_print_str(char * string);
void ax_print_num(unsigned long unum, unsigned int radix);
void dump_reg(unsigned int base_addr, unsigned int size);


#define console_init print_init

#define printf printf_tb




#define NOOP(...)

#ifdef DEBUG
#define print printf_tb
#define debug printf_tb
#define info  printf_tb
#define error printf_tb
#define warn  printf_tb
#else
#define print NOOP
#define debug NOOP
#define info  NOOP
#define err   NOOP
#define warn  NOOP
#endif


#endif
