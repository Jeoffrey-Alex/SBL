#ifndef __IMG_HEADER_H__
#define __IMG_HEADER_H__

#include "cmn.h"
#include "spi-mem.h"

struct basic_img_header{
	u32 check_sum;//0x00
	u32 magic_data;//0x04, should be 0x55543322
	u32 capability;
	u32 pre_img_size; //Possibly part of the image size is loaded in romcode
	u32 img_check_sum;
	u32 img_size;
	u32 ddr_bin_offset;
	u32 reserved0[121];
	/* location is 512 byte */
	u32 key_n_header;
	u32 rsa_key_n[96];
	u32 key_e_header;
	u32 rsa_key_e;
	u32 sig_header;
	u32 signature[96];
};

/* basic_img_header capbility bit field */
#define BASIC_IMG_GZIP_EN                       (1 << 0)
#define BASIC_RSA_3072_MODE                     (1 << 1)
#define BASIC_IMG_CIPHER_ENABLE                 (1 << 2)

#define SPL_IMG_HEADER_SIZE         (0x600)
#define AUTOSAR_IMG_HEADER_SIZE     (0x600)



#define HEADER_SPI_OP_NUM           20

struct uart_stat_info_t {
	u32 disable : 1;
	u32 timeout : 7;
	u32 bps     : 24;
};

struct sbl_opt_param_t {
	u32 bus_clk : 8; // current freq xx MHz. 0MHz ~ 255MHz
	u32 pll_sel : 2; // 0 ~ 3 freq point
	u32 dqs_en : 1;
	u32 dqs_inverted : 1;
	u32 cmd_convert : 1;
	u32 data_convert : 1;
	u32 reserved : 2;
	u32 rx_delay : 8;
	u32 rx_edge : 1;
	u32 rxdqs_delay: 7;
};

struct img_header{
	u32 check_sum;//0x00
	u32 magic_data;//0x04, should be 0x55543322
	u32 capability;
	u32 img_size;
	u32 img_check_sum;
	u32 fw_size;
	u32 fw_check_sum;
	u32 fw_flash_offset;
	u32 img_load_zip_addr;
	u32 autosar_flash_addr[2];
	u32 autosar_load_addr;
	/*
	 * [1:0]: nand page_size, page_size = 2^(nand_nor_cfg[1:0] + 11), 2KB ~ 16KB
	 * [4:2]: nand block_size, block_size = 2^(nand_nor_cfg[4:2] + 16), 64KB ~ 8MB
	 * [6:5]: nand oob_size, oob_size = 2^(nand_nor_cfg[6:5] + 6), 64Bytes ~ 512Bytes
	 * [7]: nand bad block marker size, if nand_nor_cfg[7] is 0, the bad block marker
	 * is 1 byte, if nand_type[7] is 1, bad block marker is 2 bytes.
	 * [15: 8]: nor QE read status register cmd
	 * [23:16]: nor QE write status register cmd
	 * [31:24]: nor QE bit offset
	 */
	u32 nand_nor_cfg;
	/*
	 * [1:0]: nand planes, 1 ~ 3
	 * [2]: nor write enable use 0x50
	 * [3]: use header spi-mem op in BUS_WIDTH_4
	 */
	u32 nand_ext_cfg;
	/*
	 * [7:0]: Receive Data (rxd) Sample Delay
	 * [8:8]: Receive Data (rxd) Sampling Edge
	 * [15:9]: Reserved
	 * [23:16]: TXD Drive edge register which decided the driving edge of transmit data
	 * [31:17]: Reserved
	 */
	u32 flash_delay_setting[2];
	u32 emmc_phy_legacy_delayline;
	u32 emmc_phy_hs_delayline;
	u32 sd_phy_default_delayline;
	u32 security_attr;
	struct uart_stat_info_t uart_stat_info;
	union {
		struct header_spi_mem_op extend_op[HEADER_SPI_OP_NUM];
		u32 __pad[80];
	};
	struct sbl_opt_param_t sbl_opt_param;
	u32 reserved[26];
	/* location is 512 byte */
	u32 key_n_header;
	u32 rsa_key_n[96];
	u32 key_e_header;
	u32 rsa_key_e;
	u32 sig_header;
	u32 signature[96];
};

#define IMG_HEADER_MAGIC_DATA       (0x55543322)

#define FIRST_HEAD_SIZE             (512)
#define SECOND_HEAD_SIZE            (1024)
#define IMG_HEADER_SIZE             (FIRST_HEAD_SIZE + SECOND_HEAD_SIZE) //512 + 1024
#define IMG_PKG_SIZE                (0x20000)  //128K
#define MAX_BLK__SIZE               (0x200000) //2M


/* img_header capbility bit field */
#define MMC_BUSWIDTH_4                          (1 << 0)
#define MMC_BUSWIDTH_8                          (1 << 1)
#define SPI_NAND_BUSWIDTH_4                     (1 << 2)
#define SPI_NOR_BUSWIDTH_4                      (1 << 3)
#define SPI_SLV_BUSWIDTH_RX_TX_1                (1 << 4)
#define SPI_SLV_BUSWIDTH_4                      (1 << 5)
#define SDCARD_BUSWIDTH_4                       (1 << 6)
#define SDIO_BUSWIDTH_4                         (1 << 7)
#define CPU_CLK_CONFIG                          (1 << 8)
#define IMG_CHECK_ENABLE                        (1 << 9) //to enable image checksum verify, if check fail, read the backup from flash
#define FW_CHECK_ENABLE                         (1 << 10) //to enable FW image checksum verify, if check fail, read the backup from flash
#define MMC_BUSCLK_25M                          (1 << 11)
#define MMC_BUSCLK_50M                          (1 << 12)
#define SPI_NAND_BUSCLK_25M                     (1 << 13)
#define SPI_NAND_BUSCLK_50M                     (1 << 14)
#define SPI_NOR_BUSCLK_25M                      (1 << 15)
#define SPI_NOR_BUSCLK_50M                      (1 << 16)
#define SPI_NOR_BUSWIDTH_8                      (1 << 17)
#define SPI_NOR_DDR_EN                          (1 << 18)
#define SPI_NAND_BUSWIDTH_8                     (1 << 19)
#define SPI_NAND_DDR_EN                         (1 << 20)
#define SPI_DQS_EN                              (1 << 21)
#define IMG_GZIP_EN                             (1 << 22)
#define FLASH_TX_OPCODE_BYTEORDER_CONVERT       (1 << 23) // 当指令长度、地址长度和DFS配置成16bit或者32bit的时候,控制器发送cmd和addr是否进行字节序翻转
#define FLASH_DATA_BYTEORDER_CONVERT            (1 << 24) // 当指令长度、地址长度和DFS配置成16bit或者32bit的时候,控制器发送和接收数据的时候，是否进行字节序翻转
#define MANAGE_AB                               (1 << 30)
#define SBL_USE_INDEPENDENT_OPTIMIZATIONS       (1 << 31) // 该配置用于控制sbl是否使用一些独立flash参数，1，使用独立flash参数；为0，则仍和romcode共用一套参数

/* img_header security_attr bit field */
#define RSA_3072_MODE                           (1 << 0)
#define SW_SECUREBOOT_ENABLE                    (1 << 1)
#define IMG_CIPHER_ENABLE                       (1 << 2)
#define CE_CLK_UP_MODE                          (1 << 3)

#endif
