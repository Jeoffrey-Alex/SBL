#ifndef __CORE_H__
#define __CORE_H__

#include "cmn.h"

void local_irq_enable(void);
void local_irq_disable(void);
unsigned long local_irq_save(void);
void local_irq_restore(unsigned long flags);

/**************************************************  ARM R5 APIs: Cache  ***************************************************/


/**
 *  \brief Get the size of instruction cache Line
 *
 *  \return The size of instruction cache Line
 */
u32  armR5CacheGetIcacheLineSize(void);

/**
 *  \brief Get the size of data cache Line
 *
 *  \return The size of data cache Line
 */
u32  armR5CacheGetDcacheLineSize(void);

/**
 * \brief   Function to enable/disable instruction cache
 *
 * \param   enable (0:diable  !0:enable )
 *
 * \return  None
 **/
void armR5CacheEnableICache(u32 enable);

/**
 * \brief   Function to enable/disable data cache
 *
 * \param   enable (0:diable  !0:enable )
 *
 * \return  None
 **/
void armR5CacheEnableDCache(u32 enable);

/**
 * \brief   Function to enable/disable instruction cache and data cache
 *
 * \param   enable (0:diable  !0:enable )
 *
 * \return  None
 **/
void armR5CacheEnableAllCache(u32 enable);

/**
 *  \brief Invalidate All Data cache
 */
void armR5CacheInvalidateAllDcache(void);

/**
 *  \brief Invalidate All instruction cache
 */
void armR5CacheInvalidateAllIcache(void);

/**
 *  \brief Invalidate All instruction cache and Data cache
 */
void armR5CacheInvalidateAllCache(void);


/**
 * \brief   Function to invalidate instruction cache lines by address
 *
 * \param   addr  Start address of the cache line/s
 *                notice: The caller must ensure that the address is aligned at cache line
 * \param   size  size (in bytes) of the memory to be invalidate
 *
 * \return  None
 **/
void armR5CacheInvalidateIcacheMva(u32 address);

/**
 * \brief   Function to clean data cache lines by address
 *
 * \param   addr  Start address of the cache line/s
 *                notice: The caller must ensure that the address is aligned at cache line
 * \param   size  size (in bytes) of the memory to be cleaned
 *
 * \return  None
 **/
void armR5CacheCleanDcacheMva(u32 address);

/**
 * \brief   Function to invalidate data cache lines by address
 *
 * \param   addr  Start address of the cache line/s
 *                notice: The caller must ensure that the address is aligned at cache line
 * \param   size  size (in bytes) of the memory to be invalidate
 *
 * \return  None
 **/
void armR5CacheInvalidateDcacheMva(u32 address);

/**
 * \brief   Function to clean and invalidate data cache lines by address
 *
 * \param   addr  Start address of the cache line/s
 *                notice: The caller must ensure that the address is aligned at cache line
 * \param   size  size (in bytes) of the memory to be cleaned and invalidated
 *
 * \return  None
 **/
void armR5CacheCleanInvalidateDcacheMva(u32 address);


/**
 * \brief   Function to clean data cache lines
 *
 * \param   addr  Start address of the cache line/s
 *                notice: addr will be automatically aligned as cache line
 * \param   size  size (in bytes) of the memory to be cleaned
 *
 * \return  None
 **/
void cache_clean(const void * addr, u32 size);

/**
 * \brief   Function to invalidate data cache lines
 *
 * \param   addr  Start address of the cache line/s
 *                notice: addr will be automatically aligned as cache line
 * \param   size  size (in bytes) of the memory to be invalidate
 *
 * \return  None
 **/
void cache_inval(const void * addr, u32 size);

/**
 * \brief   Function to clean and invalidate data cache lines
 *
 * \param   addr  Start address of the cache line/s
 *                notice: addr will be automatically aligned as cache line
 * \param   size  size (in bytes) of the memory to be cleaned and invalidated
 *
 * \return  None
 **/
void cache_clean_inval(const void * addr, u32 size);


/**************************************************  ARM R5 APIs: MPU  ***************************************************/

