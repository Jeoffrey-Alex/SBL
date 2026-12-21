#ifndef __DW_APB_SPI_H
#define __DW_APB_SPI_H

#define min_t(type, x, y) ({			\
	type __min1 = (x);			\
	type __min2 = (y);			\
	__min1 < __min2 ? __min1: __min2; })

#define max_t(type, x, y) ({			\
	type __max1 = (x);			\
	type __max2 = (y);			\
	__max1 > __max2 ? __max1: __max2; })

//#define DW_APB_SPI_TEST	1

struct spi_transfer_info {
	const u8 *tx_buf;
	u8 *rx_buf;
	u32 length;
#ifdef CONFIG_SUPPORT_INTERRUPT
	void (*spi_transfer_cb)(u8 transfer_okay);
#endif
};

/* dw_apb_spi_slave_abort: abort spi-slv transfer.
 * spi_base - base addr of spi-slv controller */
int dw_apb_spi_slave_abort(u32 spi_base);

/* dw_apb_spi_xfer: tx/rx transfer
 * spi_base - base addr of spi controller
 * ts_info - transfer info of user
 */
int dw_apb_spi_xfer(u32 spi_base, struct spi_transfer_info *ts_info);

/* dw_apb_spi_set_speed: set spi speed
 * spi_base - base addr of spi controller
 * speed_hz - speed of spi in Hz */
int dw_apb_spi_set_speed(u32 spi_base, u32 speed_hz);

/* dw_apb_spi_set_mode: set mode and bits_per_word of spi
 * spi_base - base addr of spi controller
 * mode - spi mode0~3
 * bits_per_word - bits per word of spi, 8/16/32 */
int dw_apb_spi_set_mode(u32 spi_base, u32 mode, u32 bits_per_word);

/* dw_apb_spi_ipc_sel: select one spi used for ipc.
 * note: support safety-domain spi(spi-m1/2/3/4/6/s0) only in baremetal
 * spi_base - base addr of spi controller */
int dw_apb_spi_ipc_sel(u32 spi_base);

/* dw_apb_spi_init: init spi
 * spi_base - base addr of spi controller
 * cs_gpio_group - group of cs gpio, group is 3 when use ipc-spi
 * cs_gpio_offset - offset of cs gpio, offset is 31 when use ipc-spi */
int dw_apb_spi_init(u32 spi_base, u32 cs_gpio_group, u32 cs_gpio_offset);

/* dw_apb_spi_deinit: deinit spi, disable clk and enable rst
 * spi_base - base addr of spi controller */
int dw_apb_spi_deinit(u32 spi_base);

#ifdef DW_APB_SPI_TEST
void dw_apb_spi_test(u32 spi_base);
#endif
#endif
