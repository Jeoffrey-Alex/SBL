/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "fdl_channel.h"
#include "cmn.h"
#include "usb.h"


static int usb_dl_open(FDL_ChannelHandler_T *channel)
{
	return axera_usb_init();
}

static int usb_dl_read(FDL_ChannelHandler_T *channel, u8 *buf, u32 len, u32 timeout_ms)
{
	return usb_recv(buf, len, timeout_ms);
}

static int usb_dl_write(FDL_ChannelHandler_T *channel, const u8 *buf, u32 len, u32 timeout_ms)
{
	return usb_send(buf, len, timeout_ms);
}


struct FDL_ChannelHandler gUSBChannel = {
	.channel = DL_CHAN_USB,
	.open = usb_dl_open,
	.read = usb_dl_read,
	.write = usb_dl_write,
};
