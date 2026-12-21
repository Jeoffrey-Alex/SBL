#ifndef __M57_CHIP_REG_H__
#define __M57_CHIP_REG_H__


/************************* clk/rst/glb [safety_island] *******************************/
/* safety_wrap_ck_rst_cfg */
#define SAFETY_WRAP_CK_RST_CFG              (0x600000)
#define CLK_RST_DEV_BASE                    SAFETY_WRAP_CK_RST_CFG

#define SAFETY_WRAP_CLK_MUX_0               (SAFETY_WRAP_CK_RST_CFG + 0)
#define SAFETY_WRAP_CLK_MUX_0_SET           (SAFETY_WRAP_CK_RST_CFG + 0x400)
#define SAFETY_WRAP_CLK_M_EB_0_SET          (SAFETY_WRAP_CK_RST_CFG + 0x420)
#define SAFETY_WRAP_CLK_G_EB_0_SET          (SAFETY_WRAP_CK_RST_CFG + 0x440)
#define SAFETY_WRAP_CLK_G_EB_1_SET          (SAFETY_WRAP_CK_RST_CFG + 0x444)
#define SAFETY_WRAP_CLK_G_EB_2_SET          (SAFETY_WRAP_CK_RST_CFG + 0x448)
#define SAFETY_WRAP_CLK_G_EB_3_SET          (SAFETY_WRAP_CK_RST_CFG + 0x44C)
#define SAFETY_WRAP_CLK_MUX_0_CLR           (SAFETY_WRAP_CK_RST_CFG + 0x800)
#define SAFETY_WRAP_CLK_M_EB_0_CLR          (SAFETY_WRAP_CK_RST_CFG + 0x820)
#define SAFETY_WRAP_CLK_G_EB_0_CLR          (SAFETY_WRAP_CK_RST_CFG + 0x840)
#define SAFETY_WRAP_CLK_G_EB_1_CLR          (SAFETY_WRAP_CK_RST_CFG + 0x844)
#define SAFETY_WRAP_CLK_G_EB_2_CLR          (SAFETY_WRAP_CK_RST_CFG + 0x848)
#define SAFETY_WRAP_CLK_G_EB_3_CLR          (SAFETY_WRAP_CK_RST_CFG + 0x84C)
#define SAFETY_WRAP_SW_RST_0_SET            (SAFETY_WRAP_CK_RST_CFG + 0x520)
#define SAFETY_WRAP_SW_RST_1_SET            (SAFETY_WRAP_CK_RST_CFG + 0x524)
#define SAFETY_WRAP_SW_RST_2_SET            (SAFETY_WRAP_CK_RST_CFG + 0x528)
#define SAFETY_WRAP_SW_RST_3_SET            (SAFETY_WRAP_CK_RST_CFG + 0x52C)
#define SAFETY_WRAP_SW_RST_0_CLR            (SAFETY_WRAP_CK_RST_CFG + 0x920)
#define SAFETY_WRAP_SW_RST_1_CLR            (SAFETY_WRAP_CK_RST_CFG + 0x924)
#define SAFETY_WRAP_SW_RST_2_CLR            (SAFETY_WRAP_CK_RST_CFG + 0x928)
#define SAFETY_WRAP_SW_RST_3_CLR            (SAFETY_WRAP_CK_RST_CFG + 0x92C)

#define CLK_RST_DEV_CLK_MUX0                (0x0)
#define CLK_RST_DEV_CLK_M_EB0               (0x20)
#define CLK_RST_DEV_CLK_G_EB0               (0x40)
#define CLK_RST_DEV_CLK_G_EB1               (0x44)
#define CLK_RST_DEV_CLK_G_EB2               (0x48)
#define CLK_RST_DEV_CLK_G_EB3               (0x4c)
#define CLK_RST_DEV_SW_RST0                 (0x120)
#define CLK_RST_DEV_SW_RST1                 (0x124)
#define CLK_RST_DEV_SW_RST2                 (0x128)
#define CLK_RST_DEV_SW_RST3                 (0x12c)
#define CLK_RST_DEV_SW_RST4                 (0x130)
#define CAN_SOFT_RESET						(0X160)


#define CLK_SAFE_R5F_SEL_SAFE_FAB_PLL_24M   (0x0)
#define CLK_SAFE_R5F_SEL_SAFE_FAB_PLL_600M  (0x1)
#define CLK_SAFE_R5F_SEL_SAFE_FAB_PLL_800M  (0x2)
#define CLK_SAFE_R5F_SEL_SAFE_RPLL_996M     (0x3)
#define CLK_SAFE_R5F_SEL_OFFSET             (0)
#define CLK_SAFE_R5F_SEL_MASK               (0x3 << CLK_SAFE_R5F_SEL_OFFSET)

#define CLK_SAFE_CE_SEL_SAFE_FAB_PLL_24M    (0x0)
#define CLK_SAFE_CE_SEL_SAFE_FAB_PLL_400M   (0x1)
#define CLK_SAFE_CE_SEL_SAFE_FAB_PLL_600M   (0x2)
#define CLK_SAFE_CE_SEL_OFFSET              (4)
#define CLK_SAFE_CE_SEL_MASK                (0x3 << CLK_SAFE_CE_SEL_OFFSET)

#define CLK_SAFE_SER_SEL_SAFE_FAB_PLL_24M   (0x0)
#define CLK_SAFE_SER_SEL_SAFE_FAB_PLL_100M  (0x1)
#define CLK_SAFE_SER_SEL_SAFE_FAB_PLL_200M  (0x2)
#define CLK_SAFE_SER_SEL_OFFSET             (10)
#define CLK_SAFE_SER_SEL_MASK               (0x3 << CLK_SAFE_SER_SEL_OFFSET)

#define PCLK_TOP_SEL_FAB_PLL_24M            (0x0)
#define PCLK_TOP_SEL_FAB_PLL_100M           (0x1)
#define PCLK_TOP_SEL_FAB_PLL_200M           (0x2)
#define PCLK_TOP_SEL_OFFSET                 (9)
#define PCLK_TOP_SEL_MASK                   (0x3 << PCLK_TOP_SEL_OFFSET)

#define ACLK_TOP2_SEL_FAB_PLL_24M           (0x0)
#define ACLK_TOP2_SEL_FAB_PLL_300M          (0x1)
#define ACLK_TOP2_SEL_FAB_PLL_400M          (0x2)
#define ACLK_TOP2_SEL_EPLL_500M             (0x3)
#define ACLK_TOP2_SEL_FAB_PLL_600M          (0x4)
#define ACLK_TOP2_SEL_OFFSET                (6)
#define ACLK_TOP2_SEL_MASK                  (0x7 << ACLK_TOP2_SEL_OFFSET)

#define ACLK_TOP1_SEL_FAB_PLL_24M           (0x0)
#define ACLK_TOP1_SEL_FAB_PLL_300M          (0x1)
#define ACLK_TOP1_SEL_FAB_PLL_400M          (0x2)
#define ACLK_TOP1_SEL_EPLL_500M             (0x3)
#define ACLK_TOP1_SEL_FAB_PLL_600M          (0x4)
#define ACLK_TOP1_SEL_FAB_PLL_800M          (0x5)
#define ACLK_TOP1_SEL_OFFSET                (3)
#define ACLK_TOP1_SEL_MASK                  (0x7 << ACLK_TOP1_SEL_OFFSET)

