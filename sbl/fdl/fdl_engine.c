/**********************************************************************************
 *
 * Copyright (c) 2019-2020 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/


#include "uart.h"
#include "cmn.h"
#include "fdl_engine.h"
#include "fdl_channel.h"
#include "secure.h"
#include "board.h"
#include "trace.h"
#include "wdt.h"
#include "printf.h"
#include "axdma.h"
#include "img_header.h"


static u32 secure_done = 0;

extern FDL_ChannelHandler_T *g_CurrChannel;
extern struct FDL_ChannelHandler gUartChannel;
struct fdl_cmdproc cmdproc_tab[FDL_CMD_TYPE_MAX - FDL_CMD_TYPE_MIN];
struct fdl_file_info g_file_info = {
	.start_addr = -1,
	.curr_addr = -1,
	.target_len = -1,
	.recv_len = 0,
	.image_id = 0,
	.secure_en = 0,
};

#define CMD_HANDLER(cmd, pframe) cmdproc_tab[cmd - FDL_CMD_TYPE_MIN].handler\
						(pframe, cmdproc_tab[cmd - FDL_CMD_TYPE_MIN].arg)

static u32 calc_word_chksum(int *data, int size)
{
	int count = size / 4;
	int i;
	u32 sum = 0;
	if(ax_dma_word_checksum(&sum, (u64)(u32)data, size)) {
		/* if dma calulate failed, use cpu calu. */
		sum = 0;
		for(i = 0; i < count; i++) {
			sum += data[i];
		}
	}
	return sum;
}

static u32 calc_image_checkSum(u8 *buf, u32 len)
{
	u32 chkSum = 0;
	u32 aligned = (len & ~0x3);
	u32 remaining = (len & 0x3);

	chkSum = calc_word_chksum((int *)buf, aligned);

	for (int i = 0; i< remaining; i++) {
		chkSum += *(buf + aligned + i);
	}
	return chkSum;
}

static int verify_img_header(struct img_header *header)
{
	if(header->magic_data != IMG_HEADER_MAGIC_DATA)
		return -1;

	if(calc_word_chksum((int *)&header->capability, FIRST_HEAD_SIZE - 8) != header->check_sum)
		return -1;

	return 0;
}

int cmd_connect(fdl_frame_t *pframe, void *arg)
{
	int ret;

	wait_main_sys_ready();

	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	return 0;
}

int cmd_start_transfer(fdl_frame_t *pframe, void *arg)
{
	struct fdl_file_info *pfile = (struct fdl_file_info *)arg;
	int ret;

	pfile->start_addr = *((u32 *)pframe->data);
	pfile->target_len = *((u64 *)(pframe->data + sizeof(u64)));
	pfile->curr_addr = pfile->start_addr;
	pfile->recv_len = 0;
	pfile->image_id++;
	pfile->secure_en = is_secure_enable();

	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	return 0;
}

int cmd_transfer_data(fdl_frame_t *pframe, void *arg)
{
	struct fdl_file_info *pfile = (struct fdl_file_info *)arg;
	u32 img_size, chksum, chksum_en, retlen;
	int ret;

	img_size = ((u32 *)pframe->data)[0];
	chksum_en = ((u32 *)pframe->data)[1];
	chksum = ((u32 *)pframe->data)[2];
	if (pfile->recv_len + img_size > pfile->target_len) {
		ret = frame_send_respone(FDL_RESP_SIZE_ERR);
		if (ret)
			return ret;
		return 0;
	}

	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	retlen = g_CurrChannel->read(g_CurrChannel, (u8 *)(ulong)pfile->curr_addr, img_size, 5000);//5s timeout
	if (retlen != img_size) {
		printf("transfer_data retlen:%d", retlen);
		return -1;
	}

	if (chksum_en && chksum != calc_image_checkSum((u8 *)(ulong)pfile->curr_addr, img_size)) {
		ret = frame_send_respone(FDL_RESP_VERIFY_ERROR);
		if (ret)
			return ret;
		return 0;
	} else {
		pfile->curr_addr += img_size;
		pfile->recv_len += img_size;
	}
	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	return 0;
}

