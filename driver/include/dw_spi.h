#ifndef __DW_SPI_H
#define __DW_SPI_H

#include "spi-mem.h"

#define min_t(type, x, y) ({			\
	type __min1 = (x);			\
	type __min2 = (y);			\
	__min1 < __min2 ? __min1: __min2; })

#define max_t(type, x, y) ({			\
	type __max1 = (x);			\
	type __max2 = (y);			\
	__max1 > __max2 ? __max1: __max2; })

#ifdef BOARD_HAPS
#define SPI_HAPS_DEBUG
#endif
/* Register offsets */
// OSPI pin config reg, pin_reg_g9
#define PIN_CTRL				0x0
#define PIN_CTRL_SET				0x4
#define PIN_CTRL_CLR				0x8
#define OSPI_SIO0				0x90
#define OSPI_SIO1				0x78
#define OSPI_SIO2				0x54
#define OSPI_SIO3				0x84
#define OSPI_SIO4				0x48
#define OSPI_SIO5				0x30
#define OSPI_SIO6				0x24
#define OSPI_SIO7				0x0C
#define OSPI_CSN0				0x60
#define OSPI_CSN1				0x3C
#define OSPI_CLK				0x6C
#define OSPI_RWDS				0x18
// safety qspi config, pin_reg_g2
#define QSPI_SIO0				0x0C
#define QSPI_SIO1				0x3C
#define QSPI_SIO2				0x30
#define QSPI_SIO3				0x18
#define QSPI_CLK				0x24
#define QSPI_CS0_N				0x48


#define DW_SPI_BASE				0x1a00000

#define DW_SPI_CTRL0				0x00
#define DW_SPI_CTRL1				0x04
#define DW_SPI_SSIENR				0x08
#define DW_SPI_MWCR				0x0c
#define DW_SPI_SER				0x10
#define DW_SPI_BAUDR				0x14
#define DW_SPI_TXFLTR				0x18
#define DW_SPI_RXFLTR				0x1c
#define DW_SPI_TXFLR				0x20
#define DW_SPI_RXFLR				0x24
#define DW_SPI_SR				0x28
#define DW_SPI_IMR				0x2c
#define DW_SPI_ISR				0x30
#define DW_SPI_RISR				0x34
#define DW_SPI_TXOICR				0x38
#define DW_SPI_RXOICR				0x3c
#define DW_SPI_RXUICR				0x40
#define DW_SPI_MSTICR				0x44
#define DW_SPI_ICR				0x48
#define DW_SPI_DMACR				0x4c
#define DW_SPI_DMATDLR				0x50
#define DW_SPI_DMARDLR				0x54
#define DW_SPI_IDR				0x58
#define DW_SPI_VERSION				0x5c
#define DW_SPI_DR				0x60
#define DW_SPI_RX_SAMPLE_DELAY			0xf0
#define DW_SPI_SPI_CTRL0			0xf4
#define DW_SPI_DDR_DRIVE_EDGE			0xf8
#define DW_SPI_DLL_MST_CTRL     0x14cU
#define DW_SPI_DLL_SLV_CTRL     0x150U
#define DW_SPI_DLL_OBS_REG1     0x154U
#define DW_SPI_DLL_OBS_REG2     0x158U
#define DW_SPI_RESETN_TO_PAD    0x15cU
#define DW_SPI_INTN_IN          0x160U
#define DW_SPI_EXT_CTRL         0x164U
#define DW_SPI_MST_CTRL_SET     0x168U
#define DW_SPI_MST_CTRL_CLR     0x16cU
#define DW_SPI_SLV_CTRL_SET     0x170U
#define DW_SPI_SLV_CTRL_CLR     0x174U
#define DW_SPI_EXT_CTRL_SET     0x178U
#define DW_SPI_EXT_CTRL_CLR     0x17cU

/* Bit fields in CTRLR0 */
#define SPI_DFS_OFFSET				0
#define DFS_8_BIT				8
#define DFS_32_BIT				32

