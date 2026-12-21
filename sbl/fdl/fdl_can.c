/**********************************************************************************
 *
 * Copyright (c) 2019-2024 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "chip_reg.h"
#include "fdl_channel.h"
#include "cmn.h"
#include "timer.h"
#include "can.h"
#include "printf.h"
#include "trace.h"

#define FDL_CAN_ID 0x57a

struct udevice gCanInfo;
static uint8_t gInitFlag = 0;

static int can_dl_open(FDL_ChannelHandler_T *channel)
{
	if (gInitFlag == 0) {
		gInitFlag = 1;
		dm_can_uclassregister(&gCanInfo);
		gCanInfo.plat->base = CAN_BASE;
	}

	if (gInitFlag == 1) {
		dm_can_init(&gCanInfo);
	}

	return 0;
}

static int can_dl_read(FDL_ChannelHandler_T *channel, u8 *buf, u32 len, u32 timeout_ms)
{
	u32 ret = 0;
	u32 start = 0;
	u32 rx_len = 0;
	struct can_frame_info frame;

	if (timeout_ms == 0) {
		timeout_ms = 20;
	}

	frame.buf = buf;
	start = getCurrTime(MSEC);
	while(getCurrTime(MSEC) - start <= timeout_ms){
		if (len - rx_len > 64) {
			ret = dm_can_recv(&gCanInfo, &frame, 64);
		} else {
			ret = dm_can_recv(&gCanInfo, &frame, len - rx_len);
		}
		if (ret > 0) {
			rx_len += ret;
			if (rx_len >= len) {
				break;
			}
			frame.buf = buf + rx_len;
		}
	}

	if(getCurrTime(MSEC) - start > timeout_ms){
		trace(CAN, CAN_DBG_RECV_TIMEOUT);
		err("recv timeout, exit can download!\r\n");
		return -1;
	}
	return rx_len;
}

static int can_dl_write(FDL_ChannelHandler_T *channel, const u8 *buf, u32 len, u32 timeout_ms)
{
	struct can_frame_info frame;
	frame.mode = E_CAN_MODE_CANFD;
	frame.type = E_CAN_FRAME_TYPE_DATA;
	frame.format = E_CAN_FRAME_FORMAT_STANDARD;
	frame.id = FDL_CAN_ID;
	frame.len = E_CAN_FRAME_LENGTH_64;
	frame.buf = (u8 *)buf;

	if (0 == dm_can_xfer(&gCanInfo, &frame)) {
		return len;
	}
	printf("%s failed\n", __func__);
	return -1;
}

int can_dl_send_ready(FDL_ChannelHandler_T *channel)
{
	u8 buf[64]; /* CANFD 64bytes buf */

	buf[0] = DEVICE_RDY;
	return can_dl_write(channel, buf, 8, 10);
}

struct FDL_ChannelHandler gCanChannel = {
	.channel = DL_CHAN_CAN,
	.open = can_dl_open,
	.read = can_dl_read,
	.write = can_dl_write,
	.priv = 0,
};

#if 0
void can_dl_test(void)
{
	u8 i;
	int val;
	u8 buf[64];

	for (i = 0;i < 64; i++) {
		buf[i] = 10 + i;
	}
	can_dl_open(&gCanChannel);
	can_dl_write(&gCanChannel, buf, 8, 10);
	printf("can fdl test recv start\n");
CAN_DL_RECV:
	val = can_dl_read(&gCanChannel, buf, 64, 0);
	if (val > 0) {
		printf("can fdl test recv:\n");
		for (i = 0;i < val; i++) {
			printf("%x ", buf[i]);
			if (i % 8 == 7) {
				printf("\n");
			}
		}
	}
	goto CAN_DL_RECV;
}
#endif