/** \brief index of R5 MPU region supported */
typedef enum
{
	ARM_R5F_MPU_REGION_0  = 0U,
	ARM_R5F_MPU_REGION_1,
	ARM_R5F_MPU_REGION_2,
	ARM_R5F_MPU_REGION_3,
	ARM_R5F_MPU_REGION_4,
	ARM_R5F_MPU_REGION_5,
	ARM_R5F_MPU_REGION_6,
	ARM_R5F_MPU_REGION_7,
	ARM_R5F_MPU_REGION_8,
	ARM_R5F_MPU_REGION_9,
	ARM_R5F_MPU_REGION_10,
	ARM_R5F_MPU_REGION_11,
	ARM_R5F_MPU_REGION_12,
	ARM_R5F_MPU_REGION_13,
	ARM_R5F_MPU_REGION_14,
	ARM_R5F_MPU_REGION_15,
	ARM_R5F_MPU_REGION_MAX = 16U,
} ArmR5MpuRegionIndex;

/** \brief sub-regions supported */
typedef enum
{
	ARM_R5_MPU_SUB_REGION_ENABLE_ALL = 0x0U,
	ARM_R5_MPU_SUB_REGION_0_DISABLE  = 0x1U,
	ARM_R5_MPU_SUB_REGION_1_DISABLE  = 0x2U,
	ARM_R5_MPU_SUB_REGION_2_DISABLE  = 0x4U,
	ARM_R5_MPU_SUB_REGION_3_DISABLE  = 0x8U,
	ARM_R5_MPU_SUB_REGION_4_DISABLE  = 0x10U,
	ARM_R5_MPU_SUB_REGION_5_DISABLE  = 0x20U,
	ARM_R5_MPU_SUB_REGION_6_DISABLE  = 0x40U,
	ARM_R5_MPU_SUB_REGION_7_DISABLE  = 0x80U,
} ArmR5MpuSubRegionEnable;

/** \brief MPU region sizes supported */
typedef enum
{
    ARM_R5_MPU_REGION_SIZE_32B = 4U,
	ARM_R5_MPU_REGION_SIZE_64B,
	ARM_R5_MPU_REGION_SIZE_128B,
	ARM_R5_MPU_REGION_SIZE_256B,
	ARM_R5_MPU_REGION_SIZE_512B,
	ARM_R5_MPU_REGION_SIZE_1KB,
	ARM_R5_MPU_REGION_SIZE_2KB,
	ARM_R5_MPU_REGION_SIZE_4KB,
	ARM_R5_MPU_REGION_SIZE_8KB,
	ARM_R5_MPU_REGION_SIZE_16KB,
	ARM_R5_MPU_REGION_SIZE_32KB,
	ARM_R5_MPU_REGION_SIZE_64KB,
	ARM_R5_MPU_REGION_SIZE_128KB,
	ARM_R5_MPU_REGION_SIZE_256KB,
	ARM_R5_MPU_REGION_SIZE_512KB,
	ARM_R5_MPU_REGION_SIZE_1MB,
	ARM_R5_MPU_REGION_SIZE_2MB,
	ARM_R5_MPU_REGION_SIZE_4MB,
	ARM_R5_MPU_REGION_SIZE_8MB,
	ARM_R5_MPU_REGION_SIZE_16MB,
	ARM_R5_MPU_REGION_SIZE_32MB,
	ARM_R5_MPU_REGION_SIZE_64MB,
	ARM_R5_MPU_REGION_SIZE_128MB,
	ARM_R5_MPU_REGION_SIZE_256MB,
	ARM_R5_MPU_REGION_SIZE_512MB,
	ARM_R5_MPU_REGION_SIZE_1GB,
	ARM_R5_MPU_REGION_SIZE_2GB,
	ARM_R5_MPU_REGION_SIZE_4GB
} ArmR5MpuRegionSize;

/** \brief R5 MPU region enable control supported */
typedef enum
{
	ARM_R5_MPU_REGION_DISABLE           = 0U,
	ARM_R5_MPU_REGION_ENABLE            = 1U
} ArmR5MpuRegionEnableCtrl;


/** \brief R5 MPU Region Never execute control supported */
typedef enum
{
	ARM_R5_MPU_REGION_EXECUTE           = 0U,
	ARM_R5_MPU_REGION_NEVER_EXECUTE     = 1U
} ArmR5MpuRegionExeCtrl;

/** \brief R5 MPU Region access permissions supported */
typedef enum
{
	/* No accesses are permitted to MPU region */
	ARM_R5_ACC_PERM_NO_ACCESS           = 0U,
	/* Privileged accesses only */
	ARM_R5_ACC_PERM_PRIV_RD_WR          = 1U,
	/* Privileged read/write accesses and user read only */
	ARM_R5_ACC_PERM_PRIV_RD_WR_USR_RD   = 2U,
	/* Full access to privileged and user modes */
	ARM_R5_ACC_PERM_PRIV_USR_RD_WR      = 3U,
	/* Privileged read accesses only */
	ARM_R5_ACC_PERM_PRIV_RD_ONLY        = 5U,
	/* Read only accesses to privileged and user modes */
	ARM_R5_ACC_PERM_PRIV_USR_RD         = 6U
} ArmR5MpuRegionAccessPerm;

