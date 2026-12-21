#include "remap.h"
#include "printf.h"
#include "core.h"


/********************* remap ip : axi_addr_remap_0(dyn) for core0 **************************************************************************************/

int core0_config_remap0(REMAP_REGION_INDEX index, u32 src_addr, u32 size, u64 dst_addr)
{
	u32 data = 0, addr = 0, i = 0;
	u32 region_sa = 0, region_size = 0, region_dst_sa = 0, region_en = 0;
	u32 region_sa_rb = 0, region_size_rb = 0, region_dst_sa_rb = 0, region_en_rb = 0;
	u32 hsk_thresh = 0;
	ulong flags = 0;

	if((src_addr & GENMASK(11, 0)) || (size & GENMASK(11, 0))) {
		return -EINVAL;
	}
	if(dst_addr & GENMASK_ULL(11, 0)) {
		return -EINVAL;
	}

	/*init  Safety remap0 ip clk/rst  */
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3;
	data = readl(addr);
	if(!(data & BIT(14))) {
		data = data | BIT(14);
		writel(data, addr);
	}
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
	data = readl(addr);
	if(data & BIT(22)) {
		data &= ~BIT(22);
		writel(data, addr);
	}

	/* clean cache to before exited region */
	data = armR5ReadSCTLRReg();
	region_en_rb = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_EN_(index));
	if((data & BIT(2)) && (REMAP_REGION_EN_SET == region_en_rb)) {
		region_sa_rb   = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_SA_(index));
		region_sa_rb   = region_sa_rb<<12U;
		region_size_rb = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_SIZE_(index));
		region_size_rb = (region_size_rb + 1U)<<12U;

		//printf("\n[Debug]: cache clean -- SCTLR=0x%x region_en_rb=0x%x region_sa_rb=0x%x region_size_rb=0x%x\n", data, region_en_rb, region_sa_rb, region_size_rb);
		for(addr = region_sa_rb; addr < (region_sa_rb + region_size_rb); addr+=32) {
			cache_clean((void *)addr, 32);
		}
	}

	/*1. configure region regs */
	region_sa     = src_addr>>12U;
	region_size   = (size>>12U) - 1U;
	region_dst_sa = dst_addr>>12ULL;
	region_en     = REMAP_REGION_EN_SET;
	writel(region_sa,     REMAP_REGION_SETTING_BASE + REGION_SA_(index));
	writel(region_size,   REMAP_REGION_SETTING_BASE + REGION_SIZE_(index));
	writel(region_dst_sa, REMAP_REGION_SETTING_BASE + REGION_DST_SA_(index));
	writel(region_en,     REMAP_REGION_SETTING_BASE + REGION_EN_(index));

	/*2. diable irq */
	flags = local_irq_save();

	/*3. hsk en set */
	writel(REMAP_HSK_EN_SET, REMAP_GLB_CFG_BASE + CFG_CFG_REG_SET);

	/*4. wfe loop*/
	data = readl(REMAP_GLB_CFG_BASE + CFG_CFG_REG);
	hsk_thresh = (data & REMAP_HSK_THRESH_MASK) >> REMAP_HSK_THRESH_SHIFT;
	for(i = 0; i < hsk_thresh*3; i++)
	{
		asm volatile("wfe" : : :);
	}
	asm volatile("ISB" : : :);

	/*5. hsk en clr */
	writel(REMAP_HSK_EN_CLR, REMAP_GLB_CFG_BASE + CFG_CFG_REG_CLR);

	/*6. enable irq */
	local_irq_restore(flags);

	/*7. check shadow region  */
	region_sa_rb     = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_SA_(index));
	region_size_rb   = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_SIZE_(index));
	region_dst_sa_rb = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_DST_SA_(index));
	region_en_rb     = readl(REMAP_SHADOW_REGION_BASE + SHADOW_REGION_EN_(index));
	if((region_sa != region_sa_rb) || (region_size != region_size_rb) || (region_dst_sa != region_dst_sa_rb) || (region_en != region_en_rb)) {
		printf("\nFAIL: Remap shadow check   sa 0x%x -> 0x%x, size 0x%x -> 0x%x, dst_sa 0x%x -> 0x%x, en 0x%x -> 0x%x \n",
				region_sa, region_sa_rb, region_size, region_size_rb, region_dst_sa, region_dst_sa_rb, region_en, region_en_rb);
		return -EPERM;
	}

	/* invalid cache to current configure region */
	data = armR5ReadSCTLRReg();
	if(data & BIT(2)) {
		region_sa_rb   = region_sa_rb<<12U;
		region_size_rb = (region_size_rb + 1U)<<12U;

		//printf("\n[Debug]: cache invalid -- SCTLR=0x%x region_en_rb=0x%x region_sa_rb=0x%x region_size_rb=0x%x\n", data, region_en_rb, region_sa_rb, region_size_rb);
		for(addr = region_sa_rb; addr < (region_sa_rb + region_size_rb); addr+=32) {
			cache_inval((void *)addr, 32);
		}
	}

	return 0;
}


