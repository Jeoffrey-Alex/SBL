/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/
#ifndef _ROLLBACK_H_
#define _ROLLBACK_H_

#define ROLLBACK_MAC_SIZE                  32
#define ROLLBACK_BUF_MAX_SIZE              1024
#define ROLLBACK_BOND_EN                   (1 << 10)

int is_rollback_upgrade_version_enable(void);
int rollback_upgrade_version_get(uint8_t *buf, uint32_t len, const char *name, uint32_t *version);
int rollback_base_version_get(const char *name, uint32_t *version);

#endif
