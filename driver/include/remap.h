#ifndef __REMAP_H__
#define __REMAP_H__

#include "cmn.h"

/********************* remap ip : axi_addr_remap_0(dyn) for core0 **************************************************************************************/
#define REMAP_REGION_SETTING_BASE			(REMAP0_BASE + 0x0)
#define REMAP_SHADOW_REGION_BASE			(REMAP0_BASE + 0x800)
#define REMAP_GLB_CFG_BASE					(REMAP0_BASE + 0x1000)

typedef enum  {
	REMAP_REGION_0 = 0,
	REMAP_REGION_1,
	REMAP_REGION_2,
	REMAP_REGION_3,
	REMAP_REGION_MAX
} REMAP_REGION_INDEX;

/* REMAP_REGION_SETTING_BASE regs offset */
#define REGION_SA_(index)					(0x0 + (index*0x10))
#define REGION_SIZE_(index)					(0x4 + (index*0x10))
#define REGION_DST_SA_(index)				(0x8 + (index*0x10))
#define REGION_EN_(index)					(0xc + (index*0x10))

/* REMAP_SHADOW_REGION_BASE  regs offset */
#define SHADOW_REGION_SA_(index)			(0x0 + (index*0x10))
#define SHADOW_REGION_SIZE_(index)			(0x4 + (index*0x10))
#define SHADOW_REGION_DST_SA_(index)		(0x8 + (index*0x10))
#define SHADOW_REGION_EN_(index)			(0xc + (index*0x10))

/* REMAP_GLB_CFG_BASE        regs offset */
#define CFG_IRQ_CLR							(0x0)
#define CFG_IRQ_MSK							(0x4)
#define CFG_IRQ_RAW_STS						(0x8)
#define CFG_IRQ_MSK_STS						(0xC)
#define CFG_OVERLAP_REGION_REG0				(0x10)
#define CFG_OVERLAP_REGION_REG1				(0x14)
#define CFG_OVERLAP_REGION_REG2				(0x18)
#define CFG_OVERLAP_REGION_REG3				(0x1C)
#define CFG_OVERSIZE_REGION_REG0			(0x20)
#define CFG_OVERSIZE_REGION_REG1			(0x24)
#define CFG_OVERSIZE_REGION_REG2			(0x28)
#define CFG_OVERSIZE_REGION_REG3			(0x2C)
#define CFG_DEFAULT_ADDR_4KB_PAGE			(0x30)

#define CFG_HW_CFG_PARAM0					(0x34)
#define CFG_HW_CFG_PARAM1					(0x38)
#define CFG_FAULT_REG						(0x3C)
#define CFG_CFG_REG							(0x40)

#define CFG_IRQ_MSK_SET						(0x104)
#define CFG_FAULT_REG_SET					(0x13C)
#define CFG_CFG_REG_SET						(0x140)

#define CFG_IRQ_MSK_CLR						(0x204)
#define CFG_FAULT_REG_CLR					(0x23C)
#define CFG_CFG_REG_CLR						(0x240)

/* REGION_EN_(index) reg bit field */
#define REMAP_REGION_EN_SET					(1 << 0)

/* CFG_CFG_REG reg bit field */
#define REMAP_HSK_THRESH_MASK				(0xff00)
#define REMAP_HSK_THRESH_SHIFT				(8U)

/* CFG_CFG_REG_SET reg bit field */
#define REMAP_HSK_EN_SET					(1 << 0)

/* CFG_CFG_REG_CLR reg bit field */
#define REMAP_HSK_EN_CLR					(1 << 0)


int core0_config_remap0(REMAP_REGION_INDEX index, u32 src_addr, u32 size, u64 dst_addr);


/********************* remap ip : axi_addr_remap_1 for core1 **************************************************************************************/
#define REMAP1_REGION_SETTING_BASE			(REMAP1_BASE + 0x0)
#define REMAP1_GLB_CFG_BASE					(REMAP1_BASE + 0x800)

typedef enum  {
	REMAP1_REGION_0 = 0,
	REMAP1_REGION_1,
	REMAP1_REGION_2,
	REMAP1_REGION_3,
	REMAP1_REGION_MAX
} REMAP1_REGION_INDEX;

/* REMAP1_REGION_SETTING_BASE regs offset */
#define REMAP1_REGION_SA_(index)					(0x0 + (index*0x10))
#define REMAP1_REGION_SIZE_(index)					(0x4 + (index*0x10))
#define REMAP1_REGION_DST_SA_(index)				(0x8 + (index*0x10))
#define REMAP1_REGION_EN_(index)					(0xc + (index*0x10))

/* REMAP1_GLB_CFG_BASE        regs offset */
#define REMAP1_CFG_IRQ_CLR							(0x0)
#define REMAP1_CFG_IRQ_MSK							(0x4)
#define REMAP1_CFG_IRQ_RAW_STS						(0x8)
#define REMAP1_CFG_IRQ_MSK_STS						(0xC)
#define REMAP1_CFG_OVERLAP_REGION_REG0				(0x10)
#define REMAP1_CFG_OVERLAP_REGION_REG1				(0x14)
#define REMAP1_CFG_OVERLAP_REGION_REG2				(0x18)
#define REMAP1_CFG_OVERLAP_REGION_REG3				(0x1C)
#define REMAP1_CFG_OVERSIZE_REGION_REG0				(0x20)
#define REMAP1_CFG_OVERSIZE_REGION_REG1				(0x24)
#define REMAP1_CFG_OVERSIZE_REGION_REG2				(0x28)
#define REMAP1_CFG_OVERSIZE_REGION_REG3				(0x2C)

#define REMAP1_CFG_AUTO_GATE_PCLK					(0x30)
#define REMAP1_CFG_DEFAULT_ADDR_4KB_PAGE			(0x34)

#define REMAP1_CFG_HW_CFG_PARAM						(0x38)

#define REMAP1_CFG_IRQ_CLR_SET						(0x100)
#define REMAP1_CFG_IRQ_MSK_SET						(0x104)
#define REMAP1_CFG_IRQ_MSK_CLR						(0x204)

/* REMAP1_REGION_EN_(index) reg bit field */
#define REMAP1_REGION_EN_SET						(1 << 0)


int core0_config_remap1(REMAP1_REGION_INDEX index, u32 src_addr, u32 size, u64 dst_addr);



/********************* Further encapsulation of the interface for remap0(for core1) and remap1(for core1)******************************************/
#ifdef PRODUCT_SBL
typedef enum  {
	REMAP_FUNC_IPC_RUN = 0,
	REMAP_FUNC_DDR_BIN_RUN,
	REMAP_FUNC_DDR_BIN_BOOT,
	REMAP_FUNC_REMAP1_REGION_MAX
} REMAP_FUNC_TYPE;

int config_remap_func(REMAP_FUNC_TYPE remap_func, u32 core_index, u64 phy_addr, u32 remap_size);
#endif

typedef struct {
	u64 phy_addr;
	u32 virt_addr;
	u32 remap_size;
}REMAP_REGION_CFG;

typedef struct {
	REMAP_REGION_CFG remap_cfg_core0[REMAP_REGION_MAX];
	REMAP_REGION_CFG remap_cfg_core1[REMAP1_REGION_MAX];
}REMAP_CFG_MNG;

u64 remap_virt_to_phy_boot(u32 virt_addr);
u32 remap_phy_to_virt_boot(u64 phy_addr);

#ifdef PRODUCT_SBL
extern REMAP_CFG_MNG remap_cfg_mng_boot;
extern REMAP_CFG_MNG remap_cfg_mng_transfer;
#endif

#endif
