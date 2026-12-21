#include "common_spl.h"
#include "cmn.h"
#include "core.h"
#include "mpu.h"


static ArmR5MpuRegionCfg  InitMpuCfg[] =
{
	{
		/* Region 0 : all 4GB   read/write full access,  strongly-ordered(shareable, no exec) */
		.regionId         = ARM_R5F_MPU_REGION_0,              //region0: 0x0 - 0xffff_ffff , enable region
		.baseAddr         = (u32) (0x00000000u),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_4GB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_NEVER_EXECUTE,   //no exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		.memAttr          = ARM_R5_MEM_ATTR_STRONGLY_ORDERED,  //strongly-ordered(implicitly shareable, no exec)
		.shareable        = ARM_R5_MPU_REGION_SHARE,
	},
	{
		/* Region 1 : OCM 2MB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_1,              //region1: 0x20_0000 - 0x3f_ffff, enable region
		.baseAddr         = (u32) (0x200000u),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_2MB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		//.exeNeverControl  = ARM_R5_MPU_REGION_NEVER_EXECUTE,
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		//.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD,
		//.accessPermission = ARM_R5_ACC_PERM_NO_ACCESS,

#if ENABLE_CACHEABLE_FOR_SAFETY_OCM == 1
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_WB_WA,      //outer and inner write-back write-allocate, non-shareable
#else
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
#endif
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 2 : IRAM 64KB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_2,             //region2: 0x40_0000 - 0x40_ffff, enable region
		.baseAddr         = (u32) (0x400000u),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_64KB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		//.exeNeverControl  = ARM_R5_MPU_REGION_NEVER_EXECUTE,
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		//.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD,
		//.accessPermission = ARM_R5_ACC_PERM_NO_ACCESS,

#if ENABLE_CACHEABLE_FOR_SAFETY_IRAM == 1
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_WB_WA,      //outer and inner write-back write-allocate, non-shareable
#else
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
#endif
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 3 : TCM 128KB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_3,              //region3: 0x0 - 0x1_ffff, enable region
		.baseAddr         = (u32) (0x0),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_128KB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 4 : mcu0_slv 256KB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_4,              //region4: 0x44_0000 - 0x47_ffff, enable region
		.baseAddr         = (u32) (0x440000),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_256KB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 5 : mcu1_slv 256KB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_5,              //region5: 0x48_0000 - 0x4b_ffff, enable region
		.baseAddr         = (u32) (0x480000),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_256KB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 6 : Remap DDR-0 1GB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_6,              //region6: remap ddr 0x4000_0000 - 0x7fff_ffff, enable region
		.baseAddr         = (u32) (0x40000000),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_1GB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,

#if ENABLE_CACHEABLE_FOR_REMAP_DDR == 1
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_WB_WA,      //outer and inner write-back write-allocate, non-shareable
#else
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
#endif
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 7 : ROM 64KB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_7,             //region7: 0xffff_0000u - 0xffff_ffffu, enable region
		.baseAddr         = (u32) (0xffff0000u),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_64KB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,

		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable

		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
	{
		/* Region 8 : NPU OCM 2MB exec, read/write full access,  outer and inner non-cacheable, non-shareable */
		.regionId         = ARM_R5F_MPU_REGION_8,              //region8: 0x1400_0000 - 0x141f_ffff, enable region
		.baseAddr         = (u32) (0x14000000u),

		.subRegionEnable  = ARM_R5_MPU_SUB_REGION_ENABLE_ALL,
		.size             = ARM_R5_MPU_REGION_SIZE_2MB,
		.enable           = ARM_R5_MPU_REGION_ENABLE,

		.exeNeverControl  = ARM_R5_MPU_REGION_EXECUTE,         //exec, read/write full access
		.accessPermission = ARM_R5_ACC_PERM_PRIV_USR_RD_WR,

#if ENABLE_CACHEABLE_FOR_NPU_OCM == 1
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_WB_WA,      //outer and inner write-back write-allocate, non-shareable
#else
		.memAttr          = ARM_R5_MEM_ATTR_NORMAL_NON_CACHED, //outer and inner non-cacheable, non-shareable
#endif
		.shareable        = ARM_R5_MPU_REGION_NON_SHARE,
	},
};

void chip_mpu_init(void)
{
	int i = 0;

	for(i = 0; i < sizeof(InitMpuCfg)/sizeof(InitMpuCfg[0]); i++)
	{
		MpuCfgRegion(&InitMpuCfg[i]);
	}

	/* spec requirements: before mpu enable/disable, need to do these*/
	armR5CacheInvalidateAllDcache();
	armR5CacheEnableAllCache(0);
	armR5CacheInvalidateAllIcache();

	/* enable mpu */
	armR5MpuEnable(1);

#if ENABLE_GLOBAL_ICACHE == 1
	armR5CacheEnableICache(1);
#endif
#if ENABLE_GLOBAL_DCACHE == 1
	armR5CacheEnableDCache(1);
#endif

}

