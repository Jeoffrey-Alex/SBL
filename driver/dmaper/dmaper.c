/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/
// PRQA MS "printf" ALL EOF
#include "dmaper.h"
#include "printf.h"

static char  lli_base[(int)AX_DMAPER_MAX + 1][LLI_SIZE * 4U] = {0};
static char* lli_base_ptr[(int)AX_DMAPER_MAX + 1][MAX_DMAPER_CHN] = {0};

static void ax_writel(ax_dma_per_id_t dma_id, u32 val, u32 addr)
{
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			addr += (u32)DMAPER_FLASH_BASE;
			writel(val, addr);
			break;
		case AX_DMAPER_PERIPH:
			addr += (u32)DMAPER_PERIPH_BASE;
			writel(val, addr);
			break;
		case AX_DMAPER_SAFETY:
			addr += (u32)DMAPER_SAFETY_BASE;
			writel(val, addr);
			break;
		default:
			printf("ax_writel error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static u32 ax_readl(ax_dma_per_id_t dma_id, u32 addr)
{
	u32 val = 0;
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			addr += (u32)DMAPER_FLASH_BASE;
			val = readl(addr);
			break;
		case AX_DMAPER_PERIPH:
			addr += (u32)DMAPER_PERIPH_BASE;
			val = readl(addr);
			break;
		case AX_DMAPER_SAFETY:
			addr += (u32)DMAPER_SAFETY_BASE;
			val = readl(addr);
			break;
		default:
			printf("ax_readl error, invalid dma_id %d\r\n", dma_id);
			break;
	}

	return val;
}

static void ax_dma_per_set_mask(ax_dma_per_id_t dma_id, u32 addr, u32 val, u32 shift, u32 mask)
{
	u32 tmp;
	tmp = ~(mask << shift) & ax_readl(dma_id, addr);
	ax_writel(dma_id, (val << shift) | tmp, addr);
}

static void ax_dma_per_boot_mode_en(ax_dma_per_id_t dma_id, int en)
{
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			if (en != 0) {
				writel(BIT_UL(AX_DMAPER_FLASH_BOOT_SHIFT), AX_DMAPER_FLASH_BOOT_SET);
			} else {
				writel(BIT_UL(AX_DMAPER_FLASH_BOOT_SHIFT), AX_DMAPER_FLASH_BOOT_CLR);
			}
			break;
		case AX_DMAPER_PERIPH:
			printf("ax_dma_per_boot_mode_en error, AX_DMAPER_PERIPH not support boot mode\r\n" );
			break;
		case AX_DMAPER_SAFETY:
			if (en != 0) {
				writel(BIT_UL(AX_DMAPER_SAFETY_BOOT_SHIFT), AX_DMAPER_SAFETY_BOOT_SET);
			} else {
				writel(BIT_UL(AX_DMAPER_SAFETY_BOOT_SHIFT), AX_DMAPER_SAFETY_BOOT_CLR);
			}
			break;
		default:
			printf("ax_dma_per_boot_mode_en error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static void ax_dma_per_reset(ax_dma_per_id_t dma_id)
{
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			writel(BIT_UL(AX_DMAPER_FLASH_PRST_SHIFT) | BIT_UL(AX_DMAPER_FLASH_ARST_SHIFT), AX_DMAPER_FLASH_RST_SET);
			writel(BIT_UL(AX_DMAPER_FLASH_PRST_SHIFT) | BIT_UL(AX_DMAPER_FLASH_ARST_SHIFT), AX_DMAPER_FLASH_RST_CLR);
			break;
		case AX_DMAPER_PERIPH:
			writel(BIT_UL(AX_DMAPER_PERIPH_PRST_SHIFT) | BIT_UL(AX_DMAPER_PERIPH_ARST_SHIFT), AX_DMAPER_PERIPH_RST_SET);
			writel(BIT_UL(AX_DMAPER_PERIPH_PRST_SHIFT) | BIT_UL(AX_DMAPER_PERIPH_ARST_SHIFT), AX_DMAPER_PERIPH_RST_CLR);
			break;
		case AX_DMAPER_SAFETY:
			writel(BIT_UL(AX_DMAPER_SAFETY_PRST_SHIFT) | BIT_UL(AX_DMAPER_SAFETY_ARST_SHIFT), AX_DMAPER_SAFETY_RST_SET);
			writel(BIT_UL(AX_DMAPER_SAFETY_PRST_SHIFT) | BIT_UL(AX_DMAPER_SAFETY_ARST_SHIFT), AX_DMAPER_SAFETY_RST_CLR);
			break;
		default:
			printf("ax_dma_per_reset error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static void ax_dma_per_clk_en(ax_dma_per_id_t dma_id, int en)
{
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			if (en != 0) {
				writel(BIT_UL(AX_DMAPER_FLASH_PCLK_SHIFT) | BIT_UL(AX_DMAPER_FLASH_ACLK_SHIFT), AX_DMAPER_FLASH_CLK_EB_SET);
			} else {
				writel(BIT_UL(AX_DMAPER_FLASH_PCLK_SHIFT) | BIT_UL(AX_DMAPER_FLASH_ACLK_SHIFT), AX_DMAPER_FLASH_CLK_EB_CLR);
			}
			break;
		case AX_DMAPER_PERIPH:
			if (en != 0) {
				writel(BIT_UL(AX_DMAPER_PERIPH_PCLK_SHIFT) | BIT_UL(AX_DMAPER_PERIPH_ACLK_SHIFT), AX_DMAPER_PERIPH_CLK_EB_SET);
			} else {
				writel(BIT_UL(AX_DMAPER_PERIPH_PCLK_SHIFT) | BIT_UL(AX_DMAPER_PERIPH_ACLK_SHIFT), AX_DMAPER_PERIPH_CLK_EB_CLR);
			}
			break;
		case AX_DMAPER_SAFETY:
			if (en != 0) {
				writel(BIT_UL(AX_DMAPER_SAFETY_PCLK_SHIFT) | BIT_UL(AX_DMAPER_SAFETY_ACLK_SHIFT), AX_DMAPER_SAFETY_CLK_EB_SET);
			} else {
				writel(BIT_UL(AX_DMAPER_SAFETY_PCLK_SHIFT) | BIT_UL(AX_DMAPER_SAFETY_ACLK_SHIFT), AX_DMAPER_SAFETY_CLK_EB_CLR);
			}
			break;
		default:
			printf("ax_dma_per_clk_en error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static void ax_dma_per_chn_en(ax_dma_per_id_t dma_id, u32 ch, int en)
{
	u32 val;
	if (en != 0) {
		ax_writel(dma_id, BIT_UL((u32)ch), AX_DMAPER_CHN_EN);
	} else {
		val = ax_readl(dma_id, AX_DMAPER_CHN_EN);
		ax_writel(dma_id, ~(BIT_UL((u32)ch)) & val, AX_DMAPER_CHN_EN);
	}
}

static void ax_dma_per_lli_prefetch(ax_dma_per_id_t dma_id, int en)
{
	ax_dma_per_set_mask(dma_id, AX_DMAPER_CTRL, (en == 0) ? 0U : 1U, LLI_RD_PREFETCH_SHIFT,
			    LLI_RD_PREFETCH_MASK);
}

static void ax_dma_per_set_req_id(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch, u32 req_num)
{
	//printf( "dma%d ch %d, set req_num %d\r\n", dma_id, ch, req_num);
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			writel(0x7FU, AX_DMAPER_FLASH_REQ_SEL_CLR((u32)ch));
			writel(req_num, AX_DMAPER_FLASH_REQ_SEL_SET((u32)ch));
			break;
		case AX_DMAPER_PERIPH:
			writel(0x7FUL << ((u32)ch % 4U) * 7U, AX_DMAPER_PERIPH_REQ_SEL_CLR((u32)ch / 4U));
			writel(req_num << ((u32)ch % 4U) * 7U, AX_DMAPER_PERIPH_REQ_SEL_SET((u32)ch / 4U));
			break;
		case AX_DMAPER_SAFETY:
			writel(0x7FUL << ((u32)ch % 4U) * 7U, AX_DMAPER_SAFETY_REQ_SEL_CLR((u32)ch / 4U));
			writel(req_num << ((u32)ch % 4U) * 7U, AX_DMAPER_SAFETY_REQ_SEL_SET((u32)ch / 4U));
			break;
		default:
			printf("dma_per set req id error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static void ax_dma_per_clr_req_id(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch)
{
	//printf( "dma%d ch %d, clear\r\n", dma_id, ch);
	switch(dma_id) {
		case AX_DMAPER_FLASH:
			writel(0x7FU, AX_DMAPER_FLASH_REQ_SEL_SET((u32)ch));
			break;
		case AX_DMAPER_PERIPH:
			writel(0x7FUL << ((u32)ch % 4U) * 7U, AX_DMAPER_PERIPH_REQ_SEL_SET((u32)ch / 4U));
			break;
		case AX_DMAPER_SAFETY:
			writel(0x7FUL << ((u32)ch % 4U) * 7U, AX_DMAPER_SAFETY_REQ_SEL_SET((u32)ch / 4U));
			break;
		default:
			printf("dma_per clear req id error, invalid dma_id %d\r\n", dma_id);
			break;
	}
}

static inline u32 __ffs(u32 x)
{
	u32 r = 0;

	if (0U == x)
		return 0;
	if (0U == (x & 0xffffU)) {
		x >>= 16;
		r += 16U;
	}
	if (0U == (x & 0xffU)) {
		x >>= 8;
		r += 8U;
	}
	if (0U == (x & 0xfU)) {
		x >>= 4;
		r += 4U;
	}
	if (0U == (x & 3U)) {
		x >>= 2;
		r += 2U;
	}
	if (0U == (x & 1U)) {
		r += 1U;
	}
	return r;
}

static int ax_dma_per_set_lli(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch, u64 src_addr, u64 dst_addr, u32 xfer_len,
			       ax_dma_per_tr_width_t src_width, ax_dma_per_tr_width_t dst_width, u32 burst_len,
			       ax_dma_per_endian_t endian, ax_dma_per_dir_t direction)
{
	u32 burst_size_byte, tr_width, blk_ts, single_xfer_len, lli_cnt, lli_idx = 0;
	ax_dma_per_lli_info_t *first_lli = NULL, *cur_lli = NULL, *prev_lli = NULL;
	//char *lli_base = NULL;
	if(xfer_len == 0U){
		printf("ax_dma_per_set_lli error: xfer_len is zero\r\n");
		return -E_NOT_OK;
	}

	if (direction == AX_DMAPER_DEV_TO_MEM) {
		tr_width = (u32)src_width;
		//invalidate_dcache_range(ALIGN_DOWN(dst_addr, 64), ALIGN((dst_addr + xfer_len), 64));
		//cache_inval((void *)dst_addr, xfer_len);
	} else {
		tr_width = (u32)dst_width;
		//flush_dcache_range(ALIGN_DOWN(src_addr, 64), ALIGN(src_addr + xfer_len, 64));
		//cache_clean((void *)src_addr, xfer_len);
	}

	lli_cnt = ((xfer_len >> tr_width) + MAX_BLK_SIZE - 1U) / MAX_BLK_SIZE;
	/* lli base addr must be 64 bytes aligned */
	//lli_base = (char *)malloc_cache_aligned(LLI_SIZE * lli_cnt); //CONFIG_SYS_CACHELINE_SIZE = 64
	if(lli_cnt > sizeof(lli_base[dma_id])/LLI_SIZE) {
		printf("ax_dma_per_set_lli error\r\n");
		return -E_NOT_OK;
	}
	lli_base_ptr[dma_id][ch] = lli_base[dma_id];

	while(xfer_len != 0U) {
		single_xfer_len = xfer_len;
		blk_ts = single_xfer_len >> tr_width;
		if (blk_ts > MAX_BLK_SIZE) {
			blk_ts = MAX_BLK_SIZE;
			single_xfer_len = MAX_BLK_SIZE << tr_width;
		}

		cur_lli = (ax_dma_per_lli_info_t*)((unsigned long)lli_base[dma_id] + lli_idx * LLI_SIZE);
		cur_lli->ctrl.ioc = 0;
		cur_lli->ctrl.endian = (unsigned char)endian;
		cur_lli->ctrl.dst_osd = 0xf;
		cur_lli->ctrl.src_osd = 0xf;
		cur_lli->sar = src_addr;
		cur_lli->dar = dst_addr;
		cur_lli->ctrl.last = 0;
		cur_lli->ctrl.dst_tr_wridth = tr_width;
		cur_lli->ctrl.src_tr_wridth = tr_width;

		if (direction == AX_DMAPER_DEV_TO_MEM) {
			dst_addr += single_xfer_len;
			cur_lli->ctrl.src_per = 1;
			cur_lli->ctrl.sinc = 0;
			cur_lli->ctrl.dinc = 1;
			cur_lli->ctrl.arlen = (unsigned char)AX_DMAPER_TR_WIDTH_16BITS;
			cur_lli->ctrl.awlen = (unsigned char)AX_DMAPER_TR_WIDTH_32BITS;
			burst_size_byte = burst_len << cur_lli->ctrl.src_tr_wridth;
			cur_lli->ctrl.dst_tr_wridth = __ffs(single_xfer_len | 0x8U | burst_size_byte);
			cur_lli->ctrl.src_msize = burst_len;
			cur_lli->ctrl.dst_msize = burst_size_byte >> cur_lli->ctrl.dst_tr_wridth;
		} else {
			src_addr += single_xfer_len;
			cur_lli->ctrl.src_per = 0;
			cur_lli->ctrl.sinc = 1;
			cur_lli->ctrl.dinc = 0;
			cur_lli->ctrl.arlen = (unsigned char)AX_DMAPER_TR_WIDTH_32BITS;
			cur_lli->ctrl.awlen = (unsigned char)AX_DMAPER_TR_WIDTH_16BITS;
			burst_size_byte = burst_len << cur_lli->ctrl.dst_tr_wridth;
			cur_lli->ctrl.src_tr_wridth = __ffs(single_xfer_len | 0x8U | burst_size_byte);
			cur_lli->ctrl.dst_msize = burst_len;
			cur_lli->ctrl.src_msize = burst_size_byte >> cur_lli->ctrl.src_tr_wridth;
			blk_ts = single_xfer_len >> cur_lli->ctrl.src_tr_wridth;
		}
		cur_lli->data.block_ts = blk_ts;
		if (first_lli == NULL) {
			first_lli = cur_lli;
		} else {
			prev_lli->data.llp = (u64)(long)cur_lli;
		}
		prev_lli = cur_lli;
		lli_idx++;
		xfer_len -= single_xfer_len;
	}
	cur_lli->ctrl.last = 1;
	cur_lli->data.llp = 0;

	/* handle memory cache */
	//flush_dcache_range((u64)(long)lli_base,  ALIGN((u64)(long)lli_base + sizeof(ax_dma_per_lli_info_t) * lli_cnt, 64));
	//cache_clean((void *)lli_base[dma_id], sizeof(lli_base[dma_id]));

	ax_writel(dma_id, (u32)(((u64)(long)first_lli) >> 32), AX_DMAPER_CHN_LLI_H(ch));
	ax_writel(dma_id, (u32)(((u64)(long)first_lli)), AX_DMAPER_CHN_LLI_L(ch));

	return E_OK;
}

void ax_dma_per_hw_init(ax_dma_per_id_t dma_id)
{
	u32 i;

	ax_dma_per_clk_en(dma_id, 1);
	ax_dma_per_reset(dma_id);
	//disabled lli prefetch
	ax_dma_per_lli_prefetch(dma_id, 0);
	for (i = 0U; i < MAX_DMAPER_CHN; i++)
		ax_dma_per_clr_req_id(dma_id, (ax_dma_per_chn_id_t)i);
	ax_dma_per_set_mask(dma_id, AX_DMAPER_CTRL, 0, LLI_BLOCK_SMALLER_MSIZE_SHIFT,
			LLI_BLOCK_SMALLER_MSIZE_MASK);
	ax_dma_per_boot_mode_en(dma_id, 0);
}

int ax_dma_per_xfer_start(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch, u64 src_addr, u64 dst_addr, u32 xfer_len,
		       ax_dma_per_tr_width_t src_width, ax_dma_per_tr_width_t dst_width, u32 burst_len, ax_dma_per_endian_t endian,
		       ax_dma_per_dir_t direction, u32 per_req_num)
{
	if (dma_id > AX_DMAPER_MAX || dma_id < AX_DMAPER_MIN)
		return -E_NOT_OK;
	if ((u32)ch > MAX_DMAPER_CHN - 1U)
		return -E_NOT_OK;

	ax_dma_per_set_req_id(dma_id, ch, per_req_num);
	if(ax_dma_per_set_lli(dma_id, ch, src_addr, dst_addr, xfer_len, src_width,
			   dst_width, burst_len, endian, direction) != 0) {
		printf("ax_dma_per_xfer_start error\r\n");
		ax_dma_per_clr_req_id(dma_id, ch);
		return -E_NOT_OK;
	}
	ax_dma_per_chn_en(dma_id, (u32)ch, 1);

	ax_writel(dma_id, BIT_UL((u32)ch) | (u32)INT_RESP_ERR, AX_DMAPER_INT_GLB_MASK);
	ax_writel(dma_id, RESP_ALL_ERR, AX_DMAPER_INT_RESP_ERR_MASK);
	ax_writel(dma_id, CHN_TRANSF_DONE, AX_DMAPER_INT_MASK((u32)ch));

	ax_writel(dma_id, BIT_UL((u32)ch), AX_DMAPER_START);

	return E_OK;
}

int ax_dma_per_wait_xfer_done(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch)
{
	/* wait until DMA transfer done */
	while (ax_readl(dma_id, AX_DMAPER_INT_STA((u32)ch)) == 0U) ;

	/* clear int */
	ax_writel(dma_id, CHN_TRANSF_DONE, AX_DMAPER_INT_CLR((u32)ch));

	ax_dma_per_clr_req_id(dma_id, ch);

	ax_dma_per_chn_en(dma_id, (u32)ch, 0);
	//free(lli_base_ptr[ch]);
	//lli_base_ptr[ch] = 0;

	return E_OK;
}

void ax_dma_per_suspend(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch)
{
	ax_dma_per_set_mask(dma_id, AX_DMAPER_CTRL, 1, (u32)ch, 1);
}

void ax_dma_per_resume(ax_dma_per_id_t dma_id, ax_dma_per_chn_id_t ch)
{
	while ((ax_readl(dma_id, AX_DMAPER_STA) & BIT_UL((u32)ch)) == 0U) ;
	ax_dma_per_set_mask(dma_id, AX_DMAPER_CTRL, 0, (u32)ch, 1);
}

