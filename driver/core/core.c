#include "core.h"

void local_irq_enable(void)
{
	asm volatile(
		"	cpsie i			@ arch_local_irq_enable"
		:
		:
		: "memory", "cc");
}
void local_irq_disable(void)
{
	asm volatile(
		"	cpsid i			@ arch_local_irq_disable"
		:
		:
		: "memory", "cc");
}

unsigned long local_irq_save(void)
{
	unsigned long flags;

	asm volatile(
		"	mrs	%0, cpsr	@ arch_local_irq_save\n"
		"	cpsid	i"
		: "=r" (flags) : : "memory", "cc");
	return flags;
}

void local_irq_restore(unsigned long flags)
{
	asm volatile(
		"	msr	cpsr_c, %0	@ local_irq_restore"
		:
		: "r" (flags)
		: "memory", "cc");
}


void cache_clean(const void * addr, u32 size)
{
	u32 i, firstAddr, lastAddr;
	u32 cacheLineSize = armR5CacheGetDcacheLineSize();

	/* Calculate the last address */
	lastAddr = (u32) addr + size;

	/* find the first address for cache clean */
	firstAddr = (u32 ) addr & ~(cacheLineSize -1U);

	for (i = firstAddr; i < lastAddr; i+=cacheLineSize)
	{
		/* clean single entry in DCache to PoC */
		armR5CacheCleanDcacheMva(i);
	}

	return;
}

void cache_inval(const void * addr, u32 size)
{
	u32 i, firstAddr, lastAddr;
	u32 cacheLineSize = armR5CacheGetDcacheLineSize();

	/* Calculate the last address */
	lastAddr = (u32) addr + size;

	/* find the first address for cache invalidate */
	firstAddr = (u32 ) addr & ~(cacheLineSize -1U);

	for (i = firstAddr; i < lastAddr; i+=cacheLineSize)
	{
		/* invalidate single entry in DCache */
		armR5CacheInvalidateDcacheMva(i);
	}

	return;
}

void cache_clean_inval(const void * addr, u32 size)
{
	u32 i, firstAddr, lastAddr;
	u32 cacheLineSize = armR5CacheGetDcacheLineSize();

	/* Calculate the last address */
	lastAddr = (u32) addr + size;

	/* find the first address for cache clean and invalidate */
	firstAddr = (u32 ) addr & ~(cacheLineSize -1U);

	for (i = firstAddr; i < lastAddr; i+=cacheLineSize)
	{
		/* clean and invalidate single entry in DCache to PoC */
		armR5CacheCleanInvalidateDcacheMva(i);
	}

	return;
}




int MpuCfgRegion(ArmR5MpuRegionCfg *mpuRegionCfg)
{
	u32 regionNum = 0, baseAddrRegVal = 0, sizeRegVal = 0, accessCtrlRegVal = 0;

	if(NULL == mpuRegionCfg) {
		return -EFAULT;
	}

	if( mpuRegionCfg->regionId >= armR5MpuGetNumRegions()) {
		return -EINVAL;
	}

	if(ARM_R5_MPU_REGION_SIZE_4GB == mpuRegionCfg->size) {
		if(0x0 != mpuRegionCfg->baseAddr) {
			return -EINVAL;
		}
	} else if(0 != ((mpuRegionCfg->baseAddr) % (1U << (1U + mpuRegionCfg->size)))) {
		return -EINVAL;
	}

	regionNum      = mpuRegionCfg->regionId;
	baseAddrRegVal = mpuRegionCfg->baseAddr;

	sizeRegVal = (((mpuRegionCfg->subRegionEnable) << ARM_R5_MPU_REGION_SZEN_SRD_SHIFT) \
			    | ((mpuRegionCfg->size) << ARM_R5_MPU_REGION_SZEN_SZ_SHIFT) | ((mpuRegionCfg->enable) << ARM_R5_MPU_REGION_SZEN_EN_SHIFT));

	accessCtrlRegVal = (((mpuRegionCfg->exeNeverControl) << ARM_R5_MPU_REGION_AC_XN_SHIFT) \
					  | ((mpuRegionCfg->accessPermission) << ARM_R5_MPU_REGION_AC_AP_SHIFT) \
					  | (((mpuRegionCfg->memAttr & ARM_R5_MEM_ATTR_TEX_MASK) >> ARM_R5_MEM_ATTR_TEX_SHIFT) << ARM_R5_MPU_REGION_AC_TEX_SHIFT) \
					  | (((mpuRegionCfg->memAttr & ARM_R5_MEM_ATTR_CB_MASK) >> ARM_R5_MEM_ATTR_CB_SHIFT)   << ARM_R5_MPU_REGION_AC_CB_SHIFT) \
					  | ((mpuRegionCfg->shareable) << ARM_R5_MPU_REGION_AC_S_SHIFT));

	armR5MpuCfgRegion(regionNum, baseAddrRegVal, sizeRegVal, accessCtrlRegVal);

	return 0;
}

