#ifndef __IRQCHIP_H__
#define __IRQCHIP_H__

#include "common_spl.h"
#include "cmn.h"

#ifdef CONFIG_SUPPORT_INTERRUPT

#define GIC_CPU_CTRL					0x00
#define GIC_CPU_PRIMASK					0x04
#define GIC_CPU_BINPOINT				0x08
#define GIC_CPU_INTACK					0x0c
#define GIC_CPU_EOI						0x10
#define GIC_CPU_RUNNINGPRI				0x14
#define GIC_CPU_HIGHPRI					0x18
#define GIC_CPU_ALIAS_BINPOINT			0x1c
#define GIC_CPU_ACTIVEPRIO				0xd0
#define GIC_CPU_IDENT					0xfc
#define GIC_CPU_DEACTIVATE				0x1000

#define GICC_ENABLE						0x1
#define GICC_INT_PRI_THRESHOLD			0xf0

#define GIC_CPU_CTRL_EnableGrp0_SHIFT	0
#define GIC_CPU_CTRL_EnableGrp0			(1 << GIC_CPU_CTRL_EnableGrp0_SHIFT)
#define GIC_CPU_CTRL_EnableGrp1_SHIFT	1
#define GIC_CPU_CTRL_EnableGrp1			(1 << GIC_CPU_CTRL_EnableGrp1_SHIFT)
#define GIC_CPU_CTRL_AckCtl_SHIFT		2
#define GIC_CPU_CTRL_AckCtl				(1 << GIC_CPU_CTRL_AckCtl_SHIFT)
#define GIC_CPU_CTRL_FIQEn_SHIFT		3
#define GIC_CPU_CTRL_FIQEn				(1 << GIC_CPU_CTRL_FIQEn_SHIFT)
#define GIC_CPU_CTRL_CBPR_SHIFT			4
#define GIC_CPU_CTRL_CBPR				(1 << GIC_CPU_CTRL_CBPR_SHIFT)
#define GIC_CPU_CTRL_EOImodeNS_SHIFT	9
#define GIC_CPU_CTRL_EOImodeNS			(1 << GIC_CPU_CTRL_EOImodeNS_SHIFT)

#define GICC_IAR_INT_ID_MASK			0x3ff
#define GICC_INT_SPURIOUS				1023
#define GICC_DIS_BYPASS_MASK			0x1e0

#define GIC_DIST_CTRL					0x000
#define GIC_DIST_CTR					0x004
#define GIC_DIST_IIDR					0x008
#define GIC_DIST_IGROUP					0x080
#define GIC_DIST_ENABLE_SET				0x100
#define GIC_DIST_ENABLE_CLEAR			0x180
#define GIC_DIST_PENDING_SET			0x200
#define GIC_DIST_PENDING_CLEAR			0x280
#define GIC_DIST_ACTIVE_SET				0x300
#define GIC_DIST_ACTIVE_CLEAR			0x380
#define GIC_DIST_PRI					0x400
#define GIC_DIST_TARGET					0x800
#define GIC_DIST_CONFIG					0xc00
#define GIC_DIST_SOFTINT				0xf00
#define GIC_DIST_SGI_PENDING_CLEAR		0xf10
#define GIC_DIST_SGI_PENDING_SET		0xf20

#define GICD_ENABLE						0x1
#define GICD_DISABLE					0x0
#define GICD_INT_ACTLOW_LVLTRIG			0x0
#define GICD_INT_EN_CLR_X32				0xffffffff
#define GICD_INT_EN_SET_SGI				0x0000ffff
#define GICD_INT_EN_CLR_PPI				0xffff0000
#define GICD_INT_DEF_PRI				0xa0
#define GICD_INT_DEF_PRI_X4				((GICD_INT_DEF_PRI << 24) | (GICD_INT_DEF_PRI << 16) | (GICD_INT_DEF_PRI << 8) | GICD_INT_DEF_PRI)

#define GICD_IIDR_IMPLEMENTER_SHIFT		0
#define GICD_IIDR_IMPLEMENTER_MASK		(0xfff << GICD_IIDR_IMPLEMENTER_SHIFT)
#define GICD_IIDR_REVISION_SHIFT		12
#define GICD_IIDR_REVISION_MASK			(0xf << GICD_IIDR_REVISION_SHIFT)
#define GICD_IIDR_VARIANT_SHIFT			16
#define GICD_IIDR_VARIANT_MASK			(0xf << GICD_IIDR_VARIANT_SHIFT)
#define GICD_IIDR_PRODUCT_ID_SHIFT		24
#define GICD_IIDR_PRODUCT_ID_MASK		(0xff << GICD_IIDR_PRODUCT_ID_SHIFT)


#define GICH_HCR						0x0
#define GICH_VTR						0x4
#define GICH_VMCR						0x8
#define GICH_MISR						0x10
#define GICH_EISR0 						0x20
#define GICH_EISR1 						0x24
#define GICH_ELRSR0 					0x30
#define GICH_ELRSR1 					0x34
#define GICH_APR						0xf0
#define GICH_LR0						0x100

#define GICH_HCR_EN						(1 << 0)
#define GICH_HCR_UIE					(1 << 1)
#define GICH_HCR_NPIE					(1 << 3)

