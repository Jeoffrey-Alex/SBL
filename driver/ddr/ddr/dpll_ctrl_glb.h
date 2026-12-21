#ifndef __DPLL_CTRL_GLB__
#define __DPLL_CTRL_GLB__

#define DDR_SYS_CK_RST__BASE_ADDR                                 0xA000000
#define DDR_CK_RST_CFG_CLK_G_EB_0_ADDR                            0x40
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLK_DDRMC_REF_EB_LSB            (25)
#define DDR_CK_RST_CFG_CLK_G_EB_0_PCLK_DDRC_EB_LSB                (22)
#define DDR_CK_RST_CFG_CLK_G_EB_0_PCLK_DDR_PLL_EB_LSB             (21)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLK_DDRPHY_1X_IN_EB_LSB         (1)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLK_DDRMC_EB_LSB                (0)

#define DDR_SYS_CK_RST_SW_RST_0_ADDR                              0x120
#define DDR_CK_RST_CFG_SW_RST_0_DDR_PLL_SW_PRST_LSB               (31)
#define DDR_CK_RST_CFG_SW_RST_0_DDRPHY_SW_RST_LSB                 (1)
#define DDR_CK_RST_CFG_SW_RST_0_DDRMC_SW_RST_LSB                  (0)

#define DDR_CK_RST_CFG_SW_RST_1_ADDR                              0x124
#define DDR_CK_RST_CFG_SW_RST_1_DDRMC_REF_SW_RST_LSB              (3)
#define DDR_CK_RST_CFG_SW_RST_1_DDRC_SW_PRST_LSB                  (0)

#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_ADDR                        0x440
#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_REF_EB_SET_LSB    (25)
#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_PCLK_DDRC_EB_SET_LSB        (22)
#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_PCLK_DDR_PLL_EB_SET_LSB     (21)
#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRPHY_1X_IN_EB_SET_LSB (1)
#define DDR_CK_RST_CFG_CLK_G_EB_0_SET_CLK_DDRMC_EB_SET_LSB        (0)

#define DDR_CK_RST_CFG_SW_RST_0_SET_ADDR                          0x520
#define DDR_CK_RST_CFG_SW_RST_0_SET_DDR_PLL_SW_PRST_SET_LSB       (31)
#define DDR_CK_RST_CFG_SW_RST_0_SET_DDRPHY_SW_RST_SET_LSB         (1)
#define DDR_CK_RST_CFG_SW_RST_0_SET_DDRMC_SW_RST_SET_LSB          (0)

#define DDR_CK_RST_CFG_SW_RST_1_SET_ADDR                          0x524
#define DDR_CK_RST_CFG_SW_RST_1_SET_DDRMC_REF_SW_RST_SET_LSB      (3)
#define DDR_CK_RST_CFG_SW_RST_1_SET_DDRC_SW_PRST_SET_LSB          (0)

#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR                        0x840
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_REF_EB_CLR_LSB    (25)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_PCLK_DDRC_EB_CLR_LSB        (22)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_PCLK_DDR_PLL_EB_CLR_LSB     (21)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRPHY_1X_IN_EB_CLR_LSB (1)
#define DDR_CK_RST_CFG_CLK_G_EB_0_CLR_CLK_DDRMC_EB_CLR_LSB        (0)

#define DDR_CK_RST_CFG_SW_RST_0_CLR_ADDR                          0x920
#define DDR_CK_RST_CFG_SW_RST_0_CLR_DDR_PLL_SW_PRST_CLR_LSB       (31)
#define DDR_CK_RST_CFG_SW_RST_0_CLR_DDRPHY_SW_RST_CLR_LSB         (1)
#define DDR_CK_RST_CFG_SW_RST_0_CLR_DDRMC_SW_RST_CLR_LSB          (0)

#define DDR_CK_RST_CFG_SW_RST_1_CLR_ADDR                          0x924
#define DDR_CK_RST_CFG_SW_RST_1_CLR_DDRMC_REF_SW_RST_CLR_LSB      (3)
#define DDR_CK_RST_CFG_SW_RST_1_CLR_DDRC_SW_PRST_CLR_LSB          (0)

#define DDR_SYS_GLB__BASE_ADDR                                    0xA001000
#define DDR_SYS_GLB_AXICLK_OFF_SET_ADDR                           0x138
#define DDR_SYS_GLB_CORECLK_OFF_SET_ADDR                          0x140
#define DDR_SYS_GLB_ABORT_RST_CLR_ADDR                            0x14C
#define DDR_SYS_GLB_DDR_DEEP_SLEEP_LATCH_CLR_SET_ADDR             0x1A8
#define DDR_SYS_GLB_DDR_DEEP_SLEEP_LATCH_CLR_CLR_ADDR             0x1AC

//dpll_ctrl_glb
#define DDR_SYS_PLL_CTRL_2__BASE_ADDR                             0xA01C000
#define DDR_PLLC_GLB_DDR_PLL_STS_ADDR                             0x0
#define DDR_PLLC_GLB_DDR_PLL_CFG0_ADDR                            0x4
#define DDR_PLLC_GLB_DDR_PLL_CFG1_ADDR                            0x10
#define DDR_PLLC_GLB_DDR_PLL_CFG2_ADDR                            0x1C
#define DDR_PLLC_GLB_DDR_PLL_CFG3_ADDR                            0x28
#define DDR_PLLC_GLB_DDR_PLL_CFG5_ADDR                            0x40
#define DDR_PLLC_GLB_DDR_PLL_RDY_STS_ADDR                         0x58
#define DDR_PLLC_GLB_DDR_PLL_ON_CFG_ADDR                          0x5C
#define DDR_PLLC_GLB_DDR_PLL_RE_OPEN_ADDR                         0x80

#endif