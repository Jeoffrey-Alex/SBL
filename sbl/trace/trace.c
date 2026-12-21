#include "chip_reg.h"
#include "trace.h"
#include "cmn.h"
#include "uart.h"
#include "boot.h"
#include "board.h"
#include "fdl_channel.h"
#include "printf.h"

BootLogManage *log_buf_mng = (BootLogManage *)SYS_IRAM_BOOT_LOG_BASE;

extern u32 g_efuse_opt;


/* Need to pay attention to the order -> LOG_PRINT_ID */
static const char * log_id_to_string[LOG_PRINT_MAX] = {
	[LOG_UART_DOWNLOAD] = "UA",
	[LOG_USB_DOWNLOAD] = "US",
	[LOG_SPI_MST_CS0_BOOT] = "C0",
	[LOG_SPI_MST_CS1_BOOT] = "C1",
	[LOG_EMMC_UDA_BOOT] = "EU",
	[LOG_EMMC_BOOT] = "E",
	[LOG_NAND_2K_BOOT] = "N2",
	[LOG_NAND_2K_MP_BOOT] = "N2M",
	[LOG_NAND_4K_BOOT] = "N4",
	[LOG_NAND_4K_MP_BOOT] = "N4M",
	[LOG_NOR_BOOT] = "NO",
	[LOG_SD_BOOT] = "SD",
	[LOG_HYPER_BOOT] = "HP",
	[LOG_FLASH_INIT_FAIL] = "IF",
	[LOG_FLASH_READ_SUCC] = "RS",
	[LOG_FLASH_READ_FAIL] = "RF",
	[LOG_FLASH_CHKSUM_FAIL] = "CF",
	[LOG_SECURE_INIT_FAIL] = "SIF",
	[LOG_SECURE_PUBKEY_FAIL] = "PKF",
	[LOG_SECURE_SHA_FAIL] = "SHF",
	[LOG_SECURE_RSA_FAIL] = "RSF",
	[LOG_AES_DEC_FAIL] = "DF",
	[LOG_LOAD_AUTOSAR_FAIL] = "AF",
	[LOG_CAN_DOWNLOAD] = "CAN",
	[LOG_GZIPD_FAIL] = "GF",
	[LOG_FLASH_AUTOSAR_CHKSUM_FAIL] = "ACF",
	[LOG_AUTOSAR_HEAD_FAIL] = "AHF",
	[LOG_S_FLASH_READ_FAIL] = "R2F",
	[LOG_EMMC_DUAL_BOOT] = "EDU",
};

#if 0  //mark done: sbl don't need trace
void trace_init()
{
	ax_memset((void *)TRACE_MEM_BASE, 0, TRACE_MAX * 4);
}

void trace(TRACE_TYPE type, int flag)
{
	u32 val;
	if ((type < 0) || (type >= TRACE_MAX))
		return;
	val = readl(TRACE_MEM_BASE + (type * 4));
	val |= flag;
	writel(val, TRACE_MEM_BASE + (type * 4));
}
#else
void trace_init()
{
	return;
}
void trace(TRACE_TYPE type, int flag)
{
	return;
}
#endif


int is_allowed_boot_print_uart(void)
{
	if ((DL_CHAN_UART == get_download_info()) || (g_efuse_opt & BIT(UART0_DISABLE))) {
		return 0; /* disallow */
	} else {
		return 1; /* allow */
	}
}

void boot_log_buf_init(void)
{
	#if CONFIG_BOOT_LOG_REDIRECT_TO_BUF
	memset((void *)log_buf_mng, 0, sizeof(BootLogManage));
	#endif
	return;
}

void boot_log_buf_put(char data)
{
	#if CONFIG_BOOT_LOG_REDIRECT_TO_BUF
	if(log_buf_mng->log_size < (BOOT_LOG_MAX_SIZE - 1)) {
		log_buf_mng->log_buf[log_buf_mng->log_size] = data;
		(log_buf_mng->log_size)++;
	}
	#endif
	return;
}


void log_buf_write(const char * buf, int len) {
	u32 wr_count = 0;

	while (wr_count < len) {
		output_char(*(buf + wr_count));
		wr_count++;
	}
	return;
}

void log_buf_write_str(const char * string) {
	printf("%s", string);
	return;
}


#if 0
void log_print_str(const char * string)
{
	char * ch = (char *)string;

	while('\0' != *ch) {
		uart_putc(CONSOLE_BASE, *ch, 500);
		ch++;
	}
}

void log_print(LOG_PRINT_ID id)
{
	if ((id < 0) || (id >= LOG_PRINT_MAX))
		return;
	log_print_str(log_id_to_string[id]);
}
#endif

void log_print_to_buf(LOG_PRINT_ID id)
{
	if ((id < 0) || (id >= LOG_PRINT_MAX))
		return;
	log_buf_write_str(log_id_to_string[id]);
}

void log_buf_write_u32hex(u32 val)
{
	const char hex_digits[] = "0123456789ABCDEF";
	char hex_char;
	for (int i = 28; i >= 0; i -= 4) {
		hex_char = hex_digits[(val >> i) & 0x0F];
		log_buf_write(&hex_char, 1);
	}
}

void trace_print_dl(void)
{
	u32 i;

	log_buf_write_str(" DS");
	for (i = 1; i < BOOT; i++) {
		log_buf_write_str(" 0x");
		log_buf_write_u32hex(readl(TRACE_MEM_BASE + (i * 4)));
	}
	log_buf_write_str(" 0x");
	log_buf_write_u32hex(readl(TRACE_MEM_BASE + (DOWNLOAD * 4)));
	log_buf_write_str("DN ");
}

void trace_print_all(void)
{
	u32 i;

	log_buf_write_str(" BS");
	for (i = 1; i < TRACE_MAX; i++) {
		log_buf_write_str(" 0x");
		log_buf_write_u32hex(readl(TRACE_MEM_BASE + (i * 4)));
	}
	log_buf_write_str("BN ");
}

void trace_print_flash_type_and_slot(char flash_type)
{
	char buf[2];
	if (flash_type < 10) {
		buf[0] = '0' + flash_type;
	} else {
		buf[0] = 'A' + (flash_type - 10);
	}
	buf[1] = get_slot() + 'A';
	log_buf_write(buf, 2);
}
