/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __DMAPER_H__
#define __DMAPER_H__
#include <dma.h>
#include <core.h>
#include <m57_chip_reg.h>

#define AX_DMAPER_BASE                  (0U)

#define AX_DMAPER_CHN_EN                (AX_DMAPER_BASE + 0x0U)
#define CHN_MASK                        (0xFFFF)
#define AX_DMAPER_CTRL                  (AX_DMAPER_BASE + 0x4U)
#define LLI_BLOCK_SMALLER_MSIZE_SHIFT   (18)
#define LLI_BLOCK_SMALLER_MSIZE_MASK    (1)
#define LLI_RD_PREFETCH_SHIFT           (17)
#define LLI_RD_PREFETCH_MASK            (1)
#define LLI_SUSPEND_EN_SHIFT            (16)
#define LLI_SUSPEND_EN_MASK             (1)
#define LLI_CHN_SUSPEND_EN_SHIFT        (0)
#define LLI_CHN_SUSPEND_EN_MASK         (0xFFFF)
#define AX_DMAPER_START                 (AX_DMAPER_BASE + 0xCU)
#define AX_DMAPER_STA                   (AX_DMAPER_BASE + 0x10U)
#define AX_DMAPER_TIMEOUT_REQ           (AX_DMAPER_BASE + 0x14U)
#define AX_DMAPER_TIMEOUT_RD            (AX_DMAPER_BASE + 0x18U)
#define REQ_TIMEMOUT_CHN_SEL_SHIFT      (5)
#define REQ_TIMEMOUT_CHN_SEL_MASK       (0xF)
#define TIMEMOUT_BYPASS_SHIFT           (4)
#define TIMEMOUT_BYPASS_MASK            (1)
#define TIMEMOUT_LVL_SEL_SHIFT          (0)
#define TIMEMOUT_LVL_MASK               (0xF)
#define AX_DMAPER_CHN_PRIORITY          (AX_DMAPER_BASE + 0x1CU)
#define AX_DMAPER_CHN_LLI_H(x)          (AX_DMAPER_BASE + 0x20U + (unsigned)(x) * 0x8U)
#define AX_DMAPER_CHN_LLI_L(x)          (AX_DMAPER_BASE + 0x24U + (unsigned)(x) * 0x8U)
#define AX_DMAPER_CLEAR                 (AX_DMAPER_BASE + 0xA0U)
#define TOTAL_CLR_EN_SHIFT              (16)
#define TOTAL_CLR_EN_MASK               (1)
#define CHN_CLR_EN_SHIFT                (0)
#define CHN_CLR_EN_MASK                 (0xFFFF)

#define AX_DMAPER_HIGH_PERF             (AX_DMAPER_BASE + 0xA4U)
#define AX_DMAPER_INT_GLB_MASK          (AX_DMAPER_BASE + 0xD8U)
#define AX_DMAPER_INT_GLB_RAW           (AX_DMAPER_BASE + 0xDCU)
#define AX_DMAPER_INT_GLB_STA           (AX_DMAPER_BASE + 0xE0U)
#define AX_DMAPER_INT_RESP_ERR_MASK     (AX_DMAPER_BASE + 0xE4U)
#define AX_DMAPER_INT_RESP_ERR_CLR      (AX_DMAPER_BASE + 0xE8U)
#define AX_DMAPER_INT_RESP_ERR_RAW      (AX_DMAPER_BASE + 0xECU)
#define AX_DMAPER_INT_RESP_ERR_STA      (AX_DMAPER_BASE + 0xF0U)
#define AX_DMAPER_INT_MASK(x)           (AX_DMAPER_BASE + 0xF4U + (unsigned)(x) * 0x10U)
#define AX_DMAPER_INT_CLR(x)            (AX_DMAPER_BASE + 0xF8U + (unsigned)(x) * 0x10U)
#define AX_DMAPER_INT_RAW(x)            (AX_DMAPER_BASE + 0xFCU + (unsigned)(x) * 0x10U)
#define AX_DMAPER_INT_STA(x)            (AX_DMAPER_BASE + 0x100U + (unsigned)(x) * 0x10U)
#define AX_DMAPER_SRC_ADDR_H(x)         (AX_DMAPER_BASE + 0x1F4U + (unsigned)(x) * 0x10U)
#define AX_DMAPER_SRC_ADDR_L(x)         (AX_DMAPER_BASE + 0x1F8U + (unsigned)(x) * 0x10U)
#define AX_DMAPER_DST_ADDR_H(x)         (AX_DMAPER_BASE + 0x1FCU + (unsigned)(x) * 0x10U)
#define AX_DMAPER_DST_ADDR_L(x)         (AX_DMAPER_BASE + 0x200U + (unsigned)(x) * 0x10U)