int MpuGetRegion(ArmR5MpuRegionIndex regionId, ArmR5MpuRegionCfg *mpuRegionCfg)
{
	u32 baseAddrRegVal = 0, sizeRegVal = 0, accessCtrlRegVal = 0;

	if(NULL == mpuRegionCfg) {
		return -EFAULT;
	}

	if(regionId >= armR5MpuGetNumRegions()) {
		return -EINVAL;
	}

	baseAddrRegVal   = armR5MpuGetRegionBaseAddr(regionId);
	sizeRegVal       = armR5MpuGetRegionSizeEn(regionId);
	accessCtrlRegVal = armR5MpuGetRegionAttrAccessCtrl(regionId);

	mpuRegionCfg->regionId = regionId;
	mpuRegionCfg->baseAddr = baseAddrRegVal;

	mpuRegionCfg->subRegionEnable = (sizeRegVal & ARM_R5_MPU_REGION_SZEN_SRD_MASK) >> ARM_R5_MPU_REGION_SZEN_SRD_SHIFT;
	mpuRegionCfg->size            = (sizeRegVal & ARM_R5_MPU_REGION_SZEN_SZ_MASK)  >> ARM_R5_MPU_REGION_SZEN_SZ_SHIFT;
	mpuRegionCfg->enable          = (sizeRegVal & ARM_R5_MPU_REGION_SZEN_EN_MASK)  >> ARM_R5_MPU_REGION_SZEN_EN_SHIFT;

	mpuRegionCfg->exeNeverControl  = (accessCtrlRegVal & ARM_R5_MPU_REGION_AC_XN_MASK) >> ARM_R5_MPU_REGION_AC_XN_SHIFT;
	mpuRegionCfg->accessPermission = (accessCtrlRegVal & ARM_R5_MPU_REGION_AC_AP_MASK) >> ARM_R5_MPU_REGION_AC_AP_SHIFT;
	mpuRegionCfg->memAttr          = (((accessCtrlRegVal & ARM_R5_MPU_REGION_AC_TEX_MASK) >> ARM_R5_MPU_REGION_AC_TEX_SHIFT)  << ARM_R5_MEM_ATTR_TEX_SHIFT)
									 | (((accessCtrlRegVal & ARM_R5_MPU_REGION_AC_CB_MASK) >> ARM_R5_MPU_REGION_AC_CB_SHIFT) << ARM_R5_MEM_ATTR_CB_SHIFT);
	mpuRegionCfg->shareable        = (accessCtrlRegVal & ARM_R5_MPU_REGION_AC_S_MASK) >> ARM_R5_MPU_REGION_AC_S_SHIFT;

	return 0;
}

int MpuGetAllRegions(ArmR5MpuRegionCfg *mpuAllRegionsCfg)
{
	int regionid = 0, ret  = 0;

	if(NULL == mpuAllRegionsCfg) {
		return -EFAULT;
	}

	for(regionid = 0; regionid < armR5MpuGetNumRegions(); regionid++)
	{
		ret = MpuGetRegion(regionid, &mpuAllRegionsCfg[regionid]);
		if(0 != ret) {
			return ret;
		}
	}

	return 0;
}


u32 GetCoreID(void)
{
    u32 regVal = 0;

    regVal = armR5ReadMpidrReg();
    return (regVal & 0xff);
}