#define ACLK_TOP0_SEL_FAB_PLL_24M           (0x0)
#define ACLK_TOP0_SEL_FAB_PLL_300M          (0x1)
#define ACLK_TOP0_SEL_FAB_PLL_400M          (0x2)
#define ACLK_TOP0_SEL_EPLL_500M             (0x3)
#define ACLK_TOP0_SEL_FAB_PLL_600M          (0x4)
#define ACLK_TOP0_SEL_OFFSET                (0)
#define ACLK_TOP0_SEL_MASK                  (0x7 << ACLK_TOP0_SEL_OFFSET)

#define CLK_PERIPH_GLB_SEL_FAB_PLL_24M      (0x0)
#define CLK_PERIPH_GLB_SEL_FAB_PLL_200M     (0x1)
#define CLK_PERIPH_GLB_SEL_FAB_PLL_300M     (0x2)
#define CLK_PERIPH_GLB_SEL_FAB_PLL_400M     (0x3)
#define CLK_PERIPH_GLB_SEL_OFFSET           (0)
#define CLK_PERIPH_GLB_SEL_MASK             (0x3 << CLK_PERIPH_GLB_SEL_OFFSET)

#define CLK_FLASH_GLB_SEL_FAB_PLL_24M       (0x0)
#define CLK_FLASH_GLB_SEL_FAB_PLL_200M      (0x1)
#define CLK_FLASH_GLB_SEL_FAB_PLL_300M      (0x2)
#define CLK_FLASH_GLB_SEL_FAB_PLL_400M      (0x3)
#define CLK_FLASH_GLB_SEL_OFFSET            (0)
#define CLK_FLASH_GLB_SEL_MASK              (0x3 << CLK_FLASH_GLB_SEL_OFFSET)

/* safety_top_ck_rst */
#define SAFETY_TOP_CK_RST                   (0x6D2000)
#define CLK_RST_BASE                        SAFETY_TOP_CK_RST

#define SAFETY_TOP_PINREG_SHIIT             (0)
#define SAFETY_TOP_PINREG_EB_SET            (SAFETY_TOP_CK_RST + 0x440)
#define SAFETY_TOP_PINREG_PRESET_CLR        (SAFETY_TOP_CK_RST + 0x920)

/* safety_island_glb */
#define SAFETY_GLB_BASE                     (0x601000)
#define GLB_BASE                            SAFETY_GLB_BASE

#define IRAM_STAT                           (SAFETY_GLB_BASE + 0xBC)
#define IRAM_INIT_DONE                      (1)
#define OCM_STAT                            (SAFETY_GLB_BASE + 0xE4)
#define OCM_INIT_DONE                       (1)
#define SAFETY_GLB_DUMMY0                   (SAFETY_GLB_BASE + 0x224)
#define SAFETY_GLB_DUMMY0_SET               (SAFETY_GLB_BASE + 0x228)
#define SAFETY_GLB_DUMMY0_CLR               (SAFETY_GLB_BASE + 0x22C)
#define SAFETY_GLB_DUMMY1                   (SAFETY_GLB_BASE + 0x230)
#define SAFETY_GLB_DUMMY1_SET               (SAFETY_GLB_BASE + 0x234)
#define SAFETY_GLB_DUMMY1_CLR               (SAFETY_GLB_BASE + 0x238)

#define GLB_LOCKSTEP_GIC400                 (0x1ec)
#define GLB_FAB_INT_INFO_F0                 (0x12c)
#define GLB_FAB_INT_INFO_F1                 (0x130)
#define GLB_FAB_INT_INFO_F2                 (0x134)
#define GLB_FAB_INT_INFO_F3                 (0x138)
#define GLB_FAB_INT_INFO_F4                 (0x13c)
#define GLB_FAB_INT_INFO_F5                 (0x140)
#define GLB_FAB_INT_INFO_F6                 (0x144)
#define GLB_FAB_INT_INFO_F7                 (0x148)
#define GLB_FAB_INT_MSK_F0                  (0xf0)
#define GLB_FAB_INT_MSK_F0_SET              (0xf4)
#define GLB_FAB_INT_MSK_F0_CLR              (0xf8)
#define GLB_FAB_INT_MSK_F1                  (0xfC)
#define GLB_FAB_INT_MSK_F1_SET              (0x100)
#define GLB_FAB_INT_MSK_F1_CLR              (0x104)
#define GLB_FAB_INT_CLR                     (0x120)
#define GLB_FAB_INT_CLR_SET                 (0x124)
#define GLB_FAB_INT_CLR_CLR                 (0x128)
#define GLB_FAB_ERR_INJ_F0                  (0x1c0)
#define GLB_FAB_ERR_INJ_F0_SET              (0x1c4)
#define GLB_FAB_ERR_INJ_F0_CLR              (0x1c8)
#define GLB_FAB_ERR_INJ_F1                  (0x1cc)
#define GLB_FAB_ERR_INJ_F1_SET              (0x1d0)
#define GLB_FAB_ERR_INJ_F1_CLR              (0x1d4)

/* safety_island_glb_aon */
#define SAFETY_GLB_AON_BASE                 (0x6CF000)
#define GLB_AON_BASE                        SAFETY_GLB_AON_BASE

#define SAFETY_GLB_AON_SAFETY_RST_CTRL      (SAFETY_GLB_AON_BASE + 0x0C)
#define SAFETY_GLB_AON_SAFETY_RST_CTRL_SET  (SAFETY_GLB_AON_BASE + 0x10)
#define SAFETY_GLB_AON_SAFETY_RST_CTRL_CLR  (SAFETY_GLB_AON_BASE + 0x14)
#define SAFETY_GLB_AON_SAFETY_RST_ALARM     (SAFETY_GLB_AON_BASE + 0x18)

	/* SAFETY_GLB_AON_SAFETY_RST_CTRL reg bit field */
#define  SAFETY_ABORT_LBIST_CLR             (0x1 << 6)
#define  SAFETY_ABORT_THM_CLR               (0x1 << 5)
#define  SAFETY_ABORT_WDT5_CLR              (0x1 << 4)
#define  SAFETY_ABORT_WDT4_CLR              (0x1 << 3)
#define  SAFETY_ABORT_FCU_CLR               (0x1 << 2)
#define  SAFETY_ABORT_FOSU_CLR              (0x1 << 1)
#define  SAFETY_ABORT_SWRST_CLR             (0x1 << 0)

#define MAIN_READY                          (SAFETY_GLB_AON_BASE + 0x1C)  /* 1 is main ready */
#define PTEST_FUNC_MODE                     (SAFETY_GLB_AON_BASE + 0x6C)
#define BOND_OPT0                           (SAFETY_GLB_AON_BASE + 0xD0)
#define BOND_OPT1                           (SAFETY_GLB_AON_BASE + 0xD4)
#define PTEST_OBS                           (SAFETY_GLB_AON_BASE + 0x134) /* [0-3]: 0x5 is load done */
#define SAFETY_LBIST_CNT                    (SAFETY_GLB_AON_BASE + 0x104)
#define SAFETY_LBIST_FAIL_CNT_OFFSET        (0)
#define SAFETY_LBIST_FAIL_CNT_MASK          (0x7 << SAFETY_LBIST_FAIL_CNT_OFFSET)