/* for flash_sys dma_per*/
#define AX_DMAPER_FLASH_REQ_BASE        (0x18008000U)
#define AX_DMAPER_FLASH_REQ_SEL_SET(x)  (AX_DMAPER_FLASH_REQ_BASE + 0x14U + (unsigned)(x) * 0xCU)
#define AX_DMAPER_FLASH_REQ_SEL_CLR(x)  (AX_DMAPER_FLASH_REQ_BASE + 0x18U + (unsigned)(x) * 0xCU)

#define AX_DMAPER_FLASH_GLB_BASE        (0xC000000U)
#define AX_DMAPER_FLASH_BOOT_SET        (AX_DMAPER_FLASH_GLB_BASE + 0x34CU)
#define AX_DMAPER_FLASH_BOOT_CLR        (AX_DMAPER_FLASH_GLB_BASE + 0x54CU)
#define AX_DMAPER_FLASH_BOOT_SHIFT      (2)

#define AX_DMAPER_FLASH_CLK_RST_BASE    (0xC001000U)
#define AX_DMAPER_FLASH_CLK_EB_SET      (AX_DMAPER_FLASH_CLK_RST_BASE + 0x440U)
#define AX_DMAPER_FLASH_CLK_EB_CLR      (AX_DMAPER_FLASH_CLK_RST_BASE + 0x840U)
#define AX_DMAPER_FLASH_RST_SET         (AX_DMAPER_FLASH_CLK_RST_BASE + 0x520U)
#define AX_DMAPER_FLASH_RST_CLR         (AX_DMAPER_FLASH_CLK_RST_BASE + 0x920U)
#define AX_DMAPER_FLASH_ACLK_SHIFT      (2)
#define AX_DMAPER_FLASH_PCLK_SHIFT      (1)
#define AX_DMAPER_FLASH_PRST_SHIFT      (2)
#define AX_DMAPER_FLASH_ARST_SHIFT      (3)

/* for periph_sys dma_per*/
#define AX_DMAPER_PERIPH_REQ_BASE       (0xE000000U)
#define AX_DMAPER_PERIPH_REQ_SEL_SET(x) (AX_DMAPER_PERIPH_REQ_BASE + 0x258U + (unsigned)(x) * 0x4U)
#define AX_DMAPER_PERIPH_REQ_SEL_CLR(x) (AX_DMAPER_PERIPH_REQ_BASE + 0x458U + (unsigned)(x) * 0x4U)

#define AX_DMAPER_PERIPH_CLK_RST_BASE   (0xE001000U)
#define AX_DMAPER_PERIPH_CLK_EB_SET     (AX_DMAPER_PERIPH_CLK_RST_BASE + 0x444U)
#define AX_DMAPER_PERIPH_CLK_EB_CLR     (AX_DMAPER_PERIPH_CLK_RST_BASE + 0x844U)
#define AX_DMAPER_PERIPH_RST_SET        (AX_DMAPER_PERIPH_CLK_RST_BASE + 0x524U)
#define AX_DMAPER_PERIPH_RST_CLR        (AX_DMAPER_PERIPH_CLK_RST_BASE + 0x924U)
#define AX_DMAPER_PERIPH_ACLK_SHIFT     (2)
#define AX_DMAPER_PERIPH_PCLK_SHIFT     (1)
#define AX_DMAPER_PERIPH_PRST_SHIFT     (4)
#define AX_DMAPER_PERIPH_ARST_SHIFT     (5)

