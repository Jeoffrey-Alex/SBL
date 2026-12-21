/**********************************************************************************
 *
 * Copyright (c) 2019-2024 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/


#ifndef __FDL_CHANNEL_H
#define __FDL_CHANNEL_H

#include "cmn.h"
#include "board.h"

#define DEVICE_RDY          0x56
#define HOST_RDY            0x3C

struct uart_info{
	u32 reg_base;
	u32 baudrate;
};

typedef struct FDL_ChannelHandler {
	dl_channel_t channel;
	int (*open) (struct FDL_ChannelHandler *channel);
	char (*getchar) (struct FDL_ChannelHandler *channel, u32 timeout_ms);
	int (*putchar) (struct FDL_ChannelHandler *channel, const u8 ch, u32 timeout_ms);
	int (*read) (struct FDL_ChannelHandler *channel, u8 *buf, u32 len, u32 timeout_ms);
	int (*write) (struct FDL_ChannelHandler *channel, const u8 *buf, u32 len, u32 timeout_ms);
	int (*set_baudrate) (struct FDL_ChannelHandler *channel, u32 baud_rate);
	void *priv;
} FDL_ChannelHandler_T;

void uart_download_init();
int fdl_channel_init(dl_channel_t chan, u32 timeout_ms);
#endif
