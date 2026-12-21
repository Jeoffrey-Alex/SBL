
#include "ddrmc_init.h"
#if defined (DDR_DQEYE_BIT_SCAN) || defined (DDR_DQEYE_BYTE_SCAN)
#include "ddrmc_reg_addr.h"
#include "ddrphy_reg_addr.h"
#include "ddrmc_init_train.h"
#include "ddr_eye.h"
//#include <common.h>
//#include <iostream>
//using namespace std;
//#include <time.h>
//#include <windows.h>

extern DRAM_INFO_T dram_info;

static u32 delay = 0, delay_max = 0, delay_min = 0;
u32 vref = 0, vref_max = 0, vref_min = 0;
u32 old_vref = 0, old_delay = 0;
static u8 dqx = 0xff;


void set_vref_rd(u8 dq, u8 vref) {
	if (dq == 0) {
		reg_bit_set(DDRPHY_DQ0_(PARM_DDRPHY_GEN_TMG10_F0_ADDR), 0, 7, vref);
	}else {
		reg_bit_set(DDRPHY_DQ1_(PARM_DDRPHY_GEN_TMG10_F0_ADDR), 0, 7, vref);
	}
	DDR_DBG_PRINT("\r\n\n#####set_vref");
	print_hex(vref);
	ddrphy_train_soft_update_dq();
}

void set_vref_wr(u8 dq, u8 vref) {
	ddrmc_mrw(DRAM_MR_14, DRAM_CS_ALL, wreye_vref_range + vref);//range0:0x00 range1:0x40
	DDR_DBG_PRINT("\r\n\n#####set_vref");
	print_hex(vref);
	ddrphy_train_soft_update_dq();
}

void set_delay_rd(u8 dq, u8 ds, u8 pos_neg, u16 delay) {
	u32 addr = (dq == 0) ? DDRPHY_DQ0_REG_BASE_ADDR : DDRPHY_DQ1_REG_BASE_ADDR;
	if (ds == 0) {
		addr += DDRPHY_DS0_TMG_OFFSET;
	}
	else if (ds == 1) {
		addr += DDRPHY_DS1_TMG_OFFSET;
	}

	if(dq==0) {
	if (pos_neg == 0) {
		addr += DDRPHY_TMG_3_OFFSET;
		if (ds == 0) {
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFF00); //data_0 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << dqx)); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFFFF); //data_1 mask
		}
		else if (ds == 1) {
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFF00FF); //data_0 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (8 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFFFF); //data_1 mask
		}
		reg_bit_set(addr, 0, 11, delay);
	}
	else if (pos_neg == 1) {
		addr += DDRPHY_TMG_4_OFFSET;
		if (ds == 0) {
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFFFF); //data_0 mask
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFF00); //data_1 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << dqx)); //data_1 mask
		}
		else if (ds == 1) {
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFFFF); //data_0 mask
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFF00FF); //data_1 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (8 + dqx))); //data_1 mask
		}
		reg_bit_set(addr, 0, 11, delay);
	}
	else if (pos_neg == 3) {
		if (ds == 0) {
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFF00); //data_0 mask
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFF00); //data_1 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << dqx)); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << dqx)); //data_1 mask
		}
		else if (ds == 1) {
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFF00FF); //data_0 mask
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFF00FF); //data_1 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (8 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (8 + dqx))); //data_1 mask
		}
		addr += DDRPHY_TMG_3_OFFSET;
		ddrphy_train_soft_update_dq();
		reg_bit_set(addr, 0, 11, delay);
		addr += 0x4;	//set ddrphy_tmg4_offset
		ddrphy_train_soft_update_dq();
		reg_bit_set(addr, 0, 11, delay);
	}
	}
	else if(dq==1) {
	if (pos_neg == 0) {
		addr += DDRPHY_TMG_3_OFFSET;
		if (ds == 0) {
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFF00FFff); //data_0 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (16 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFFFF); //data_1 mask
		}
		else if (ds == 1) {
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0x00FFffFF); //data_0 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (24 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFFFFFFFF); //data_1 mask
		}
		reg_bit_set(addr, 0, 11, delay);
	}
	else if (pos_neg == 1) {
		addr += DDRPHY_TMG_4_OFFSET;
		if (ds == 0) {
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFFFF); //data_0 mask
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFF00FFff); //data_1 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (16 + dqx))); //data_1 mask
		}
		else if (ds == 1) {
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFFFFFFFF); //data_0 mask
			if (0xff == dqx)
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0x00FFffFF); //data_1 mask
			else
				__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (24 + dqx))); //data_1 mask
		}
		reg_bit_set(addr, 0, 11, delay);
	}
	else if (pos_neg == 3) {
		if (ds == 0) {
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xFF00FFFF); //data_0 mask
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xFF00FFFF); //data_1 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (16 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (16 + dqx))); //data_1 mask
		}
		else if (ds == 1) {
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0x00FFFFFF); //data_0 mask
			//__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0x00FFFFFF); //data_1 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), ~(1 << (24 + dqx))); //data_0 mask
			__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), ~(1 << (24 + dqx))); //data_1 mask
		}
		addr += DDRPHY_TMG_3_OFFSET;
		ddrphy_train_soft_update_dq();
		reg_bit_set(addr, 0, 11, delay);
		addr += 0x4;	//set ddrphy_tmg4_offset
		ddrphy_train_soft_update_dq();
		reg_bit_set(addr, 0, 11, delay);
	}
	}
	DDR_DBG_PRINT("\r\n\n$$$$$set_delay");
	print_hex(delay);
	DDR_DBG_PRINT(", DDRMC_BIST_CTRL4=");
	print_hex(__raw_readl(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR)));
	DDR_DBG_PRINT(", DDRMC_BIST_CTRL5=");
	print_hex(__raw_readl(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR)));
	ddrphy_train_soft_update_dq();
}

