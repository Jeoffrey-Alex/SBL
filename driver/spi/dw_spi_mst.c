#include "cmn.h"
#include "dw_spi.h"
#include "spinand.h"
#include "dma.h"
#include "chip_reg.h"
#include "timer.h"
#include "boot.h"
#ifdef DEBUG
#include "printf.h"
#else
#define printf(format, ...)
#endif

#ifdef SPI_MST_USE_DMA
#include "dmaper.h"
#endif

#include "remap.h"

u32 ssi_rx_sample_delay[2] = {0};
u32 ssi_ddr_drive_edge[2] = {0};
u32 flash_delay_setting[4] = {0};
static u32 ssi_version = SPI_VERSION_200A;
#ifdef SUPPORT_COMMON_FLASH_DRIVER
u8 flash_tx_opcode_byteorder_convert = 1; //for w35n
u8 flash_data_byteorder_convert = 1; //for w35n
#else
u8 flash_tx_opcode_byteorder_convert[2] = {0, 0};
u8 flash_data_byteorder_convert[2] = {0, 0};
#endif
u8 flash_rxds_en[2] = {0, 0};
u8 sbl_opt_en[2] = {0, 0};
struct sbl_opt_param_t flash_opt_param[2] = {0U};
static u8 dll_set_flag[2] = {0, 0};
static u32 flash_current_freq[2] = {0U};
static u32 flash_current_srcfreq[2] = {0U};

int spi_dynamic_qe = 0;

#ifdef SPI_MST_USE_DMA
struct ax_dma_per {
	ax_dma_per_id_t id;
	struct {
		u32 rx_req_num;
		u32 tx_req_num;
	} dma_req_num;
	u32 dev_base;
};
static struct ax_dma_per dma[2];
static u8 dma_initialized[2] = {0, 0};
#endif

static u32 main_flash[] = {
	FLASH_HYPER,
	FLASH_NAND_2K,
	FLASH_NAND_2KMP,
	FLASH_NAND_4K,
	FLASH_NAND_4KMP,
	FLASH_NOR,
};

static u32 safety_flash[] = {
	FLASH_SAFETY_NAND_2K,
	FLASH_SAFETY_NAND_2KMP,
	FLASH_SAFETY_NAND_4K,
	FLASH_SAFETY_NAND_4KMP,
	FLASH_SAFETY_NOR,
};

static u8 is_main_flash(u32 flash_type)
{
	u8 i;
	for (i = 0; i < 6; i++) {
		if (flash_type == main_flash[i]) {
			return 1;
		}
	}
	return 0;
}

static u8 is_safety_flash(u32 flash_type)
{
	u8 i;
	for (i = 0; i < 5; i++) {
		if (flash_type == safety_flash[i]) {
			return 1;
		}
	}
	return 0;
}

static inline u32 dw_read(u32 flash_type, u32 offset)
{
	u32 dw_spi_base = FLASH_SYS_OSPI_BASE;

	if (is_safety_flash(flash_type)) {
		dw_spi_base = SAFETY_QSPI_BASE;
	}
	return readl((dw_spi_base + offset));
}

static inline void dw_write(u32 flash_type, u32 offset, u32 val)
{
	u32 dw_spi_base = FLASH_SYS_OSPI_BASE;
	if (is_safety_flash(flash_type)) {
		dw_spi_base = SAFETY_QSPI_BASE;
	}
	writel(val, (dw_spi_base + offset));
}

static void main_ospi_pin_config(void)
{
	u32 val;

#ifndef SPI_HAPS_DEBUG
	// pull-up/pull-down and driver strength config
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_CLK));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO0));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO1));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO2));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO3));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO4));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO5));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO6));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_SIO7));
	writel(0x10003, (PIN_MUX_G9_BASE + OSPI_RWDS));
	writel(0x60083, (PIN_MUX_G9_BASE + OSPI_CSN0)); // GPIO6 A06
	writel(0x60083, (PIN_MUX_G9_BASE + OSPI_CSN1)); // GPIO6 A17
	//software mode
	val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
	val &= ~(1 << 2);
	//direction
	val |= (1 << 1);
	//default high
	val |= (1 << 0);
	writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
#else
	/* gpio clk reset */
	val = readl(FLASH_SYS_CK_RST_BASE + 0x40);
	val |= (0x3 << 11);
	writel(val, (FLASH_SYS_CK_RST_BASE + 0x40));

	val = readl(FLASH_SYS_CK_RST_BASE + 0x120);
	val &= ~(0x3 << 12 | 0x3);
	writel(val, (FLASH_SYS_CK_RST_BASE + 0x120));

	// gpio default high
	val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
	val &= ~(1 << 2);
	//direction
	val |= (1 << 1);
	val |= (1 << 0);
	writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
#endif
}

static void safety_qspi_pin_config(void)
{
	u32 val;
#ifndef SPI_HAPS_DEBUG
	// pull-up/pull-down and driver strength config
	writel(0x00003, (PIN_MUX_G2_BASE + QSPI_CLK));
	writel(0x00003, (PIN_MUX_G2_BASE + QSPI_SIO0));
	writel(0x00003, (PIN_MUX_G2_BASE + QSPI_SIO1));
	writel(0x00003, (PIN_MUX_G2_BASE + QSPI_SIO2));
	writel(0x00003, (PIN_MUX_G2_BASE + QSPI_SIO3));
	writel(0x00003, (PIN_MUX_G2_BASE + OSPI_SIO4));
	writel(0x60083, (PIN_MUX_G2_BASE + QSPI_CS0_N)); // GPIO1 A21

	//software mode
	val = readl((SAFETY_GPIO1_BASE + 0x4 + 21 * 0x4));
	val &= ~(1 << 2);
	//direction
	val |= (1 << 1);
	//default high
	val |= (1 << 0);
	writel(val, (SAFETY_GPIO1_BASE + 0x4 + 21 * 0x4));
#else
	/* gpio clk reset */
	val = readl(SAFETY_WRAP_CK_RST_CFG + 0x20);
	val |= (1 << 1);
	writel(val, SAFETY_WRAP_CK_RST_CFG + 0x20);
	val = readl(SAFETY_WRAP_CK_RST_CFG + 0x48);
	val |= (1 << 3 | 1 << 8);
	writel(val, SAFETY_WRAP_CK_RST_CFG + 0x48);
	val = readl(SAFETY_WRAP_CK_RST_CFG + 0x128);
	val &= ~(0x3 << 13);
	writel(val, (SAFETY_WRAP_CK_RST_CFG + 0x128));
	// gpio default high
	val = readl((GPIO1_BASE + 0x4 + 21 * 0x4));
	val &= ~(1 << 2);
	//direction
	val |= (1 << 1);
	val |= (1 << 0);
	writel(val, (GPIO1_BASE + 0x4 + 21 * 0x4));
#endif
}