/** \brief R5 MPU Region Memory attributes encodings(TEX[2:0], C, B) supported */
typedef enum
{
	/* Strongly-ordered. */
	ARM_R5_MEM_ATTR_STRONGLY_ORDERED     = 0U,
	/* Shareable Device. */
	ARM_R5_MEM_ATTR_SHAREABLE_DEVICE     = 1U,
	/* Outer and Inner write-through, no write-allocate. */
	ARM_R5_MEM_ATTR_NORMAL_WT_NO_WA      = 2U,
	/* Outer and Inner write-back, no write-allocate. */
	ARM_R5_MEM_ATTR_NORMAL_WB_NO_WA      = 3U,
	/* Outer and Inner Non cacheable. */
	ARM_R5_MEM_ATTR_NORMAL_NON_CACHED    = 4U,
	/* Outer and Inner write-back, write-allocate. */
	ARM_R5_MEM_ATTR_NORMAL_WB_WA         = 7U,
	/* Non-shareable Device. */
	ARM_R5_MEM_ATTR_NON_SHAREABLE_DEVICE = 8U
} ArmR5MpuRegionMemAttr;

/** \brief R5 MPU Region share supported */
typedef enum
{
	ARM_R5_MPU_REGION_NON_SHARE         = 0U,
	ARM_R5_MPU_REGION_SHARE             = 1U
} ArmR5MpuRegionShareCtrl;


/* memAttr encodings: TEX[2:0], C, B */
#define ARM_R5_MEM_ATTR_TEX_MASK        0x1CU
#define ARM_R5_MEM_ATTR_TEX_SHIFT       0x2U
#define ARM_R5_MEM_ATTR_CB_MASK         0x3U
#define ARM_R5_MEM_ATTR_CB_SHIFT        0x0U


/* RGNR: MPU_REGION_NUM */
#define ARM_R5_MPU_REGION_NUM_MASK                                             (0x0000000FU)
#define ARM_R5_MPU_REGION_NUM_SHIFT                                            (0x00000000U)
#define ARM_R5_MPU_REGION_NUM_RESETVAL                                         (0x00000000U)
#define ARM_R5_MPU_REGION_NUM_MAX                                              (0x0000000FU)

/* DRBAR: MPU_REGION_BASE */
#define ARM_R5_MPU_REGION_BASE_ADDR_MASK                                       (0xFFFFFFE0U)
#define ARM_R5_MPU_REGION_BASE_ADDR_SHIFT                                      (0x00000005U)
#define ARM_R5_MPU_REGION_BASE_ADDR_RESETVAL                                   (0x00000000U)
#define ARM_R5_MPU_REGION_BASE_ADDR_MAX                                        (0x07FFFFFFU)

/* DRSR: MPU_REGION_SZEN */
#define ARM_R5_MPU_REGION_SZEN_SRD_MASK                                        (0x0000FF00U)
#define ARM_R5_MPU_REGION_SZEN_SRD_SHIFT                                       (0x00000008U)
#define ARM_R5_MPU_REGION_SZEN_SRD_RESETVAL                                    (0x00000000U)
#define ARM_R5_MPU_REGION_SZEN_SRD_MAX                                         (0x000000FFU)

#define ARM_R5_MPU_REGION_SZEN_SZ_MASK                                         (0x0000003EU)
#define ARM_R5_MPU_REGION_SZEN_SZ_SHIFT                                        (0x00000001U)
#define ARM_R5_MPU_REGION_SZEN_SZ_RESETVAL                                     (0x00000000U)
#define ARM_R5_MPU_REGION_SZEN_SZ_MAX                                          (0x0000001FU)

#define ARM_R5_MPU_REGION_SZEN_EN_MASK                                         (0x00000001U)
#define ARM_R5_MPU_REGION_SZEN_EN_SHIFT                                        (0x00000000U)
#define ARM_R5_MPU_REGION_SZEN_EN_RESETVAL                                     (0x00000000U)
#define ARM_R5_MPU_REGION_SZEN_EN_MAX                                          (0x00000001U)

/* DRACR: MPU_REGION_AC */
#define ARM_R5_MPU_REGION_AC_XN_MASK                                           (0x00001000U)
#define ARM_R5_MPU_REGION_AC_XN_SHIFT                                          (0x0000000CU)
#define ARM_R5_MPU_REGION_AC_XN_RESETVAL                                       (0x00000000U)
#define ARM_R5_MPU_REGION_AC_XN_MAX                                            (0x00000001U)