/********************* remap ip : axi_addr_remap_1 for core1 **************************************************************************************/


int core0_config_remap1(REMAP1_REGION_INDEX index, u32 src_addr, u32 size, u64 dst_addr)
{
	u32 data = 0, addr = 0;
	u32 region_sa = 0, region_size = 0, region_dst_sa = 0, region_en = 0;

	if((src_addr & GENMASK(11, 0)) || (size & GENMASK(11, 0))) {
		return -EINVAL;
	}
	if(dst_addr & GENMASK_ULL(11, 0)) {
		return -EINVAL;
	}

	/*init  Safety remap1 ip  clk/rst  */
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3;
	data = readl(addr);
	if(!(data & BIT(15))) {
		data = data | BIT(15);
		writel(data, addr);
	}
	addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3;
	data = readl(addr);
	if(data & BIT(23)) {
		data &= ~BIT(23);
		writel(data, addr);
	}

	/*1. configure region regs */
	region_sa     = src_addr>>12U;
	region_size   = (size>>12U) - 1U;
	region_dst_sa = dst_addr>>12ULL;
	region_en     = REMAP1_REGION_EN_SET;
	writel(region_sa,     REMAP1_REGION_SETTING_BASE + REMAP1_REGION_SA_(index));
	writel(region_size,   REMAP1_REGION_SETTING_BASE + REMAP1_REGION_SIZE_(index));
	writel(region_dst_sa, REMAP1_REGION_SETTING_BASE + REMAP1_REGION_DST_SA_(index));
	writel(region_en,     REMAP1_REGION_SETTING_BASE + REMAP1_REGION_EN_(index));

	return 0;
}


/********************* Further encapsulation of the interface for remap0(for core1) and remap1(for core1)******************************************/
#ifdef PRODUCT_SBL
REMAP_CFG_MNG remap_cfg_mng_boot = {0};
REMAP_CFG_MNG remap_cfg_mng_transfer = {0};