void set_delay_wr(u8 dq, u8 ds, u16 delay) {
	u32 addr = (dq == 0) ? DDRPHY_DQ0_REG_BASE_ADDR : DDRPHY_DQ1_REG_BASE_ADDR;
	if (ds == 0) {
		addr += DDRPHY_DS0_TMG1_OFFSET;
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xff00ff00); //data_0 mask
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xff00ff00); //data_1 mask
	}
	else if (ds == 1) {
		addr += DDRPHY_DS1_TMG1_OFFSET;
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0x00ff00ff); //data_0 mask
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0x00ff00ff); //data_1 mask
	}
	else if (ds == 2) {
		addr += DDRPHY_DS2_TMG1_OFFSET;
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0xff00ffff); //data_0 mask
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0xff00ffff); //data_1 mask
	}
	else {
		addr += DDRPHY_DS3_TMG1_OFFSET;
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL4_ADDR), 0x00ffffff); //data_0 mask
		__raw_writel(DDRMC_BIST_(PARM_DDRMC_BIST_CTRL5_ADDR), 0x00ffffff); //data_1 mask
	}
	reg_bit_set(addr, 0, 11, delay);
	DDR_DBG_PRINT("\r\n\n$$$$$set_delay");
	print_hex(delay);
	ddrphy_train_soft_update_dq();
}

u32 get_vref_rd(u8 dq) {
	u8 vref = 0;
	if (dq == 0) {
		vref = reg_bit_get(DDRPHY_DQ0_(PARM_DDRPHY_GEN_TMG10_F0_ADDR), 0, 8);
	}
	else {
		vref = reg_bit_get(DDRPHY_DQ1_(PARM_DDRPHY_GEN_TMG10_F0_ADDR), 0, 8);
	}
	DDR_DBG_PRINT("\r\nget_vref ");
	print_hex(vref);
	return vref;
}

u32 get_vref_wr(u8 dq) {
	u8 vref = 0;
	DDR_DBG_PRINT("\r\nget_vref ");
	vref = dram_info.wreye_vref_train_value;
	print_hex(vref);
	return vref;
}