#define GICH_LR_VIRTUALID				(0x3ff << 0)
#define GICH_LR_PHYSID_CPUID_SHIFT		(10)
#define GICH_LR_PHYSID_CPUID			(0x3ff << GICH_LR_PHYSID_CPUID_SHIFT)
#define GICH_LR_PRIORITY_SHIFT			23
#define GICH_LR_STATE					(3 << 28)
#define GICH_LR_PENDING_BIT				(1 << 28)
#define GICH_LR_ACTIVE_BIT				(1 << 29)
#define GICH_LR_EOI						(1 << 19)
#define GICH_LR_GROUP1					(1 << 30)
#define GICH_LR_HW						(1 << 31)

#define GICH_VMCR_ENABLE_GRP0_SHIFT		0
#define GICH_VMCR_ENABLE_GRP0_MASK		(1 << GICH_VMCR_ENABLE_GRP0_SHIFT)
#define GICH_VMCR_ENABLE_GRP1_SHIFT		1
#define GICH_VMCR_ENABLE_GRP1_MASK		(1 << GICH_VMCR_ENABLE_GRP1_SHIFT)
#define GICH_VMCR_ACK_CTL_SHIFT			2
#define GICH_VMCR_ACK_CTL_MASK			(1 << GICH_VMCR_ACK_CTL_SHIFT)
#define GICH_VMCR_FIQ_EN_SHIFT			3
#define GICH_VMCR_FIQ_EN_MASK			(1 << GICH_VMCR_FIQ_EN_SHIFT)
#define GICH_VMCR_CBPR_SHIFT			4
#define GICH_VMCR_CBPR_MASK				(1 << GICH_VMCR_CBPR_SHIFT)
#define GICH_VMCR_EOI_MODE_SHIFT		9
#define GICH_VMCR_EOI_MODE_MASK			(1 << GICH_VMCR_EOI_MODE_SHIFT)

#define GICH_VMCR_PRIMASK_SHIFT			27
#define GICH_VMCR_PRIMASK_MASK			(0x1f << GICH_VMCR_PRIMASK_SHIFT)
#define GICH_VMCR_BINPOINT_SHIFT		21
#define GICH_VMCR_BINPOINT_MASK			(0x7 << GICH_VMCR_BINPOINT_SHIFT)
#define GICH_VMCR_ALIAS_BINPOINT_SHIFT	18
#define GICH_VMCR_ALIAS_BINPOINT_MASK	(0x7 << GICH_VMCR_ALIAS_BINPOINT_SHIFT)

#define GICH_MISR_EOI					(1 << 0)
#define GICH_MISR_U						(1 << 1)

#define GICV_PMR_PRIORITY_SHIFT			3
#define GICV_PMR_PRIORITY_MASK			(0x1f << GICV_PMR_PRIORITY_SHIFT)



enum {
	IRQ_TYPE_NONE			= 0x00000000,
	IRQ_TYPE_EDGE_RISING	= 0x00000001,
	IRQ_TYPE_EDGE_FALLING	= 0x00000002,
	IRQ_TYPE_EDGE_BOTH		= (IRQ_TYPE_EDGE_FALLING | IRQ_TYPE_EDGE_RISING),
	IRQ_TYPE_LEVEL_HIGH		= 0x00000004,
	IRQ_TYPE_LEVEL_LOW		= 0x00000008,
	IRQ_TYPE_LEVEL_MASK		= (IRQ_TYPE_LEVEL_LOW | IRQ_TYPE_LEVEL_HIGH),
};



struct pt_regs {
	u32 uregs[18];
};

#define ARM_cpsr	uregs[16]
#define ARM_pc		uregs[15]
#define ARM_lr		uregs[14]
#define ARM_sp		uregs[13]
#define ARM_ip		uregs[12]
#define ARM_fp		uregs[11]
#define ARM_r10		uregs[10]
#define ARM_r9		uregs[9]
#define ARM_r8		uregs[8]
#define ARM_r7		uregs[7]
#define ARM_r6		uregs[6]
#define ARM_r5		uregs[5]
#define ARM_r4		uregs[4]
#define ARM_r3		uregs[3]
#define ARM_r2		uregs[2]
#define ARM_r1		uregs[1]
#define ARM_r0		uregs[0]
#define ARM_ORIG_r0	uregs[17]




struct gic_chip_data {
	void   *raw_dist_base;
	void   *raw_cpu_base;
	u32    gic_irqs;
};

#define gic_data_dist_base(d)	((d)->raw_dist_base)
#define gic_data_cpu_base(d)	((d)->raw_cpu_base)

#if !defined(BOARD_QEMU)
#define MAX_NUM_IRQVECTOR       (128u)
#else
#define MAX_NUM_IRQVECTOR       (256u)
#endif
#define CPUMASK_CPU0            (1u)




void gic_handle_irq(struct pt_regs *regs);


int  irqchip_init(void);

int request_irq_data(u32 irq_num, void *irq_handler, void *data);
int  request_irq(u32 irq_num, void *irq_handler);
int  free_irq(u32 irq_num);

int  set_irq_trigger(u32 irq_num, u32 type);
void enable_irq(u32 irq_num);
void disable_irq(u32 irq_num);

#endif

#endif