#define SPI_FRF_OFFSET				6
#define SPI_FRF_SPI				0x0
#define SPI_FRF_SSP				0x1
#define SPI_FRF_MICROWIRE			0x2
#define SPI_FRF_RESV				0x3

#define SPI_MODE_OFFSET				8
#define SPI_SCPH_OFFSET				8
#define SPI_SCOL_OFFSET				9

#define SPI_TMOD_OFFSET				10
#define SPI_TMOD_MASK				(0x3 << SPI_TMOD_OFFSET)
#define	SPI_TMOD_TR				0x0		/* xmit & recv */
#define SPI_TMOD_TO				0x1		/* xmit only */
#define SPI_TMOD_RO				0x2		/* recv only */
#define SPI_TMOD_EPROMREAD			0x3		/* eeprom read mode */

#define SPI_SLVOE_OFFSET			12
#define SPI_SLVOE_MASK				(1 << SPI_SLVOE_OFFSET)
#define SPI_SLVOE_ENABLE			0
#define SPI_SLVOE_DISABLE			1

#define SPI_SRL_OFFSET				13
#define SPI_CFS_OFFSET				16

#define SPI_SPI_FRF_OFFSET			22
#define SPI_SPI_FRF_MASK			(3 << SPI_FRF_OFFSET)
#define SPI_STANDARD_MODE			0
#define SPI_DUAL_MODE				1
#define SPI_QAUD_MODE				2
#define SPI_OCTAL_MODE				3

/* Bit fields in SPI_CTRLR0 */
#define SPI_TRANS_TYPE_OFFSET			0
#define SPI_CTRLR0_TRANS_TYPE_OFFSET		0
#define SPI_CTRLR0_TRANS_TYPE_MASK		GENMASK(1, 0)
#define SPI_CTRLR0_TRANS_TYPE_TT0		0 /* Instruction and Address will be sent in Standard SPI Mode */
#define SPI_CTRLR0_TRANS_TYPE_TT1		1 /* Instruction will be sent in Standard SPI Mode and Address will be sent in the mode specified by CTRLR0.SPI_FRF */
#define SPI_CTRLR0_TRANS_TYPE_TT2		2 /* Both Instruction and Address will be sent in the mode specified by SPI_FRF */
#define SPI_CTRLR0_TRANS_TYPE_TT3		3 /* Reserved */

#define SPI_BOTH_IN_SPIFRF_MODE			2
#define SPI_ADDR_L_OFFSET			2
#define SPI_ADDR_L_8_BITS			2
#define SPI_ADDR_L_16_BITS			4
#define SPI_ADDR_L_32_BITS			8
#define SPI_CLK_STRETCH_EN_OFFSET		30
#define SPI_CLK_STRETCH_EN			1

#define SPI_CTRLR0_INST_L_OFFSER		8
#define SPI_CTRLR0_INST_L_MASK			GENMASK(9, 8)
#define SPI_CTRLR0_NO_INST			0
#define SPI_CTRLR0_INST_L4			0x1
#define SPI_CTRLR0_INST_L8			0x2
#define SPI_CTRLR0_INST_L16			0x3

#define SPI_CTRLR0_WAIT_CYCLE_OFFSET		11U

/* Bit fields in TXFTLR */
#define SPI_TXFTHR_OFFSET			16

/* Bit fields in SR, 7 bits */
#define SR_MASK					GENMASK(6, 0)	/* cover 7 bits */
#define SR_BUSY					BIT(0)
#define SR_TF_NOT_FULL				BIT(1)
#define SR_TF_EMPT				BIT(2)
#define SR_RF_NOT_EMPT				BIT(3)
#define SR_RF_FULL				BIT(4)
#define SR_TX_ERR				BIT(5)
#define SR_DCOL					BIT(6)

/* Bit fields in VERSION */
#define SPI_VERSION_102A			0x3130322a
#define SPI_VERSION_103A			0x3130332a
#define SPI_VERSION_200A			0x3230302a

