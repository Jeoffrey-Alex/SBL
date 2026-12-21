// PRQA MS "printf" ALL EOF
#include "axdma.h"
#include "printf.h"
#include "remap.h"

void ax_dma_clk_en(int en)
{
	if (en != 0) {
		writel(DMA_CLK_EB, DMA_CLK_EB_CLR);
		writel(DMA_SW_RESET, DMA_SW_RESET_SET);
		writel(DMA_SW_RESET, DMA_SW_RESET_CLR);
		udelay(1);
		writel(DMA_CLK_EB, DMA_CLK_EB_SET);
	} else {
		writel(DMA_SW_RESET, DMA_SW_RESET_SET);
		writel(DMA_CLK_EB, DMA_CLK_EB_CLR);
	}
}

static int ax_dma_checksum_config(u32 *out, u64 sar, u32 size)
{
	u32 ret = 0;
	int wait_cnt = 0;
	unsigned long long lli_buf[5] = { sar, 0, (u64)size >> 3, 0x101101AAA4436F, 0 };

	*out = 0;
	writel(DMA_CH0, DMA_REG_CH);
	writel(DMA_OFF_TYPE_64B, DMA_REG_CTRL);
	writel((u32)(remap_virt_to_phy_boot((u32)lli_buf)>> 32), DMA_REG_LLI_BASE_H);
	writel((u32)(remap_virt_to_phy_boot((u32)lli_buf)), DMA_REG_LLI_BASE_L);
	writel(DMA_INT_MASK, DMA_REG_INT_MASK);
	writel(DMA_START, DMA_REG_START);
	writel(DMA_TRIG_CH0, DMA_REG_TRIG);
	while (1) {
		ret = readl(DMA_REG_INT_RAW);
		if ((ret & DMA_XFER_ERR) != 0U) {
			return -E_NOT_OK;
		} else if ((ret & DMA_XFER_DONE) != 0U) {
			writel(DMA_INT_CLR, DMA_REG_INT_CLR);
			*out = readl(DMA_REG_CHECKSUME);
			return E_OK;
		}
		udelay(1);
		if (wait_cnt++ > 200*1000) {
			printf("ax_dma_checksum_config timeout\n");
			return -E_NOT_OK;
		}
	}
}

int ax_dma_word_checksum(u32 *out, u64 sar, u32 size)
{
	u32 ret;
	u32 tmp_size;
	u32 cur_size;
	u64 cur_sar = sar;
	size &= ~(0x3U);
	tmp_size = size;

	if ((sar & 0x7ULL) != 0U || (size < MIN_DATA_SIZE)) {
		return -E_NOT_OK;
	}
	ax_dma_clk_en(1);
	*out = 0;
	while (tmp_size > 7U) {
		cur_size = tmp_size > MAX_NODE_SIZE ? MAX_NODE_SIZE : tmp_size & ~(0x7U);
		if (ax_dma_checksum_config(&ret, cur_sar, cur_size) != 0) {
			return -E_NOT_OK;
		}
		(*out) += ret;
		tmp_size -= cur_size;
		cur_sar += cur_size;
	}
	if ((size & 0x7U) != 0U) {
		(*out) += (*((u32 *)(unsigned long)(remap_phy_to_virt_boot(sar) + (u64)(size & ~(0x7U)))));
	}
	return E_OK;
}

static void ax_dma_set_base_lli(ax_dma_lli_reg_t * lli)
{
	writel(2, DMA_REG_CTRL);
	writel((u32)(remap_virt_to_phy_boot((u32)lli)>> 32), DMA_REG_LLI_BASE_H);
	writel((u32)(remap_virt_to_phy_boot((u32)lli)), DMA_REG_LLI_BASE_L);
}

static void ax_dma_enable_irq(u8 hwch, u8 en)
{
	u32 tmp;
	tmp = readl(DMA_REG_INT_GLB_MASK);
	if (en != 0U) {
		tmp |= BIT_UL(hwch);
		writel(tmp, DMA_REG_INT_GLB_MASK);
		writel(0x3F, DMA_REG_INT_MASK_X(hwch));
	} else {
		tmp &= ~(BIT_UL(hwch));
		writel(tmp, DMA_REG_INT_GLB_MASK);
		writel(0x0, DMA_REG_INT_MASK_X(hwch));
	}
}

static void ax_dma_start(u8 hwch, u8 en)
{
	u32 tmp;

	tmp = readl(DMA_REG_INT_GLB_MASK);
	if (en != 0U) {
		tmp |= BIT_UL(hwch);
		writel(tmp, DMA_REG_INT_GLB_MASK);
		writel(0x3F, DMA_REG_INT_MASK_X(hwch));
	} else {
		tmp &= ~(BIT_UL(hwch));
		writel(tmp, DMA_REG_INT_GLB_MASK);
		writel(0x0, DMA_REG_INT_MASK_X(hwch));
	}
	writel(en, DMA_REG_START);
	writel(hwch, DMA_REG_TRIG);
}

static void ax_dma_clear_int_sta(u8 hwch)
{
	writel(0x3F, DMA_REG_INT_CLR_X(hwch));
}

static u32 ax_dma_is_xfer_down(u8 hwch)
{
	return (readl(DMA_REG_INT_RAW_X(hwch)) & 0x01U);
}

