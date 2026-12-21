/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef _DMA_H_
#define _DMA_H_

typedef enum {
	AX_DMAPER_FLASH = 0,
	AX_DMAPER_PERIPH,
	AX_DMAPER_SAFETY,
	AX_DMAPER_MIN = AX_DMAPER_FLASH,
	AX_DMAPER_MAX = AX_DMAPER_SAFETY,
} ax_dma_per_id_t;

typedef enum {
	AX_DMAPER_DEV_TO_MEM = 0,
	AX_DMAPER_MEM_TO_DEV,
} ax_dma_per_dir_t;

typedef enum {
	AX_DMAPER_CHN0 = 0,
	AX_DMAPER_CHN1,
	AX_DMAPER_CHN2,
	AX_DMAPER_CHN3,
	AX_DMAPER_CHN4,
	AX_DMAPER_CHN5,
	AX_DMAPER_CHN6,
	AX_DMAPER_CHN7,
} ax_dma_per_chn_id_t;

typedef enum {
	AX_DMAPER_ENDIAN_DISABLE= 0,
	AX_DMAPER_ENDIAN_32BITS,	//	ABCD->DCBA
	AX_DMAPER_ENDIAN_16BITS,	//	ABCD->BADC
} ax_dma_per_endian_t;

typedef enum {
	AX_DMAPER_TR_WIDTH_8BITS= 0,
	AX_DMAPER_TR_WIDTH_16BITS,
	AX_DMAPER_TR_WIDTH_32BITS,
	AX_DMAPER_TR_WIDTH_64BITS,
} ax_dma_per_tr_width_t;

/* dma request number for flash_sys dma_per*/
#define	AX_DMAPER_FLASH_OSPI_TX_REQ     (0)
#define	AX_DMAPER_FLASH_OSPI_RX_REQ     (1)

/* dma request number for safety_sys dma_per*/
#define	AX_DMAPER_SAFETY_IIC2_RX_REQ     (0)
#define	AX_DMAPER_SAFETY_IIC2_TX_REQ     (1)
#define	AX_DMAPER_SAFETY_IIC3_RX_REQ     (2)
#define	AX_DMAPER_SAFETY_IIC3_TX_REQ     (3)
#define	AX_DMAPER_SAFETY_UART0_RX_REQ    (4)
#define	AX_DMAPER_SAFETY_UART0_TX_REQ    (5)
#define	AX_DMAPER_SAFETY_SPI1_RX_REQ     (6)
#define	AX_DMAPER_SAFETY_SPI1_TX_REQ     (7)
#define	AX_DMAPER_SAFETY_SPI2_RX_REQ     (8)
#define	AX_DMAPER_SAFETY_SPI2_TX_REQ     (9)
#define	AX_DMAPER_SAFETY_SPI3_RX_REQ     (10)
#define	AX_DMAPER_SAFETY_SPI3_TX_REQ     (11)
#define	AX_DMAPER_SAFETY_SPI4_RX_REQ     (12)
#define	AX_DMAPER_SAFETY_SPI4_TX_REQ     (13)
#define	AX_DMAPER_SAFETY_SPI6_RX_REQ     (14)
#define	AX_DMAPER_SAFETY_SPI6_TX_REQ     (15)
#define	AX_DMAPER_SAFETY_SPI0_RX_REQ     (16)
#define	AX_DMAPER_SAFETY_SPI0_TX_REQ     (17)
#define	AX_DMAPER_SAFETY_CAN2_RX_REQ     (18)
#define	AX_DMAPER_SAFETY_CAN3_RX_REQ     (18)
#define	AX_DMAPER_SAFETY_CAN4_RX_REQ     (20)
#define	AX_DMAPER_SAFETY_CAN5_RX_REQ     (21)
#define	AX_DMAPER_SAFETY_CAN6_RX_REQ     (22)
#define	AX_DMAPER_SAFETY_QSPI_RX_REQ     (23)
#define	AX_DMAPER_SAFETY_QSPI_TX_REQ     (24)
#define	AX_DMAPER_SAFETY_IIC10_RX_REQ    (25)
#define	AX_DMAPER_SAFETY_IIC10_TX_REQ    (26)


typedef unsigned long long u64;
typedef unsigned int u32;

void ax_dma_per_hw_init(ax_dma_per_id_t dma_id);
int ax_dma_per_xfer_start(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch, u64 src_addr, u64 dst_addr, u32 xfer_len,
		       ax_dma_per_tr_width_t src_width, ax_dma_per_tr_width_t dst_width, u32 burst_len, ax_dma_per_endian_t endian,
		       ax_dma_per_dir_t direction, u32 per_req_num);
int ax_dma_per_wait_xfer_done(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch);
void ax_dma_per_suspend(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch);
void ax_dma_per_resume(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch);

#endif