u32 get_delay_rd(u8 dq, u8 ds, u8 pos_neg) {
	u32 delay = 0;
	u32 addr = (dq == 0) ? DDRPHY_DQ0_REG_BASE_ADDR : DDRPHY_DQ1_REG_BASE_ADDR;
	if (ds == 0) {
		addr += DDRPHY_DS0_TMG_OFFSET;
	}
	else if (ds == 1) {
		addr += DDRPHY_DS1_TMG_OFFSET;
	}

	if (ds == 0)
		addr += (pos_neg == EYE_POS) ? DDRPHY_TMG_3_OFFSET : DDRPHY_TMG_4_OFFSET;
	else if (ds == 1)
		addr += (pos_neg == EYE_POS) ? DDRPHY_TMG_3_OFFSET : DDRPHY_TMG_4_OFFSET;
	else if (ds == 2)
		addr += (pos_neg == EYE_POS) ? DDRPHY_TMG_3_OFFSET : DDRPHY_TMG_4_OFFSET;
	else
		addr += (pos_neg == EYE_POS) ? DDRPHY_TMG_3_OFFSET : DDRPHY_TMG_4_OFFSET;
	delay = reg_bit_get(addr, 0, 11);
	DDR_DBG_PRINT("\r\nget_delay ");
	print_hex(delay);
	return delay;
}

u32 get_delay_wr(u8 dq, u8 ds) {
	u32 delay = 0;
	u32 addr = (dq == 0) ? DDRPHY_DQ0_REG_BASE_ADDR : DDRPHY_DQ1_REG_BASE_ADDR;
	if (ds == 0) {
		addr += DDRPHY_DS0_TMG1_OFFSET;
	}
	else if (ds == 1) {
		addr += DDRPHY_DS1_TMG1_OFFSET;
	}
	else if (ds == 2) {
		addr += DDRPHY_DS2_TMG1_OFFSET;
	}
	else {
		addr += DDRPHY_DS3_TMG1_OFFSET;
	}
	delay = reg_bit_get(addr, 0, 11);
	DDR_DBG_PRINT("\r\nget_delay ");
	print_hex(delay);
	return delay;
}

int rdeye_bist(u8 vref, u16 delay, EYE_INFO_T *eye_test_info) {
	u32 err_cnt = 0;
	for (u8 pattern = 0; pattern < RDEYE_BIST_CNT; pattern++) {
		err_cnt += dram_bist_test(pattern);  //patern£º 0:USER; 1:SIPI; 2:LFSR;
	}
	u32 vref_off = (vref - vref_min) / eye_test_info->para.vref_step;
	u32 delay_off = (delay - delay_min) / eye_test_info->para.delay_step;
	eye_test_info->result[vref_off][delay_off].succes_cnt = RDEYE_BIST_CNT - err_cnt;
	eye_test_info->result[vref_off][delay_off].fail_cnt = err_cnt;
	return err_cnt;
}

void print_eye(EYE_INFO_T *eye_test_info,u32 delay_min, u32 delay_max,u32 vref_min,u32 vref_max) {
	DDR_DBG_PRINT("\n eyeScan: DQ DS BIT POS_NEG(0:pos,1:neg) vref[min, max, step] delay[min, max, step] vref_train delay_train\n");
	DDR_DBG_PRINT("\n eyeScan: ");
	print_dec(eye_test_info->para.dqn);		print_dec(eye_test_info->para.dsn);		print_dec(dqx);		print_dec(eye_test_info->para.pos_neg);
	print_hex(vref_min);					print_hex(vref_max);					print_hex(eye_test_info->para.vref_step);
	print_hex(delay_min);					print_hex(delay_max);					print_hex(eye_test_info->para.delay_step);
	print_hex(old_vref);					print_hex(old_delay);
	for (int i = ((vref_max - vref_min) / eye_test_info->para.vref_step); i >= 0; i--) {
		DDR_DBG_PRINT("\n eyeScan: vref=");
		print_hex(vref_min + i * eye_test_info->para.vref_step);
		for (int j = 0; j < ((delay_max - delay_min) / eye_test_info->para.delay_step) + 1; j++) {
			print_dec(eye_test_info->result[i][j].succes_cnt);
		}
	}
	DDR_DBG_PRINT("\n eye_shape: ");
	print_dec(eye_test_info->para.dqn);		print_dec(eye_test_info->para.dsn);		print_dec(eye_test_info->para.pos_neg);
	print_hex(vref_min);					print_hex(vref_max);					print_hex(eye_test_info->para.vref_step);
	print_hex(delay_min);					print_hex(delay_max);					print_hex(eye_test_info->para.delay_step);
	print_hex(old_vref);					print_hex(old_delay);
//	for (int i = 0; i < ((eye_test_info->para.vref_max - eye_test_info->para.vref_min) / eye_test_info->para.vref_step) + 1; i++) {
	for (int i = ((vref_max - vref_min) / eye_test_info->para.vref_step); i >= 0; i--) {
		DDR_DBG_PRINT("\n eye_shape: vref=");
		print_hex(vref_min + i* eye_test_info->para.vref_step);
		for (int j = 0; j < ((delay_max - delay_min) / eye_test_info->para.delay_step) + 1; j++) {
			if (eye_test_info->result[i][j].succes_cnt >= RDEYE_BIST_CNT) {
				DDR_DBG_PRINT(".");
			}else if (eye_test_info->result[i][j].succes_cnt > RDEYE_FAIL_CNT) {
				DDR_DBG_PRINT("-");
			}else {
				DDR_DBG_PRINT("*");
			}
		}
	}
}