#define ARM_R5_MPU_REGION_AC_AP_MASK                                           (0x00000700U)
#define ARM_R5_MPU_REGION_AC_AP_SHIFT                                          (0x00000008U)
#define ARM_R5_MPU_REGION_AC_AP_RESETVAL                                       (0x00000000U)
#define ARM_R5_MPU_REGION_AC_AP_MAX                                            (0x00000007U)
#define ARM_R5_MPU_REGION_AC_AP_VAL_NO_ACCESS                                  (0U)
#define ARM_R5_MPU_REGION_AC_AP_VAL_RW                                         (3U)
#define ARM_R5_MPU_REGION_AC_AP_VAL_RO                                         (6U)

#define ARM_R5_MPU_REGION_AC_TEX_MASK                                          (0x00000038U)
#define ARM_R5_MPU_REGION_AC_TEX_SHIFT                                         (0x00000003U)
#define ARM_R5_MPU_REGION_AC_TEX_RESETVAL                                      (0x00000000U)
#define ARM_R5_MPU_REGION_AC_TEX_MAX                                           (0x00000007U)

#define ARM_R5_MPU_REGION_AC_CB_MASK                                           (0x00000003U)
#define ARM_R5_MPU_REGION_AC_CB_SHIFT                                          (0x00000000U)
#define ARM_R5_MPU_REGION_AC_CB_RESETVAL                                       (0x00000000U)

#define ARM_R5_MPU_REGION_AC_C_MASK                                            (0x00000002U)
#define ARM_R5_MPU_REGION_AC_C_SHIFT                                           (0x00000001U)
#define ARM_R5_MPU_REGION_AC_C_RESETVAL                                        (0x00000000U)
#define ARM_R5_MPU_REGION_AC_C_MAX                                             (0x00000001U)

#define ARM_R5_MPU_REGION_AC_B_MASK                                            (0x00000001U)
#define ARM_R5_MPU_REGION_AC_B_SHIFT                                           (0x00000000U)
#define ARM_R5_MPU_REGION_AC_B_RESETVAL                                        (0x00000000U)
#define ARM_R5_MPU_REGION_AC_B_MAX                                             (0x00000001U)

#define ARM_R5_MPU_REGION_AC_S_MASK                                            (0x00000004U)
#define ARM_R5_MPU_REGION_AC_S_SHIFT                                           (0x00000002U)
#define ARM_R5_MPU_REGION_AC_S_RESETVAL                                        (0x00000000U)
#define ARM_R5_MPU_REGION_AC_S_MAX                                             (0x00000001U)


/**
 * \brief  ARM_R5_MPU_DATASTRUCT: ArmR5MpuRegionCfg
 *         Structure containing the region configuration parameters.
 */
typedef struct
{
    /**< Region index to configure: Range: ARM_R5F_MPU_REGION_0 to (ARM_R5F_MPU_REGION_MAX - 1U) */
    ArmR5MpuRegionIndex regionId;
    /**< Region base address:  must aligned to the region size, otherwise MpuCfgRegion will return error */
    u32 baseAddr;

    /**< Sub-region enable: Multiple sub-regions can disabled by ORing multiple masks from above */
    ArmR5MpuSubRegionEnable  subRegionEnable;
    /**< Region size */
    ArmR5MpuRegionSize       size;
    /**< Region enable control */
    ArmR5MpuRegionEnableCtrl enable;

    /**< Region execute control */
    ArmR5MpuRegionExeCtrl    exeNeverControl;
    /**< Access permissions */
    ArmR5MpuRegionAccessPerm accessPermission;
    /**< Memory region attributes encodings (TEX[2:0], C, B) */
    ArmR5MpuRegionMemAttr    memAttr;
    /**< Region share attribute */
    ArmR5MpuRegionShareCtrl  shareable;
}ArmR5MpuRegionCfg;


/**
 *  \brief Get the number of unified MPU regions supported
 *
 *  \return The number of unified MPU regions supported
 */
u32 armR5MpuGetNumRegions(void);

/**
 *  \brief Enable/disable the Memory Protection Unit (MPU)
 *
 *  \param enable   [IN] 0=MPU is disabled, otherwise MPU is enabled
 *
 *  \return None
 */
void armR5MpuEnable(u32 enable);

