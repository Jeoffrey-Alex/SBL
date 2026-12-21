#pragma once
void ddrphy_train_soft_update_ac(void);
void ddrphy_train_soft_update_dq(void);
void ddrphy_train_ddr4(u32 fn);
void ddrphy_ddr4_train_read_training(void);
void ddrphy_train_ddr4_rd_pattern(void);
int ddrphy_train_ddr4_rdeye(u32 vref_scan, u32 train_phy);
void ddrphy_train_ddr4_rddsk(void);
void ddrphy_ddr4_train_write_training(void);
void ddrphy_train_ddr4_wr_pattern(void);
void ddrphy_train_ddr4_wreye(u32 vref_scan);
void ddrphy_train_ddr4_wrdsk(void);

void ddrphy_train_ddr3(u32 fn);
void ddrphy_ddr3_train_read_training(void);
void ddrphy_train_ddr3_rd_pattern(void);
int ddrphy_train_ddr3_rdeye(u32 vref_scan, u32 train_phy);

void ddrphy_ddr3_train_write_training(void);
void ddrphy_train_ddr3_wrdsk_pattern(void);
void ddrphy_train_ddr3_wreye_pattern(void);
void ddrphy_train_ddr3_wrdsk(void);
void ddrphy_train_ddr3_wreye(u32 vref_scan);
void ddrphy_train_wrlvl_training(u32 fn);
void ddrphy_train_coarse_wrlvl_training(void);
void ddrmc_auto_refresh_open(void);
int ddrphy_train_gate_training(u32 train_phy);
void ddrphy_train_rd_en_turning(void);
void ddrphy_train_wrlvl_config(u32 train_byte_sel, u32 restore_config);
void ddrphy_train_wrlvl_training_pro_max(u32 fn, u32 train_byte_sel, u8 cs_num);
void ddrphy_train_lpddr4_rd_pattern(void);
void ddrphy_train_lpddr4_rddsk(void);
int  ddrphy_train_lpddr4_rdeye(u32 vref_scan_en, u32 pos_neg, u32 train_phy);
void ddrphy_train_lpddr4_wr_pattern(void);
void ddrphy_train_lpddr4_wreye(u32 vref_scan_en);
void ddrphy_train_lpddr4(u32 fn);
void ddrphy_lpddr4_train_read_training(void);
void ddrphy_lpddr4_train_ca_training(void);
void ddrphy_train_lpddr4_caeye(u32 vref_scan_en);
void ddrphy_train_lpddr4_cadsk(void);
void ddrphy_train_lpddr4_ca_pattern(void);
void ddrphy_ca_cfg(void);
void ddrphy_lpddr4_train_write_training(void);
void ddrphy_lpddr4_train_read_training(void);
#ifdef M57_LPDDR4_DUAL_RANK
void ddrphy_train_wr2rank(u32 record);
#endif
