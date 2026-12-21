#include "uart.h"
#include "timer.h"
#ifdef PRODUCT_SBL
#include "board.h"
#endif

static void IsThrEmpty(int base, u32 timeout_us)
{
	u32 start = getCurrTime(USEC);
	int status = 0;
	u32 delay = 0, now = 0;
	u32 max_us_cnt = 0xffffffffu/(TMR32_BASE_CLK/1000000);

	do {
		status = readl(base + LSR_R) & UART_LSR_THRE;
		now = getCurrTime(USEC);
		if(now >= start) {
			delay = now - start;
		} else {
			delay = (max_us_cnt - start) + now;
		}
	} while (!status && delay <= timeout_us);
}

static void IsTemtEmpty(int base, u32 timeout_us)
{
	u32 start = getCurrTime(USEC);
	int status = 0;
	u32 delay = 0, now = 0;
	u32 max_us_cnt = 0xffffffffu/(TMR32_BASE_CLK/1000000);

	do {
		status = readl(base + LSR_R) & UART_LSR_TEMT;
		now = getCurrTime(USEC);
		if(now >= start) {
			delay = now - start;
		} else {
			delay = (max_us_cnt - start ) + now;
		}
	} while (!status && delay <= timeout_us);
}

void uart_putc(int base, const char ch, u32 timeout_us)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return;
	}
#endif
	if(ch == '\n') {
		IsThrEmpty(base, timeout_us);
		writel('\r', base + THR_R);
	}
	IsThrEmpty(base, timeout_us);
	writel(ch, base + THR_R);
}


static int IsDataReady(int base, u32 timeout_us)
{
	u32 start = getCurrTime(USEC);
	int status = 0;
	u32 delay = 0, now = 0;
	u32 max_us_cnt = 0xffffffffu/(TMR32_BASE_CLK/1000000);

	while(1) {
		status = readl(base + LSR_R) & UART_LSR_DR;
		if(status) {
			break;
		}

		now = getCurrTime(USEC);
		if(now >= start) {
			delay = now - start;
		} else {
			delay = (max_us_cnt - start) + now;
		}
		if (delay > timeout_us) {
			return -1;
		}
	}

	return 0;
}

int uart_getc(int base, u32 timeout_us)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return -1;
	}
#endif
	return IsDataReady(base, timeout_us) ? -1 : readl(base + RBR_R);
}

int uart_write(int base, unsigned char *buf, int len)
{
	u8 ch;
	u32 wr_count = 0;

	while (wr_count < len) {
		ch = *buf++;
		uart_putc(base, ch, 500);
		wr_count++;
	}

	return wr_count;
}

int uart_read(int base, unsigned char *buf, int len)
{
	int ch;
	u32 recv_count = 0;
	u8 *pframe = buf;
	recv_count = 0;

	while (1) {
		ch = uart_getc(base, 10000000);//timeout 10 s, fix cmd to rawdate may timeout
		if (ch < 0) {
			return recv_count;
		}
		recv_count++;
		*pframe++ = (u8)ch;

		if (recv_count == len)
			break;
	}

	return recv_count;
}

static int uart_cfg_baudrate(int base, int bps)
{
	u32   temp = 0;
	u32   baud = 0;
	u32   baud_tmp1 = 0, baud_dec = 0;
	float baud_tmp2 = 0;

	//LCR[bit7]=1 Enter the clock division configurable mode:  config baudrate to DLL DLH
	temp = readl(base + LCR_R) & ~UART_LCR_BKSE;
	writel(temp | UART_LCR_BKSE, base + LCR_R);

#if 1   //New uart baud config(support DLF decimal point config)
	/*
		Integer part(DLH | DLL) :     UART_BASE_CLK / (bps * 16)
		Decimal numerator part(DLF) : (UART_BASE_CLK % (bps * 16)) * 16 / (bps * 16) ,   results need to be rounded up
		Decimal part : Decimal numerator part / 16
	*/
	baud      = (UART_BASE_CLK) / (bps * 16);                 //eg: 10M  115200 -> 5      ; 10M  38400 -> 16     ; 24M  115200 -> 13     200M  115200 -> 108
	baud_tmp1 = (UART_BASE_CLK) % (bps * 16);                 //eg: 10M  115200 -> 784000 ; 10M  38400 -> 169600 ; 24M  115200 -> 38400  200M  115200 -> 934400
	baud_tmp2 = (float)(baud_tmp1 * 16) / (float)(bps * 16);  //eg: 10M  115200 -> 6.805  ; 10M  38400 -> 4.416  ; 24M  115200 -> 0.333  200M  115200 -> 8.111
	baud_dec  = (u32)(baud_tmp2 + 0.5);                       //eg: 10M  115200 -> 7      ; 10M  38400 -> 4      ; 24M  115200 -> 0      200M  115200 -> 8
	writel(baud_dec,           base + DLF_R);
	writel(baud & 0xFF,        base + DLL_R);
	writel((baud >> 8) & 0xFF, base + DLH_R);
#else  //Old uart baud config(do not support DLF decimal point config)
	baud = (UART_BASE_CLK + bps/2) / 16 / bps;
	writel(baud & 0xFF, base + DLL_R);
	writel((baud >> 8) & 0xFF, base + DLH_R);
#endif
	//LCR[bit7]=0 Switch back to normal working mode
	writel(temp, base + LCR_R);

	return 0;
}

int uart_set_baudrate(int base, int bps)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return -1;
	}
#endif
	IsTemtEmpty(base, 100000);

	uart_cfg_baudrate(base, bps);

	return 0;
}

void uart_init(int base, int bps)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return;
	}
#endif
	/* init DELAY_TMR32 if defined DELAY_USE_TIMER */
#if defined(DELAY_USE_TIMER)
	delay_timer_init();
#endif
	IsTemtEmpty(base, 100000);

	//Disable UART interrupt
	writel(0, base + IER_R);                //off: 0x4   val: 0x0

	//bit0[DTR] enable uart transmission, bit1[RTS]
	writel(UART_MCRVAL, base + MCR_R);      //off: 0x10  val: 0x03
	//bit0[FIFOE] enable receive and send FIFO, bit1[RFIFOR] reset receivce FIFO, bit2[XFIFOR] reset send FIFO
	writel(UART_FCR_DEFVAL, base + FCR_R);  //off: 0x8   val: 0x07

    //LCR[bit7]=0  normal working mode:  config  data bits 8 , stop_bits 1 , NONE_PARITY
	writel(UART_LCRVAL, base + LCR_R);      //off: 0xc   val: 0x03

	uart_cfg_baudrate(base, bps);

	return;
}

void uart_base_clk_adjust_wait(int base)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return;
	}
#endif
	IsTemtEmpty(base, 100000);
	return;
}

void uart_enable_rx_int(int base)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return;
	}
#endif
	writel(UART_IER_RDI | UART_IER_RLSI, base + IER_R);  // enable uart0 rx int
}

void uart_enable_tx_int(int base)
{
#ifdef PRODUCT_SBL
	if (!is_uart_enable()) {
		return;
	}
#endif
	writel(UART_IER_THRI, base + IER_R);  // enable uart0 tx int
}