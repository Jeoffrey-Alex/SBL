#include "common_spl.h"

    .align  2
/**************************************************  ARM R5 APIs: Cache  ***************************************************/
//==============================================================================
//   void armR5CacheEnableICache(u32 enable)
//==============================================================================
ENTRY(armR5CacheEnableICache)
    MRC     p15, #0, r1, c1, c0, #0         // Read SCTLR
    CMP     r0, #0
    BEQ     armR5CacheEnableICaches_disable
    ORR     r1, r1, #(1<<12)                // Set I bit (enable L1 instruction caches)
    MOV     r2, #0
    MCR     p15, #0, r2, c7, c5, #0         // Invalidate entire instruction cache
    B       armR5CacheEnableICaches_00
armR5CacheEnableICaches_disable:
    BIC     r1, r1, #(1<<12)                // Clear I bit (disable L1 instruction caches)
armR5CacheEnableICaches_00:
    DSB
    MCR     p15, #0, r1, c1, c0, #0         // Write modified SCTLR
    ISB
    BX      lr
ENDPROC(armR5CacheEnableICache)

//==============================================================================
//   void armR5CacheEnableDCache(u32 enable)
//==============================================================================
ENTRY(armR5CacheEnableDCache)
    MRC     p15, #0, r1, c1, c0, #0         // Read SCTLR
    CMP     r0, #0
    BEQ     armR5CacheEnableDCaches_disable
    ORR     r1, r1, #(1<<2)                 // Set C bit (enable L1 data caches)
    DSB
    MOV     r2, #0
    MCR     p15, #0, r2, c15, c5, #0        // Invalidate entire data cache
    B       armR5CacheEnableDCaches_00
armR5CacheEnableDCaches_disable:
    BIC     r1, r1, #(1<<2)                 // Clear C bit (disable L1 data caches)
armR5CacheEnableDCaches_00:
    DSB
    MCR     p15, #0, r1, c1, c0, #0         // Write modified SCTLR
    BX      lr
ENDPROC(armR5CacheEnableDCache)

//==============================================================================
//   u32 armR5CacheGetIcacheLineSize(void)
//==============================================================================
ENTRY(armR5CacheGetIcacheLineSize)
    DMB
    MRC       p15, #0, r0, c0, c0, #1   // Read Cache Type Register
    UBFX      r0, r0, #0, #4            // Extract the iMinLine
    ADD       r0, r0, #2                // Convert words to bytes
    MOV       r1, #1
    LSL       r0, r1, r0                // Calculate the line size
    BX        lr
ENDPROC(armR5CacheGetIcacheLineSize)

//==============================================================================
//   u32 armR5CacheGetDcacheLineSize(void)
//==============================================================================
ENTRY(armR5CacheGetDcacheLineSize)
    DMB
    MRC       p15, #0, r0, c0, c0, #1   // Read Cache Type Register
    UBFX      r0, r0, #16, #4           // Extract the DMinLine
    ADD       r0, r0, #2                // Convert words to bytes
    MOV       r1, #1
    LSL       r0, r1, r0                // Calculate the line size
    BX        lr
ENDPROC(armR5CacheGetDcacheLineSize)

//==============================================================================
//   void armR5CacheEnableAllCache(u32 enable)
//==============================================================================
ENTRY(armR5CacheEnableAllCache)
    PUSH    {lr}
    BL      armR5CacheEnableICache
    BL      armR5CacheEnableDCache
    POP     {lr}
    BX      lr
ENDPROC(armR5CacheEnableAllCache)

//==============================================================================
//   void armR5CacheInvalidateAllIcache(void)
//==============================================================================
ENTRY(armR5CacheInvalidateAllIcache)
    DMB     // Ensure all previous memory accesses are completed
    MOV     r0, #0
    MCR     p15, #0, r0, c7, c5, #0         // Invalidate I caches
    DSB
    ISB
    BX      lr
ENDPROC(armR5CacheInvalidateAllIcache)

//==============================================================================
//   void armR5CacheInvalidateAllDcache(void)
//==============================================================================
ENTRY(armR5CacheInvalidateAllDcache)
    DMB     // Ensure all previous memory accesses are completed
    MOV     r0, #0
    MCR     p15, #0, r0, c15, c5, #0        // Invalidate D caches
    DSB
    ISB
    BX      lr