static void spi_pin_config(u32 flash_type)
{
	if ((is_main_flash(flash_type))) {
		main_ospi_pin_config();
	} else if ((is_safety_flash(flash_type))) {
		safety_qspi_pin_config();
	}
}

static void spi_enable_chip(u32 flash_type, int enable)
{
	dw_write(flash_type, DW_SPI_SSIENR, (enable ? 1 : 0));
}

#if 0
static u32 get_left_cnt(struct dw_spi_priv *priv, u32 left_len)
{
	u32 left_cnt;

	switch (priv->bits_per_word) {
	case 32:
		left_cnt = left_len / 4 + left_len % 4 ? 1 : 0;
		break;
	case 16:
		left_cnt = left_len / 2 + left_len % 2 ? 1 : 0;
		break;
	case 8:
	default:
		left_cnt = left_len;
		break;
	}

	return left_cnt;
}
#endif

/* Return the max entries we can fill into tx fifo */
static inline u32 tx_max(u32 flash_type, struct dw_spi_priv *priv)
{
	u32 tx_left_len, tx_left_cnt, tx_room;

	tx_left_len = priv->tx_end - priv->tx;
	tx_room = priv->fifo_len - dw_read(flash_type, DW_SPI_TXFLR);

	if (priv->xfer_data == 0) {
		switch (priv->inst_l) {
		case SPI_CTRLR0_INST_L16:
			// tx_left_cnt = tx_left_len / 2 + tx_left_len % 2 ? 1 : 0;
			tx_left_cnt = (tx_left_len >> 1) + (tx_left_len & 1);
			break;
		default:
			tx_left_cnt = tx_left_len;
			break;
		}
	} else if (priv->xfer_data == 1) {
		switch (priv->bits_per_word) {
		case 32:
			// tx_left_cnt = tx_left_len / 4 + tx_left_len % 4 ? 1 : 0;
			tx_left_cnt = (tx_left_len >> 2) + (tx_left_len & 3) ? 1 : 0;
			break;
		case 16:
			// tx_left_cnt = tx_left_len / 2 + tx_left_len % 2 ? 1 : 0;
			tx_left_cnt = (tx_left_len >> 1) + (tx_left_len & 1);
			break;
		case 8:
		default:
			tx_left_cnt = tx_left_len;
			break;
		}
	} else {
		tx_left_cnt = tx_left_len;
	}

	return min_t(u32, tx_left_cnt, tx_room);
}

/* Return the max entries we should read out of rx fifo */
static inline u32 rx_max(u32 flash_type, struct dw_spi_priv *priv)
{
	u32 rx_left_len, rx_left_cnt;

	rx_left_len = priv->rx_end - priv->rx;

	switch (priv->bits_per_word) {
	case 32:
		// rx_left_cnt = rx_left_len / 4 + rx_left_len % 4 ? 1 : 0;
		rx_left_cnt = (rx_left_len >> 2) + (rx_left_len & 3) ? 1 : 0;
		break;
	case 16:
		// rx_left_cnt = rx_left_len / 2 + rx_left_len % 2 ? 1 : 0;
		rx_left_cnt = (rx_left_len >> 1) + (rx_left_len & 1);
		break;
	case 8:
	default:
		rx_left_cnt = rx_left_len;
		break;
	}

	return min_t(u32, rx_left_cnt, dw_read(flash_type, DW_SPI_RXFLR));
}

#if 0
static void dw_write_cmd(u32 flash_type, struct dw_spi_priv *priv,
				const struct spi_mem_op *op)
{
	u16 i, txw;

	switch (priv->inst_l) {
	case SPI_CTRLR0_INST_L16:
		for (i = 0; i < op->cmd.nbytes; i += 2) {
			txw = *(u16 *)(priv->tx + i);
			// printf("-> tx = 0x%x\r\n", txw);
			dw_write(flash_type, DW_SPI_DR, txw);
		}
		break;
	}
}

static void dw_write_addr(u32 flash_type, struct dw_spi_priv *priv,
				const struct spi_mem_op *op)
{
	u16 i, txw;

	switch (priv->addr_l) {
	case SPI_ADDR_L_16_BITS:
		for (i = 0; i < op->addr.nbytes; i += 2) {
			txw = *((u16 *)(priv->tx + op->cmd.nbytes + i));
			// printf("-> tx = 0x%x\r\n", txw);
			dw_write(flash_type, DW_SPI_DR, txw);
		}
		break;
	}
}