/**
 *  \brief Configure an MPU region
 *
 *  The value arguments provided to this function are directly written into the corresponding R5 system register
 *  As a result, the values must be constructed per the expected register format.
 *
 *  See the "MPU memory region programming registers" section of the ARM Cortex R5 TRM for more information.
 *
 *  \param regionNum        [IN]    Region number
 *  \param baseAddrRegVal   [IN]    Value written to the MPU Region Base Address Register
 *                                  notice: The caller must ensure the baseAddrRegVal be aligned to the region size
 *  \param sizeRegVal       [IN]    Value written to the MPU Size and Enable Register
 *  \param accessCtrlRegVal [IN]    Value written to the MPU Region Access Control Register
 *
 *  \return None
 */
void armR5MpuCfgRegion(u32 regionNum, u32 baseAddrRegVal, u32 sizeRegVal, u32 accessCtrlRegVal);

/**
 *  \brief Enable/disable an MPU region
 *
 *  \param regionNum        [IN]    Region number
 *  \param enable           [IN]    0=The specified MPU region is disabled,  otherwise it is enabled
 *
 *  \return None
 */
void armR5MpuEnableRegion(ArmR5MpuRegionIndex regionNum, ArmR5MpuRegionEnableCtrl enable);


/**
 *  \brief Configure an MPU region based on the mpuRegionCfg passed in by the caller
 *
 *  See the "Structure  ArmR5MpuRegionCfg" for more information.
 *
 *  \param mpuRegionCfg     [IN]    Structure containing the region configuration parameters.
 *
 *  \return 0 : PASS
 *         <0 : input mpuRegionCfg(region configuration parameters) is incorrect
 */
int MpuCfgRegion(ArmR5MpuRegionCfg *mpuRegionCfg);


/**
 *  \brief Get the specific region's BaseAddr regval
 *
 *  \param regionId         [IN]    specific region
 *
 *  \return specific region's BaseAddr regval
 */
u32 armR5MpuGetRegionBaseAddr(u32 regionNum);

/**
 *  \brief Get the specific region's SizeEn regval
 *
 *  \param regionId         [IN]    specific region
 *
 *  \return specific region's SizeEn regval
 */
u32 armR5MpuGetRegionSizeEn(u32 regionNum);

/**
 *  \brief Get the specific region's AttrAccessCtrl regval
 *
 *  \param regionId         [IN]    specific region
 *
 *  \return specific region's AttrAccessCtrl regval
 */
u32 armR5MpuGetRegionAttrAccessCtrl(u32 regionNum);

/**
 *  \brief Get mpu specific region's mpuRegionCfg
 *
 *  See the "Structure  ArmR5MpuRegionCfg" for more information.
 *
 *  \param regionId         [IN]    mpu specific region
 *  \param mpuRegionCfg     [OUT]   region configuration Structure.
 *
 *  \return 0 : PASS
 *         <0 : input regionId is incorrect or input mpuRegionCfg is NULL
 */
int MpuGetRegion(ArmR5MpuRegionIndex regionId, ArmR5MpuRegionCfg *mpuRegionCfg);

/**
 *  \brief Get all regions's mpuAllRegionsCfg
 *
 *  See the "Structure  ArmR5MpuRegionCfg" for more information.
 *
 *  \param mpuAllRegionsCfg     [OUT]   all regions configuration Structure.
 *
 *  \return 0 : PASS
 *         <0 : input mpuAllRegionsCfg is NULL
 */
int MpuGetAllRegions(ArmR5MpuRegionCfg *mpuAllRegionsCfg);


/**************************************************  ARM R5 APIs: PMU  ***************************************************/


/**
 * @brief This enumerator defines PMU event types
 */