ENDPROC(armR5CacheInvalidateAllDcache)

//==============================================================================
//   void armR5CacheInvalidateAllCache(void)
//==============================================================================
ENTRY(armR5CacheInvalidateAllCache)
    PUSH    {lr}
    BL      armR5CacheInvalidateAllIcache
    BL      armR5CacheInvalidateAllDcache
    POP     {lr}
    BX      lr
ENDPROC(armR5CacheInvalidateAllCache)

//==============================================================================
//   void armR5CacheInvalidateIcacheMva(u32 address)
//==============================================================================
ENTRY(armR5CacheInvalidateIcacheMva)
    DMB     // Ensure all previous memory accesses are completed
    MCR     p15, #0, r0, c7, c5, #1
    DSB
    BX      lr
ENDPROC(armR5CacheInvalidateIcacheMva)

//==============================================================================
//   void armR5CacheInvalidateDcacheMva(u32 address)
//==============================================================================
ENTRY(armR5CacheInvalidateDcacheMva)
    DMB     // Ensure all previous memory accesses are completed
    MCR     p15, #0, r0, c7, c6, #1
    DSB
    BX      lr
ENDPROC(armR5CacheInvalidateDcacheMva)

//==============================================================================
//   void armR5CacheCleanDcacheMva(u32 address)
//==============================================================================
ENTRY(armR5CacheCleanDcacheMva)
    DMB     // Ensure all previous memory accesses are completed
    MCR     p15, #0, r0, c7, c10, #1
    DSB

    BX      lr
ENDPROC(armR5CacheCleanDcacheMva)

//==============================================================================
//   void armR5CacheCleanInvalidateDcacheMva(u32 address)
//==============================================================================
ENTRY(armR5CacheCleanInvalidateDcacheMva)
    MCR     p15, #0, r0, c7, c14, #1
    BX      lr
ENDPROC(armR5CacheCleanInvalidateDcacheMva)




/**************************************************  ARM R5 APIs: MPU  ***************************************************/
//==============================================================================
//    u32 armR5MpuGetNumRegions(void)
//==============================================================================
ENTRY(armR5MpuGetNumRegions)
    MRC     p15, #0, r0, c0, c0, #4         // Read MPUIR (MPU Type Register)
    LSR     r0, r0, #8                      // Shift and
    AND     r0, r0, #0xFF                   // mask to get DRegion
    BX      lr
ENDPROC(armR5MpuGetNumRegions)

//==============================================================================
//    void armR5MpuEnable(u32 enable)
//==============================================================================
ENTRY(armR5MpuEnable)
    MRC     p15, #0, r1, c1, c0, #0         // Read SCTLR (System Control Register)
    CMP     r0, #0
    BEQ     armR5MpuEnable_disable
    ORR     r1, r1, #0x1                    // Set M bit to enable MPU
    B       armR5MpuEnable_00
armR5MpuEnable_disable:
    BIC     r1, r1, #0x1                    // Clr M bit to disable MPU
armR5MpuEnable_00:
    DSB
    MCR     p15, #0, r1, c1, c0, #0         // Write modified SCTLR
    ISB
    BX      lr
ENDPROC(armR5MpuEnable)

//==============================================================================
//    void armR5MpuCfgRegion(u32 regionNum, u32 baseAddrRegVal, u32 sizeRegVal, u32 accessCtrlRegVal)
//==============================================================================
ENTRY(armR5MpuCfgRegion)
    AND     r0, r0, #0xF
    MCR     p15, #0, r0, c6, c2, #0         // Write RGNR (MPU Region Number Register)
    BIC     r1, r1, #0x1F                   // Base address must be 16-bit aligned
    MCR     p15, #0, r1, c6, c1, #0         // Write MPU Region Base Address Register
    MCR     p15, #0, r2, c6, c1, #2         // Write Data MPU Region Size and Enable Register
    MCR     p15, #0, r3, c6, c1, #4         // Write MPU Region Access Control Register
    BX      lr
ENDPROC(armR5MpuCfgRegion)

