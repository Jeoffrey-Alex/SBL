/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "ax_gzipd_adapter.h"
#include "ax_gzipd_reg.h"
#include "ax_gzipd_api.h"
#ifdef AX_GZIPD_CRC_ENABLE
#include "crc32_mpeg2.h"
#endif

#define MAX_TILE_SIZE    (512 * 1024 * 1024)

#define CMDQ_DEPTH           (16)
#define GZIP_COMPLETE_INTR   (0x1 << 0)
#define ALMOST_EMPTY_INTR    (0x1 << 1)

typedef enum {
	gzipd_error = -1,
	gzipd_ok = 0,
} gzipd_ret_e;

static void *gzipdRegBaseVirAddr = NULL;
static u32 gzipdTriggerFlag = FALSE;
static u64 gzipdTileSize = 0;

#ifdef AX_GZIPD_CRC_ENABLE
static u8  *gzipdInputDataAddr = NULL;
static u32  gzipdInputDataSize = 0;
static u32  gzipdInDataGoldenCRC = 0;
#endif

static u32 gzip_reg_read(u32 addr_offset)
{
	return __raw_readl(gzipdRegBaseVirAddr + addr_offset);
}

static void gzip_reg_write(u32 addr_offset, u32 val)
{
	__raw_writel(val, gzipdRegBaseVirAddr + addr_offset);
}

#ifdef AX_GZIP_DEBUG_LOG_EN
static int gzipd_dev_show_regvalue(void)
{
	int row;
	u32 val0; u32 val1;
	u32 val2; u32 val3;
	AX_GZIP_LOG_ERR(" >>>>>>>>>>>>>>>>>>>>>>>> gzip reg value >>>>>>>>>>>>>>>>>>>>>>>\r\n");
	for (row = 0; row < 3; row++) {
		val0 = gzip_reg_read(row * 0x10 + 0 * 4);
		val1 = gzip_reg_read(row * 0x10 + 1 * 4);
		val2 = gzip_reg_read(row * 0x10 + 2 * 4);
		val3 = gzip_reg_read(row * 0x10 + 3 * 4);
		AX_GZIP_LOG_ERR("    offset-%d0 : [0x%08x, 0x%08x, 0x%08x, 0x%08x]  \r\n", row, val0, val1, val2, val3);
	}
	AX_GZIP_LOG_ERR(" <<<<<<<<<<<<<<<<<<<<<<<< gzip reg value <<<<<<<<<<<<<<<<<<<<<<<<\r\n");
	return gzipd_ok;
}
#endif

#ifdef AX_GZIPD_CRC_ENABLE
static int gzipd_check_crc_is_valid(void)
{
	u32 crc;
	u32 offset;
	offset = sizeof(gzipd_header_info_t);
	crc = do_crc_table(gzipdInputDataAddr + offset, gzipdInputDataSize - offset);
	AX_GZIP_LOG_ERR("Computed CRC[0x%x], Golden CRC[0x%x]\n", crc, gzipdInDataGoldenCRC);
	return crc == gzipdInDataGoldenCRC;
}
#endif

static int wait_intr(u32 intr_mask)
{
	u32 loop = 50000;
	while ((gzip_reg_read(GZIPD_STATUS1_REG) & intr_mask) == 0 && --loop) {
		udelay(1*100);
	}

	if (loop == 0 || (gzip_reg_read(GZIPD_STATUS1_REG) & 0x1C)) {
		AX_GZIP_LOG_ERR("gzipd wait complete interrupt timeout 5s, loop= %d,\n", loop);
#ifdef AX_GZIP_DEBUG_LOG_EN
		gzipd_dev_show_regvalue();
#endif
#ifdef AX_GZIPD_CRC_ENABLE
		if (!gzipd_check_crc_is_valid()) {
			AX_GZIP_LOG_ERR("gzipd input data's CRC error\n");
		}
#endif
		return gzipd_error;
	}

	gzip_reg_write(GZIPD_INTR_CLR_REG, 0x1);
	return gzipd_ok;
}

