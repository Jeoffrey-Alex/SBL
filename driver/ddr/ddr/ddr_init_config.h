#ifndef __DDR_INIT_CONFIG__
#define __DDR_INIT_CONFIG__


#if defined (AX637_DDR_CONFIG_3733) || defined(AXM57_DDR_CONFIG_3733)
#define LPDDR4_CONFIG_1600              0
#define LPDDR4_CONFIG_2133              0
#define LPDDR4_CONFIG_2666              0
#define LPDDR4_CONFIG_3200              0
#define LPDDR4_CONFIG_3733              1
#define LPDDR4_CONFIG_4266              0
#else
#define LPDDR4_CONFIG_1600              0
#define LPDDR4_CONFIG_2133              0
#define LPDDR4_CONFIG_2666              0
#define LPDDR4_CONFIG_3200              0
#define LPDDR4_CONFIG_3733              0
#define LPDDR4_CONFIG_4266              1
#endif

#if defined (AX637_DDR_PINSWAP)
#define D_LP4_T12_FINAL_PINMUX_HDI
#endif

#define M57_LPDDR4_DUAL_RANK
#define DDR_EARLY_INIT_LOW_CLK
#define DDR_PLL_RG_SSC_EN
//#define DDR_INIT_PERFORMACE_PRINT

//#define DRAM_TYPE_LPDDR4
//#if !defined (DRAM_TYPE_LPDDR4)
#define RD_VREF_MID_DQEYE_HEIGHT
//#endif
#define RD_PATTERN_OPTIMIZE
#ifndef DRAM_CFG_TYPE
#define DRAM_CFG_TYPE	TYPE_LPDDR4X_2CS_2CH_X32_32GBIT
#endif

//#define DDR_DETECT_BOARD_ID
#ifdef DDR_DETECT_BOARD_ID
#define DDR_BOARD_ID_INFO_COLS	6
#endif

//#define DDR_OFFLINE_SCAN
#ifdef DDR_OFFLINE_SCAN
#define RANK_MAX        (2)
#define CA_SCAN_MAX     (128)
#define RD_SCAN_MAX     (128)
#define WR_SCAN_MAX     (128)
#define CA_BYTE_SEL_MAX (2)
#define DQ_BYTE_SEL_MAX (4)
struct training_window_t {
	u8 vref;
	u32 width;
	u32 center;
	u8 dly_start[DQ_BYTE_SEL_MAX];
	u8 dly_end[DQ_BYTE_SEL_MAX];
};
#endif

typedef enum
{
	RF_DATA_WIDTH_X16	= 0,
	RF_DATA_WIDTH_X32	= 1,
	RF_DATA_WIDTH_X64	= 2,
	RF_DATA_WIDTH_X8	= 3
}RF_DATA_WIDTH_E;

typedef enum
{
	RF_DBURST_LENGTH_8	= 3,
	RF_DBURST_LENGTH_16	= 4
}RF_DBURST_LENGTH_E;

typedef enum
{
	RF_CS_MODE_CS1_CS0	= 0,
	RF_CS_MODE_CS0_CS0	= 1,
	RF_CS_MODE_CS1_CS1	= 2,
	RF_CS_MODE_CS0_CS1	= 3
}RF_CS_MODE_E;

typedef enum
{
	RF_BANK_MODE_4	= 0,
	RF_BANK_MODE_8	= 1,
	RF_BANK_MODE_16	= 2,
	RF_BANK_MODE_32	= 3
}RF_BANK_MODE_E;

typedef enum
{
	RF_CS_POSITION_BA_CS_COL	= 0,
	RF_CS_POSITION_ADDR27		= 1,
	RF_CS_POSITION_ADDR28		= 2,
	RF_CS_POSITION_ADDR29		= 3,
	RF_CS_POSITION_ADDR30		= 4,
	RF_CS_POSITION_ADDR31		= 5,
	RF_CS_POSITION_ADDR32		= 6,
	RF_CS_POSITION_ADDR33		= 7
}RF_CS_POSITION_E;

typedef enum
{
	RF_ROW_MODE_14	= 0,
	RF_ROW_MODE_15	= 1,
	RF_ROW_MODE_16	= 2,
	RF_ROW_MODE_17	= 3,
	RF_ROW_MODE_18	= 4,
	RF_ROW_MODE_19	= 5
}RF_ROW_MODE_E;

typedef enum
{
	RF_COLUMN_MODE_8	= 0,
	RF_COLUMN_MODE_9	= 1,
	RF_COLUMN_MODE_10	= 2,
	RF_COLUMN_MODE_11	= 3,
	RF_COLUMN_MODE_12	= 4
}RF_COLUMN_MODE_E;

typedef enum
{
	DDR_SINGLE_CHANNEL	= 1,
	DDR_DUAL_CHANNEL	= 2,
	DDR_QUAD_CHANNEL	= 3
}DDR_DATA_CHANNEL;

typedef enum
{
	DDR_CAPACITY_2GBIT		= 0,
	DDR_CAPACITY_4GBIT		= 1,
	DDR_CAPACITY_8GBIT		= 2,
	DDR_CAPACITY_16GBIT		= 3,
	DDR_CAPACITY_32GBIT		= 4
}DDR_CAPACITY;

typedef enum
{
	DDR_1CS	= 1,
	DDR_2CS	= 2,
}DDR_CS_NUMS;

typedef enum
{
	TYPE_LPDDR4X  					= 0x1000,
	TYPE_LPDDR4X_1CS_2CH_X32_4GBIT  = 0x1000 | (DDR_1CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_4GBIT,
	TYPE_LPDDR4X_1CS_2CH_X32_8GBIT  = 0x1000 | (DDR_1CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_8GBIT,
	TYPE_LPDDR4X_1CS_2CH_X32_16GBIT	= 0x1000 | (DDR_1CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_16GBIT,
	TYPE_LPDDR4X_1CS_2CH_X32_32GBIT	= 0x1000 | (DDR_1CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_32GBIT,
	TYPE_LPDDR4X_2CS_2CH_X32_8GBIT	= 0x1000 | (DDR_2CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_8GBIT,
	TYPE_LPDDR4X_2CS_2CH_X32_16GBIT	= 0x1000 | (DDR_2CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_16GBIT,
	TYPE_LPDDR4X_2CS_2CH_X32_32GBIT	= 0x1000 | (DDR_2CS << 8) | (DDR_DUAL_CHANNEL << 6) | (RF_DATA_WIDTH_X32 << 4) | DDR_CAPACITY_32GBIT,
}DDR_TYPE;

typedef struct ddr_jedec_info
{
	DDR_TYPE ddr_type;
	RF_DATA_WIDTH_E rf_data_width;
	RF_DBURST_LENGTH_E rf_dburst_len;
	RF_CS_MODE_E rf_cs_mode;
	RF_BANK_MODE_E rf_bank_mode;
	RF_CS_POSITION_E rf_cs_position;
	RF_ROW_MODE_E rf_row_mode;
	RF_COLUMN_MODE_E rf_column_mode;
}DDR_JEDEC_INFO_T;

typedef struct ddr_ecc_info
{
	u64 total_size;
	u64 ecc_block_0_offset;
	u64 ecc_block_1_offset;
	u64 ecc_block_0_physic_size;
	u64 ecc_block_1_physic_size;
	u64 ecc_block_0_valid_size;
	u64 ecc_block_1_valid_size;
}DDR_ECC_INFO_T;

void ddr_info_get(void * data);

#endif
