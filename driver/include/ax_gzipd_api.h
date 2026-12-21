/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef _AX_GZIPD_API_H_
#define _AX_GZIPD_API_H_

typedef struct {
	u8 type[2];
	u16 blk_num;
	u32 osize;
	u32 isize;
	u32 icrc32;
} gzipd_header_info_t;

int ax_gzip_decode(const char *pZIPSrcData, char *pZIPDstData);

#endif
