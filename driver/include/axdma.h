#ifndef _AXDMA_H_
#define _AXDMA_H_

#include "cmn.h"
#include "timer.h"

#define DMA_REG_BASE             (0x550000U)
#define DMA_REG_CH               (DMA_REG_BASE + 0x00U)
#define DMA_REG_CTRL             (DMA_REG_BASE + 0x04U)
#define DMA_REG_TRIG             (DMA_REG_BASE + 0x08U)
#define DMA_REG_START            (DMA_REG_BASE + 0x0CU)
#define DMA_REG_STA              (DMA_REG_BASE + 0x10U)
#define DMA_REG_LLI_BASE_H       (DMA_REG_BASE + 0x14U)
#define DMA_REG_LLI_BASE_L       (DMA_REG_BASE + 0x18U)
#define DMA_REG_CLEAR            (DMA_REG_BASE + 0x1CU)
#define DMA_REG_INT_GLB_MASK     (DMA_REG_BASE + 0xECU)
#define DMA_REG_INT_GLB_RAW      (DMA_REG_BASE + 0xF0U)
#define DMA_REG_INT_GLB_STA      (DMA_REG_BASE + 0xF4U)
#define DMA_REG_INT_MASK         (DMA_REG_BASE + 0xF8U)
#define DMA_REG_INT_CLR          (DMA_REG_BASE + 0xFCU)
#define DMA_REG_INT_RAW          (DMA_REG_BASE + 0x100U)
#define DMA_REG_INT_MASK_X(x)    (DMA_REG_BASE + 0xF8U + (u32)(x) * 0x10U)
#define DMA_REG_INT_CLR_X(x)     (DMA_REG_BASE + 0xFCU + (u32)(x) * 0x10U)
#define DMA_REG_INT_RAW_X(x)     (DMA_REG_BASE + 0x100U + (u32)(x) * 0x10U)
#define DMA_REG_INT_STA_X(x)     (DMA_REG_BASE + 0x104U + (u32)(x) * 0x10U)
#define DMA_REG_CHECKSUME        (DMA_REG_BASE + 0x20U)

#define DMA_CH0                  (0x1)
#define DMA_START                (0x1)
#define DMA_TRIG_CH0             (0x0)
#define DMA_OFF_TYPE_64B         (0x0)
#define DMA_INT_MASK             (0x3F)
#define DMA_INT_CLR              (0x3F)
#define DMA_XFER_ERR             (0x38U)
#define DMA_XFER_DONE            (0x01U)

#define DMA_PCLK_SHIFT           (2)
#define DMA_ACLK_SHIFT           (3)
#define DMA_PRST_SHIFT           (12)
#define DMA_ARST_SHIFT           (13)

#define DMA_CLK_EB               (BIT_UL(DMA_PCLK_SHIFT) | BIT_UL(DMA_ACLK_SHIFT))
#define DMA_SW_RESET             (BIT_UL(DMA_PRST_SHIFT) | BIT_UL(DMA_ARST_SHIFT))
#define DMA_CLK_EB_SET           (0x600000 + 0x444)
#define DMA_CLK_EB_CLR           (0x600000 + 0x844)
#define DMA_SW_RESET_SET         (0x600000 + 0x524)
#define DMA_SW_RESET_CLR         (0x600000 + 0x924)

#define MAX_NODE_SIZE               (0x800000U)
#define MIN_DATA_SIZE               (0x50U)

#define DMA_TR_1B2B_MAXBLOCK        (0x3FFFF8)
#define DMA_TR_4B_MAXBLOCK          (0x200000)
#define DMA_TR_8B_MAXBLOCK          (0x100000)

typedef struct {
	u64 block_ts:22;
	u64 dst_msize:10;
	u64 src_msize:10;
	u64 chn_en:16;
	u64 :6;
} ax_dma_lli_data_t;

typedef struct {
	u64 dinc:1;
	u64 sinc:1;
	u64 dst_tr_wridth:3;
	u64 src_tr_wridth:3;
	u64 wosd:6;
	u64 rosd:6;
	u64 awcache:4;
	u64 arcache:4;
	u64 awport:3;
	u64 arport:3;
	u64 arlen:2;
	u64 awlen:2;
	u64 lli_per:2;
	u64 last:1;
	u64 wb:1;
	u64 endian:2;
	u64 checksum:1;
	u64 xor_num:4;
	u64 type:3;
	u64 ioc:1;
	u64 :11;
} ax_dma_lli_ctrl_t;

/* LLI == Linked List Item */
typedef struct ax_dma_lli_reg {
	u64 sar;
	u64 dar;
	ax_dma_lli_data_t data;
	ax_dma_lli_ctrl_t ctrl;
	u64 llp;
	u32 dst_stride1;
	u32 src_stride1;
	u32 dst_stride2;
	u32 src_stride2;
	u32 dst_stride3;
	u32 src_stride3;
	u16 dst_ntile2;
	u16 src_ntile2;
	u16 dst_ntile1;
	u16 src_ntile1;
	u16 dst_ntile3;
	u16 src_ntile3;
	u16 Reserved2;
	u16 Reserved1;
	u16 dst_imgw;
	u16 src_imgw;
	u16 Reserved4;
	u16 Reserved3;
} ax_dma_lli_reg_t;

typedef struct dim_data {
	u32 src_stride;
	u16 src_imgw;
	u16 src_line;
	u32 dst_stride;
	u16 dst_imgw;
	u16 dst_line;
} dim_data_t;

enum dma_tr_size {
	DMA_TR_1B = 0,
	DMA_TR_2B,
	DMA_TR_4B,
	DMA_TR_8B
};

enum dma_axi_len {
	DMA_AXI_1B = 0,
	DMA_AXI_2B,
	DMA_AXI_4B,
};

enum dma_type {
	AX_DMA_1D = 0,
	AX_DMA_MEMORY_INIT = 4,
};

void ax_dma_clk_en(int en);
int ax_dma_word_checksum(u32 *out, u64 sar, u32 size);
int ax_dma_memcpy(u64 dst, u64 src, u32 size);
int ax_dma_memset(u64 dst, u64 value, u32 size);

#endif