#define SPI_MAX_BUS_CLK				24000000U
#define SPI_PLL_200M_MAX_BUS_CLK	200000000U
#define SPI_PLL_300M_MAX_BUS_CLK	300000000U
#define SPI_PLL_400M_MAX_BUS_CLK	400000000U
#define SPI_PLL_600M_MAX_BUS_CLK	600000000U
#define SPI_PLL_800M_MAX_BUS_CLK	800000000U

#define RX_TIMEOUT				10000
#define DW_SPI_FIFO_LEN				64
#define SPI_MST_DMA_TXRX_DLR			(DW_SPI_FIFO_LEN >> 1) //half fifo depth
#define DW_SPI_SLV_FIFO_LEN			32
#define SPI_SLV_DMA_TXRX_DLR			16

#define RXDQS_SAMPLE_DLY_MAX        (0x7fU) /* 127 sample delays */

#define SPI_MST_USE_DMA
// #define SPI_SLV_USE_DMA

/* 控制器发送inst和addr的长度, 8bit或者16bit, 仅对8线模式有效 */
#define INST_ADDR_LEN_16BIT
// #define INST_ADDR_LEN_8BIT

#ifdef SPI_MST_USE_DMA
#define MAX_WRITE_SIZE			(32 << 10) //32KB
#define MAX_READ_SIZE			(32 << 10) //32KB
#else
#define MAX_WRITE_SIZE			64
#define MAX_READ_SIZE			64
#endif

#define SPI_XFER_BEGIN			BIT(0)	/* Assert CS before transfer */
#define SPI_XFER_END			BIT(1)	/* Deassert CS after transfer */
#define SPI_XFER_ONCE			(SPI_XFER_BEGIN | SPI_XFER_END)
#define SPI_XFER_OPCODE			BIT(2)
#define SPI_XFER_DATA			BIT(3)

#define CLK_SPI_S_SEL_OFFSET		(20)
#define CLK_SPI_S_SEL_MASK		(0x3 << CLK_SPI_S_SEL_OFFSET)
#define CLK_SPI_S_SEL_CPLL_24M		(0x0)
#define CLK_SPI_S_SEL_EPLL_125M		(0x1)
#define CLK_SPI_S_SEL_CPLL_156M		(0x2)
#define CLK_SPI_S_SEL_CPLL_208M		(0x3)
#define CLK_SPI_S_SEL_MAX		(0x4)

struct dw_poll_priv {
	u32 entries;
	void *tx;
	void *rx;
	u32 fifowidth;
};

struct dw_spi_priv {
	unsigned int mode;
	const void *tx;
	const void *tx_end;
	void *rx;
	void *rx_end;
	u32 fifo_len;			/* depth of the FIFO buffer */
	u32 max_xfer;			/* Maximum transfer size (in bits) */
	int bits_per_word;
	int len;
	u8 cs;				/* chip select pin */
	u8 tmode;			/* TR/TO/RO/EEPROM */
	u8 type;			/* SPI/SSP/MicroWire */
	u8 frf;			/* standard/dual/qaud/octal */
	u32 ndf;
	u8 trans_type;	/* tt0/tt1/tt2/tt3 */
	u8 addr_l;
	u8 inst_l;
	u8 spi_ddr;
	u8 inst_ddr;
	u8 rxds_en;
	u8 rxds_vl;
	u8 clk_streth;
	u8 wait_cycle;
	u32 txftlr;
	u32 rxftlr;
	u32 ext_ctrl;
	u8 xfer_data;	/* 当前传输的是指令还是数据 */
};

extern u32 flash_delay_setting[4];
extern int spi_dynamic_qe;

/* spi master APIs */
void spi_hw_init(u32 flash_type, u32 bus_clk);
void spi_delay_init(u32 flash_delay_setting);
int spi_mem_adjust_op_size(struct spi_mem_op *op);
int spi_mem_exec_op(u32 flash_type, const struct spi_mem_op *op);

/* spi slave APIs */
void spi_slv_hw_init();
void spi_slv_quad_mode(u8 enable);
void spi_slv_freq_boost(u8 sel);
int spi_slv_read(unsigned int nbytes, void *din, u32 timeout_ms);
int spi_slv_write(unsigned int nbytes, void *dout, u32 timeout_ms);

#endif