#define SAFETY_GLB_AON_SW_INFO              (SAFETY_GLB_AON_BASE + 0x184)
#define SAFETY_GLB_AON_SW_INFO_SET          (SAFETY_GLB_AON_BASE + 0x188)
#define SAFETY_GLB_AON_SW_INFO_CLR          (SAFETY_GLB_AON_BASE + 0x18C)

#define GLB_AON_R5F_F0                      (0x38)
#define GLB_AON_R5F_F1                      (0x44)
#define GLB_AON_BOOT_CHECK                  (0x1c)
#define GLB_AON_R5F_LOCKSTEP_CTRL           (0x108)
#define GLB_AON_R5F_LOCKSTEP_CTRL_SET       (0x10C)
#define GLB_AON_R5F_LOCKSTEP_CTRL_CLR       (0x110)
#define GLB_AON_R5F_LOCKSTEP_OBJS           (0x114)
#define GLB_AON_R5F_AXIRESP2INT             (0x124)
#define GLB_AON_R5F_AXIRESP2INT_SET         (0x128)
#define GLB_AON_R5F_AXIRESP2INT_CLR         (0x12c)
#define GLB_AON_R5F_AXIRESP2INT_STS         (0x130)


/* safety_island_top_chipmode_glb */
#define TOP_CHIPMODE_GLB                    (0x6D9000)

#define TOP_CHIPMODE_GLB_SW_PORT            (TOP_CHIPMODE_GLB + 0x0)
#define TOP_CHIPMODE_GLB_SW_PORT_SET        (TOP_CHIPMODE_GLB + 0x4)
#define TOP_CHIPMODE_GLB_SW_PORT_CLR        (TOP_CHIPMODE_GLB + 0x8)
#define TOP_CHIPMODE_GLB_SW                 (TOP_CHIPMODE_GLB + 0xC)
#define TOP_CHIPMODE_GLB_SW_SET             (TOP_CHIPMODE_GLB + 0x10)
#define TOP_CHIPMODE_GLB_SW_CLR             (TOP_CHIPMODE_GLB + 0x14)
#define TOP_CHIPMODE_GLB_BACKUP0            (TOP_CHIPMODE_GLB + 0x24)
#define TOP_CHIPMODE_GLB_BACKUP0_SET        (TOP_CHIPMODE_GLB + 0x28)
#define TOP_CHIPMODE_GLB_BACKUP0_CLR        (TOP_CHIPMODE_GLB + 0x2C)
#define TOP_CHIPMODE_GLB_BACKUP1            (TOP_CHIPMODE_GLB + 0x30)
#define TOP_CHIPMODE_GLB_BACKUP1_SET        (TOP_CHIPMODE_GLB + 0x34)
#define TOP_CHIPMODE_GLB_BACKUP1_CLR        (TOP_CHIPMODE_GLB + 0x38)

/* safety_island_sec_glb1 */
#define SAFETY_SEC_GLB1                     (0x558000)

#define SAFETY_SEC_GLB_CPUUID0_REMAP        (SAFETY_SEC_GLB1 + 0x3fc)
#define SAFETY_SEC_GLB_GPIO1                (SAFETY_SEC_GLB1 + 0x390)
#define SAFETY_SEC_GLB_GPIO2                (SAFETY_SEC_GLB1 + 0x39c)
#define SAFETY_SEC_GLB_GPIO3                (SAFETY_SEC_GLB1 + 0x3A8)
#define SAFETY_SEC_GLB_USB                  (SAFETY_SEC_GLB1 + 0x468)
#define SAFETY_SEC_GLB_SAFETY_EMAC          (SAFETY_SEC_GLB1 + 0x46c)
#define SAFETY_SEC_GLB_MAIN_EMAC            (SAFETY_SEC_GLB1 + 0x470)
#define SAFETY_SEC_GLB_UART0                (SAFETY_SEC_GLB1 + 0x474)
#define SAFETY_SEC_GLB_UART1                (SAFETY_SEC_GLB1 + 0x478)
#define SAFETY_SEC_GLB_CAN6                 (SAFETY_SEC_GLB1 + 0x47c)
#define SAFETY_SEC_GLB_JTAG                 (SAFETY_SEC_GLB1 + 0x480)

/************************* clk/rst/glb [top_sys] *******************************/
/* top_glb */
#define TOP_SYS_GLB_CPU_BASE                (0x18008000)

#define TOP_SYS_GLB_ABORT_CFG               (0x07C)
#define TOP_SYS_GLB_ABORT_CFG_SET           (0x080)
#define TOP_SYS_GLB_ABORT_CFG_CLR           (0x084)
#define TOP_SYS_GLB_ABORT_ALARM             (0x088)

	/* TOP_SYS_GLB_ABORT_CFG reg bit field */
#define  TOP_ABORT_WDT3_CLR                 (0x1 << 11)
#define  TOP_ABORT_WDT2_CLR                 (0x1 << 9)
#define  TOP_ABORT_WDT1_CLR                 (0x1 << 7)
#define  TOP_ABORT_WDT0_CLR                 (0x1 << 5)
#define  TOP_ABORT_SAFETY_HW_CLR            (0x1 << 3)
#define  TOP_ABORT_SAFETY_SW_CLR            (0x1 << 2)
#define  TOP_ABORT_MAIN_SW_CLR              (0x1 << 1)


#define TOP_SYS_GLB_FAULT_TOP_POR_CTRL      (0x158)
#define TOP_SYS_GLB_FAULT_TOP_POR_CTRL_SET  (0x15C)
#define TOP_SYS_GLB_FAULT_TOP_POR_CTRL_CLR  (0x160)
#define TOP_SYS_GLB_ERR_INJECT_EN           (0x1d4)
#define TOP_SYS_GLB_ERR_INJECT_EN_SET       (0x1d8)
#define TOP_SYS_GLB_ERR_INJECT_EN_CLR       (0x1dc)
#define TOP_SYS_GLB_INT_STA_GPIO_MERGE      (0x204)
#define TOP_SYS_GLB_INT_RAW_GPIO_MERGE      (0x208)
#define TOP_SYS_GLB_INT_MASK_GPIO_MERGE     (0x20C)
#define TOP_SYS_GLB_INT_MASK_GPIO_MERGE_SET (0x210)
#define TOP_SYS_GLB_INT_MASK_GPIO_MERGE_CLR (0x214)
#define TOP_SYS_GLB_INT_STA_I2C_MERGE       (0x218)
#define TOP_SYS_GLB_INT_RAW_I2C_MERGE       (0x21c)
#define TOP_SYS_GLB_INT_MASK_I2C_MERGE      (0x220)
#define TOP_SYS_GLB_INT_MASK_I2C_MERGE_SET  (0x224)
#define TOP_SYS_GLB_INT_MASK_I2C_MERGE_CLR  (0x228)
#define TOP_SYS_GLB_INT_STA_UART_MERGE      (0x22c)
#define TOP_SYS_GLB_INT_RAW_UART_MERGE      (0x230)
#define TOP_SYS_GLB_INT_MASK_UART_MERGE     (0x234)
#define TOP_SYS_GLB_INT_MASK_UART_MERGE_SET (0x238)
#define TOP_SYS_GLB_INT_MASK_UART_MERGE_CLR (0x23c)
#define TOP_SYS_GLB_INT_STA_SPI_MERGE       (0x240)
#define TOP_SYS_GLB_INT_RAW_SPI_MERGE       (0x244)
#define TOP_SYS_GLB_INT_MASK_SPI_MERGE      (0x248)
#define TOP_SYS_GLB_INT_MASK_SPI_MERGE_SET  (0x24c)
#define TOP_SYS_GLB_INT_MASK_SPI_MERGE_CLR  (0x250)
#define TOP_SYS_GLB_INT_STA_CAN_MERGE       (0x254)
#define TOP_SYS_GLB_INT_RAW_CAN_MERGE       (0x258)
#define TOP_SYS_GLB_INT_MASK_CAN_MERGE      (0x25c)
#define TOP_SYS_GLB_INT_MASK_CAN_MERGE_SET  (0x260)
#define TOP_SYS_GLB_INT_MASK_CAN_MERGE_CLR  (0x264)