static int gzipd_dev_init(void)
{
#if 0
	// SW_RST
	__raw_writel(GZIP_SW_ARST_SET | GZIP_SW_PRST_SET, SAFETY_WRAP_SW_RST_1_SET);
	__raw_writel(GZIP_SW_ARST_SET | GZIP_SW_PRST_SET, SAFETY_WRAP_SW_RST_1_CLR);

	// gzip cllk = r5f clk / 2

	// enable clk
	__raw_writel(ACLK_SAFE_GZIP_EB_SET| PCLK_SAFE_GZIP_EB_SET, SAFETY_WRAP_CLK_G_EB_0_SET);

#endif

	gzipdRegBaseVirAddr = (void *)AX_GZIPD_BASE_PADDR;

	return gzipd_ok;
}

static int gzipd_dev_get_header_info(void *pData, gzipd_header_info_t *pInfo)
{
	u8 type[2];
	if (pData == NULL || pInfo == NULL) {
		AX_GZIP_LOG_ERR(" input param is NULL, pData = 0x%p, pInfo = 0x%p", pData, pInfo);
		return gzipd_error;
	}

	memcpy(&type[0], pData, 2);
	if (memcmp(&type[0], "20", 2)) {
		AX_GZIP_LOG_ERR("This data is without gzipd header info [%x, %x]", *(char *)pData, *((char *)pData + 1));
		return gzipd_error;
	}
	memcpy(pInfo, pData, sizeof(gzipd_header_info_t));
	AX_GZIP_LOG_DBG(" ZIP data info .blk_num = %d, .isize = %d, osize = %d, icrc = %d",
					pInfo->blk_num, pInfo->isize, pInfo->osize, pInfo->icrc32);

#ifdef AX_GZIPD_CRC_ENABLE
	gzipdInputDataAddr = (u8 *)pData;
	gzipdInputDataSize = pInfo->isize;
	gzipdInDataGoldenCRC = pInfo->icrc32;
#endif

	return gzipd_ok;
}

static int gzipd_dev_cfg(u64 tileSize, u64 out_addr, u64 isize, u64 osize, u32 blk_num, u32 *cnt, u32 *last_size)
{
	u32 tile_cnt;
	const u64 MinTileSz = 8 * 1024;
	u64 validDataLen;
#ifdef AX_GZIPD_BYPASS_EN
	u32 bypass = 1;
#else
	u32 bypass = 0;
#endif

	if (tileSize % MinTileSz && !(tileSize / MinTileSz)) {
		AX_GZIP_LOG_ERR("tile size MUST more than 8KB and a intergral multiple of it \n");
		return gzipd_error;
	}

	if (out_addr == 0) {
		AX_GZIP_LOG_ERR("output address is NULL");
		return gzipd_error;
	}

	if (isize == 0 || osize == 0 || blk_num == 0) {
		AX_GZIP_LOG_ERR("isize , osize or blk_num is 0");
		return gzipd_error;
	}

	validDataLen = isize - sizeof(gzipd_header_info_t);
	gzipdTileSize = tileSize;
	if (validDataLen % gzipdTileSize < MinTileSz || validDataLen / gzipdTileSize == 0) {
		tile_cnt = validDataLen / gzipdTileSize;
	} else {
		tile_cnt = validDataLen / gzipdTileSize + 1;
	}

#ifdef AX_GZIPD_BYPASS_EN
	gzip_reg_write(GZIPD_WDMA_CFG1_REG, validDataLen-1);
#else
	gzip_reg_write(GZIPD_WDMA_CFG1_REG, osize-1);
#endif
	gzip_reg_write(GZIPD_WDMA_CFG0_REG, (u32)((u64)out_addr >> 3));
	if (tile_cnt == 0) {
		gzip_reg_write(GZIPD_RDMA_CFG0_REG, (0x10 << 11) | (blk_num << 16) | bypass << 31);
	} else {
		gzip_reg_write(GZIPD_RDMA_CFG0_REG, (tile_cnt - 1) | (0x10 << 11) | (blk_num << 16) | bypass << 31);
	}

	*cnt = tile_cnt;
	*last_size = tile_cnt? validDataLen - (tile_cnt - 1) * gzipdTileSize : validDataLen;
	return gzipd_ok;
}