int config_remap_func(REMAP_FUNC_TYPE remap_func, u32 core_index, u64 phy_addr, u32 remap_size)
{
	int ret = 0;
	u32 region_idx = 0;
	u32 virt_addr  = 0;
	REMAP_REGION_CFG *remap_regn_cfg_boot = NULL;
	REMAP_REGION_CFG *remap_regn_cfg_transfer = NULL;

	if((0 != core_index) && (1 != core_index)) {
		printf("config remap para core_index%d error\n", core_index);
		return -1;
	}

	if(0 == core_index) {
		switch(remap_func) {
			case REMAP_FUNC_IPC_RUN:
				region_idx = CONFIG_REMAP_CORE0_IPC_REGION;
				virt_addr  = CONFIG_REMAP_CORE0_IPC_VIRT_ADDR;
				remap_regn_cfg_transfer = &(remap_cfg_mng_transfer.remap_cfg_core0[region_idx]);
				break;
			case REMAP_FUNC_DDR_BIN_RUN:
				region_idx = CONFIG_REMAP_CORE0_RUN_IMG_REGION;
				virt_addr  = CONFIG_REMAP_CORE0_RUN_IMG_VIRT_ADDR;
				remap_regn_cfg_boot = &(remap_cfg_mng_boot.remap_cfg_core0[region_idx]);
				remap_regn_cfg_transfer = &(remap_cfg_mng_transfer.remap_cfg_core0[region_idx]);
				break;
			case REMAP_FUNC_DDR_BIN_BOOT:
				region_idx = CONFIG_REMAP_CORE0_LOAD_IMG_REGION;
				virt_addr  = CONFIG_REMAP_CORE0_LOAD_IMG_VIRT_ADDR;
				remap_regn_cfg_boot = &(remap_cfg_mng_boot.remap_cfg_core0[region_idx]);
				break;
			default:
				printf("config remap core%d para remap_func %d error\n", core_index, remap_func);
				return -1;
		}
		ret = core0_config_remap0(region_idx, virt_addr, remap_size, phy_addr);
		if(0 != ret) {
			printf("config Remap0 failed ret %d\n", ret);
			return -EINVAL;
		}
	} else {
		switch(remap_func) {
			case REMAP_FUNC_IPC_RUN:
				region_idx = CONFIG_REMAP_CORE1_IPC_REGION;
				virt_addr  = CONFIG_REMAP_CORE1_IPC_VIRT_ADDR;
				remap_regn_cfg_transfer = &(remap_cfg_mng_transfer.remap_cfg_core1[region_idx]);
				break;
			case REMAP_FUNC_DDR_BIN_RUN:
				region_idx = CONFIG_REMAP_CORE1_RUN_IMG_REGION;
				virt_addr  = CONFIG_REMAP_CORE1_RUN_IMG_VIRT_ADDR;
				remap_regn_cfg_boot = &(remap_cfg_mng_boot.remap_cfg_core1[region_idx]);
				remap_regn_cfg_transfer = &(remap_cfg_mng_transfer.remap_cfg_core1[region_idx]);
				break;
			case REMAP_FUNC_DDR_BIN_BOOT:
				region_idx = CONFIG_REMAP_CORE1_LOAD_IMG_REGION;
				virt_addr  = CONFIG_REMAP_CORE1_LOAD_IMG_VIRT_ADDR;
				remap_regn_cfg_boot = &(remap_cfg_mng_boot.remap_cfg_core1[region_idx]);
				break;
			default:
				printf("config remap core%d para remap_func %d error\n", core_index, remap_func);
				return -1;
		}
		ret = core0_config_remap1(region_idx, virt_addr, remap_size, phy_addr);
		if(0 != ret) {
			printf("config Remap1 failed ret %d\n", ret);
			return -EINVAL;
		}
	}
	if(NULL != remap_regn_cfg_boot) {
		remap_regn_cfg_boot->phy_addr   = phy_addr;
		remap_regn_cfg_boot->virt_addr  = virt_addr;
		remap_regn_cfg_boot->remap_size = remap_size;
	}
	if(NULL != remap_regn_cfg_transfer) {
		remap_regn_cfg_transfer->phy_addr   = phy_addr;
		remap_regn_cfg_transfer->virt_addr  = virt_addr;
		remap_regn_cfg_transfer->remap_size = remap_size;
	}
	debug("config remap_func %d remap%d phy_addr 0x%x%08x remap_size 0x%x ok\n", remap_func, core_index, (u32)((phy_addr>>32)&0xffffffff), (u32)(phy_addr&0xffffffff), remap_size);

	return 0;
}
#endif