/* main_sec_glb0 */
#define MAIN_SEC_GLB0                       (0x18000000)

#define MAIN_SEC_GLB_GPIO0                  (MAIN_SEC_GLB0 + 0x684)
#define MAIN_SEC_GLB_GPIO4                  (MAIN_SEC_GLB0 + 0x690)
#define MAIN_SEC_GLB_GPIO5                  (MAIN_SEC_GLB0 + 0x69C)
#define MAIN_SEC_GLB_GPIO6                  (MAIN_SEC_GLB0 + 0x6A8)
#define MAIN_SEC_GLB_GPIO7                  (MAIN_SEC_GLB0 + 0x6B4)


/************************* clk/rst/glb [cpu_sys] *******************************/
/* cpu_sys_glb */
#define CPU_SYS_GLB_BASE                    (0x8010000)

#define CA55_CORE_SW_RST                    (0xe0)
#define CPU_GLB_CA55_RVBARADDR0_1           (0xe8)
#define CPU_GLB_CA55_RVBARADDR0_h           (0xec)
#define CPU_GLB_CA55_RVBARADDR1_l           (0xf0)
#define CPU_GLB_CA55_RVBARADDR1_h           (0xf4)
#define CPU_GLB_CA55_RVBARADDR2_l           (0xf8)
#define CPU_GLB_CA55_RVBARADDR2_h           (0xfc)
#define CPU_GLB_CA55_RVBARADDR3_l           (0x100)
#define CPU_GLB_CA55_RVBARADDR3_h           (0x104)
#define CPU_SYS_GLB_DUMMY_SW0               (0xb0)
#define CPU_SYS_GLB_DUMMY_SW1               (0xb4)
#define CPU_SYS_GLB_DUMMY_SW2               (0xb8)
#define CPU_SYS_GLB_DUMMY_SW3               (0xbc)


/************************* clk/rst/glb [npu_sys] *******************************/
/* npu_sys_ck_rst */
#define NPU_SYS_CLK_RST_BASE                (0x14310000)

#define NPU_SYS_CLK_RST_CLK_MUX0            (0x0)
#define NPU_SYS_CLK_RST_CLK_MUX0_ADDR       (NPU_SYS_CLK_RST_BASE + 0x0)
#define NPU_SYS_CLK_RST_CLK_MUX0_SET        (NPU_SYS_CLK_RST_BASE + 0x400)
#define NPU_SYS_CLK_RST_CLK_MUX0_CLR        (NPU_SYS_CLK_RST_BASE + 0x800)

#define CLK_NN_GLB_SEL_FAB_PLL_24M          (0x0)
#define CLK_NN_GLB_SEL_FAB_PLL_200M         (0x1)
#define CLK_NN_GLB_SEL_OFFSET               (4)
#define CLK_NN_GLB_SEL_MASK                 (0x1 << CLK_NN_GLB_SEL_OFFSET)

#define CLK_NN_OCM_SEL_FAB_PLL_24M          (0x0)
#define CLK_NN_OCM_SEL_FAB_PLL_600M         (0x1)
#define CLK_NN_OCM_SEL_FAB_PLL_800M         (0x2)
#define CLK_NN_OCM_SEL_OFFSET               (2)
#define CLK_NN_OCM_SEL_MASK                 (0x3 << CLK_NN_OCM_SEL_OFFSET)

#define CLK_NN_FAB_SEL_FAB_PLL_24M          (0x0)
#define CLK_NN_FAB_SEL_FAB_PLL_600M         (0x1)
#define CLK_NN_FAB_SEL_FAB_PLL_800M         (0x2)
#define CLK_NN_FAB_SEL_NPU_PLL_996M         (0x3)
#define CLK_NN_FAB_SEL_OFFSET               (0)
#define CLK_NN_FAB_SEL_MASK                 (0x3 << CLK_NN_FAB_SEL_OFFSET)


/************************* clk/rst/glb [common_sys] *******************************/
/* common_sys_ck_rst */
#define COMM_CLK_RST_CFG_BASE               (0x6101000)
#define COMMON_SYS_CLK_RST_BASE             COMM_CLK_RST_CFG_BASE

#define COMM_CLK_RST_CFG_CLK_MUX_0_SET      (COMM_CLK_RST_CFG_BASE + 0x400)
#define COMM_CLK_RST_CFG_CLK_MUX_0_CLR      (COMM_CLK_RST_CFG_BASE + 0x800)

#define COMMON_SYS_CLK_RST_CLK_MUX0         (0x0)
#define COMMON_SYS_CLK_RST_CLK_G_EB0        (0x40)
#define COMMON_SYS_CLK_RST_SW_RST_0         (0x120)


/************************* clk/rst/glb [periph_sys] *******************************/
/* periph_sys_ck_rst */
#define PERIPH_SYS_CK_RST_BASE              (0xE001000)
#define PERIPH_SYS_CLK_RST_BASE             PERIPH_SYS_CK_RST_BASE

#define PERIPH_SYS_CK_RST_CLK_MUX_0_SET     (PERIPH_SYS_CK_RST_BASE + 0x400)
#define PERIPH_SYS_CK_RST_CLK_MUX_0_CLR     (PERIPH_SYS_CK_RST_BASE + 0x800)
#define PERIPH_SYS_CK_RST_CLK_G_EB_0_SET    (PERIPH_SYS_CK_RST_BASE + 0x440)
#define PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR    (PERIPH_SYS_CK_RST_BASE + 0x840)
#define PERIPH_SYS_CK_RST_SW_RST_0_SET      (PERIPH_SYS_CK_RST_BASE + 0x520)
#define PERIPH_SYS_CK_RST_SW_RST_0_CLR      (PERIPH_SYS_CK_RST_BASE + 0x920)
#define PCLK_PERIPH_PINREG_EB_SHIFT         (8)
#define PCLK_PERIPH_PINREG_RST_SHIFT        (10)

#define PERIPH_SYS_CLK_RST_CLK_MUX0         (0x0)
#define PERIPH_SYS_CLK_RST_CLK_M_EB_0		(0X20)
#define PERIPH_SYS_CLK_RST_CLK_G_EB0        (0x40)
#define PERIPH_SYS_CLK_RST_CLK_G_EB1        (0x44)
#define PERIPH_SYS_CLK_RST_SW_RST_0         (0x120)
#define PERIPH_SYS_CLK_RST_SW_RST_1         (0x124)