//==============================================================================
//    void armR5MpuEnableRegion(u32 regionNum, u32 enable)
//==============================================================================
ENTRY(armR5MpuEnableRegion)
    AND     r0, r0, #0xF
    MCR     p15, #0, r0, c6, c2, #0         // Write RGNR (MPU Region Number Register)
    MRC     p15, #0, r2, c6, c1, #2         // Read Data MPU Region Size and Enable Register
    CMP     r1, #0
    BEQ     armR5MpuEnableRegion_disable
    ORR     r2, r2, #0x1                    // Set Enable bit to enable MPU region
    B       armR5MpuEnableRegion_00
armR5MpuEnableRegion_disable:
    BIC     r2, r2, #0x1                    // Clr Enable bit to disable MPU region
armR5MpuEnableRegion_00:
    DSB
    MCR     p15, #0, r2, c6, c1, #2         // Write modified Data MPU Region Size and Enable Register
    ISB
    BX      lr
ENDPROC(armR5MpuEnableRegion)

//==============================================================================
//    u32 armR5MpuGetRegionBaseAddr(u32 regionNum)
//==============================================================================
ENTRY(armR5MpuGetRegionBaseAddr)
    AND     r0, r0, #0xF
    MCR     p15, #0, r0, c6, c2, #0         // Write RGNR (MPU Region Number Register)
    MRC     p15, #0, r0, c6, c1, #0         // Read MPU Region Base Address Register
    BX      lr
ENDPROC(armR5MpuGetRegionBaseAddr)

//==============================================================================
//    u32 armR5MpuGetRegionSizeEn(u32 regionNum)
//==============================================================================
ENTRY(armR5MpuGetRegionSizeEn)
    AND     r0, r0, #0xF
    MCR     p15, #0, r0, c6, c2, #0         // Write RGNR (MPU Region Number Register)
    MRC     p15, #0, r0, c6, c1, #2         // Read Data MPU Region Size and Enable Register
    BX      lr
ENDPROC(armR5MpuGetRegionSizeEn)

//==============================================================================
//    u32 armR5MpuGetRegionAttrAccessCtrl(u32 regionNum)
//==============================================================================
ENTRY(armR5MpuGetRegionAttrAccessCtrl)
    AND     r0, r0, #0xF
    MCR     p15, #0, r0, c6, c2, #0         // Write RGNR (MPU Region Number Register)
    MRC     p15, #0, r0, c6, c1, #4         // Read MPU Region Attributes and Access Control Register
    BX      lr
ENDPROC(armR5MpuGetRegionAttrAccessCtrl)



/**************************************************  ARM R5 APIs: PMU  ***************************************************/

//==============================================================================
//   void armR5PmuSelectCntr(u32 cntrNum)
//==============================================================================
ENTRY(armR5PmuSelectCntr)
    AND     r0, r0, #0x1F
    MCR     p15, #0, r0, c9, c12, #5        // Write PMSELR Register
    BX      lr
ENDPROC(armR5PmuSelectCntr)

//==============================================================================
//   void armR5PmuCfg(u32 cycleCntDiv, u32 exportEvents, u32 userEnable)
//==============================================================================
ENTRY(armR5PmuCfg)
    MRC     p15, #0, r3, c9, c12, #0        // Read PMCR Register
    BIC     r3, r3, #((1<<3) | (1<<4))      // Clear D and X bits
    CMP     r0, #0
    BEQ     armR5PmuCfg_00
    ORR     r3, r3, #(1<<3)                 // Set D bit
armR5PmuCfg_00:
    CMP     r1, #0
    BEQ     armR5PmuCfg_01
    ORR     r3, r3, #(1<<4)                 // Set X bit
armR5PmuCfg_01:
    MCR     p15, #0, r3, c9, c12, #0        // Write PMCR Register
    EOR     r3, r3, r3                      // Clear r3
    CMP     r2, #0
    BEQ     armR5PmuCfg_02
    ORR     r3, r3, #1
armR5PmuCfg_02:
    MCR     p15, #0, r3, c9, c14, #0        // Write PMUSERENR Register
    BX      lr
ENDPROC(armR5PmuCfg)