u64 remap_virt_to_phy_boot(u32 virt_addr)
{
	u64 phy_addr = 0;
	u32 core_index = 0;
	REMAP_REGION_CFG *remap_regn_cfg = NULL;
	int i = 0;

	/* TCM conditions */
	if(virt_addr < 0x20000) {
		if(0 == GetCoreID()) {
			phy_addr = (u64)(virt_addr + SYS_MCU0_SLV_BASE);
		} else {
			phy_addr = (u64)(virt_addr + SYS_MCU1_SLV_BASE);
		}
		return phy_addr;
	}

	/* !(Remap Reserverd) conditions */
	if(virt_addr < 0x40000000 || virt_addr >= 0xffff0000) {
		return (u64)virt_addr;
	}

	core_index = GetCoreID();
	if((0 != core_index) && (1 != core_index)) {
		printf("remap_virt_to_phy_boot core_index%d error\n", core_index);
		return 0;
	}
	if(0 == core_index) {
		for(i = 0; i< REMAP_REGION_MAX; i++) {
			#ifdef PRODUCT_SBL
			remap_regn_cfg = &(remap_cfg_mng_boot.remap_cfg_core0[i]);
			#endif
			if(NULL == remap_regn_cfg) {
				goto remap_vtp_exit;
			}
			if(0 != remap_regn_cfg->remap_size) {
				if((virt_addr >= remap_regn_cfg->virt_addr) && (virt_addr < (remap_regn_cfg->virt_addr + remap_regn_cfg->remap_size))) {
					phy_addr = remap_regn_cfg->phy_addr + (virt_addr - remap_regn_cfg->virt_addr);
					return phy_addr;
				}
			}
		}
	} else {
		for(i = 0; i< REMAP1_REGION_MAX; i++) {
			#ifdef PRODUCT_SBL
			remap_regn_cfg = &(remap_cfg_mng_boot.remap_cfg_core1[i]);
			#endif
			if(NULL == remap_regn_cfg) {
				goto remap_vtp_exit;
			}
			if(0 != remap_regn_cfg->remap_size) {
				if((virt_addr >= remap_regn_cfg->virt_addr) && (virt_addr < (remap_regn_cfg->virt_addr + remap_regn_cfg->remap_size))) {
					phy_addr = remap_regn_cfg->phy_addr + (virt_addr - remap_regn_cfg->virt_addr);
					return phy_addr;
				}
			}
		}
	}

remap_vtp_exit:
	printf("remap_virt_to_phy_boot not find match region\n");
	return 0;
}

u32 remap_phy_to_virt_boot(u64 phy_addr)
{
	u32 virt_addr = 0;
	u32 core_index = 0;
	REMAP_REGION_CFG *remap_regn_cfg = NULL;
	int i = 0;

	/* TCM conditions */
	if((phy_addr >= SYS_MCU0_SLV_BASE) && (phy_addr < (SYS_MCU1_SLV_BASE + SYS_MCU1_SLV_SIZE))) {
		if(phy_addr < SYS_MCU1_SLV_BASE) {
			virt_addr = (u32)(phy_addr - SYS_MCU0_SLV_BASE);
		} else {
			virt_addr = (u32)(phy_addr - SYS_MCU1_SLV_BASE);
		}
		return (u32)virt_addr;
	}

	/* !(DDR) conditions */
	if(phy_addr < 0x100000000) {
		return (u32)phy_addr;
	}

	core_index = GetCoreID();
	if((0 != core_index) && (1 != core_index)) {
		printf("remap_phy_to_virt_boot core_index%d error\n", core_index);
		return 0;
	}
	if(0 == core_index) {
		for(i = 0; i< REMAP_REGION_MAX; i++) {
			#ifdef PRODUCT_SBL
			remap_regn_cfg = &(remap_cfg_mng_boot.remap_cfg_core0[i]);
			#endif
			if(NULL == remap_regn_cfg) {
				goto remap_ptv_exit;
			}
			if(0 != remap_regn_cfg->remap_size) {
				if((phy_addr >= remap_regn_cfg->phy_addr) && (phy_addr < (remap_regn_cfg->phy_addr + remap_regn_cfg->remap_size))) {
					virt_addr = remap_regn_cfg->virt_addr + (phy_addr - remap_regn_cfg->phy_addr);
					return virt_addr;
				}
			}
		}
	} else {
		for(i = 0; i< REMAP1_REGION_MAX; i++) {
			#ifdef PRODUCT_SBL
			remap_regn_cfg = &(remap_cfg_mng_boot.remap_cfg_core1[i]);
			#endif
			if(NULL == remap_regn_cfg) {
				goto remap_ptv_exit;
			}
			if(0 != remap_regn_cfg->remap_size) {
				if((phy_addr >= remap_regn_cfg->phy_addr) && (phy_addr < (remap_regn_cfg->phy_addr + remap_regn_cfg->remap_size))) {
					virt_addr = remap_regn_cfg->virt_addr + (phy_addr - remap_regn_cfg->phy_addr);
					return virt_addr;
				}
			}
		}
	}

remap_ptv_exit:
	printf("remap_phy_to_virt_boot not find match region\n");
	return 0;
}