/* periph_sys_glb */
#define PERIPH_SYS_GLB_BASE                 (0xe000000)


/************************* clk/rst/glb [flash_sys] *******************************/
/* flash_sys_ck_rst */
#define FLASH_SYS_CK_RST_BASE               (0xC001000)
#define FLASH_SYS_CLK_RST_BASE              FLASH_SYS_CK_RST_BASE

#define FLASH_SYS_CK_RST_MUX0               (FLASH_SYS_CK_RST_BASE + 0x0)
#define FLASH_SYS_CK_RST_MUX0_SET           (FLASH_SYS_CK_RST_BASE + 0x400)
#define FLASH_SYS_CK_RST_MUX0_CLR           (FLASH_SYS_CK_RST_BASE + 0x800)
#define FLASH_SYS_CK_RST_M_EB_SET           (FLASH_SYS_CK_RST_BASE + 0x420)
#define FLASH_SYS_CK_RST_M_EB_CLR           (FLASH_SYS_CK_RST_BASE + 0x820)
#define FLASH_SYS_CK_RST_G_EB_SET           (FLASH_SYS_CK_RST_BASE + 0x440)
#define FLASH_SYS_CK_RST_G_EB_CLR           (FLASH_SYS_CK_RST_BASE + 0x840)
#define FLASH_SYS_CK_RST_SW_RST0_SET        (FLASH_SYS_CK_RST_BASE + 0x520)
#define FLASH_SYS_CK_RST_SW_RST0_CLR        (FLASH_SYS_CK_RST_BASE + 0x920)
#define PCLK_FLASH_PINMUX_EB_SHIFT          (13)
#define PCLK_FLASH_PINMUX_RST_SHIFT         (14)

#define FLASH_SYS_CLK_RST_CLK_G_EB0         (0x40)
#define FLASH_SYS_CLK_RST_SW_RST_0          (0x120)

/* flash_sys_glb */
#define FLASH_SYS_GLB_BASE                  (0xC000000)

#define FLASH_SYS_GLB_EMMC0_SET             (FLASH_SYS_GLB_BASE + 0x200)
#define FLASH_SYS_GLB_EMMC1_SET             (FLASH_SYS_GLB_BASE + 0x204)
#define FLASH_SYS_GLB_EMMC2_SET             (FLASH_SYS_GLB_BASE + 0x208)
#define FLASH_SYS_GLB_EMMC3_SET             (FLASH_SYS_GLB_BASE + 0x20c)
#define FLASH_SYS_GLB_EMMC4_SET             (FLASH_SYS_GLB_BASE + 0x210)
#define FLASH_SYS_GLB_EMMC5_SET             (FLASH_SYS_GLB_BASE + 0x214)
#define FLASH_SYS_GLB_EMMC6_SET             (FLASH_SYS_GLB_BASE + 0x218)
#define FLASH_SYS_GLB_EMMC7                 (FLASH_SYS_GLB_BASE + 0x1C)
#define FLASH_SYS_GLB_EMMC7_SET             (FLASH_SYS_GLB_BASE + 0x21C)

#define FLASH_SYS_GLB_EMMC0_CLR             (FLASH_SYS_GLB_BASE + 0x400)
#define FLASH_SYS_GLB_EMMC1_CLR             (FLASH_SYS_GLB_BASE + 0x404)
#define FLASH_SYS_GLB_EMMC2_CLR             (FLASH_SYS_GLB_BASE + 0x408)
#define FLASH_SYS_GLB_EMMC3_CLR             (FLASH_SYS_GLB_BASE + 0x40c)
#define FLASH_SYS_GLB_EMMC4_CLR             (FLASH_SYS_GLB_BASE + 0x410)
#define FLASH_SYS_GLB_EMMC5_CLR             (FLASH_SYS_GLB_BASE + 0x414)
#define FLASH_SYS_GLB_EMMC6_CLR             (FLASH_SYS_GLB_BASE + 0x418)
#define FLASH_SYS_GLB_EMMC7_CLR             (FLASH_SYS_GLB_BASE + 0x41C)


/************************* clk/rst/glb [isp_sys] *******************************/
/* isp_sys_ck_rst */
#define SEN_CK_RST_CFG_BASE                 (0x11001000)

#define SEN_CK_RST_CFG_CLK_G_EB_0_SET       (SEN_CK_RST_CFG_BASE + 0x440)
#define SEN_CK_RST_CFG_CLK_G_EB_0_CLR       (SEN_CK_RST_CFG_BASE + 0x840)
#define SEN_CK_RST_CFG_SW_RST_0_SET         (SEN_CK_RST_CFG_BASE + 0x520)
#define SEN_CK_RST_CFG_SW_RST_0_CLR         (SEN_CK_RST_CFG_BASE + 0x920)
#define SEN_PINMUX_EB_SHIFT                 (12)
#define SEN_PINMUX_RST_SHIFT                (12)
#define PCLK_SEN_GPIO0_EB_SHIFT             (13)
#define CLK_SEN_GPIO0_EB_SHIFT              (14)
#define SEN_GPIO0_SW_PRST_SHIFT             (13)
#define SEN_GPIO0_SW_RST_SHIFT              (14)


/************************* clk/rst/glb [debug_sys] *******************************/
/* debug_sys_glb */
#define DEBUG_SYS_GLB_BASE                  (0x4000000)

#define DEBUG_SYS_GLB_FAB_IRQ_CTRL          (0x20)
#define DEBUG_SYS_GLB_FAB_IRQ_CTRL_SET      (0x420)
#define DEBUG_SYS_GLB_FAB_IRQ_CTRL_CLR      (0x820)
#define DEBUG_SYS_GLB_IRQ_CLR               (0x24)
#define DEBUG_SYS_GLB_IRQ_CLR_SET           (0x424)
#define DEBUG_SYS_GLB_IRQ_CLR_CLR           (0x824)
#define DEBUG_SYS_GLB_DUMMY_SW0             (0x2c)
#define DEBUG_SYS_GLB_DUMMY_SW1             (0x30)










/************************* IP [safety_island RAM] **************************/
#define SYS_OCM_BASE                        (0x200000)
#define SYS_IRAM_BASE                       (0x400000)

#define SYS_MCU0_SLV_BASE                   (0x440000)
#define SYS_MCU0_SLV_SIZE                   (0x40000)
#define SYS_MCU1_SLV_BASE                   (0x480000)
#define SYS_MCU1_SLV_SIZE                   (0x40000)
#define SYS_MCU1_SLV_TCMA_BASE              SYS_MCU1_SLV_BASE
#define SYS_MCU1_TCMA_SIZE                  (32*1024)
#define SYS_MCU1_SLV_TCMB_BASE              (SYS_MCU1_SLV_BASE + 2*SYS_MCU1_TCMA_SIZE)
#define SYS_MCU1_TCMB_SIZE                  (32*1024)

/************************* IP [safety_island gic400] **************************/
#define CONFIG_GIC0_DIST_ADDR               (0x501000)
#define CONFIG_GIC0_DIST_SIZE               (0x1000)
#define CONFIG_GIC0_CPU_ADDR                (0x502000)
#define CONFIG_GIC0_CPU_SIZE                (0x2000)
#define CONFIG_GIC1_DIST_ADDR               (0x509000)
#define CONFIG_GIC1_DIST_SIZE               (0x1000)
#define CONFIG_GIC1_CPU_ADDR                (0x50a000)
#define CONFIG_GIC1_CPU_SIZE                (0x2000)

