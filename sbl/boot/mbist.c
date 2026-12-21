/**********************************************************************************
 *
 * Copyright (c) 2019-2025 AXERA Technology Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of AXERA Technology Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of AXERA Technology Co., Ltd.
 *
 **********************************************************************************/

#include "mbist.h"
#include "printf.h"
#include "timer.h"

static uint32_t *fail_buffer = (uint32_t *)SW_MBIST_FAIL_BUFFER;

static const uint32_t mbist_pattern_main[] = {
	1u,  /* version */
	0u,  /* prior read transaction count */
	(2u << 2) | IST_OP_WRITE_NO_COMPARE,
	0xc0000000u,
	0xc0000011u,
	(6u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x00000000u,
	0x00000001u,  /* @1 */
	0x9c000000u,
	0x00000000u,  /* @2 */
	0xa0000000u,
	0x00000000u,  /* @3 */
	0x9fc00000u,
	0x00000000u,  /* @4 */
	0x9fff0000u,
	0x00000000u,  /* @5 */
	0x9fffff00u,
	0x00000000u,  /* @6 */
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x7e000000u,
	0x3ce739cfu,
	0x00000000u,  /* @7 */
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x9fffffffu,
	0x00000000u,  /* @8 */
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x4001d000u,
	0x0020001fu,
	0x00000000u,  /* @9 */
	0x44382408u,
	0x200043c0u,
	0x00000000u,  /* @10 */
	0x49027048u,
	0x00f00027u,
	0x00000000u,  /* @11 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40000038u,
	(10u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x00040000u,
	0x00000000u,  /* @12 */
	0x40070481u,
	0x00200078u,
	0x00000000u,  /* @13 */
	0x9ffc2408u,
	0x3fffffc0u,
	0x00000000u,  /* @14 */
	0x9ffff040u,
	0x3f9ce7ffu,
	0x00000000u,  /* @15 */
	0x50fff000u,
	0x00010fffu,
	0x00000000u,  /* @16 */
	0x6409e120u,
	0x03c0009eu,
	0x00000000u,  /* @17 */
	0x812040f0u,
	0x3ffe0004u,
	0x00000000u,  /* @18 */
	0x6aabf000u,
	0x3fe0001fu,
	0x10000000u,  /* @19 */
	0x457c040au,
	0x2fffc3d7u,
	0x01200002u,  /* @20 */
	0x4102f808u,
	0x00f7ffe7u,
	0x00009000u,  /* @21 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x5555557cu,
	(6u << 2) | IST_OP_WRITE_X_COMPARE,
	0x55555555u,
	0x3ffc0000u,
	0x12000000u,  /* @22 */
	0x6aaf8081u,
	0x3fe0007bu,
	0x10000000u,  /* @23 */
	0x55fc040au,
	0x2fff0fdfu,
	0x04800002u,  /* @24 */
	0x440be020u,
	0x03d7ff9eu,
	0x00024000u,  /* @25 */
	0x802055f0u,
	0x3ffebffcu,
	0x00001200u,  /* @26 */
	0x78000000u,
	0x0000001fu,
	0x00000000u,  /* @27 */
	(178u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40000001u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000600u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40c00000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000060u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x400c0000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000006u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x4000c000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x58000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3ff80000u,
	0x04000000u,  /* @28 */
	0x50810c00u,
	0x000000ffu,
	0x00000000u,  /* @29 */
	(11u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x4000000eu,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x4000000cu,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x46000000u,
	0x007ffff0u,
	0x00000800u,  /* @30 */
	(7u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40072102u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3fc00000u,
	0x20000000u,  /* @31 */
	0x44086000u,
	0x000007ffu,
	0x00000000u,  /* @32 */
	(161u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40000072u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000008u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40010000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x48000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000400u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x60000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000001u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x42000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000040u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000040u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000080u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000008u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000008u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000010u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000010u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000040u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000040u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000040u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000002u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40200000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000800u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000400u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000010u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40004000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40020000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40020000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000001u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x20000000u,
	0x00000000u,  /* @33 */
	0x44200000u,
	0x0003ffffu,
	0x00000040u,  /* @34 */
	(75u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40003908u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x70000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40180000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000600u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x4c000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40060000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40180000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3ffe0000u,
	0x01000000u,  /* @35 */
	0x64204300u,
	0x000000ffu,
	0x00000000u,  /* @36 */
	(60u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x4000000fu,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40006000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3f000000u,
	0x00000000u,  /* @37 */
	0x50218000u,
	0x00001fffu,
	0x00000002u,  /* @38 */
	(37u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x400001c8u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3f000000u,
	0x00000000u,  /* @39 */
	0x50218000u,
	0x00001fffu,
	0x00000002u,  /* @40 */
	(113u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x400001c8u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x4000c000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40300000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	0x40000000u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40000000u,
	0x3ffe0000u,
	0x01000000u,  /* @41 */
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x84204300u,
	0x00000000u,  /* @42 */
	(1u << 2) | IST_OP_WAIT,
	1u,
	(6u << 2) | IST_OP_WRITE_X_COMPARE,
	0x7f000000u,
	0x3ff77fffu,
	0x00021000u,  /* @43 */
	0x4207d840u,
	0x377ffeefu,
	0x02100042u,  /* @44 */
	0x47d840fbu,
	0x3ffeefffu,
	0x10004200u,  /* @45 */
	0x5840fb08u,
	0x3bbfffddu,
	0x01080008u,  /* @46 */
	0x43ec207fu,
	0x3fff77ffu,
	0x08002100u,  /* @47 */
	0x8c207d84u,
	0x3fffffeeu,
	0x00000004u,  /* @48 */
	(1u << 2) | IST_OP_WAIT,
	1u,
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x6aabd000u,
	0x10000000u,  /* @49 */
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x417da402u,
	0x3efffffdu,
	0x0c200018u,  /* @50 */
	0x6900f348u,
	0x3fff7fffu,
	0x00061000u,  /* @51 */
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x55555579u,
	0x00000000u,  /* @52 */
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x55555555u,
	0x2fffffffu,
	0x02000000u,  /* @53 */
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x6aaf3480u,
	0x10000003u,  /* @54 */
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x45eda402u,
	0x3bfffffdu,
	0x30800018u,  /* @55 */
	0x6403ed20u,
	0x3ffdffffu,
	0x00184000u,  /* @56 */
	0x8d2015f6u,
	0x3fffefffu,
	0x0000c200u,  /* @57 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	222u,
	(2u << 2) | IST_OP_WRITE_X_COMPARE,
	0x79000000u,
	0x3fffff3fu,
	0x30600300u,  /* @58 */
	0x853a3b01u,
	0x3ffffff0u,
	0x00000000u,  /* @59 */
	(1u << 2) | IST_OP_WAIT,
	1u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x82902d91u,
	0x35ffffffu,
	0x04900000u,  /* @60 */
	(1u << 2) | IST_OP_WAIT,
	71u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @61 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x55555557u,
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x80555555u,
	0x00000003u,  /* @62 */
	(1u << 2) | IST_OP_WAIT,
	92u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x61000000u,
	0x000000ffu,
	0x00000000u,  /* @63 */
	0x55555557u,
	0x0c000000u,
	0x0c000000u,  /* @64 */
	0x90455555u,
	0x3ffffffcu,
	0x00000000u,  /* @65 */
	(1u << 2) | IST_OP_WAIT,
	47u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x913a8400u,
	0x3fff3fffu,
	0x00003000u,  /* @66 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	316u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x82a2bd10u,
	0x3f8181ffu,
	0x00018000u,  /* @67 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	444u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @68 */
	0x55555557u,
	0x00030000u,
	0x00030000u,  /* @69 */
	0x80455155u,
	0x3ffffffcu,
	0x00000000u,  /* @70 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	204u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @71 */
	0x55555557u,
	0x00003000u,
	0x00003000u,  /* @72 */
	0x90455115u,
	0x3ffffffcu,
	0x00000000u,  /* @73 */
	(1u << 2) | IST_OP_WAIT,
	158u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x55579400u,
	0x000000ffu,
	0x00000000u,  /* @74 */
	0x50155555u,
	0x0000c000u,
	0x0000c000u,  /* @75 */
	0x84398115u,
	0x3ffccffcu,
	0x0000c000u,  /* @76 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	158u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x81074000u,
	0x3ffffcffu,
	0x000000c0u,  /* @77 */
	0x805205d0u,
	0x3fefffffu,
	0x000d2000u,  /* @78 */
	0x9c520590u,
	0x3feeffffu,
	0x00042000u,  /* @79 */
	(1u << 2) | IST_OP_WAIT,
	224u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x61000000u,
	0x000003ffu,
	0x00000300u,  /* @80 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x55555553u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x78455015u,
	0x0fe1807cu,
	0x00018000u,  /* @81 */
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x941f282bu,
	0x00000003u,  /* @82 */
	(1u << 2) | IST_OP_WAIT,
	110u,
	(5u << 2) | IST_OP_WRITE_X_COMPARE,
	0x7ca02f04u,
	0x3f8061ffu,
	0x00006000u,  /* @83 */
	0x901c5205u,
	0x3f0fafffu,
	0x03002480u,  /* @84 */
	0x416c1000u,
	0x3abfffffu,
	0x00080000u,  /* @85 */
	0x85205c52u,
	0x3ffebfffu,
	0x00009200u,  /* @86 */
	0x85205c91u,
	0x2affffffu,
	0x00200000u,  /* @87 */
	(1u << 2) | IST_OP_WAIT,
	516u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @88 */
	0x55555553u,
	0x30000000u,
	0x30000000u,  /* @89 */
	0x80055015u,
	0x3ffffffcu,
	0x00000000u,  /* @90 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	399u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @91 */
	0x55555553u,
	0x00c00000u,
	0x00c00000u,  /* @92 */
	0x80045015u,
	0x3ffffffcu,
	0x00000000u,  /* @93 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	548u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x61000000u,
	0x300000ffu,
	0x30000000u,  /* @94 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x55155553u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x88045015u,
	0x3ffffffcu,
	0x00000000u,  /* @95 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	158u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x82803f10u,
	0x3f8019ffu,
	0x00001800u,  /* @96 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1384u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x555538c0u,
	0x000000ffu,
	0x00000000u,  /* @97 */
	0x44015545u,
	0x000c0000u,
	0x000c0000u,  /* @98 */
	0x82801c01u,
	0x3fe001fcu,
	0x00000180u,  /* @99 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	820u,
	(1u << 2) | IST_OP_WRITE_BIN_COMPARE,
	0x84800034u,
	0x001fffe0u,  /* @100 */
	(1u << 2) | IST_OP_WAIT,
	79u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x73000000u,
	0x000000ffu,
	0x00000000u,  /* @101 */
	0x55155553u,
	0x00300000u,
	0x00300000u,  /* @102 */
	0x88040015u,
	0x3ffffffcu,
	0x00000000u,  /* @103 */
	(1u << 2) | IST_OP_WAIT,
	95u,
	(4u << 2) | IST_OP_WRITE_X_COMPARE,
	0x40b40000u,
	0x03f5ffffu,
	0x00049000u,  /* @104 */
	0x55153c29u,
	0x00000030u,
	0x00000030u,  /* @105 */
	0x40015545u,
	0x01f00000u,
	0x00000000u,  /* @106 */
	0x80801c01u,
	0x3fffff80u,
	0x00000180u,  /* @107 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	384u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x00000cffu,
	0x00000c00u,  /* @108 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x55155143u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80040015u,
	0x3ffffffcu,
	0x00000000u,  /* @109 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	377u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @110 */
	0x54155143u,
	0x00000003u,
	0x00000003u,  /* @111 */
	0x80040015u,
	0x3ffffffcu,
	0x00000000u,  /* @112 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	213u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x0c0000ffu,
	0x0c000000u,  /* @113 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x54055143u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80040015u,
	0x3ffffffcu,
	0x00000000u,  /* @114 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1346u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x030000ffu,
	0x03000000u,  /* @115 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x54015143u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80040015u,
	0x3ffffffcu,
	0x00000000u,  /* @116 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1194u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x61000000u,
	0x000c00ffu,
	0x000c0000u,  /* @117 */
	0x54014143u,
	0x00000c00u,
	0x00000c00u,  /* @118 */
	0x88040005u,
	0x3ffffffcu,
	0x00000000u,  /* @119 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	371u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x88000f10u,
	0x3f9801ffu,
	0x00180000u,  /* @120 */
	(1u << 2) | IST_OP_WAIT,
	179u,
	(4u << 2) | IST_OP_WRITE_X_COMPARE,
	0x54143840u,
	0x000000ffu,
	0x00000000u,  /* @121 */
	0x40005000u,
	0x0000003cu,
	0x0000003cu,  /* @122 */
	0x82902e01u,
	0x3fdffffcu,
	0x001a4000u,  /* @123 */
	0x82902d10u,
	0x3f77ffffu,
	0x00210000u,  /* @124 */
	(1u << 2) | IST_OP_WAIT,
	504u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x003000ffu,
	0x00300000u,  /* @125 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40010143u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80040005u,
	0x3ffffffcu,
	0x00000000u,  /* @126 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	948u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @127 */
	0x40010143u,
	0x000000c0u,
	0x000000c0u,  /* @128 */
	0x80040004u,
	0x3ffffffcu,
	0x00000000u,  /* @129 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	4318u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @130 */
	0x40010143u,
	0x00000300u,
	0x00000300u,  /* @131 */
	0x80040000u,
	0x3ffffffcu,
	0x00000000u,  /* @132 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	666u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000030ffu,
	0x00003000u,  /* @133 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40010103u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80040000u,
	0x3ffffffcu,
	0x00000000u,  /* @134 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1113u,
	(3u << 2) | IST_OP_WRITE_X_COMPARE,
	0x71000000u,
	0x000000ffu,
	0x00000000u,  /* @135 */
	0x40010103u,
	0x03000000u,
	0x03000000u,  /* @136 */
	0x80000000u,
	0x3ffffffcu,
	0x00000000u,  /* @137 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1083u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x79000000u,
	0x0000c0ffu,
	0x0000c000u,  /* @138 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40010003u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x80000000u,
	0x3ffffffcu,
	0x00000000u,  /* @139 */
	(2u << 2) | IST_OP_WAIT,
	1u,
	1029u,
	(1u << 2) | IST_OP_WRITE_X_COMPARE,
	0x78c40000u,
	0x30003fffu,
	0x30000180u,  /* @140 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0x40000001u,
	(4u << 2) | IST_OP_WRITE_X_COMPARE,
	0x84000000u,
	0x3fffff00u,
	0x00000000u,  /* @141 */
	0x81481790u,
	0x3fbfffffu,
	0x00348000u,  /* @142 */
	0x40b90000u,
	0x3fdfffffu,
	0x001a4000u,  /* @143 */
	0x81481729u,
	0x3ffffbbfu,
	0x00000108u,  /* @144 */
	(1u << 2) | IST_OP_WRITE_NO_COMPARE,
	0xc0000010u,
	0u  /* end */
};

static int data[10] = {
	0x5aa50ff0,
	0x11ee3333,
	0x69ffff96,
	0xdd0000dd,
	0x12345678,
	0x9abcdef0,
	0xaaaaaaaa,
	0x55555555,
	0xf0f0f0f0,
	0x0f0f0f0f
};

#if 0
#define PCLK_PERIOD_IN_USEC   750U
static void IST_WAIT(uint32_t tck_cycles) {
	uint32_t total;
	total = tck_cycles * PCLK_PERIOD_IN_USEC;
	printf("In IST_WAIT %d\n", total);
	while(total > 0){
		total--;
	}
}
#else
static void IST_WAIT(uint32_t tck_cycles)
{
	u64 i = 0;
	while((++i) <= (u64)tck_cycles*17);

	//udelay(tck_cycles);
}
#endif

static int execute_ist_test_impl(uint32_t* ist_addr, uint32_t* data) {
	int status = 0;

	if (data[0] != 1u) {
		status = -1;  /* version mismatch */
	} else {
		uint32_t i = 2u;
		while ((status == 0) && (data[i] != 0u)) {
			uint32_t repeat;
			uint32_t opw = data[i++];;
			uint32_t op = (opw & 0x3u);

			//debug("i=%d\n", i);
			for (repeat = (opw >> 2); (status == 0) && (repeat != 0u); --repeat) {
				if (op == IST_OP_WAIT) {
					IST_WAIT(data[i++]);
				} else {
					writel(data[i++], (u32)ist_addr);
					if (op == IST_OP_WRITE_X_COMPARE) {
						uint32_t rdval = readl((u32)ist_addr) & data[i++];
						uint32_t expval = data[i++];
						if (rdval != expval) {
							status = 1;
						}
					} else if (op == IST_OP_WRITE_BIN_COMPARE) {
						uint32_t rdval = readl((u32)ist_addr);
						uint32_t expval = data[i++];
						if (rdval != expval) {
							status = 1;
						}
					} else {
					/* no compare */
					}
				}
			}
		}
	}
	return status;
}

static int execute_ist_test(uint32_t* ist_addr) {
	return execute_ist_test_impl(ist_addr, (uint32_t*)mbist_pattern_main);
}

static int check_ist_test_impl(uint32_t* ist_addr, uint32_t* data,
     uint32_t* fail_buffer, uint32_t fail_limit, uint32_t* fail_index) {
	int status = 0;

	if (data[0] != 1u) {
		status = -1;  /* version mismatch */
	} else {
		uint32_t i = 1u;
		uint32_t readID = data[i++];

		while (data[i] != 0u) {
			uint32_t repeat;
			uint32_t opw = data[i++];
			uint32_t op = (opw & 0x3u);
			for (repeat = (opw >> 2); repeat != 0u; --repeat) {
			if (op == IST_OP_WAIT) {
				IST_WAIT(data[i++]);
			} else {
				writel(data[i++], (u32)ist_addr);
				if (op == IST_OP_WRITE_X_COMPARE) {
					++readID;
					uint32_t rdval = readl((u32)ist_addr) & data[i++];
					uint32_t expval = data[i++];
					if (rdval != expval) {
						status = 1;
						if (*fail_index < (fail_limit * 2u)) {
							uint32_t failmask = rdval ^ expval;
							fail_buffer[*fail_index] = readID;
							(*fail_index)++;
							fail_buffer[*fail_index] = failmask;
							(*fail_index)++;
						}
					}
				} else if (op == IST_OP_WRITE_BIN_COMPARE) {
					++readID;
					uint32_t rdval = readl((u32)ist_addr);
					uint32_t expval = data[i++];
					if (rdval != expval) {
						status = 1;
						if (*fail_index < (fail_limit*2u)) {
							uint32_t failmask = rdval ^ expval;
							fail_buffer[*fail_index] = readID;
							(*fail_index)++;
							fail_buffer[*fail_index] = failmask;
							(*fail_index)++;
						}
					}
				} else {
				/* no compare */
				}
			}
			}
		}
	}
	return status;
}

static int check_ist_test(uint32_t* ist_addr, uint32_t* fail_buffer, uint32_t fail_limit) {
	uint32_t fail_index = 0;

	int status = check_ist_test_impl(ist_addr, (uint32_t *)mbist_pattern_main, fail_buffer, fail_limit, &fail_index);
	if (fail_index < (fail_limit * 2u)) {
		fail_buffer[fail_index] = 0;
	}
	return status;
}

static int r32_check_reg(ulong reg_addr, int value) {
	int rdata;

	rdata = readl(reg_addr);
	if(rdata != value) {
		printf("ERROR [0x%lx] should be 0x%x, but 0x%x\n", reg_addr, rdata, value);
		return -1;
	}

	return 0;
}


int mbist_sw(void)
{
	int result = 0;
	u32 ticks = 0;
	int ret = 0;

	//debug("Start SW MBIST for main domain\n");

	MBIST_REG_W32(0x06101000 + 0x920, 0x80000000);   //mbist 24 sw rst clear
	MBIST_REG_W32(0x06101000 + 0x440, 0x80000000);   //mbist 24m eb set
	//debug("mbist clk & rst done\n");

	//enter reset
	MBIST_REG_W32(0x06080000 + 0xa4, 0x5E);  //pmu_glb: clk_frc_en, set;
	MBIST_REG_W32(0x06080000 + 0xb4, 0x5E);  //pmu_glb: rst_frc_en; set;
	//debug("(enter reset) pmu_glb done\n");

	//set mbist mode
	MBIST_REG_W32(0x06000000 + 0x18, 1);  //main_bist_ctrl_reg: sw_mbist_mode
	//debug("mbist mode done\n");

	//exit reset
	MBIST_REG_W32(0x06080000 + 0xbc, 0x5E);  //pmu_glb  rst_frc_sw , set;
	MBIST_REG_W32(0x06080000 + 0xac, 0x5E);  //pmu_glb  clk_frc_sw , set;
	//debug("(exit reset) pmu_glb done\n");

	ticks = getCurrTime(USEC);
	execute_ist_test((void *)TST_ADDR);
	ticks = getCurrTime(USEC) - ticks;
	debug("Exec mbist: %dus\n", ticks);

	ticks = getCurrTime(USEC);
	result = check_ist_test((void *)TST_ADDR, fail_buffer, FAIL_LIMIT);
	ticks = getCurrTime(USEC) - ticks;
	debug("Collect mbist mismatch: %dus\n", ticks);
	if(result==1) {
		printf("\n*** ERROR, MBIST Mismatch *** \n");
		for(int i=0; i < 100; i++) {
			printf("[0x%x]=0x%x\n", i, fail_buffer[i]);
		}
		ret = -1;
	} else {
		debug("GOOD, bist done\n");
	}

	//enter reset
	MBIST_REG_W32(0x06080000 + 0xb0, 0xDE);  //pmu_glb: clk_frc_sw, clear
	MBIST_REG_W32(0x06080000 + 0xc0, 0xDE);  //pmu_glb: rst_frc_sw; clear

	//clear mbist mode
	MBIST_REG_W32(0x06000000 + 0x18, 0);     //main_bist_ctrl_reg: sw_mbist_mode

	//exit reset
	MBIST_REG_W32(0x06080000 + 0xbc, 0xDE);  //pmu_glb  rst_frc_sw , set;
	MBIST_REG_W32(0x06080000 + 0xac, 0xDE);  //pmu_glb  clk_frc_sw , set;

	//test sys access
	MBIST_REG_W32(0x0a001000 + 0xa8, data[0] );     //ddr_sys_glb,
	MBIST_REG_W32(0x0c000000 + 0x154,data[1] );     //flash_sys_glb
	MBIST_REG_W32(0x0e000000 + 0x98, data[2] );     //periph_sys_glb
	MBIST_REG_W32(0x10000000 + 0x2c, data[3] );     //isp_sys_glb
	MBIST_REG_W32(0x12000000 + 0x1cc,data[4] );     //mm_sys_glb
	MBIST_REG_W32(0x14300000 + 0x14, data[5] );     //npu_sys_glb
	MBIST_REG_W32(0x16000000 + 0xb4, data[6] );     //vpu_sys_glb

	if(r32_check_reg(0x0a001000 + 0xa8, data[0])) {
		ret = -1;
	}
	if(r32_check_reg(0x0c000000 + 0x154,data[1])) {
		ret = -1;
	}
	if(r32_check_reg(0x0e000000 + 0x98, data[2])) {
		ret = -1;
	}
	if(r32_check_reg(0x10000000 + 0x2c, data[3])) {
		ret = -1;
	}
	if(r32_check_reg(0x12000000 + 0x1cc,data[4])) {
		ret = -1;
	}
	if(r32_check_reg(0x14300000 + 0x14, data[5])) {
		ret = -1;
	}
	if(r32_check_reg(0x16000000 + 0xb4, data[6])) {
		ret = -1;
	}

	//debug("MBIST End\n");

	return ret;
}