int cmd_transfer_end(fdl_frame_t *pframe, void *arg)
{
	int ret;
	struct fdl_file_info *pfile = (struct fdl_file_info *)arg;

	if ((pfile->recv_len != pfile->target_len) || (pfile->image_id > 1)) {
		ret = frame_send_respone(FDL_RESP_SIZE_ERR);
		if (ret)
			return ret;
		return 0;
	}

	if (pfile->secure_en) {
		/* when the first image is fdl2( <= MAX_BLK__SIZE) */
		if (pfile->target_len <= (MAX_BLK__SIZE)) {
			struct basic_img_header *header = (struct basic_img_header *)(ulong)pfile->start_addr;
			char *img_addr = (char*)header + SPL_IMG_HEADER_SIZE;
			int key_len = (header->capability & BASIC_RSA_3072_MODE) ? 3072 : 2048;

			/* verify image header */
			if(verify_img_header((struct img_header *)header) < 0) {
				printf("donwload verify img header failed\n");
				goto secure_err;
			}

			/* SecureBoot: secure init at fdl phase */
			ret = secure_init();
			if(SECURE_SUCCESS != ret) {
				printf("secure init failed(%d)\n", ret);
				goto secure_err;
			}
			/* SecureBoot: signature verification for image data */
			ret = public_key_verify((u64)(u32)(&header->key_n_header), (int)((ulong)&header->sig_header - (ulong)&header->key_n_header));
			if(ret < 0) {
				printf("donwload public key verify failed(%d)\n", ret);
				goto secure_err;
			}
			ret = cipher_sha256((u64)(u32)img_addr, (char *)hash_digest, header->img_size);
			if(ret < 0) {
				printf("donwload cipher sha256 failed(%d)\n", ret);
				goto secure_err;
			}
			ret = cipher_rsa_verify((u64)(u32)(&header->key_n_header), (u64)(u32)(&header->sig_header), hash_digest, key_len);
			if(ret < 0) {
				printf("donwload cipher rsa verify failed(%d)\n", ret);
				goto secure_err;
			}

			secure_done = 1;
		}
	}

	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	return 0;

secure_err:
	ret = frame_send_respone(FDL_RESP_SECURE_SIGNATURE_ERR);
	if (ret)
		return ret;
	return -1;
}

int cmd_execute(fdl_frame_t *pframe, void *arg)
{
#if 0
	int ret;
#endif
	struct fdl_file_info *pfile = (struct fdl_file_info *)arg;
	u32 start_addr = pfile->start_addr + SPL_IMG_HEADER_SIZE;

	if (pfile->recv_len != pfile->target_len)
		return -1;

	if (pfile->secure_en && !secure_done)
		return -1;

	/* response ACK in FDL2 */
#if 0
	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;
#endif

	main_core_release(start_addr);
	while(1);

	return 0;
}

static int cmd_change_baudrate(fdl_frame_t *pframe, void *arg)
{
	u32 baudrate = 0;
	int ret = 0;
	baudrate = *((u32 *)pframe->data);
	ret = frame_send_respone(FDL_RESP_ACK);
	if (ret)
		return ret;

	if(g_CurrChannel->set_baudrate) {
		ret = fill_boot_params_Acore(BOOT_PARAMS_FDL_CHG_BAUD, baudrate);
		if(ret) {
			printf("failed at fill fdl chg baud 0x%x to boot params\n", baudrate);
		}
		ret = g_CurrChannel->set_baudrate(g_CurrChannel, baudrate);
	}
	return ret;
}

static void cmdproc_register(CMD_TYPE cmd, cmd_handler_t handler, void *arg)
{
	//cmdproc_tab[cmd - FDL_CMD_TYPE_MIN].cmd = cmd;
	cmdproc_tab[cmd - FDL_CMD_TYPE_MIN].handler = handler;
	cmdproc_tab[cmd - FDL_CMD_TYPE_MIN].arg = arg;
}

void fdl_dl_init()
{
	ax_memset(cmdproc_tab, 0, sizeof(cmdproc_tab));

	cmdproc_register(FDL_CMD_CONNECT, cmd_connect, 0);
	cmdproc_register(FDL_CMD_START_TRANSFER, cmd_start_transfer, &g_file_info);
	cmdproc_register(FDL_CMD_START_TRANSFER_DATA, cmd_transfer_data, &g_file_info);
	cmdproc_register(FDL_CMD_START_TRANSFER_END, cmd_transfer_end, &g_file_info);
	cmdproc_register(FDL_CMD_EXECUTE, cmd_execute, &g_file_info);
	cmdproc_register(FDL_CMD_CHANGE_BAUD, cmd_change_baudrate, &g_file_info);
}

int fdl_dl_entry()
{
	int ret;
	CMD_TYPE cmd;
	fdl_frame_t *pframe;

	fdl_dl_init();

	while (1) {
		pframe = frame_get(10000);
		if (!pframe) {
			ret = -1;
			break;
		}

		cmd = pframe->cmd_index;
		ret = CMD_HANDLER(cmd, pframe);
		if (ret < 0) {
			break;
		}
	}
	return ret;
}

void fw_load_and_exec()
{
	/* this function should never return in normal case */
	fdl_dl_entry();
}