/* interrupt_list */
#define NSEC_SAFETY_GPIO_1_IRQ              (6)
#define SEC_SAFETY_GPIO_1_IRQ               (7)
#define NSEC_SAFETY_GPIO_2_IRQ              (8)
#define SEC_SAFETY_GPIO_2_IRQ               (9)
#define NSEC_SAFETY_GPIO_3_IRQ              (10)
#define SEC_SAFETY_GPIO_3_IRQ               (11)
#define UART0_IRQ                           (14)
#define TMR32_IRQ                           (29)
#define FCU_IRQ                             (47)
#define FCU_NMI_IRQ                         (48)
#define SAFE_FAB_IRQ                        (57)
#define DEBUG_FAB_IRQ                       (66)
#define MAIN_INT_RGMII1_IMU_PPS_IRQ         (68)
#define R5F0_AXIRESP_ERR_IRQ                (69)
#define R5F1_AXIRESP_ERR_IRQ                (70)
#define MAIN_INT_GPIO_MERGE_IRQ             (73)  /* MAIN GPIO_0/4/5/6/7 nsec/sec */
#define MAIN_INT_I2C_MERGE_IRQ              (74)  /* MAIN I2C_M_0/1/4/5/6/7/8/9 */
#define MAIN_INT_UART_MERGE_IRQ             (75)  /* MAIN UART_1/2/3/4/5 */
#define MAIN_INT_LPWM_IRQ                   (76)
#define MAIN_INT_PWM0_IRQ                   (77)
#define MAIN_INT_RGMII1_IRQ                 (78)
#define MAIN_INT_SPI_MERGE_IRQ              (79)  /* MAIN SPI_M_0/5/7 and SPI_SLV_1 */
#define MAIN_INT_CAN_MERGE_IRQ              (80)  /* MAIN CAN_0/1 */


/************************* IP [safety_island uart] **************************/
#define UART0_BASE                          (0x602000)
#define UART1_BASE                          (0xe403000)


/************************* IP [safety_island tmr32] **************************/
#define TMR32_BASE                          (0x6C7000)
#define TMR32_SIZE                          (0x100)
#define TMR32_OFFSET                        (0x1000)
#define TMR32_CNT                           (8)

#define TMR32_4_BASE                        (0x6C7000)
#define TIMER_BASE                          TMR32_4_BASE


/************************* IP [safety_island remap] **************************/
#define REMAP0_BASE                         (0x53c000)
#define REMAP0_SIZE                         (0x2000)
#define REMAP1_BASE                         (0x53e000)
#define REMAP1_SIZE                         (0x1000)


/************************* IP [safety_island efuse] **************************/
#define SAFETY_EFS_CTRL_0                   (0x6C0000)
#define SAFETY_EFS_CTRL_1                   (0x6C1000)


/************************* IP [safety_island can] **************************/
/** Peripheral CAN base address */
#define CAN2_BASE                                (0x00608000UL)
#define CAN3_BASE                                (0x0060C000UL)
#define CAN4_BASE                                (0x00708000UL)
#define CAN5_BASE                                (0x0070C000UL)
#define CAN6_BASE                                (0x00710000UL)
#define CAN_BASE                           			CAN6_BASE
/************************* IP [safety_island wwdt] **************************/
#define WWDT4_BASE                          (0x6C5000)
#define WWDT5_BASE                          (0x6C6000)

/********************* IP [safety_island SPI Master] ************************/
#define SPI1_BASE                          (0x610000)
#define SPI2_BASE                          (0x611000)
#define SPI3_BASE                          (0x612000)
#define SPI4_BASE                          (0x703000)
#define SPI6_BASE                          (0x704000)
/************************* IP [safety_island qspi] **************************/
#define SAFETY_QSPI_BASE                    (0x51F000)


/************************* IP [safety_island axera_dma] **************************/
#define AXERA_DMA1_BASE                     (0x550000)


/************************* IP [safety_island axera_dma_per] **************************/
#define AXERA_DMA_PER2_BASE                 (0x551000)
#define DMAPER_SAFETY_BASE                  AXERA_DMA_PER2_BASE


/************************* IP [safety_island fcu] **************************/
#define FCU_CFG_BASE                        (0x6C4000)
#define SW_DATA0                            (FCU_CFG_BASE + 0x0)
#define SW_DATA0_SET                        (FCU_CFG_BASE + 0x4)
#define SW_DATA0_CLR                        (FCU_CFG_BASE + 0x8)
#define SW_DATA1                            (FCU_CFG_BASE + 0xC)
#define SW_DATA1_SET                        (FCU_CFG_BASE + 0x10)
#define SW_DATA1_CLR                        (FCU_CFG_BASE + 0x14)

#define SW_DATA5                            (FCU_CFG_BASE + 0x3C)
#define SW_DATA5_SET                        (FCU_CFG_BASE + 0x40)
#define SW_DATA5_CLR                        (FCU_CFG_BASE + 0x44)
#define SW_DATA6                            (FCU_CFG_BASE + 0x48)
#define SW_DATA6_SET                        (FCU_CFG_BASE + 0x4C)
#define SW_DATA6_CLR                        (FCU_CFG_BASE + 0x50)

/************************* IP [safety_island crc] **************************/
#define AXERA_SAFETY_CRC_BASE		    (0x552000)

/************************* IP [safety_island pin_reg] **************************/
#define PIN_MUX_G0_BASE                     (0x6D0000)
#define PIN_MUX_G1_BASE                     (0x6D0200)
#define PIN_MUX_G2_BASE                     (0x6D0400)
#define PIN_MUX_G3_BASE                     (0x6D0600)
#define PIN_MUX_G4_BASE                     (0x6D0800)
#define PIN_MUX_G5_BASE                     (0x6D0A00)
#define PIN_MUX_G6_BASE                     (0x6D0C00)

#define PIM_MUX_PIN_CTRL_VDET_MASK          GENMASK(8, 7)

/* G2 */
#define PIN_MUX_G2_PINCTRL                  (PIN_MUX_G2_BASE + 0x0)   /* bit[8:7] */
#define PIN_MUX_G2_PINCTRL_SET              (PIN_MUX_G2_BASE + 0x4)
#define PIN_MUX_G2_PINCTRL_CLR              (PIN_MUX_G2_BASE + 0x8)
#define PIN_MUX_G2_VDET_RO0                 (PIN_MUX_G2_BASE + 0x64)  /* bit0 */

/* G3 */
#define PIN_MUX_G3_PINCTRL                  (PIN_MUX_G3_BASE + 0x0)   /* bit[8:7] */
#define PIN_MUX_G3_PINCTRL_SET              (PIN_MUX_G3_BASE + 0x4)
#define PIN_MUX_G3_PINCTRL_CLR              (PIN_MUX_G3_BASE + 0x8)
#define PIN_MUX_G3_VDET_RO0                 (PIN_MUX_G3_BASE + 0xAC)  /* bit0 */