typedef enum
{
    ARM_R5_PMU_EVENT_TYPE_SWINC                     = 0,
    ARM_R5_PMU_EVENT_TYPE_ICACHE_MISS               = 0x01U,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_MISS               = 0x03U,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_ACCESS             = 0x04U,
    ARM_R5_PMU_EVENT_TYPE_D_RD                      = 0x06U,
    ARM_R5_PMU_EVENT_TYPE_D_WR                      = 0x07U,
    ARM_R5_PMU_EVENT_TYPE_I_X                       = 0x08U,
    ARM_R5_PMU_EVENT_TYPE_PI_X                      = 0x5EU,
    ARM_R5_PMU_EVENT_TYPE_EXCEPTION                 = 0x09U,
    ARM_R5_PMU_EVENT_TYPE_EXCEPTION_RET             = 0x0AU,
    ARM_R5_PMU_EVENT_TYPE_CID_CHANGE                = 0x0BU,
    ARM_R5_PMU_EVENT_TYPE_SW_PC                     = 0x0CU,
    ARM_R5_PMU_EVENT_TYPE_B_IMMEDIATE               = 0x0DU,
    ARM_R5_PMU_EVENT_TYPE_PROC_RET                  = 0x0EU,
    ARM_R5_PMU_EVENT_TYPE_UNALIGNED_ACCESS          = 0x0FU,
    ARM_R5_PMU_EVENT_TYPE_BRANCH_TAKEN              = 0x10U,
    ARM_R5_PMU_EVENT_TYPE_BRANCH_PRED               = 0x12U,
    ARM_R5_PMU_EVENT_TYPE_ICACHE_STALL              = 0x40U,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_STALL              = 0x41U,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_WB                 = 0x42U,
    ARM_R5_PMU_EVENT_TYPE_MEM_REQ                   = 0x43U,
    ARM_R5_PMU_EVENT_TYPE_LSU_BUSY_STALL            = 0x44U,
    ARM_R5_PMU_EVENT_TYPE_SB_DRAIN                  = 0x45U,
    ARM_R5_PMU_EVENT_TYPE_FIQ_DISABLED_CYCLES       = 0x46U,
    ARM_R5_PMU_EVENT_TYPE_IRQ_DISABLED_CYCLES       = 0x47U,
    ARM_R5_PMU_EVENT_TYPE_ETMEXTOUTM0               = 0x48U,
    ARM_R5_PMU_EVENT_TYPE_ETMEXTOUTM1               = 0x49U,
    ARM_R5_PMU_EVENT_TYPE_ICACHE_TAG_CECC           = 0x4AU,
    ARM_R5_PMU_EVENT_TYPE_ICACHE_DATA_CECC          = 0x4BU,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_TAG_CECC           = 0x4CU,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_DATA_CECC          = 0x4DU,
    ARM_R5_PMU_EVENT_TYPE_TCM_FECC_PF               = 0x4EU,
    ARM_R5_PMU_EVENT_TYPE_TCM_FECC_LS               = 0x4FU,
    ARM_R5_PMU_EVENT_TYPE_SB_MERGE                  = 0x50U,
    ARM_R5_PMU_EVENT_TYPE_LSU_SB_STALL              = 0x51U,
    ARM_R5_PMU_EVENT_TYPE_LSU_QF_STALL              = 0x52U,
    ARM_R5_PMU_EVENT_TYPE_INT_DIV                   = 0x53U,
    ARM_R5_PMU_EVENT_TYPE_INT_DIV_STALL             = 0x54U,
    ARM_R5_PMU_EVENT_TYPE_PLD_LINEFILL              = 0x55U,
    ARM_R5_PMU_EVENT_TYPE_PLD_NO_LINEFILL           = 0x56U,
    ARM_R5_PMU_EVENT_TYPE_NONCACHEABLE_ACCESS       = 0x57U,
    ARM_R5_PMU_EVENT_TYPE_ICACHE_ACCESS             = 0x58U,
    ARM_R5_PMU_EVENT_TYPE_SB_ATTR                   = 0x59U,
    ARM_R5_PMU_EVENT_TYPE_DUAL_ISSUE_CASE_A         = 0x5AU,
    ARM_R5_PMU_EVENT_TYPE_DUAL_ISSUE_CASE_B         = 0x5BU,
    ARM_R5_PMU_EVENT_TYPE_DUAL_ISSUE_CASE_OTHER     = 0x5CU,
    ARM_R5_PMU_EVENT_TYPE_DOUBLE_FP                 = 0x5DU,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_DATA_FECC          = 0x60U,
    ARM_R5_PMU_EVENT_TYPE_DCACHE_TAG_FECC           = 0x61U,
    ARM_R5_PMU_EVENT_TYPE_LIVELOCK                  = 0x62U,
    ARM_R5_PMU_EVENT_TYPE_ATCM_MB_ECC               = 0x64U,
    ARM_R5_PMU_EVENT_TYPE_B0TCM_MB_ECC              = 0x65U,
    ARM_R5_PMU_EVENT_TYPE_B1TCM_MB_ECC              = 0x66U,
    ARM_R5_PMU_EVENT_TYPE_ATCM_SB_ECC               = 0x67U,
    ARM_R5_PMU_EVENT_TYPE_B0TCM_SB_ECC              = 0x68U,
    ARM_R5_PMU_EVENT_TYPE_B1TCM_SB_ECC              = 0x69U,
    ARM_R5_PMU_EVENT_TYPE_TCM_CECC_LS               = 0x6AU,
    ARM_R5_PMU_EVENT_TYPE_TCM_CECC_PF               = 0x6BU,
    ARM_R5_PMU_EVENT_TYPE_TCM_FECC_AXI              = 0x6CU,
    ARM_R5_PMU_EVENT_TYPE_TCM_CECC_AXI              = 0x6DU,
    ARM_R5_PMU_EVENT_TYPE_CORRECTABLE_EVENTS        = 0x6EU,
    ARM_R5_PMU_EVENT_TYPE_FATAL_EVENTS              = 0x6FU,
    ARM_R5_PMU_EVENT_TYPE_CORRECTABLE_BUS_FAULTS    = 0x70U,
    ARM_R5_PMU_EVENT_TYPE_FATAL_BUS_FAULTS          = 0x71U,
    ARM_R5_PMU_EVENT_TYPE_ACP_DCACHE_ACCESS         = 0x72U,
    ARM_R5_PMU_EVENT_TYPE_ACP_DCACHE_INVALIDATE     = 0x73U,
    ARM_R5_PMU_EVENT_TYPE_CYCLE_CNT                 = 0xFFU
} ArmR5PmuEventType;