#define TEST_VECTOR_SIZE_RD 8
const EYE_TEST_PARA_T g_rdeye_test_set[TEST_VECTOR_SIZE_RD] = {
//	{ 0,0,3,      0x10,0x90,0x1,   0x0,0x800,0x10},
//	{ 0,1,3,      0x10,0x90,0x1,   0x0,0x800,0x10}
//	{ 0,2,3,      0x10,0x90,0x4,   0x0,0x800,0x10},
//	{ 0,3,3,      0x10,0x90,0x4,   0x0,0x800,0x10},
//	{ 1,0,3,      0x10,0x90,0x4,   0x0,0x800,0x10},
//	{ 1,1,3,      0x10,0x90,0x4,   0x0,0x800,0x10},
//	{ 1,2,3,      0x10,0x90,0x4,   0x0,0x800,0x10},
//	{ 1,3,3,      0x10,0x90,0x4,   0x0,0x800,0x10}

  //pos and neg
	{ 0,0,0,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 0,0,1,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 0,1,0,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 0,1,1,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 1,0,0,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 1,0,1,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 1,1,0,      0x10,0x90,0x2,   0x0,0x800,0x10},
	{ 1,1,1,      0x10,0x90,0x2,   0x0,0x800,0x10}
};

#define TEST_VECTOR_SIZE_WR 4
const EYE_TEST_PARA_T g_wreye_test_set[TEST_VECTOR_SIZE_WR] = {
	{ 0,0,3,     0x0,0x32,0x4,   0x000,0x800,0x10}, // dq ds vref_range/min/max/step wreye_delay_min/max/delay
	{ 0,1,3,     0x0,0x32,0x4,   0x000,0x800,0x10},
	{ 1,0,3,     0x0,0x32,0x4,   0x000,0x800,0x10},
	{ 1,1,3,     0x0,0x32,0x4,   0x000,0x800,0x10}
};