/* G5 */
#define PIN_MUX_G5_PINCTRL                  (PIN_MUX_G5_BASE + 0x0)   /* bit[8:7] */
#define PIN_MUX_G5_PINCTRL_SET              (PIN_MUX_G5_BASE + 0x4)
#define PIN_MUX_G5_PINCTRL_CLR              (PIN_MUX_G5_BASE + 0x8)
#define PIN_MUX_G5_CAN6_TX_SET              (PIN_MUX_G5_BASE + 0x28)  /* bit7 pull up */
#define PIN_MUX_G5_CAN6_TX_CLR              (PIN_MUX_G5_BASE + 0x2C)  /* bit7 pull up */
#define PIN_MUX_G5_CAN6_RX_SET              (PIN_MUX_G5_BASE + 0x40)  /* bit7 pull up */
#define PIN_MUX_G5_CAN6_RX_CLR              (PIN_MUX_G5_BASE + 0x44)  /* bit7 pull up */
#define PIN_MUX_G5_UART0_RX_SET             (PIN_MUX_G5_BASE + 0x100) /* bit7 pull up */
#define PIN_MUX_G5_UART0_TX_SET             (PIN_MUX_G5_BASE + 0x10C) /* bit7 pull up */
#define PIN_MUX_G5_VDET_RO0                 (PIN_MUX_G5_BASE + 0x124) /* bit0 */

/* G6 */
#define PIN_MUX_G6_PINCTRL                  (PIN_MUX_G6_BASE + 0x0)   /* bit[8:7] */
#define PIN_MUX_G6_PINCTRL_SET              (PIN_MUX_G6_BASE + 0x4)
#define PIN_MUX_G6_PINCTRL_CLR              (PIN_MUX_G6_BASE + 0x8)
#define PIN_MUX_G6_VDET_RO0                 (PIN_MUX_G6_BASE + 0xF4)  /* bit0 */


/************************* IP [safety_island gpio] **************************/
#define GPIO1_BASE                          (0x700000)
#define GPIO2_BASE                          (0x701000)
#define GPIO3_BASE                          (0x702000)
#define SAFETY_GPIO1_BASE                   GPIO1_BASE


/************************* IP [safety_island axi_iso] **************************/
#define ISO_M_10_BASE                       (0x57C000)     /* SafetyIsland OUT */
#define ISO_S_1_BASE                        (0x56C000)
#define ISO_M_9_BASE                        (0x578000)     /* SafetyIsland IN */
#define ISO_S_0_BASE                        (0x568000)
#define ISO_M_7_BASE                        (0x570000)     /* SafetyIsland CE */

/************************* IP [safety_island sw_int] **************************/
#define SW_INT_1_BASE                       (0x538000)

/************************* IP [safety_island pmu] **************************/
#define SAFETY_PMU_BASE                     (0x6D4000)

/************************* IP [safety_island hwspinlock] **************************/
#define SAFETY_HWSPINLOCK_BASE              (0x6a1000)

#define SAFETY_PMU_MCU_WAKEUP_CPU_SET       (SAFETY_PMU_BASE + 0xE4)
#define SAFETY_PMU_MCU_WAKEUP_CPU_CLR       (SAFETY_PMU_BASE + 0xE8)
#define SAFETY_MBIST_STS                    (SAFETY_PMU_BASE + 0x64)
#define SAFETY_MBIST_STS_FAIL_CNT_OFFSET    (0)
#define SAFETY_MBIST_STS_FAIL_CNT_MASK      (0x7 << SAFETY_MBIST_STS_FAIL_CNT_OFFSET)
#define SAFETY_MBIST_STS_CTRL_FAIL_OFFSET   (4)
#define SAFETY_MBIST_STS_CTRL_FAIL_MASK     (0x3 << SAFETY_MBIST_STS_CTRL_FAIL_OFFSET)



/************************* IP [Main_Domain RAM] **************************/
#define SYS_NPU_OCM_BASE                    (0x14000000)


/************************* IP [Main_Domain axi_iso] **************************/
#define ISO_M_2_BASE                        (0xC01C000)    /* flash sys */
#define ISO_M_3_BASE                        (0xE01C000)    /* Periphe sys */
#define ISO_M_4_BASE                        (0x10004000)   /* isp sys */
#define ISO_M_5_BASE                        (0x12010000)   /* mm sys */
#define ISO_M_6_BASE                        (0x16010000)   /* vpu sys */


/************************* IP [flash_sys ospi] **************************/
#define FLASH_SYS_OSPI_BASE                 (0xC040000)


/************************* IP [flash_sys axera_dma_per] **************************/
#define AXERA_DMA_PER0_BASE                 (0xC014000)
#define DMAPER_FLASH_BASE                   AXERA_DMA_PER0_BASE


/************************* IP [periph_sys axera_dma_per] **************************/
#define AXERA_DMA_PER1_BASE                 (0xE00D000)
#define DMAPER_PERIPH_BASE                  AXERA_DMA_PER1_BASE


/************************* IP [periph_sys pin_reg] **************************/
#define PIN_MUX_G7_BASE                     (0xE402000)
#define PIN_MUX_G11_BASE                    (0xE402200)

/* G7 */
#define PIN_MUX_G7_PINCTRL                  (PIN_MUX_G7_BASE + 0x0)  /* bit[8:7] */
#define PIN_MUX_G7_PINCTRL_SET              (PIN_MUX_G7_BASE + 0x4)
#define PIN_MUX_G7_PINCTRL_CLR              (PIN_MUX_G7_BASE + 0x8)
#define PIN_MUX_G7_VDET_RO0                 (PIN_MUX_G7_BASE + 0xF4) /* bit0 */

/* G11 */
#define PIN_MUX_G11_PINCTRL                 (PIN_MUX_G11_BASE + 0x0) /* bit[8:7] */
#define PIN_MUX_G11_PINCTRL_SET             (PIN_MUX_G11_BASE + 0x4)
#define PIN_MUX_G11_PINCTRL_CLR             (PIN_MUX_G11_BASE + 0x8)
#define PIN_MUX_G11_VDET_RO0                (PIN_MUX_G11_BASE + 0xD0) /* bit0 */


/************************* IP [flash_sys pin_reg] **************************/
#define PIN_MUX_G8_BASE                     (0xC016000)
#define PIN_MUX_G9_BASE                     (0xC017000)

/* G8 */
#define PIN_MUX_G8_PINCTRL                  (PIN_MUX_G8_BASE + 0x0) /* bit[8:7] */
#define PIN_MUX_G8_PINCTRL_SET              (PIN_MUX_G8_BASE + 0x4)
#define PIN_MUX_G8_PINCTRL_CLR              (PIN_MUX_G8_BASE + 0x8)
#define PIN_MUX_G8_PAD_RO0                  (PIN_MUX_G8_BASE + 0x54)
#define PIN_MUX_G8_VDET_RO0                 (PIN_MUX_G8_BASE + 0x64) /* bit0 */
#define PIN_MUX_G8_SD_CMD_SET               (PIN_MUX_G8_BASE + 0x28)
#define PIN_MUX_G8_SD_CMD_CLR               (PIN_MUX_G8_BASE + 0x2C)
#define PIN_MUX_G8_SD_DAT0_SET              (PIN_MUX_G8_BASE + 0x10)
#define PIN_MUX_G8_SD_DAT0_CLR              (PIN_MUX_G8_BASE + 0x14)
#define PIN_MUX_G8_SD_DAT1_SET              (PIN_MUX_G8_BASE + 0x1C)
#define PIN_MUX_G8_SD_DAT1_CLR              (PIN_MUX_G8_BASE + 0x20)
#define PIN_MUX_G8_SD_DAT2_SET              (PIN_MUX_G8_BASE + 0x4C)
#define PIN_MUX_G8_SD_DAT2_CLR              (PIN_MUX_G8_BASE + 0x50)
#define PIN_MUX_G8_SD_DAT3_SET              (PIN_MUX_G8_BASE + 0x40)
#define PIN_MUX_G8_SD_DAT3_CLR              (PIN_MUX_G8_BASE + 0x44)