static void ax_dma_config_lli(ax_dma_lli_reg_t * lli, ax_dma_lli_reg_t * next_lli, u64 sar,
			  u64 dar, u64 block_ts, u64 tr_width, u64 wb, u64 chksum, u64 type,
			  dim_data_t * dim_buf, u64 endian, u64 ioc)
{
	if (lli == NULL) {
		return;
	}

	lli->data.block_ts = block_ts;
	lli->data.dst_msize = 0;
	lli->data.src_msize = 0;
	lli->data.chn_en = 0;

	lli->ctrl.sinc = 1;
	lli->ctrl.dinc = 1;
	lli->ctrl.src_tr_wridth = tr_width;
	lli->ctrl.dst_tr_wridth = tr_width;
	lli->ctrl.arlen = 2;
	lli->ctrl.awlen = 2;
	lli->ctrl.wb = wb;
	lli->ctrl.checksum = chksum;
	lli->ctrl.type = type;
	lli->ctrl.ioc = ioc;
	lli->ctrl.endian = endian;
	lli->ctrl.wosd = 0x3f;
	lli->ctrl.rosd = 0x3f;
	lli->ctrl.awcache = 0;
	lli->ctrl.arcache = 0;
	lli->ctrl.awport = 0;
	lli->ctrl.arport = 0;
	lli->ctrl.lli_per = 0;
	lli->ctrl.xor_num = 0;

	lli->sar = sar;
	lli->dar = dar;
	if (next_lli == NULL) {
		lli->llp = 0;
		lli->ctrl.last = 1;
	} else {
		lli->llp = (u64)(long)next_lli;
		lli->ctrl.last = 0;
	}
	if (dim_buf != 0) {
		lli->dst_stride1 = dim_buf[0].dst_stride;
		lli->src_stride1 = dim_buf[0].src_stride;
		lli->dst_stride2 = dim_buf[1].dst_stride;
		lli->src_stride2 = dim_buf[1].src_stride;
		lli->dst_stride3 = dim_buf[2].dst_stride;
		lli->src_stride3 = dim_buf[2].dst_stride;
		lli->dst_ntile2 = dim_buf[1].dst_line;
		lli->src_ntile2 = dim_buf[1].src_line;
		lli->dst_ntile1 = dim_buf[0].dst_line;
		lli->src_ntile1 = dim_buf[0].src_line;
		lli->dst_ntile3 = dim_buf[2].dst_line;
		lli->src_ntile3 = dim_buf[2].src_line;
		lli->dst_imgw = dim_buf[0].dst_imgw;
		lli->src_imgw = dim_buf[0].src_imgw;
	}else{
		lli->dst_stride1 = 0;
		lli->src_stride1 = 0;
		lli->dst_stride2 = 0;
		lli->src_stride2 = 0;
		lli->dst_stride3 = 0;
		lli->src_stride3 = 0;
		lli->dst_ntile2 = 0;
		lli->src_ntile2 = 0;
		lli->dst_ntile1 = 0;
		lli->src_ntile1 = 0;
		lli->dst_ntile3 = 0;
		lli->src_ntile3 = 0;
		lli->dst_imgw = 0;
		lli->src_imgw = 0;
	}
	return;
}

static inline u32 ffs(u32 x)
{
	u32 r = 1;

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

static int ax_dma_xfer(u64 dst, u64 src, u32 size, enum dma_type type)
{
	u8 hwch = 0;
	u32 tr_width = 0;
	u32 block_ts = 0;
	u32 block_ts_max = 0;
	u32 block_ts_tmp = 0;
	ax_dma_lli_reg_t lli;

	if (size < 1U)
		return -E_NOT_OK;
	ax_dma_clk_en(1);
	ax_dma_enable_irq(hwch, 1);
	tr_width = (ffs(size | 0x8U) != 0U) ? ffs(size | 0x8U) - 1U : 0U;
	block_ts = size >> tr_width;
	do {
		//lli max size 8M
		if (tr_width > 2U) {
			block_ts_max = DMA_TR_8B_MAXBLOCK;
		} else if (tr_width > 1U) {
			block_ts_max = DMA_TR_4B_MAXBLOCK;
		} else {
			block_ts_max = DMA_TR_1B2B_MAXBLOCK;
		}
		if (block_ts > block_ts_max)
			block_ts_tmp = block_ts_max;
		else
			block_ts_tmp = block_ts;
		ax_dma_set_base_lli(&lli);
		if (type == AX_DMA_1D) {
			ax_dma_config_lli(&lli, 0, src, dst, (u64)block_ts_tmp, (u64)tr_width, 1, 0, (u64)AX_DMA_1D, NULL, 0, 0);
		} else if (type == AX_DMA_MEMORY_INIT) {
			if ((size & 0x7U) != 0U)
				return -E_NOT_OK;
			ax_dma_config_lli(&lli, 0, src, dst, (u64)block_ts_tmp, (u64)tr_width, 1, 0, (u64)AX_DMA_MEMORY_INIT, NULL, 0, 0);
		} else {
			ax_dma_clear_int_sta(hwch);
			ax_dma_enable_irq(hwch, 0);
			return -E_NOT_OK;
		}
		ax_dma_start(hwch, 1);
		while (0U == ax_dma_is_xfer_down(hwch)) ;
		ax_dma_clear_int_sta(hwch);
		block_ts -= block_ts_tmp;
	} while (block_ts != 0U);

	ax_dma_enable_irq(hwch, 0);
	return E_OK;
}

int ax_dma_memcpy(u64 dst, u64 src, u32 size)
{
	return ax_dma_xfer(dst, src, size, AX_DMA_1D);
}

int ax_dma_memset(u64 dst, u64 value, u32 size)
{
	return ax_dma_xfer(dst, value, size, AX_DMA_MEMORY_INIT);
}

