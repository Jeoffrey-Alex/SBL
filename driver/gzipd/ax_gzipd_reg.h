/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __AX_GZIPD_REG_H_
#define __AX_GZIPD_REG_H_

#include "chip_reg.h"

#define GZIP_HEADER_VALUE       "GZIP"  //(0x475a4950)

#define AX_GZIPD_BASE_PADDR     0x540000
#define GZIPD_HEADER_REG        0x00
#define GZIPD_CTRL_CFG_REG      0x04
#define GZIPD_WDMA_CFG0_REG     0x08
#define GZIPD_WDMA_CFG1_REG     0x0C
#define GZIPD_RDMA_CFG0_REG     0x10
#define GZIPD_RDMA_CFG1_REG     0x14
#define GZIPD_RDMA_CFG2_REG     0x18
#define GZIPD_INTR_CLR_REG      0x1C
#define GZIPD_STATUS0_REG       0x20
#define GZIPD_STATUS1_REG       0x24
#define GZIPD_STATUS2_REG       0x28
#define GZIPD_DUMMY0_REG        0x2C
#define GZIPD_DUMMY1_REG        0x30

#define ACLK_SAFE_GZIP_EB_SET   (1 << 26)
#define PCLK_SAFE_GZIP_EB_SET   (1 << 25)

#define GZIP_SW_ARST_SET        (1 << 4)
#define GZIP_SW_PRST_SET        (1 << 3)

#endif