static int gzipd_dev_get_fifo_level(void)
{
	return (gzip_reg_read(GZIPD_STATUS0_REG) >> 16) & 0x1F;
}

static int gzipd_dev_run_once(u64 tile_start_addr,  u32 tile_size)
{
	u32 cur_cmdq_available_num;

	if (tile_start_addr == 0) {
		AX_GZIP_LOG_ERR(" tile addr is NULL");
		return gzipd_error;
	}

	if (tile_size > MAX_TILE_SIZE) {
		AX_GZIP_LOG_ERR(" tile size is too large ");
		return gzipd_error;
	}
	AX_GZIP_LOG_DBG("last tile data range [0x%x%08x, 0x%x%08x]\r\n", (u32)((tile_start_addr>>32)&0xffffffff), (u32)(tile_start_addr&0xffffffff),  (u32)(((tile_start_addr + tile_size)>>32)&0xffffffff), (u32)((tile_start_addr + tile_size)&0xffffffff));

	do {
		cur_cmdq_available_num = CMDQ_DEPTH - gzipd_dev_get_fifo_level();
	} while (cur_cmdq_available_num == 0);

	gzip_reg_write(GZIPD_RDMA_CFG1_REG, (u32)((u64)tile_start_addr >> 3));
	gzip_reg_write(GZIPD_RDMA_CFG2_REG, tile_size - 1);
	if (gzipdTriggerFlag == FALSE) {
		gzipdTriggerFlag = TRUE;
		gzip_reg_write(GZIPD_CTRL_CFG_REG,0x1f01u);
		AX_GZIP_LOG_DBG(" start to run gzipd.......");
	}
	gzipdTriggerFlag = FALSE;
	return gzipd_ok;
}

static int gzipd_dev_wait_complete_finish(void)
{
	return wait_intr(GZIP_COMPLETE_INTR);
}

int ax_gzip_decode(const char *pZIPSrcData, char *pZIPDstData)
{
	int ret;
	gzipd_header_info_t header_info;
	void *img_compressed_addr;
	u32 tile_cnt = -1;
	u32 last_tile_size = 0;
	u32 tile_addr;

	gzipd_dev_init();

	img_compressed_addr = (void *)pZIPSrcData;
	ret = gzipd_dev_get_header_info(img_compressed_addr, &header_info);
	if (ret) {
		AX_GZIP_LOG_ERR("get header info error\n");
		return -1;
	}

#ifdef AX_GZIPD_BYPASS_EN
	header_info.osize = header_info.isize;
#endif

	AX_GZIP_LOG_DBG("header_info.blk_num = %d, isize = %d, osize = %d \n",
			header_info.blk_num, header_info.isize, header_info.osize);

	gzipd_dev_cfg(MAX_TILE_SIZE, remap_virt_to_phy_boot((u32)pZIPDstData),
					header_info.isize, header_info.osize, header_info.blk_num, &tile_cnt, &last_tile_size);

	tile_addr = (u32)img_compressed_addr + sizeof(header_info);

	if (tile_cnt == 0) {
		if (gzipd_dev_run_once(remap_virt_to_phy_boot((u32)tile_addr), last_tile_size)) {
			AX_GZIP_LOG_ERR(" run gzip tile decode error\n");
			return -1;
		}
	} else {
		AX_GZIP_LOG_ERR("please check tile size ");
		return -1;
	}

	if (gzipd_dev_wait_complete_finish() == gzipd_ok) {
		AX_GZIP_LOG_ERR("finish de-compress the whole gzip file success\n");
		ret = 0;
	} else {
		AX_GZIP_LOG_ERR("Fail to de-compress the whole gzip file\n");
		ret = -1;
	}

	return ret;
}