/* for safety_sys dma_per*/
#define AX_DMAPER_SAFETY_REQ_BASE       (0x601000U)
#define AX_DMAPER_SAFETY_REQ_SEL_SET(x) (AX_DMAPER_SAFETY_REQ_BASE + 0x174U + (unsigned)(x) * 0xCU)
#define AX_DMAPER_SAFETY_REQ_SEL_CLR(x) (AX_DMAPER_SAFETY_REQ_BASE + 0x178U + (unsigned)(x) * 0xCU)
#define AX_DMAPER_SAFETY_BOOT_SET       (AX_DMAPER_SAFETY_REQ_BASE + 0x10U)
#define AX_DMAPER_SAFETY_BOOT_CLR       (AX_DMAPER_SAFETY_REQ_BASE + 0x14U)
#define AX_DMAPER_SAFETY_BOOT_SHIFT     (0)

#define AX_DMAPER_SAFETY_CLK_RST_BASE   (0x600000U)
#define AX_DMAPER_SAFETY_CLK_EB_SET     (AX_DMAPER_SAFETY_CLK_RST_BASE + 0x444U)
#define AX_DMAPER_SAFETY_CLK_EB_CLR     (AX_DMAPER_SAFETY_CLK_RST_BASE + 0x844U)
#define AX_DMAPER_SAFETY_RST_SET        (AX_DMAPER_SAFETY_CLK_RST_BASE + 0x524U)
#define AX_DMAPER_SAFETY_RST_CLR        (AX_DMAPER_SAFETY_CLK_RST_BASE + 0x924U)
#define AX_DMAPER_SAFETY_ACLK_SHIFT     (1)
#define AX_DMAPER_SAFETY_PCLK_SHIFT     (0)
#define AX_DMAPER_SAFETY_PRST_SHIFT     (10)
#define AX_DMAPER_SAFETY_ARST_SHIFT     (11)

#define MAX_BLK_SIZE                    (0x3FFFF0U)
#define LLI_SIZE                        (0x40U)
#define MAX_DMAPER_CHN                  (8U)

// PRQA S 0499, 0635, 0644 ++
enum {
	CHN_SUSPEND      = GENMASK(15, 0),
	AXI_LLI_RD_BUSY  = BIT(16),
	AXI_SRC_RD_BUSY  = BIT(17),
	AXI_WR_BUSY      = BIT(18),
	STA_SUSPEND      = BIT(19),
};
enum {
	INT_RESP_ERR      = BIT(16),
	RESP_ALL_ERR      = GENMASK(2, 0),
	DST_WR_RESP_ERR   = BIT(2),
	SRC_RD_RESP_ERR   = BIT(1),
	LLI_RD_RESP_ERR   = BIT(0),
	GLB_CHN_INT       = GENMASK(15, 0),
	CHN_BLOCK_DONE    = BIT(1),
	CHN_TRANSF_DONE   = BIT(0),
};

typedef struct {
	u64 vld:1;
	u64 last:1;
	u64 ioc:1;
	u64 endian:2;
	u64 src_per:1;
	u64 awlen:2;
	u64 arlen:2;
	u64 awport:3;
	u64 arport:3;
	u64 awcache:4;
	u64 arcache:4;
	u64 dst_tr_wridth:3;
	u64 src_tr_wridth:3;
	u64 dinc:1;
	u64 sinc:1;
	u64 dst_osd:4;
	u64 src_osd:4;
	u64 hs_sel_dst:1;
	u64 hs_sel_src:1;
	u64 dst_msize:10;
	u64 src_msize:10;
	u64 :2;
} ax_dma_per_lli_ctrl_t;

typedef struct {
	u64 llp:37;
	u64 block_ts:22;
	u64 :5;
} ax_dma_per_lli_data_t;
// PRQA S 0499, 0635, 0644 --

typedef struct {
	u64 sar;
	u64 dar;
	ax_dma_per_lli_ctrl_t ctrl;
	ax_dma_per_lli_data_t data;
} ax_dma_per_lli_info_t;

#endif