static void dw_writer(u32 flash_type, struct dw_spi_priv *priv,
				const struct spi_mem_op *op)
{
	u32 max = tx_max(flash_type, priv);
	u32 txw = 0;

	while (max--) {
		/* Set the tx word if the transfer's original "tx" is not null */
		if (priv->tx_end - priv->len) {
			if (priv->bits_per_word == 8) {
				txw = *(u8 *)(priv->tx);
				dw_write(flash_type, DW_SPI_DR, txw);
				// printf("-> tx = 0x%x\r\n", txw);
			} else if (priv->bits_per_word == 16) {
				txw = *(u16 *)(priv->tx);
				dw_write(flash_type, DW_SPI_DR, txw);
				// printf("-> tx = 0x%x\r\n", txw);
			} else if (priv->bits_per_word == 32) {
				if (priv->xfer_data == 0) {
					dw_write_cmd(flash_type, priv, op);
					dw_write_addr(flash_type, priv, op);
				}
				if (priv->xfer_data == 1) {
					txw = *(u32 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\r\n", txw);
				}
			}
		}
		priv->tx += (priv->bits_per_word >> 3);
	}
}
#endif

#if 1
static void dw_writer(u32 flash_type, struct dw_spi_priv *priv,
				const struct spi_mem_op *op)
{
	u32 max = tx_max(flash_type, priv);
	u32 txw = 0;

	while (max--) {
		/* Set the tx word if the transfer's original "tx" is not null */
		if (priv->tx_end - priv->len) {
			if (priv->xfer_data == 0) {
				if (op->cmd.buswidth == 1) {
					txw = *(u8 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\r\n", txw);
					priv->tx += 1;
				} else if (op->cmd.buswidth == 8) {
					/* addr = 16bit, inst = 16bit */
					txw = *(u16 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\r\n", txw);
					priv->tx += 2;
				}
			}
			if (priv->xfer_data == 1) {
				if (priv->bits_per_word == 8) {
					txw = *(u8 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\n", txw);
				} else if (priv->bits_per_word == 16) {
					txw = *(u16 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\r\n", txw);
				} else if (priv->bits_per_word == 32) {
					txw = *(u32 *)(priv->tx);
					dw_write(flash_type, DW_SPI_DR, txw);
					// printf("-> tx = 0x%x\r\n", txw);
				}
				priv->tx += (priv->bits_per_word >> 3);
			}
		}
	}
}
#endif

static void dw_reader(u32 flash_type, struct dw_spi_priv *priv)
{
	u32 max = rx_max(flash_type, priv);
	u32 rxw;

	while (max--) {
		u32 bytes_left = (u32)((u8 *)priv->rx_end - (u8 *)priv->rx);
		if (bytes_left == 0U) {
			break;
		}

		rxw = dw_read(flash_type, DW_SPI_DR);
		// printf("<- rx = 0x%x\r\n", rxw);
		/* Care about rx if the transfer's original "rx" is not null */
		if (priv->rx_end - priv->len) {
			if (priv->bits_per_word == 8) {
				*(u8 *)(priv->rx) = (u8)rxw;
				priv->rx = (u8 *)priv->rx + 1U;
			} else if (priv->bits_per_word == 16) {
				if (bytes_left == 1U) {
					*(u8 *)(priv->rx) = (u8)(rxw & 0xFFU);
					priv->rx = (u8 *)priv->rx + 1U;
				} else {
					*(u16 *)(priv->rx) = (u16)rxw;
					priv->rx = (u8 *)priv->rx + 2U;
				}
				//ax_memcpy(priv->rx, &rxw, 2);
			} else if (priv->bits_per_word == 32) {
				if (bytes_left < 4U) {
					u32 i;
					for(i = 0U; i < bytes_left; i++) {
						*((u8 *)priv->rx + i) = (u8)((rxw >> (i * 8U)) & 0xFFU);
					}
					priv->rx = (u8 *)priv->rx + bytes_left;
				} else {
					*(u32 *)(priv->rx) = rxw;
					priv->rx = (u8 *)priv->rx + 4U;
				}
				//ax_memcpy(priv->rx, &rxw, 4);
			}
		}
	}
}

static int poll_transfer(u32 flash_type, struct dw_spi_priv *priv,
				const struct spi_mem_op *op)
{
	if (priv->rx)
		/* dummy word to trigger RXONLY transfer */
		dw_write(flash_type, DW_SPI_DR, 0xffffffff);
	do {
		if (priv->tx) {
			dw_writer(flash_type, priv, op);
		} else if (priv->rx){
			dw_reader(flash_type, priv);
		} else {
			return -1;
		}
	} while (priv->rx_end > priv->rx || priv->tx_end > priv->tx);

	return 0;
}

static void main_ospi_ext_cs_manage(u32 on)
{
	u32 val;
#ifndef SPI_HAPS_DEBUG
	//value
	if (on) {//high
		val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
		val |= (1 << 0);
		writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
	} else {//low
		val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
		val &= ~ (1 << 0);
		writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
	}
#else
	if (on) {
		val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
		val |= (1 << 0);
		writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
	} else {
		val = readl((GPIO6_BASE + 0x4 + 6 * 0x4));
		val &= ~(1 << 0);
		writel(val, (GPIO6_BASE + 0x4 + 6 * 0x4));
	}
#endif
}

static void safety_qspi_ext_cs_manage(u32 on)
{
	u32 val;
	if (on) {
		val = readl((GPIO1_BASE+ 0x4 + 21 * 0x4));
		val |= (1 << 0);
		writel(val, (GPIO1_BASE+ 0x4 + 21 * 0x4));
	} else {
		val = readl((GPIO1_BASE+ 0x4 + 21 * 0x4));
		val &= ~(1 << 0);
		writel(val, (GPIO1_BASE+ 0x4 + 21 * 0x4));
	}
}

static void external_cs_manage(u32 flash_type, u32 on)
{
	if ((is_main_flash(flash_type))) {
		main_ospi_ext_cs_manage(on);
	} else if ((is_safety_flash(flash_type))) {
		safety_qspi_ext_cs_manage(on);
	}
}

static void dw_spi_dwc_init(struct dw_spi_priv *priv)
{
	ax_memset(priv, 0, sizeof(struct dw_spi_priv));
	priv->max_xfer = 32;
	priv->bits_per_word = 8;
	priv->fifo_len = DW_SPI_FIFO_LEN;
	priv->mode = 0;
}

static void dw_spi_priv_init(struct dw_spi_priv *priv, const struct spi_mem_op *op,
								const unsigned long flags)
{
	if (flags & SPI_XFER_OPCODE) {
		switch (op->cmd.buswidth) {
		case 4:
			priv->frf = SPI_QAUD_MODE;
			priv->bits_per_word = 8;
			break;
		case 8:
			priv->frf = SPI_OCTAL_MODE;
#ifdef INST_ADDR_LEN_16BIT
			priv->bits_per_word = 16;
			priv->ext_ctrl = 0;
			if (flash_tx_opcode_byteorder_convert[current_flash] == 1)
				priv->ext_ctrl |= (0x1 << 4);
#endif
#ifdef INST_ADDR_LEN_8BIT
			priv->bits_per_word = 8;
#endif
			break;
		default:
			priv->frf = SPI_STANDARD_MODE;
			priv->bits_per_word = 8;
			break;
		}
		priv->xfer_data = 0;
	} else if (flags & SPI_XFER_DATA) {
		switch (op->data.buswidth) {
		case 4:
			priv->frf = SPI_QAUD_MODE;
			priv->bits_per_word = 8;
			priv->ext_ctrl = 0;
			break;
		case 8:
			priv->frf = SPI_OCTAL_MODE;
			priv->bits_per_word = 16;
			priv->ext_ctrl = 0;
			if (flash_data_byteorder_convert[current_flash] == 1)
				priv->ext_ctrl |= ((0x1 << 6) | (0x1 << 4));
			break;
		default:
			priv->frf = SPI_STANDARD_MODE;
			priv->bits_per_word = 8;
			priv->ext_ctrl = 0;
			break;
		}
		priv->xfer_data = 1;
	}

	switch (priv->bits_per_word) {
	case 32:
		// priv->ndf = (priv->len / 4) + (priv->len % 4 ? 1 : 0) - 1;
		priv->ndf = (priv->len >> 2) + ((priv->len & 3) ? 1 : 0) - 1;
		break;
	case 16:
		// priv->ndf = (priv->len / 2) + (priv->len % 2 ? 1 : 0) - 1;
		priv->ndf = (priv->len >> 1) + (priv->len & 1) - 1;
		break;
	case 8:
	default:
		priv->ndf = priv->len - 1;
		break;
	}

	priv->inst_ddr = priv->spi_ddr = (op->cmd.dtr | op->data.dtr);

	switch (priv->frf) {
	case SPI_QAUD_MODE:
		if (priv->tx) {
			priv->trans_type = SPI_CTRLR0_TRANS_TYPE_TT2;
			priv->addr_l = SPI_ADDR_L_8_BITS;
			if ((priv->len > 0) && (priv->len <= priv->fifo_len))
				priv->txftlr = priv->ndf << SPI_TXFTHR_OFFSET;
			// else
			// 	printf("%s: pio xfer len %d error\n", __func__, priv->len);
		}
		if (priv->rx) {
			priv->wait_cycle = 0;
			priv->clk_streth = 1;
			priv->rxftlr = SPI_MST_DMA_TXRX_DLR + 1;
		}
		break;
	case SPI_OCTAL_MODE:
		if (priv->tx) {
			priv->trans_type = SPI_CTRLR0_TRANS_TYPE_TT2;
			priv->rxds_en = 0;
			priv->rxds_vl = 0;
			if (flags & SPI_XFER_OPCODE) {
#ifdef INST_ADDR_LEN_16BIT
				priv->wait_cycle = 0;
				if (op->addr.nbytes == 0)
						priv->addr_l = 0;
				else
					priv->addr_l = SPI_ADDR_L_16_BITS;
				priv->inst_l = SPI_CTRLR0_INST_L16;
#endif
#ifdef INST_ADDR_LEN_8BIT
				priv->addr_l = SPI_ADDR_L_8_BITS;
				priv->inst_l = SPI_CTRLR0_INST_L8;
				priv->ext_ctrl = 0;
#endif
			} else if (flags & SPI_XFER_DATA) {
				priv->wait_cycle = 0;
				priv->addr_l = SPI_ADDR_L_16_BITS;
				priv->inst_l = 0;
			}
			priv->clk_streth = 0;

			if ((priv->len > 0) && (priv->len <= priv->fifo_len))
				priv->txftlr = priv->ndf << SPI_TXFTHR_OFFSET;
			// else
			// 	printf("%s: pio xfer len %d error\n", __func__, priv->len);
		}
		if (priv->rx) {
			priv->trans_type = SPI_CTRLR0_TRANS_TYPE_TT2;
			priv->wait_cycle = 0;
			priv->clk_streth = 1;
			priv->addr_l = 0;
			priv->inst_l = 0;
			priv->rxftlr = SPI_MST_DMA_TXRX_DLR + 1;
			if (flash_rxds_en[current_flash])
				priv->rxds_en = 1;
		}
		break;
	case SPI_STANDARD_MODE:
	default:
		priv->inst_ddr = priv->spi_ddr = 0;
		priv->addr_l = 0;
		priv->inst_l = 0;
		priv->txftlr = 0;
		priv->rxftlr = 0;
		priv->trans_type = 0;
		break;
	}
}

static u32 dw_spi_dwc_update_cr0(struct dw_spi_priv *priv)
{
	return ((priv->bits_per_word - 1) | (priv->type << 6)
			| (priv->mode << 8) | (priv->tmode << 10)
			| (priv->frf << 22));
}

static u32 dw_spi_dwc_update_spicr0(struct dw_spi_priv *priv)
{
	return ((priv->addr_l << 2) | (priv->inst_l << 8)
			| (priv->spi_ddr << 16) | (priv->inst_ddr << 17)
			| (priv->clk_streth << 30) | (priv->trans_type)
			| (priv->wait_cycle << 11) | (priv->rxds_en << 18)
			| (priv->rxds_vl >> 23));
}

static void ospi_dll_config(uint32 flash_type)
{
    u32 val, clk_div;
    u32 count = 1000U;

    if(flash_current_freq[current_flash] >= 67000000U) {
        printf("lock mode freq = %d\n", flash_current_freq[current_flash]);
        val = dw_read(flash_type, DW_SPI_DLL_MST_CTRL);
        val &= ~0x1U; //set lock mode
        dw_write(flash_type, DW_SPI_DLL_MST_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val |= 0x80U; //set dll_rxds_en
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_MST_CTRL);
        val |= 0x4U; //set dll_rst
        dw_write(flash_type, DW_SPI_DLL_MST_CTRL, val);
        do {
            val = dw_read(flash_type, DW_SPI_DLL_OBS_REG1);
            if((val & 0x2U) != 0U)
                break;
            count --;
        } while (count != 0U);
        if (count == 0U) {
            printf("dll lock timeout, freq = %d\n", flash_current_freq[current_flash]);
            return;
        }
        printf("dll lock ok, count = %d\n", count);
        clk_div = flash_current_srcfreq[current_flash] / flash_current_freq[current_flash];
        clk_div = (clk_div + 1U) & 0xfffeU;
        dw_write(flash_type, DW_SPI_BAUDR, clk_div);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val &= ~RXDQS_SAMPLE_DLY_MAX; //clear dll_rxds_delay
        val |= flash_opt_param[current_flash].rxdqs_delay; //set dll_rxds_delay = 30
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val |= 0x100U; //set dll_rxds_resync
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);
    } else {
        printf("bypass mode freq = %d\n", flash_current_freq[current_flash]);
        val = dw_read(flash_type, DW_SPI_DLL_MST_CTRL);
        val |= 0x1U; //set bypass mode
        dw_write(flash_type, DW_SPI_DLL_MST_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val |= 0x80U; //set dll_rxds_en
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_MST_CTRL);
        val |= 0x4U; //set dll_rst
        dw_write(flash_type, DW_SPI_DLL_MST_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val &= ~RXDQS_SAMPLE_DLY_MAX; //clear dll_rxds_delay
        val |= flash_opt_param[current_flash].rxdqs_delay; //set dll_rxds_delay = 30
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);

        val = dw_read(flash_type, DW_SPI_DLL_SLV_CTRL);
        val |= 0x100U; //set dll_rxds_resync
        dw_write(flash_type, DW_SPI_DLL_SLV_CTRL, val);
    }
}

static int dw_spi_xfer(u32 flash_type, unsigned int bitlen, const void *dout, void *din,
				unsigned int flags, const struct spi_mem_op *op)
{
	struct dw_spi_priv ax_priv;
	const u8 *tx = dout;
	u8 *rx = din;
	int ret = 0;
	u32 cr0 = 0, spicr0 = 0;
	// u32 txftlr = 0, rxftlr = 0;
	u32 status, txEmpty, busy;
	int timeout = RX_TIMEOUT;
#ifdef SPI_MST_USE_DMA
	/* txrx_dlr and burst_len must keep identical,
	 currently configured as half fifo depth */
	u32 txrx_dlr = SPI_MST_DMA_TXRX_DLR;
	u32 burst_len = txrx_dlr;
	u32 dma_width = AX_DMAPER_TR_WIDTH_64BITS;
#endif

	if(sbl_opt_en[current_flash] == 1U) {
		if ((op->dummy.nbytes != 0U) && ((flags & SPI_XFER_END) == 0U)) {
			if((op->data.buswidth == 8U) && (op->data.dtr == 1U) &&
				(flash_opt_param[current_flash].dqs_en == 1U) && (flash_opt_param[current_flash].dqs_inverted == 1U))
				bitlen -= 2U*2U*8U; //fix: move 2 dummy cycles to Rx_only mode when dqs is reverted (w35n)
		}
	}

	dw_spi_dwc_init(&ax_priv);

	/* spi core configured to do 8 bit transfers */
	if (bitlen % 8) {
		return -1;
	}
	ax_priv.len = bitlen >> 3;

// 	if (flags & SPI_XFER_OPCODE) {
// 		switch (op->cmd.buswidth) {
// 		case 8:
// #ifdef INST_ADDR_LEN_16BIT
// 			ax_priv.len -= op->dummy.nbytes;
// #endif
// 			break;
// 		default:
// 			break;
// 		}
// 	}

	if (tx) {
		ax_priv.tmode = SPI_TMOD_TO;
		ax_priv.tx = (void *)tx;
		ax_priv.tx_end = ax_priv.tx + ax_priv.len;
		ax_priv.rx_end = ax_priv.rx = 0;
	} else if (rx) {
		ax_priv.tmode = SPI_TMOD_RO;
		ax_priv.rx = rx;
		ax_priv.rx_end = ax_priv.rx + ax_priv.len;
		ax_priv.tx_end = ax_priv.tx = 0;
	}

	dw_spi_priv_init(&ax_priv, op, flags);

	cr0 = dw_spi_dwc_update_cr0(&ax_priv);
	spicr0 = dw_spi_dwc_update_spicr0(&ax_priv);

#ifdef SPI_MST_USE_DMA
	switch (ax_priv.bits_per_word) {
	case 32:
		dma_width = AX_DMAPER_TR_WIDTH_32BITS;
		break;
	case 16:
		dma_width = AX_DMAPER_TR_WIDTH_16BITS;
		break;
	case 8:
	default:
		dma_width = AX_DMAPER_TR_WIDTH_8BITS;
		break;
	}
#endif

	/* Start the transaction if necessary. */
	if (flags & SPI_XFER_BEGIN)
		external_cs_manage(flash_type, 0);

	/* Disable controller before writing control registers */
	spi_enable_chip(flash_type, 0);
	/* Reprogram cr0 only if changed */
	if (dw_read(flash_type, DW_SPI_CTRL0) != cr0)
		dw_write(flash_type, DW_SPI_CTRL0, cr0);

	if(sbl_opt_en[current_flash] == 1U) {
		if ((ax_priv.rxds_en == 1U) && (flash_opt_param[current_flash].dqs_inverted == 1U) && (ax_priv.tmode == SPI_TMOD_RO)) { //fix: send 2 dummy cycles in Rx_only mode when dqs is reverted (w35n)
			spicr0 &= ~0x3CU;
			spicr0 |= SPI_ADDR_L_16_BITS << SPI_ADDR_L_OFFSET;

			spicr0 &= ~0xF800U;
			spicr0 |= 1U << SPI_CTRLR0_WAIT_CYCLE_OFFSET;
		}
	}

	if (dw_read(flash_type, DW_SPI_SPI_CTRL0) != spicr0)
		dw_write(flash_type, DW_SPI_SPI_CTRL0, spicr0);

	if (ax_priv.frf == SPI_OCTAL_MODE)
		dw_write(flash_type, DW_SPI_DDR_DRIVE_EDGE, flash_current_srcfreq[current_flash] / flash_current_freq[current_flash] / 4U);
	else
		dw_write(flash_type, DW_SPI_DDR_DRIVE_EDGE, 0x0U);

	dw_write(flash_type, DW_SPI_TXFLTR, ax_priv.txftlr);
	dw_write(flash_type, DW_SPI_RXFLTR, ax_priv.rxftlr);
	dw_write(flash_type, DW_SPI_EXT_CTRL, ax_priv.ext_ctrl);
	if(sbl_opt_en[current_flash] == 1U) {
		dw_write(flash_type, DW_SPI_RX_SAMPLE_DELAY, flash_opt_param[current_flash].rx_delay | (flash_opt_param[current_flash].rx_edge << 16U));
		if(dll_set_flag[current_flash] == 0U) {
			if ((ax_priv.frf == SPI_OCTAL_MODE) && (ax_priv.rxds_en != 0U)) {
				ospi_dll_config(flash_type);
				dll_set_flag[current_flash] = 1U;
			}
		}
	}
	dw_write(flash_type, DW_SPI_SER, 1 << 0);

	// printf("--------------------------------------\r\n");
	// printf("cr0 = 0x%x, spicr0 = 0x%x, ndf = %d\r\n",
	// 		 dw_read(flash_type, DW_SPI_CTRL0), dw_read(flash_type, DW_SPI_SPI_CTRL0), ax_priv.ndf);

	if (rx)
		dw_write(flash_type, DW_SPI_CTRL1, ax_priv.ndf);

#ifdef SPI_MST_USE_DMA
	if ((ax_priv.ndf + 1) >= txrx_dlr) {
		if (rx) {
			ax_dma_per_xfer_start(dma[current_flash].id, AX_DMAPER_CHN0, dma[current_flash].dev_base, remap_virt_to_phy_boot((u32)rx), ax_priv.len,
					dma_width, AX_DMAPER_TR_WIDTH_64BITS, burst_len, AX_DMAPER_ENDIAN_DISABLE, AX_DMAPER_DEV_TO_MEM, dma[current_flash].dma_req_num.rx_req_num);
			dw_write(flash_type, DW_SPI_DMARDLR, txrx_dlr-1);
			dw_write(flash_type, DW_SPI_DMACR, 1);
			spi_enable_chip(flash_type, 1);
			/* dummy word to trigger RXONLY transfer */
			dw_write(flash_type, DW_SPI_DR, 0xffffffff);
		} else {
			dw_write(flash_type, DW_SPI_DMATDLR, txrx_dlr);
			dw_write(flash_type, DW_SPI_DMACR, 2);
			spi_enable_chip(flash_type, 1);
			ax_dma_per_xfer_start(dma[current_flash].id, AX_DMAPER_CHN0, remap_virt_to_phy_boot((u32)tx), dma[current_flash].dev_base, ax_priv.len,
					AX_DMAPER_TR_WIDTH_64BITS, dma_width, burst_len, AX_DMAPER_ENDIAN_DISABLE, AX_DMAPER_MEM_TO_DEV, dma[current_flash].dma_req_num.tx_req_num);
		}
		ret = ax_dma_per_wait_xfer_done(dma[current_flash].id, AX_DMAPER_CHN0);
		// dw_write(flash_type, DW_SPI_DMACR, 0);
	} else
#endif
	{
		spi_enable_chip(flash_type, 1);
		ret = poll_transfer(flash_type, &ax_priv, op);
	}

	/* Wait for current transmit operation to complete. */
	do {
		status = dw_read(flash_type, DW_SPI_SR);
		txEmpty = status & SR_TF_EMPT;
		busy = status & SR_BUSY;
	} while (!txEmpty || (busy && timeout--));

	if (timeout < 0)
		ret = -1;

	/* Stop the transaction if necessary */
	if (flags & SPI_XFER_END)
		external_cs_manage(flash_type, 1);

	return ret;
}

int spi_mem_adjust_op_size(struct spi_mem_op *op)
{
	if (op->data.dir == SPI_MEM_DATA_IN) {
		op->data.nbytes = op->data.nbytes <= MAX_READ_SIZE ? op->data.nbytes : MAX_READ_SIZE;
	} else {
		op->data.nbytes = op->data.nbytes <= MAX_WRITE_SIZE ? op->data.nbytes : MAX_WRITE_SIZE;
	}

	if (!op->data.nbytes)
		return -1;

	return 0;
}

int spi_mem_exec_op(u32 flash_type, const struct spi_mem_op *op)
{
	unsigned int pos = 0;
	const u8 *tx_buf = NULL;
	u8 *rx_buf = NULL;
	int op_len;
	u32 flag;
	int ret;
	int i;

#if 0
	printf("spi op: %d%s-%d%s-%d%s ", op->cmd.buswidth, op->cmd.dtr ? "D":"S",
		op->addr.buswidth, op->addr.dtr ? "D":"S",
		op->data.buswidth, op->data.dtr ? "D":"S",
		op->cmd.opcode);
	printf("cmd: %d-0x%x addr: %d-0x%x dummy:%d data %s(%d): ",
		op->cmd.nbytes, op->cmd.opcode,
		op->addr.nbytes, op->addr.val,
		op->dummy.nbytes,
		op->data.dir == 0 ? "no":op->data.dir == 1 ? "in":"out" ,
		op->data.nbytes);
	for (i = 0; i < op->data.nbytes && op->data.dir == SPI_MEM_DATA_OUT; i++) {
		printf("%x ", ((u8 *)op->data.buf.out)[i]);
	}
	printf("\r\n");
#endif

	if (op->data.nbytes) {
		if (op->data.dir == SPI_MEM_DATA_IN)
			rx_buf = op->data.buf.in;
		else
			tx_buf = op->data.buf.out;
	}

	op_len = op->cmd.nbytes + op->addr.nbytes + op->dummy.nbytes;
	u8 op_buf[op_len];

	if (op->cmd.nbytes) {
		for (i = 0; i < op->cmd.nbytes; i++)
			op_buf[pos + i] = op->cmd.opcode >>
				(8 * (op->cmd.nbytes - i - 1));
		pos += op->cmd.nbytes;
	}

	if (op->addr.nbytes) {
		for (i = 0; i < op->addr.nbytes; i++)
			op_buf[pos + i] = op->addr.val >>
				(8 * (op->addr.nbytes - i - 1));
		pos += op->addr.nbytes;
	}

	if (op->dummy.nbytes) {
		for (i = 0; i < op->dummy.nbytes; i++)
			op_buf[pos + i] = 0xff;
	}

	/* 1st transfer: opcode + address + dummy cycles */
	flag = SPI_XFER_BEGIN | SPI_XFER_OPCODE;
	/* Make sure to set END bit if no tx or rx data follow */
	if (!tx_buf && !rx_buf)
		flag |= SPI_XFER_END;

	ret = dw_spi_xfer(flash_type, op_len * 8, op_buf, NULL, flag, op);
	if (ret)
		return ret;

	/* 2nd transfer: rx or tx data path */
	flag = SPI_XFER_END | SPI_XFER_DATA;
	if (tx_buf || rx_buf) {
		ret = dw_spi_xfer(flash_type, op->data.nbytes * 8, tx_buf, rx_buf, flag, op);
		if (ret)
			return ret;
	}

	return 0;
}

#define CLK_FLASH_OSPI_SEL_OFFSET   (2)
#define CLK_FLASH_OSPI_SEL_MASK     (0x3 << CLK_FLASH_OSPI_SEL_OFFSET)
#define CLK_FLASH_OSPI_SEL_PLL_24M  (0x0)
#define CLK_FLASH_OSPI_SEL_PLL_400M (0x1)
#define CLK_FLASH_OSPI_SEL_PLL_600M (0x2)
#define CLK_FLASH_OSPI_SEL_PLL_800M (0x3)

#define CLK_SAFE_QSPI_SEL_OFFSET    (2)
#define CLK_SAFE_QSPI_SEL_MASK      (0x3 << CLK_SAFE_QSPI_SEL_OFFSET)
#define CLK_SAFE_QSPI_SEL_PLL_24M   (0x0)
#define CLK_SAFE_QSPI_SEL_PLL_200M  (0x1)
#define CLK_SAFE_QSPI_SEL_PLL_300M  (0x2)
#define CLK_SAFE_QSPI_SEL_PLL_400M  (0x3)

static void main_ospi_clk_h_ssi_sel(u8 sel)
{
	u8 val = ((sel > CLK_FLASH_OSPI_SEL_PLL_800M) ? CLK_FLASH_OSPI_SEL_PLL_24M : sel);
	if (val == ((readl(FLASH_SYS_CK_RST_BASE) & CLK_FLASH_OSPI_SEL_MASK) >> CLK_FLASH_OSPI_SEL_OFFSET))
		return;
	// clk_h_ssi_eb clr
	writel(BIT(0), FLASH_SYS_CK_RST_M_EB_CLR);
	udelay(1);
	writel(CLK_FLASH_OSPI_SEL_MASK, FLASH_SYS_CK_RST_MUX0_CLR);
	writel((val << CLK_FLASH_OSPI_SEL_OFFSET), FLASH_SYS_CK_RST_MUX0_SET);
	// clk_h_ssi_eb set
	writel(BIT(0), FLASH_SYS_CK_RST_M_EB_SET);
}


 static void safety_qspi_clk_h_ssi_sel(u8 sel)
 {
	u8 val = ((sel > CLK_SAFE_QSPI_SEL_PLL_400M) ? CLK_SAFE_QSPI_SEL_PLL_24M : sel);

	if (val == ((readl(SAFETY_WRAP_CLK_MUX_0) & CLK_SAFE_QSPI_SEL_MASK) >> CLK_SAFE_QSPI_SEL_OFFSET))
		return;
	// clk_h_ssi_eb clr
	writel(BIT(0), SAFETY_WRAP_CLK_M_EB_0_CLR);
	udelay(1);
	writel(CLK_SAFE_QSPI_SEL_MASK, SAFETY_WRAP_CLK_MUX_0_CLR);
	writel((val << CLK_SAFE_QSPI_SEL_OFFSET), SAFETY_WRAP_CLK_MUX_0_SET);
	// clk_h_ssi_eb set
	writel(BIT(0), SAFETY_WRAP_CLK_M_EB_0_SET);
 }

static void clk_h_ssi_sel_pll_24m(u32 flash_type)
{
	if ((is_main_flash(flash_type))) {
		main_ospi_clk_h_ssi_sel(CLK_FLASH_OSPI_SEL_PLL_24M);
	} else if ((is_safety_flash(flash_type))) {
		safety_qspi_clk_h_ssi_sel(CLK_SAFE_QSPI_SEL_PLL_24M);
	}
}

static void clk_h_ssi_sel_pll_400m(u32 flash_type)
{
	if ((is_main_flash(flash_type))) {
		main_ospi_clk_h_ssi_sel(CLK_FLASH_OSPI_SEL_PLL_400M);
	} else if ((is_safety_flash(flash_type))) {
		safety_qspi_clk_h_ssi_sel(CLK_SAFE_QSPI_SEL_PLL_400M);
	}
}

static u32 get_pll_bus_clk(u32 flash_type, u8 sel)
{
	u32 freq = 0U;
	if (is_main_flash(flash_type)) {
		switch(sel) {
			case CLK_FLASH_OSPI_SEL_PLL_24M:
				freq = SPI_MAX_BUS_CLK;
				break;
			case CLK_FLASH_OSPI_SEL_PLL_400M:
				freq = SPI_PLL_400M_MAX_BUS_CLK;
				break;
			case CLK_FLASH_OSPI_SEL_PLL_600M:
				freq = SPI_PLL_600M_MAX_BUS_CLK;
				break;
			case CLK_FLASH_OSPI_SEL_PLL_800M:
				freq = SPI_PLL_800M_MAX_BUS_CLK;
				break;
			default:
				freq = 0U; //never go to here
				break;
		}
	} else if (is_safety_flash(flash_type)) {
		switch(sel) {
			case CLK_SAFE_QSPI_SEL_PLL_24M:
				freq = SPI_MAX_BUS_CLK;
				break;
			case CLK_SAFE_QSPI_SEL_PLL_200M:
				freq = SPI_PLL_200M_MAX_BUS_CLK;
				break;
			case CLK_SAFE_QSPI_SEL_PLL_300M:
				freq = SPI_PLL_300M_MAX_BUS_CLK;
				break;
			case CLK_SAFE_QSPI_SEL_PLL_400M:
				freq = SPI_PLL_400M_MAX_BUS_CLK;
				break;
			default:
				freq = 0; //never go to here
				break;
		}
	}
	return freq;
}

static u32 clk_h_ssi_sel_pll(u32 flash_type, u8 sel)
{
	if ((is_main_flash(flash_type))) {
		main_ospi_clk_h_ssi_sel(sel);
	} else if ((is_safety_flash(flash_type))) {
		safety_qspi_clk_h_ssi_sel(sel);
	}
	return get_pll_bus_clk(flash_type, sel);
}

#ifdef SPI_MST_USE_DMA
static void flash_dma_init(u32 flash_type)
{
	if ((is_main_flash(flash_type))) {
		dma[current_flash].id = AX_DMAPER_FLASH;
		dma[current_flash].dma_req_num.rx_req_num = AX_DMAPER_FLASH_OSPI_RX_REQ;
		dma[current_flash].dma_req_num.tx_req_num = AX_DMAPER_FLASH_OSPI_TX_REQ;
		dma[current_flash].dev_base = FLASH_SYS_OSPI_BASE + DW_SPI_DR;
	} else if ((is_safety_flash(flash_type))) {
		dma[current_flash].id = AX_DMAPER_SAFETY;
		dma[current_flash].dma_req_num.rx_req_num = AX_DMAPER_SAFETY_QSPI_RX_REQ;
		dma[current_flash].dma_req_num.tx_req_num = AX_DMAPER_SAFETY_QSPI_TX_REQ;
		dma[current_flash].dev_base = SAFETY_QSPI_BASE + DW_SPI_DR;
	}
	ax_dma_per_hw_init(dma[current_flash].id);
}
#endif

void spi_delay_init(u32 flash_delay_setting)
{
	/*
	 * [7:0]: Receive Data (rxd) Sample Delay
	 * [8:8]: Receive Data (rxd) Sampling Edge
	 * [15:9]: Reserved
	 * [23:16]: TXD Drive edge register which decided the driving edge of transmit data
	 * [31:17]: Reserved
	 */
	ssi_rx_sample_delay[current_flash] = flash_delay_setting & 0xff;
	if (flash_delay_setting & BIT(8))
		ssi_rx_sample_delay[current_flash] |= BIT(16);
	ssi_ddr_drive_edge[current_flash] = (flash_delay_setting >> 16) & 0xff;
}

/* Reset the controller, disable all interrupts, set baudrate */
void spi_hw_init(u32 flash_type, u32 bus_clk)
{
	u32 clk_div;

	if (bus_clk <= 6000000) {
		clk_h_ssi_sel_pll_24m(flash_type);
		/* clk_div doesn't support odd number */
		clk_div = SPI_MAX_BUS_CLK / bus_clk;
		clk_div = (clk_div + 1) & 0xfffe;
		flash_current_srcfreq[current_flash] = SPI_MAX_BUS_CLK;
	} else {
		if (sbl_opt_en[current_flash] == 1U) {
			flash_current_srcfreq[current_flash] = clk_h_ssi_sel_pll(flash_type, flash_opt_param[current_flash].pll_sel);
			clk_div = flash_current_srcfreq[current_flash] / bus_clk;
			if (clk_div < 4)
				printf("The minimum clk_div value is a 4:1 division (divide by 4).\n");
			clk_div = (clk_div + 1) & 0xfffe;
		} else {
			clk_h_ssi_sel_pll_400m(flash_type);
			/* clk_div doesn't support odd number */
			clk_div = SPI_PLL_400M_MAX_BUS_CLK / bus_clk;
			clk_div = (clk_div + 1) & 0xfffe;
			flash_current_srcfreq[current_flash] = SPI_PLL_400M_MAX_BUS_CLK;
		}
	}
	flash_current_freq[current_flash] = bus_clk;
	spi_pin_config(flash_type);
#ifdef SPI_MST_USE_DMA
	if (dma_initialized[current_flash] == 0) {
		flash_dma_init(flash_type);
		dma_initialized[current_flash] = 1;
	}
#endif
	spi_enable_chip(flash_type, 0);
	dw_write(flash_type, DW_SPI_IMR, 0);
#ifdef BOARD_HAPS
	dw_write(flash_type, DW_SPI_BAUDR, 0x8);
#else
	dw_write(flash_type, DW_SPI_BAUDR, clk_div);
#endif
	ssi_version = dw_read(flash_type, DW_SPI_VERSION);
	if (SPI_VERSION_103A == ssi_version || SPI_VERSION_200A == ssi_version) {
		dw_write(flash_type, DW_SPI_SPI_CTRL0, 0);
		if (ssi_rx_sample_delay[current_flash] && (0 == (ssi_rx_sample_delay[current_flash] & 0xfffeff00)))
			dw_write(flash_type, DW_SPI_RX_SAMPLE_DELAY, ssi_rx_sample_delay[current_flash]);
		else
			// dw_write(flash_type, DW_SPI_RX_SAMPLE_DELAY, clk_div / 2 - 1);
			dw_write(flash_type, DW_SPI_RX_SAMPLE_DELAY, 0);

		dw_write(flash_type, DW_SPI_DDR_DRIVE_EDGE, ssi_ddr_drive_edge[current_flash]);
	}
	spi_enable_chip(flash_type, 1);
}