//==============================================================================
//   void armR5PmuEnableAllCntrs(u32 enable)
//==============================================================================
ENTRY(armR5PmuEnableAllCntrs)
    MRC     p15, #0, r1, c9, c12, #0        // Read PMCR
    CMP     r0, #0
    BEQ     armR5PmuEnableAllCntrs_disable
    ORR     r1, r1, #0x1                    // Set E bit to enable all counters
    B       armR5PmuEnableAllCntrs_00
armR5PmuEnableAllCntrs_disable:
    BIC     r1, r1, #0x1                    // Clr E bit to disable all counters
armR5PmuEnableAllCntrs_00:
    MCR     p15, #0, r1, c9, c12, #0        // Write modified PMCR
    BX      lr
ENDPROC(armR5PmuEnableAllCntrs)

//==============================================================================
//   u32 armR5PmuGetNumCntrs(void)
//==============================================================================
ENTRY(armR5PmuGetNumCntrs)
    MRC     p15, #0, r0, c9, c12, #0        // Read PMCR (Performance Monitor Control Register)
    LSR     r0, r0, #11                     // Shift and
    AND     r0, r0, #0x1F                   // mask to get N
    BX      lr
ENDPROC(armR5PmuGetNumCntrs)

//==============================================================================
//   void armR5PmuCfgCntr(u32 cntrNum, ArmR5PmuEventType eventType)
//==============================================================================
ENTRY(armR5PmuCfgCntr)
    PUSH    {lr}
    BL      armR5PmuSelectCntr              // Select register
    AND     r1, r1, #0xFF
    MCR     p15, #0, r1, c9, c13, #1        // Write PMXEVTYPERx Register
    POP     {lr}
    BX      lr
ENDPROC(armR5PmuCfgCntr)

//==============================================================================
//   void armR5PmuEnableCntrOverflowIntr(u32 cntrNum, u32 enable)
//==============================================================================
ENTRY(armR5PmuEnableCntrOverflowIntr)
    AND     r0, r0, #0x1F                   // cntrNum must be <= 31
    MOV     r2, #1
    LSL     r0, r2, r0                      // r0 is bit-mask corresponding to cntrNum
    CMP     r1, #0
    BEQ     armR5PmuEnableCntrOverflowIntr_clear
    MCR     p15, #0, r0, c9, c14, #1        // Write PMINTENSET Register (writes of 0 have no effect)
    B       armR5PmuEnableCntrOverflowIntr_00
armR5PmuEnableCntrOverflowIntr_clear:
    MCR     p15, #0, r0, c9, c14, #2        // Write PMINTENCLR Register (writes of 0 have no effect)
armR5PmuEnableCntrOverflowIntr_00:
    BX      lr
ENDPROC(armR5PmuEnableCntrOverflowIntr)

//==============================================================================
//   void armR5PmuEnableCntr(u32 cntrNum, u32 enable)
//==============================================================================
ENTRY(armR5PmuEnableCntr)
    AND     r0, r0, #0x1F                   // cntrNum must be <= 31
    MOV     r2, #1
    LSL     r0, r2, r0                      // r0 is bit-mask corresponding to cntrNum
    CMP     r1, #0
    BEQ     armR5PmuEnableCntrs_clear
    MCR     p15, #0, r0, c9, c12, #1        // Write PMCNTENSET Register (writes of 0 have no effect)
    B       armR5PmuEnableCntrs_00
armR5PmuEnableCntrs_clear:
    MCR     p15, #0, r0, c9, c12, #2        // Write PMCNTENCLR Register (writes of 0 have no effect)
armR5PmuEnableCntrs_00:
    BX      lr
ENDPROC(armR5PmuEnableCntr)

//==============================================================================
//   u32 armR5PmuReadCntr(u32 cntrNum);
//==============================================================================
ENTRY(armR5PmuReadCntr)
    PUSH    {lr}
    CMP     r0, #0x1f
    BEQ     armR5PmuReadCntr_cycles
    BL      armR5PmuSelectCntr              // Select register
    MRC     p15, #0, r0, c9, c13, #2        // Read current PMNx Register
    B       armR5PmuReadCntr_00
armR5PmuReadCntr_cycles:
    MRC     p15, #0, r0, c9, c13, #0        // Read PMCCNTR Register
