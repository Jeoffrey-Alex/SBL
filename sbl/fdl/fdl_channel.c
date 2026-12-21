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
#include "fdl_frame.h"
#include "uart.h"
#include "timer.h"
#include "board.h"
#include "trace.h"
#include "wdt.h"
#include "printf.h"

FDL_ChannelHandler_T *g_CurrChannel = NULL;
extern struct FDL_ChannelHandler gUSBChannel;
extern struct FDL_ChannelHandler gUartChannel;
extern struct FDL_ChannelHandler gCanChannel;

extern int can_dl_send_ready(FDL_ChannelHandler_T *channel);

static int usb_handshake(u32 timeout_ms)
{
	u8 buf[64] = {0};
	u32 recv_len = 0;
	int ret = 0;

	g_CurrChannel = &gUSBChannel;
	ret = g_CurrChannel->open(g_CurrChannel);
	if(ret) {
		goto HANDSHAKE_USB_FAIL;
	}

	//ack romcode cmd_execute
	ret = frame_send_respone(FDL_RESP_ACK);
	if(ret) {
		goto HANDSHAKE_USB_FAIL;
	}

	recv_len = g_CurrChannel->read(g_CurrChannel, buf, 64, timeout_ms);

	if (recv_len > 0 && buf[0] == HOST_RDY && buf[1] == HOST_RDY && buf[2] == HOST_RDY) {
		printf("usb handshake success\r\n");
		return 0;
	}

HANDSHAKE_USB_FAIL:
	printf("usb_handshake failed %d\n", ret);
	g_CurrChannel = NULL;
	return -1;
}


static int uart_handshake(u32 timeout_ms)
{
	struct uart_info *p_info = (struct uart_info *)gUartChannel.priv;
	int ret = 0;
	int k = 0;
	char buf[3] = {0};

	g_CurrChannel = &gUartChannel;
	ret = g_CurrChannel->open(g_CurrChannel);
	if(ret) {
		goto HANDSHAKE_UART_FAIL;
	}

	//ack romcode cmd_execute
	ret = frame_send_respone(FDL_RESP_ACK);
	if(ret) {
		goto HANDSHAKE_UART_FAIL;
	}

	/* delay timeout_ms to wait for host's 0x3c arriving */
	mdelay(timeout_ms);

	for (k = 0; k < 3; k++) {
		buf[k] = uart_getc(p_info->reg_base, 1);
	}
	if (buf[0] == HOST_RDY && buf[1] == HOST_RDY && buf[2] == HOST_RDY) {
		return 0;
	}

HANDSHAKE_UART_FAIL:
	printf("uart_handshake failed\r\n");
	g_CurrChannel = NULL;
	return -1;
}

static int can_handshake(u32 timeout_ms)
{
	u8 buf[64] = {0};
	u32 recv_len = 0;
	int ret = 0;

	g_CurrChannel = &gCanChannel;
	ret = g_CurrChannel->open(g_CurrChannel);
	if(ret) {
		goto HANDSHAKE_CAN_FAIL;
	}

	//ack romcode cmd_execute
	ret = frame_send_respone(FDL_RESP_ACK);
	if(ret) {
		goto HANDSHAKE_CAN_FAIL;
	}

	recv_len = g_CurrChannel->read(g_CurrChannel, buf, 64, timeout_ms);

	if (recv_len > 0 && buf[0] == HOST_RDY && buf[1] == HOST_RDY && buf[2] == HOST_RDY) {
		printf("can handshake success\r\n");
		return 0;
	}

HANDSHAKE_CAN_FAIL:
	printf("can_handshake failed %d\n", ret);
	g_CurrChannel = NULL;
	return -1;
}


int fdl_channel_init(dl_channel_t chan, u32 timeout_ms)
{
	int ret = 0;
	g_CurrChannel = NULL;

	/* disable wtd during downloading */
	//can_dl_test(); //vision_d

	switch (chan) {
	case DL_CHAN_CAN:
		ret = can_handshake(timeout_ms);
		break;
	case DL_CHAN_USB:
		wait_main_sys_ready();
		ret = usb_handshake(timeout_ms);
		break;
	case DL_CHAN_UART:
		ret = uart_handshake(timeout_ms);
	default:
		;
	}

	if (ret < 0)
		return ret;

	//respond version
	ret = frame_send_version();
	if (ret < 0) {
		return ret;
	}

	return ret;
}