/** PMU Cycle count number */
#define ARM_R5_PMU_CYCLE_COUNTER_NUM                  (31U)

/**
 *  \brief Get the number of PMU counters supported
 *  \return The number of PMU counters supported
 */
u32 armR5PmuGetNumCntrs(void);

/**
 *  \brief Configure the Performance Management Unit (PMU)
 *
 *  The value arguments provided to this function are directly written into the corresponding R5 system register.
 *  As a result, the values must be constructed per the expected register format.
 *
 *  See the "MPU memory region programming registers" section of the ARM Cortex R5 TRM for more information.
 *
 *  \param cycleCntDiv      [IN]    Cycle count divider:
 *                                  0=Counts every processor clock cycle, otherwise counts every 64th processor clock cycle
 *  \param exportEvents     [IN]    Export of the events to the event bus for an external monitoring block(for example the ETM, to trace events)
 *                                  0=Export disabled, otherwise export is enabled.
 *  \param userEnable       [IN]    User mode access to performance monitor and validation registers:
 *                                  0=disabled, otherwise enabled.
 *  \return None
 */
void armR5PmuCfg(u32 cycleCntDiv, u32 exportEvents, u32 userEnable);

/**
 *  \brief Configure a PMU counter
 *
 *  \param cntrNum      [IN]    Counter number (0..(#armR5PmuGetNumCntrs()-1))
 *  \param eventType    [IN]    Event type to count. See #ArmR5PmuEventType for available event types.
 *
 *  \return None
 */
void armR5PmuCfgCntr(u32 cntrNum, ArmR5PmuEventType eventType);

/**
 *  \brief Reset the cycle counter to zero
 *
 *  This function resets the cycle counter to zero.
 *
 *  \return None
 */
void armR5PmuResetCycleCnt(void);

/**
 *  \brief Reset all counters to zero
 *
 *  This function resets all event counters to zero.
 *
 *  \return None
 */
void armR5PmuResetCntrs(void);

/**
 *  \brief Enable/disable all PMU counters
 *
 *  This function is used to enable or disable all of the PMU counters.
 *  Note that to enable a specific counter, both this function and the #armR5PmuEnableCntr function must be called.
 *
 *  \param enable   [IN]    0=All counters are disabled, otherwise they are enabled
 *  \return None
 */
void armR5PmuEnableAllCntrs(u32 enable);

/**
 *  \brief Enable/disable a PMU counter
 *
 *  This function is used to enable or disable the specified PMU counter.
 *  Note that to enable a specific counter, both this function and the #armR5PmuEnableAllCntrs function must be called.
 *
 *  \param cntrNum      [IN]    Counter number (0..(armR5PmuGetNumCntrs()-1)) or ARM_R5_PMU_CYCLE_COUNTER_NUM)
 *  \param enable       [IN]    0=Disable counter, otherwise it is enabled
 *
 *  \return None
 */
void armR5PmuEnableCntr(u32 cntrNum, u32 enable);

/**
 *  \brief Read a PMU counter
 *
 *  This function is used to read the specified PMU counter.
 *
 *  \param cntrNum      [IN]    Counter number (0..(armR5PmuGetNumCntrs()-1)) or ARM_R5_PMU_CYCLE_COUNTER_NUM)
 *
 *  \return The current count associated with the specified PMU counter
 */