armR5PmuReadCntr_00:
    POP     {lr}
    BX      lr
ENDPROC(armR5PmuReadCntr)

//==============================================================================
//   void  armR5PmuSetCntr(u32 cntrNum, u32 cntrVal);
//==============================================================================
ENTRY(armR5PmuSetCntr)
    PUSH    {lr}
    CMP     r0, #0x1f
    BEQ     armR5PmuSetCntr_cycles
    BL      armR5PmuSelectCntr              // Select register
    MCR     p15, #0, r1, c9, c13, #2        // Write current PMNx Register
    B       armR5PmuSetCntr_00
armR5PmuSetCntr_cycles:
    MCR     p15, #0, r1, c9, c13, #0        // Write PMCCNTR Register
armR5PmuSetCntr_00:
    POP     {lr}
    BX      lr
ENDPROC(armR5PmuSetCntr)

//==============================================================================
//   u32 armR5PmuReadCntrOverflowStatus(void)
//==============================================================================
ENTRY(armR5PmuReadCntrOverflowStatus)
    MRC     p15, #0, r0, c9, c12, #3        // Read PMOVSR Register
    BX      lr
ENDPROC(armR5PmuReadCntrOverflowStatus)

//==============================================================================
//   void armR5PmuClearCntrOverflowStatus(u32 cntrMask)
//==============================================================================
ENTRY(armR5PmuClearCntrOverflowStatus)
    MCR     p15, #0, r0, c9, c12, #3        // Write PMOVSR Register
    BX      lr
ENDPROC(armR5PmuClearCntrOverflowStatus)

//==============================================================================
//   void armR5PmuResetCycleCnt(void)
//==============================================================================
ENTRY(armR5PmuResetCycleCnt)
    MRC     p15, #0, r0, c9, c12, #0        // Read PMCR
    ORR     r0, r0, #(1<<2)                 // Set C bit to reset the cycle counter, PMCCNTR, to zero
    MCR     p15, #0, r0, c9, c12, #0        // Write modified PMCR
    BX      lr
ENDPROC(armR5PmuResetCycleCnt)

//==============================================================================
//   void armR5PmuResetCntrs(void)
//==============================================================================
ENTRY(armR5PmuResetCntrs)
    MRC     p15, #0, r0, c9, c12, #0        // Read PMCR
    ORR     r0, r0, #(1<<1)                 // Set P bit to reset all event counters to zero
    MCR     p15, #0, r0, c9, c12, #0        // Write modified PMCR
    BX      lr
ENDPROC(armR5PmuResetCntrs)


/**************************************************  ARM R5 APIs: MISC  ***************************************************/

//==============================================================================
//   void armR5AlignFaultCheck(u32 enable)
//==============================================================================
ENTRY(armR5AlignFaultCheck)
    MRC     p15, #0, r1, c1, c0, #0         // Read SCTLR
    CMP     r0, #0
    BEQ    armR5AlignFaultCheck_disable
    ORR     r1, r1, #(1<<1)                 // Set A bit (enable  strict alignment fault checking)
    B       armR5AlignFaultCheck_00
armR5AlignFaultCheck_disable:
    BIC     r1, r1, #(1<<1)                 // Clear A bit (disable  strict alignment fault checking)
armR5AlignFaultCheck_00:
    DSB
    MCR     p15, #0, r1, c1, c0, #0         // Write modified SCTLR
    BX      lr
ENDPROC(armR5AlignFaultCheck)

//==============================================================================
//   u32 armR5ReadMpidrReg(void)
//==============================================================================
ENTRY(armR5ReadMpidrReg)
    DMB
    MRC p15, #0, r0, c0, c0, #5             // Read MPIDR
    BX        lr
ENDPROC(armR5ReadMpidrReg)

//==============================================================================
//   u32 armR5ReadSCTLRReg(void)
//==============================================================================
ENTRY(armR5ReadSCTLRReg)
    MRC p15, #0, r0, c1, c0, #0             // Read SCTLR
    BX        lr
ENDPROC(armR5ReadSCTLRReg)