/* G9 */
#define PIN_MUX_G9_PINCTRL                  (PIN_MUX_G9_BASE + 0x0) /* bit[8:7] */
#define PIN_MUX_G9_PINCTRL_SET              (PIN_MUX_G9_BASE + 0x4)
#define PIN_MUX_G9_PINCTRL_CLR	            (PIN_MUX_G9_BASE + 0x8)
#define PIN_MUX_G9_PAD_RO0                  (PIN_MUX_G9_BASE + 0x9C)
#define PIN_MUX_G9_VDET_RO0                 (PIN_MUX_G9_BASE + 0xAC) /* bit0 */
#define PIN_MUX_G9_EMMC_CMD_SET             (PIN_MUX_G9_BASE + 0x64)
#define PIN_MUX_G9_EMMC_CMD_CLR             (PIN_MUX_G9_BASE + 0x68)
#define PIN_MUX_G9_EMMC_DAT0_SET            (PIN_MUX_G9_BASE + 0x94)
#define PIN_MUX_G9_EMMC_DAT0_CLR            (PIN_MUX_G9_BASE + 0x98)
#define PIN_MUX_G9_EMMC_DAT1_SET            (PIN_MUX_G9_BASE + 0x7C)
#define PIN_MUX_G9_EMMC_DAT1_CLR            (PIN_MUX_G9_BASE + 0x80)
#define PIN_MUX_G9_EMMC_DAT2_SET            (PIN_MUX_G9_BASE + 0x58)
#define PIN_MUX_G9_EMMC_DAT2_CLR            (PIN_MUX_G9_BASE + 0x5C)
#define PIN_MUX_G9_EMMC_DAT3_SET            (PIN_MUX_G9_BASE + 0x88)
#define PIN_MUX_G9_EMMC_DAT3_CLR            (PIN_MUX_G9_BASE + 0x8C)
#define PIN_MUX_G9_EMMC_CLK_SET             (PIN_MUX_G9_BASE + 0x70)
#define PIN_MUX_G9_EMMC_CLK_CLR             (PIN_MUX_G9_BASE + 0x74)
#define PIN_MUX_G9_EMMC_DAT4_SET            (PIN_MUX_G9_BASE + 0x4C)
#define PIN_MUX_G9_EMMC_DAT4_CLR            (PIN_MUX_G9_BASE + 0x50)
#define PIN_MUX_G9_EMMC_DAT5_SET            (PIN_MUX_G9_BASE + 0x34)
#define PIN_MUX_G9_EMMC_DAT5_CLR            (PIN_MUX_G9_BASE + 0x38)
#define PIN_MUX_G9_EMMC_DAT6_SET            (PIN_MUX_G9_BASE + 0x28)
#define PIN_MUX_G9_EMMC_DAT6_CLR            (PIN_MUX_G9_BASE + 0x2C)
#define PIN_MUX_G9_EMMC_DAT7_SET            (PIN_MUX_G9_BASE + 0x10)
#define PIN_MUX_G9_EMMC_DAT7_CLR            (PIN_MUX_G9_BASE + 0x14)
#define PIN_MUX_G9_EMMC_DS_SET              (PIN_MUX_G9_BASE + 0x1C)
#define PIN_MUX_G9_EMMC_DS_CLR              (PIN_MUX_G9_BASE + 0x20)
#define PIN_MUX_G9_EMMC_RESET_N_SET         (PIN_MUX_G9_BASE + 0x40)
#define PIN_MUX_G9_EMMC_RESET_N_CLR         (PIN_MUX_G9_BASE + 0x44)


/************************* IP [flash_sys pin_reg] **************************/
#define PIN_MUX_G10_BASE                    (0x11008000)
#define PIN_MUX_G12_BASE                    (0x11009000)
#define PIN_MUX_G13_BASE                    (0x1100A000)

/* G10 */
#define PIN_MUX_G10_PINCTRL                 (PIN_MUX_G10_BASE + 0x0)  /* bit[8:7] */
#define PIN_MUX_G10_PINCTRL_SET             (PIN_MUX_G10_BASE + 0x4)
#define PIN_MUX_G10_PINCTRL_CLR             (PIN_MUX_G10_BASE + 0x8)
#define PIN_MUX_G10_VDET_RO0                (PIN_MUX_G10_BASE + 0xD0) /* bit0 */


/************************* IP [periph_sys gpio] **************************/
#define GPIO4_BASE                          (0xE400000)
#define GPIO5_BASE                          (0xE401000)


/************************* IP [flash_sys gpio] **************************/
#define GPIO6_BASE                          (0xC015000)


/************************* IP [isp_sys gpio] **************************/
#define GPIO0_BASE                          (0x11006000)
#define GPIO7_BASE                          (0x11007000)


/************************* IP [common_sys pmu] **************************/
#define COMMON_SYS_PMU_BASE                 (0x6000000)
#define COMMON_SYS_PMU_GLB_BASE             (COMMON_SYS_PMU_BASE + 0x80000)
#define COMMON_SYS_PMU_PWR_STATE            (0x8)
#define COMMON_SYS_PMU_PD_STATUS            (0x3c)

#define MAIN_BIST_CTRL_REG                  (COMMON_SYS_PMU_BASE + 0x0)
#define MAIN_LBIST_CNT                      (MAIN_BIST_CTRL_REG + 0x4)
#define MAIN_LBIST_FAIL_CNT_OFFSET          (0)
#define MAIN_LBIST_FAIL_CNT_MASK            (0xFF << MAIN_LBIST_FAIL_CNT_OFFSET)
#define MAIN_MBIST_STS                      (MAIN_BIST_CTRL_REG + 0xc)
#define MAIN_MBIST_STS_FAIL_CNT_OFFSET      (0)
#define MAIN_MBIST_STS_FAIL_CNT_MASK        (0xFF << MAIN_MBIST_STS_FAIL_CNT_OFFSET)
#define MAIN_MBIST_STS_CTRL_FAIL_OFFSET     (9)
#define MAIN_MBIST_STS_CTRL_FAIL_MASK       (0x3F << MAIN_MBIST_STS_CTRL_FAIL_OFFSET)


/************************* IP [common_sys sw_int] **************************/
#define SW_INT_0_BASE                       (0x610C000)
#define SW_INT_RAW_OFFSET                   (0xC)
#define SW_INT_BANK_SIZE                    (0x40)

/************************* IP [axera thm_ctrl] **************************/
#define AX_THM_CTRL_BASE                    (0x6C3000)

/************************* IP [main  can] **************************/

#define CAN0_BASE                                (0x0E403000U)
#define CAN1_BASE                                (0x0E41C000U)

#endif