u32 armR5PmuReadCntr(u32 cntrNum);

/**
 *  \brief Set a PMU counter
 *
 *  This function is used to set the specified PMU counter.
 *
 *  \param cntrNum      [IN]    Counter number (0..(armR5PmuGetNumCntrs()-1)) or ARM_R5_PMU_CYCLE_COUNTER_NUM)
 *  \param cntrVal      [IN]    Counter Value to be set
 *
 *  \return None
 */
u32 armR5PmuSetCntr(u32 cntrNum, u32 cntrVal);

/**
 *  \brief Read the overflow status for all of the counters
 *
 *  This function is used to read the overflow status for all of the counters.
 *  A bit-mask is returned where bits set to '1' indicate overflow occurred for the corresponding counter.
 *  See the 'Overflow Flag Status Register' description in the ARM R5 TRM for the format of this bitmask.
 *
 *  \return the value of PMOVSR register
 */
u32 armR5PmuReadCntrOverflowStatus(void);

/**
 *  \brief Clear the overflow flag for the specified counter(s)
 *
 *  This function is used to clear the overflow flag for the specified counter(s).
 *  The cntrMask argument is a bit-mask where bits set to '1' indicate which counter(s)' overflow flag to clear.
 *  See the 'Overflow Flag Status Register' description in the ARM R5 TRM for the format of this bitmask.
 *
 *  \param cntrMask     [IN]    Bit-mask indicating which counter(s)' overflow flag to clear
 *
 *  \return None
 */
void armR5PmuClearCntrOverflowStatus(u32 cntrMask);

/**
 *  \brief Enable/disable overflow interrupt generation for a PMU counter
 *
 *  This function is used to enable or disable overflow interrupt generation for the specified PMU counter.
 *
 *  \param cntrNum      [IN]    Counter number (0..(#armR5PmuGetNumCntrs()-1)) or ARM_R5_PMU_CYCLE_COUNTER_NUM)
 *  \param enable       [IN]    0=Overflow interrupt generation is disabled, otherwise it is enabled
 *
 *  \return None
 */
void armR5PmuEnableCntrOverflowIntr(u32 cntrNum, u32 enable);


/**************************************************  ARM R5 APIs: MISC  ***************************************************/

/**
 *  \brief Enable/disable R5 alignment Fault check function
 * *
 *  \param enable   [IN]  0 = diable R5 alignment Fault check, otherwise enabled
 *  \return None
 */
void armR5AlignFaultCheck(u32 enable);



/** \brief index of R5 MPIDR Aff0 Core ID supported */
typedef enum
{
	Core_ID_0  = 0U,
	Core_ID_1  = 1U,
} CoreID;

/**
 *  \brief Get the Current R5F core's MPIDR register value
 *  \return Current R5F core's MPIDR register value
 */
u32 armR5ReadMpidrReg(void);

/**
 *  \brief Get the Current R5F core's ID
 *  \return Current R5F core's ID (Core_ID_0 or Core_ID_1)
 */
u32 GetCoreID(void);

/**
 *  \brief Get the Current R5F core's SCTLR register value
 *  \return Current R5F core's SCTLR register value
 */
u32 armR5ReadSCTLRReg(void);

/**
 *  \brief Get the Current R5F core's ACTLR register value
 *  \return Current R5F core's ACTLR register value
 */
u32 armR5ReadACTLRReg(void);

/**
 *  \brief Get the Current R5F core's Build Options 2 register value
 *  \return Current R5F core's Build Options 2 register value
 */
u32 armR5ReadBuildOptions2Reg(void);

/**
 *  \brief R5F inject 1bit ECC error or 2bit ECC error to core's TCM(ATCM/B0TCM/B1TCM)
 *
 *  \param inject_addr          [IN]   TCM(ATCM/B0TCM/B1TCM) addr to inject ECC error
 *  \param inject_bits          [IN]   1/2
 *  \param tcm_ecc_onoff_bit    [IN]   BIT(25) for ATCM,   BIT(26) | BIT(27) for B0TCM/B1TCM
 *
 *  \return None
 */
void armR5TCMECCbitinject(u32 inject_addr, u32 inject_bits, u32 tcm_ecc_onoff_bit);

/**
 *  \brief  enable AXI slave cache RAM access by set ACTLR's AXISCEN bit
 *  \return None
 */
void armR5CacheEnableAxiAccess(void);

/**
 *  \brief  enable Cache ECC Checking by set ACTLR's CEC bit (API need execute before enable cache)
 *  \return None
 */
void armR5CacheEnableEcc(void);

#endif