//==============================================================================
//   u32 armR5ReadACTLRReg(void)
//==============================================================================
ENTRY(armR5ReadACTLRReg)
    MRC p15, #0, r0, c1, c0, #1             // Read ACTLR
    BX        lr
ENDPROC(armR5ReadACTLRReg)

//==============================================================================
//   u32 armR5ReadBuildOptions2Reg(void)
//==============================================================================
ENTRY(armR5ReadBuildOptions2Reg)
    MRC p15, #0, r0, c15, c2, #1             // Read Build Options 2
    BX        lr
ENDPROC(armR5ReadBuildOptions2Reg)


//==============================================================================
//   void armR5TCMECCbitinject(u32 inject_addr, u32 inject_bits, u32 tcm_ecc_onoff_bit)
//==============================================================================
ENTRY(armR5TCMECCbitinject)
	PUSH    {r4, r5, r6, r7, r8}

	// Setup - these addresses MUST be doubleword aligned
	MOV r7, r0				// Address of victim TCM location to insert error
	ADD r8, r7, #8			// Address of scratch memory location
	LDR r4, =0xDEAFBEEF
	LDR r5, =0xCAFEBABE
	STR r4, [r7]
	STR r5, [r7, #0x4]

	// Disable ECC - ATCM
	MRC p15, 0, r4, c1, c0, 1	// Read aux ctl
	BIC r4, r4, r2
	MCR p15, 0, r4, c1, c0, 1

	// Memory barrier to ensure all previous accesses have completed
	DMB

	// Read data and introduce ECC error
	LDRD r4, [r7] 			// Read data to corrupt
	STRD r4, [r8]	 		// Store data to corrupt in scratch location

	LSR  r6, r4, #16 		// Only interested in 3rd byte
    CMP     r1, #1
    BEQ    armR5TCMECC1bitinject
    EOR  r6, #0x3 			// Toggle 2 bit
    B       armR5TCMECCbitinject_00
armR5TCMECC1bitinject:
    EOR  r6, #0x2 			// Toggle 1 bit
armR5TCMECCbitinject_00:
	STRB r6, [r8, #2] 		// Store byte to corrupt data and ECC

	LDRD r4, [r8] 			// Load corrupted data back to set up internal registers
	BFI  r4, r5, #0, #8		// Merge byte 0 from upper word into lower word
	ROR  r4, r4, #24 		// Shift byte 3 into byte 0 position, byte 0 into byte 1 position.
	STRH r4, [r7, #3] 		// Store byte - data unchanged, but ECC changed

	// Enable ECC
	MRC p15, 0, r4, c1, c0, 1 // Read aux ctl
	ORR r4, r4, r2
	MCR p15, 0, r4, c1, c0, 1

	// Read data - when 1bit inject,  should get corrected from 0xDEAFBEEF to 0xDEADBEEF
	// Read data - when 2bit inject,  enter arm abort
	LDRD r4, [r7]

	POP    {r4, r5, r6, r7, r8}
	BX      lr
ENDPROC(armR5TCMECCbitinject)


//==============================================================================
//   void armR5CacheEnableAxiAccess(void)
//==============================================================================
ENTRY(armR5CacheEnableAxiAccess)
    MRC     p15, #0, r0, c1, c0, #1         // Read Auxiliary Control register
    ORR     r0, r0, #(1<<24)                // Set AXISCEN bit (enable AXI slave cache RAM access)
    DSB
    MCR     p15, #0, r0, c1, c0, #1         // Write Auxiliary Control register
    ISB
    BX      lr
ENDPROC(armR5CacheEnableAxiAccess)


//==============================================================================
//   void armR5CacheEnableEcc( void )
//   Note: API execute before enable cache
//==============================================================================
ENTRY(armR5CacheEnableEcc)
    MRC     p15, #0, r1, c1, c0, #1         // Read Auxiliary Control register
    BIC     r1, r1, #(0x7<<3)               // Clear CEC field
    ORR     r1, r1, #(1<<3)                 // Set CEC field to 3'b001 (Generate abort on ECC error, enable hardware recovery)
    MCR     p15, #0, r1, c1, c0, #1         // Write Auxiliary Control register
    BX      lr
ENDPROC(armR5CacheEnableEcc)