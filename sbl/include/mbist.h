/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#ifndef __MBIST_H_
#define __MBIST_H_

#include "cmn.h"

#if defined(SAFETY_DEBUG)
#define SW_MBIST_FAIL_BUFFER     (SYS_OCM_BASE + 0x40000 + 1024)
#else
#define SW_MBIST_FAIL_BUFFER     (SYS_OCM_BASE + 0x20000 + 1024)
#endif

#define FAIL_LIMIT                  (2048)
#define TST_ADDR                    (0x18012000)

#define IST_OP_WRITE_NO_COMPARE     (0U)
#define IST_OP_WRITE_BIN_COMPARE    (1U)
#define IST_OP_WRITE_X_COMPARE      (2U)
#define IST_OP_WAIT                 (3U)

#define MBIST_REG_W32(a, v) writel(v, a)


int mbist_sw(void);

#endif