#ifndef __CONFIG_M57_COMMON_H
#define __CONFIG_M57_COMMON_H

/************************* Common Config: boot **************************/
#define CONFIG_ARCH_AXERA_M57

#define CONFIG_SUPPORT_SPL
#define CONFIG_SPL
#define CONFIG_SPL_BUILD

#define CONFIG_CPU_V7R

#define CONFIG_SPL_DM

#define CONFIG_SPL_EARLY_BSS

//#define CONFIG_SPL_SKIP_LOWLEVEL_INIT 1

#define CONFIG_TCMA_ADDR     0x0

#define CONFIG_VECTORS_LOW


/************************* Compatible Config:  sbl/autosar/cv && haps/qemu/evm **************************/

#if defined(PRODUCT_SBL)

#if defined(BOARD_HAPS)
#include "sbl/sbl_haps.h"
#elif defined(BOARD_ZEBU)
#include "sbl/sbl_zebu.h"
#elif defined(BOARD_QEMU)
#include "sbl/sbl_qemu.h"
#elif defined(BOARD_EVB)
#include "sbl/sbl_evb.h"
#elif defined(BOARD_DEMO)
#if defined(SAFETY_DEBUG)
#include "sbl/debug_sbl_demo.h"
#else
#include "sbl/sbl_demo.h"
#endif
#endif

#elif defined(PRODUCT_AUTOSAR)

#if defined(BOARD_HAPS)
#include "autosar/autosar_haps.h"
#elif defined(BOARD_QEMU)
#include "autosar/autosar_qemu.h"
#elif defined(BOARD_EVB)
#include "autosar/autosar_evb.h"
#elif defined(BOARD_DEMO)
#include "autosar/autosar_demo.h"
#endif

#elif defined(PRODUCT_CAMERA)
#if defined(SAFETY_DEBUG)
#include "camera/debug_camera_demo.h"
#else
#include "camera/camera_demo.h"
#endif

#elif defined(PRODUCT_BARE_DEMO)

#if defined(BOARD_HAPS)
#include "bare_demo/bare_demo_haps.h"
#elif defined(BOARD_ZEBU)
#include "bare_demo/bare_demo_zebu.h"
#elif defined(BOARD_QEMU)
#include "bare_demo/bare_demo_qemu.h"
#elif defined(BOARD_EVB)
#include "bare_demo/bare_demo_evb.h"
#elif defined(BOARD_DEMO)
#include "bare_demo/bare_demo_demo.h"
#endif

#elif defined(PRODUCT_CV)

#if defined(BOARD_HAPS)
#include "cv/cv_haps.h"
#elif defined(BOARD_ZEBU)
#include "cv/cv_zebu.h"
#elif defined(BOARD_QEMU)
#include "cv/cv_qemu.h"
#elif defined(BOARD_EVB)
#include "cv/cv_evb.h"
#elif defined(BOARD_DEMO)
#include "cv/cv_demo.h"
#endif

#endif


#if defined(CURRENT_CORE0)
#define CONFIG_SPL_TEXT_BASE           CONFIG_CORE0_SPL_TEXT_BASE
#define CONFIG_SPL_MAX_SIZE            CONFIG_CORE0_SPL_MAX_SIZE
#define CONFIG_SPL_BSS_START_ADDR      CONFIG_CORE0_SPL_BSS_START_ADDR
#define CONFIG_SPL_BSS_MAX_SIZE        CONFIG_CORE0_SPL_BSS_MAX_SIZE
#elif defined(CURRENT_CORE1)
#define CONFIG_SPL_TEXT_BASE           CONFIG_CORE1_SPL_TEXT_BASE
#define CONFIG_SPL_MAX_SIZE            CONFIG_CORE1_SPL_MAX_SIZE
#define CONFIG_SPL_BSS_START_ADDR      CONFIG_CORE1_SPL_BSS_START_ADDR
#define CONFIG_SPL_BSS_MAX_SIZE        CONFIG_CORE1_SPL_BSS_MAX_SIZE
#endif


#define IRQ_SP_SIZE                    0x100
#define SYS_INIT_IRQ_SP_ADDR           (CONFIG_SPL_BSS_START_ADDR - IRQ_SP_SIZE)

#define CONFIG_CUSTOM_SYS_INIT_SP_ADDR (SYS_INIT_IRQ_SP_ADDR - 0x10)
#define SYS_INIT_SP_ADDR               CONFIG_CUSTOM_SYS_INIT_SP_ADDR
#define SVC_SP_SIZE                    (SYS_INIT_SP_ADDR - (CONFIG_SPL_TEXT_BASE + CONFIG_SPL_MAX_SIZE))

#if defined(CONFIG_SYS_MALLOC_SIZE)
#define CONFIG_SYS_MALLOC_START        (CONFIG_SPL_BSS_START_ADDR + CONFIG_SPL_BSS_MAX_SIZE)
#endif


#if defined(BOARD_HAPS)
#define CONFIG_R5F_CORE_BASE_CLK_M     10 //1000
#define TMR32_BASE_CLK    10000000
#define UART_BASE_CLK     10000000
#define CONSOLE_UART      0

#elif defined(BOARD_ZEBU) || defined(BOARD_DEMO) || defined(BOARD_EVB)
#define CONFIG_R5F_CORE_BASE_CLK_M     1000 //996
#define TMR32_BASE_CLK    24000000
//#define UART_BASE_CLK   10000000
#define CONSOLE_UART      0

#elif defined(BOARD_QEMU)
#define CONFIG_R5F_CORE_BASE_CLK_M     2700
#define TMR32_BASE_CLK    133000000
#define UART_BASE_CLK     10000000
#define CONSOLE_UART      0

#endif


#endif /* __CONFIG_M57_COMMON_H */