void eyeScan_test(u32 bist_mode) {
	u16 counter_delay=0;
	u16 fail_cnt = 0;
	u32 delay_pos = 0, delay_neg = 0;
	u32 vref_pos = 0, vref_neg = 0;

	if (bist_mode == BIST_READ) {
		EYE_INFO_T *eye_test_info[TEST_VECTOR_SIZE_RD];
		for (int i = 0; i < TEST_VECTOR_SIZE_RD; i++) {
			//eye_test_info[i] = (EYE_INFO_T *)malloc(sizeof(EYE_INFO_T));
			eye_test_info[i] = (EYE_INFO_T *)0x14001000;
		}

		for (int i = 0; i < TEST_VECTOR_SIZE_RD; i++) {
			EYE_INFO_T *test_info = eye_test_info[i];
			memcpy((void *)&test_info->para, (void *)&g_rdeye_test_set[i], sizeof(EYE_TEST_PARA_T));
			EYE_TEST_PARA_T *para = (EYE_TEST_PARA_T *)&test_info->para;

			dqx = 0xff;
			old_vref = get_vref_rd(para->dqn);
			old_delay = get_delay_rd(para->dqn, para->dsn, para->pos_neg);

			//find delay bandwith
			DDR_DBG_PRINT("\n\nFind rdeyeScan delay bandwith");
			set_vref_rd(para->dqn, old_vref);
			for (delay_pos = old_delay; delay_pos <= 0x800;) {
				fail_cnt = 0;
				delay_max = 0;
				set_delay_rd(para->dqn, para->dsn, para->pos_neg, delay_pos);
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					counter_delay++;
				}
				else {
					counter_delay = 0;
				}
				if (counter_delay == 2) {
					counter_delay = 0;
					delay_max = delay_pos;
					break;
				}
				delay_pos += para->delay_step;
			}
			DDR_DBG_PRINT("\nrdeyeScan delay max: ");
			print_hex(delay_max);
			for (delay_neg = old_delay; delay_neg >= 0x0;) {
				fail_cnt = 0;
				delay_min = 0;
				set_delay_rd(para->dqn, para->dsn, para->pos_neg, delay_neg);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					counter_delay++;
				}
				else {
					counter_delay = 0;
				}
				if (counter_delay == 2) {
					counter_delay = 0;
					delay_min = delay_neg;
					break;
				}
				if (delay_neg < para->delay_step) {
					delay_min = delay_neg;
					break;
				}
				delay_neg -= para->delay_step;
			}
			DDR_DBG_PRINT("\nrdeyeScan delay min: ");
			print_hex(delay_min);

			DDR_DBG_PRINT("\n\nFind rdeyeScan vref bandwith");
			//find vref bandwith
			set_delay_rd(para->dqn, para->dsn, para->pos_neg, old_delay);
			for (vref_pos = old_vref; vref_pos <= 0x80;) {
				fail_cnt = 0;
				set_vref_rd(para->dqn, vref_pos);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					vref_max = vref_pos;
					fail_cnt = 0;
					break;
				}
				vref_pos += para->vref_step;
			}
			DDR_DBG_PRINT("\nrdeyeScan vref max: ");
			print_hex(vref_max);
			for (vref_neg = old_vref; vref_neg >= 0x0;) {
				fail_cnt = 0;
				set_vref_rd(para->dqn, vref_neg);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					vref_min = vref_neg;
					fail_cnt = 0;
					break;
				}
				vref_neg -= para->vref_step;
			}
			DDR_DBG_PRINT("\nrdeyeScan vref min: ");
			print_hex(vref_min);

			DDR_DBG_PRINT("\n\nrdeyeScan start");
			#if defined (DDR_DQEYE_BIT_SCAN)
			vref_min = 0xc;
			vref_max = 0x50;
			/*delay_min = 0;
			delay_max = 0x250;*/
			//eyeScan
			for (dqx = 0; dqx < 8; dqx++) {
			DDR_DBG_PRINT("\r\n============ BIT");
			print_dec(dqx);
			DDR_DBG_PRINT("============");
			#endif
			for (vref = vref_min; vref <= vref_max;) {
				set_vref_rd(para->dqn, vref);
				wait_us(10);
				for (delay = delay_min; delay <= delay_max;) {
					set_delay_rd(para->dqn, para->dsn, para->pos_neg, delay);
					rdeye_bist(vref, delay, test_info);
					delay += para->delay_step;
				}
				vref += para->vref_step;
			}
			//restore vref and delay
			set_vref_rd(para->dqn, old_vref);
			set_delay_rd(para->dqn, para->dsn, para->pos_neg, old_delay);
			//print eye
			DDR_DBG_PRINT("\n*****************************************************");
			DDR_DBG_PRINT("\n eyeScan: rdeyeScan_result");
			print_eye(eye_test_info[i], delay_min, delay_max, vref_min, vref_max);
			//free(eye_test_info[i]);
			#if defined (DDR_DQEYE_BIT_SCAN)
			}
			#endif
		}
	}


	//wreyeScan test
	if (bist_mode == BIST_WRITE) {
		EYE_INFO_T *wreye_test_info[TEST_VECTOR_SIZE_WR];
		for (int i = 0; i < TEST_VECTOR_SIZE_WR; i++) {
			//wreye_test_info[i] = (EYE_INFO_T *)malloc(sizeof(EYE_INFO_T));
			wreye_test_info[i] = (EYE_INFO_T *)0x14001000;
		}

		for (int i = 0; i < TEST_VECTOR_SIZE_WR; i++) {
			EYE_INFO_T *test_info = wreye_test_info[i];
			memcpy((void *)&test_info->para, (void *)&g_wreye_test_set[i], sizeof(EYE_TEST_PARA_T));
			EYE_TEST_PARA_T *para = (EYE_TEST_PARA_T *)&test_info->para;

			old_vref = get_vref_wr(para->dqn);
			old_delay = get_delay_wr(para->dqn, para->dsn);

			DDR_DBG_PRINT("\n\nFind wreyeScan delay bandwith");
			//find delay bandwith
			set_vref_wr(para->dqn, old_vref);
			for (delay_pos = old_delay; delay_pos <= 0x800;) {
				fail_cnt = 0;
				delay_max = 0x0;
				set_delay_wr(para->dqn, para->dsn, delay_pos);
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					counter_delay++;
				}
				else {
					counter_delay = 0;
				}
				if (counter_delay == 2) {
					counter_delay = 0;
					delay_max = delay_pos;
					break;
				}
				delay_pos += para->delay_step;
			}
			DDR_DBG_PRINT("\nwreyeScan delay max: ");
			print_hex(delay_max);

			for (delay_neg = old_delay; delay_neg >= 0x0;) {
				fail_cnt = 0;
				delay_min = 0x0;
				set_delay_wr(para->dqn, para->dsn, delay_neg);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					counter_delay++;
				}
				else {
					counter_delay = 0;
				}
				if (counter_delay == 2) {
					counter_delay = 0;
					delay_min = delay_neg;
					break;
				}
				if (delay_neg < para->delay_step) {
					delay_min = delay_neg;
					break;
				}
				delay_neg -= para->delay_step;
			}
			DDR_DBG_PRINT("\nwreyeScan delay min: ");
			print_hex(delay_min);

			DDR_DBG_PRINT("\n\nFind wreyeScan vref bandwith");
			//find vref bandwith
			set_delay_wr(para->dqn, para->dsn, old_delay);
			for (vref_pos = old_vref; vref_pos <= 0x38;) {
				fail_cnt = 0;
				vref_max = 0x0;
				set_vref_wr(para->dqn, vref_pos);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (vref_pos > 0x32) {
					vref_max = vref_pos - para->vref_step;
					break;
				}
				else if (fail_cnt == 3) {
					vref_max = vref_pos;
					fail_cnt = 0;
					break;
				}
				vref_pos += para->vref_step;
			}
			DDR_DBG_PRINT("\nwreyeScan vref max: ");
			print_hex(vref_max);

			for (vref_neg = old_vref; vref_neg >= 0x0;) {
				fail_cnt = 0;
				vref_min = 0x0;
				set_vref_wr(para->dqn, vref_neg);
				//fail_cnt = dram_bist_test(1);  //sipi pattern
				for (int i = 0; i < 3; i++) {
					fail_cnt += dram_bist_test(i);  //sipi pattern
				}
				if (fail_cnt == 3) {
					vref_min = vref_neg;
					break;
				}
				if (vref_neg < para->vref_step) {
					vref_min = vref_neg;
					break;
				}
				vref_neg -= para->vref_step;
			}
			DDR_DBG_PRINT("\nwreyeScan vref min: ");
			print_hex(vref_min);

			DDR_DBG_PRINT("\n\nwreyeScan start");
			//eyeScan
			for (vref = vref_min; vref <= vref_max;) {
				set_vref_wr(para->dqn, vref);
				wait_us(10);
				for (delay = delay_min; delay <= delay_max;) {
					set_delay_wr(para->dqn, para->dsn, delay);
					rdeye_bist(vref, delay, test_info);
					delay += para->delay_step;
				}
				vref += para->vref_step;
			}
			//restore vref and delay
			set_vref_wr(para->dqn, old_vref);
			set_delay_wr(para->dqn, para->dsn, old_delay);
			//print eye
			DDR_DBG_PRINT("\n*****************************************************");
			DDR_DBG_PRINT("\n eyeScan: wreyeScan_result");
			print_eye(wreye_test_info[i], delay_min, delay_max, vref_min, vref_max);
			//free(wreye_test_info[i]);
		}
	}
}
#endif