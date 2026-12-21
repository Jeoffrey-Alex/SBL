#ifndef __SPI_MEM_H__
#define __SPI_MEM_H__

#include "cmn.h"

#define SPI_MEM_OP_DTR .dtr = 1

#define SPI_MEM_OP_CMD(__opcode, __buswidth)			\
	{							\
		.buswidth = __buswidth,				\
		.opcode = __opcode,				\
		.nbytes = 1,				\
		.dtr = 0,				\
	}

#define SPI_MEM_OP_EXT_CMD(__nbytes, __opcode, __buswidth, ...)	\
	{							\
		.buswidth = __buswidth,				\
		.opcode = __opcode,				\
		.nbytes = __nbytes,				\
		__VA_ARGS__					\
	}

#define SPI_MEM_OP_ADDR(__nbytes, __val, __buswidth)		\
	{							\
		.nbytes = __nbytes,				\
		.val = __val,					\
		.buswidth = __buswidth,				\
		.dtr = 0,				\
	}

#define SPI_MEM_OP_EXT_ADDR(__nbytes, __val, __buswidth, ...)	\
	{							\
		.nbytes = __nbytes,				\
		.val = __val,					\
		.buswidth = __buswidth,				\
		__VA_ARGS__					\
	}

#define SPI_MEM_OP_NO_ADDR	SPI_MEM_OP_ADDR(0, 0, 0)

#define SPI_MEM_OP_DUMMY(__nbytes, __buswidth)			\
	{							\
		.nbytes = __nbytes,				\
		.buswidth = __buswidth,				\
		.dtr = 0,				\
	}

#define SPI_MEM_OP_EXT_DUMMY(__nbytes, __buswidth, ...)		\
	{							\
		.nbytes = __nbytes,				\
		.buswidth = __buswidth,				\
		__VA_ARGS__					\
	}

#define SPI_MEM_OP_NO_DUMMY	SPI_MEM_OP_DUMMY(0, 0)

#define SPI_MEM_OP_DATA_IN(__nbytes, __buf, __buswidth)		\
	{							\
		.dir = SPI_MEM_DATA_IN,				\
		.nbytes = __nbytes,				\
		.buf.in = __buf,				\
		.buswidth = __buswidth,				\
		.dtr = 0,				\
	}

#define SPI_MEM_OP_EXT_DATA_IN(__nbytes, __buf, __buswidth, ...)	\
	{							\
		.dir = SPI_MEM_DATA_IN,				\
		.nbytes = __nbytes,				\
		.buf.in = __buf,				\
		.buswidth = __buswidth,				\
		__VA_ARGS__					\
	}

#define SPI_MEM_OP_DATA_OUT(__nbytes, __buf, __buswidth)	\
	{							\
		.dir = SPI_MEM_DATA_OUT,			\
		.nbytes = __nbytes,				\
		.buf.out = __buf,				\
		.buswidth = __buswidth,				\
		.dtr = 0,				\
	}

#define SPI_MEM_OP_EXT_DATA_OUT(__nbytes, __buf, __buswidth, ...)	\
	{							\
		.dir = SPI_MEM_DATA_OUT,			\
		.nbytes = __nbytes,				\
		.buf.out = __buf,				\
		.buswidth = __buswidth,				\
		__VA_ARGS__					\
	}

#define SPI_MEM_OP_NO_DATA	SPI_MEM_OP_DATA_OUT(0, 0, 0)

/**
 * enum spi_mem_data_dir - describes the direction of a SPI memory data
 *			   transfer from the controller perspective
 * @SPI_MEM_NO_DATA: no data transferred
 * @SPI_MEM_DATA_IN: data coming from the SPI memory
 * @SPI_MEM_DATA_OUT: data sent the SPI memory
 */
enum spi_mem_data_dir {
	SPI_MEM_NO_DATA,
	SPI_MEM_DATA_IN,
	SPI_MEM_DATA_OUT,
};

/**
 * struct spi_mem_op - describes a SPI memory operation
 * @cmd.buswidth: number of IO lines used to transmit the command
 * @cmd.opcode: operation opcode
 * @addr.nbytes: number of address bytes to send. Can be zero if the operation
 *		 does not need to send an address
 * @addr.buswidth: number of IO lines used to transmit the address cycles
 * @addr.val: address value. This value is always sent MSB first on the bus.
 *	      Note that only @addr.nbytes are taken into account in this
 *	      address value, so users should make sure the value fits in the
 *	      assigned number of bytes.
 * @dummy.nbytes: number of dummy bytes to send after an opcode or address. Can
 *		  be zero if the operation does not require dummy bytes
 * @dummy.buswidth: number of IO lanes used to transmit the dummy bytes
 * @data.buswidth: number of IO lanes used to send/receive the data
 * @data.dir: direction of the transfer
 * @data.buf.in: input buffer
 * @data.buf.out: output buffer
 */
struct spi_mem_op {
	struct {
		u8 nbytes;
		u8 buswidth;
		u8 dtr : 1;
		u16 opcode;
	} cmd;

	struct {
		u8 nbytes;
		u8 buswidth;
		u8 dtr : 1;
		u32 val;
	} addr;

	struct {
		u8 nbytes;
		u8 buswidth;
		u8 dtr;
	} dummy;

	struct {
		u8 buswidth;
		u8 dtr : 1;
		enum spi_mem_data_dir dir;
		unsigned int nbytes;
		/* buf.{in,out} must be DMA-able. */
		union {
			void *in;
			const void *out;
		} buf;
	} data;
};

#define NO_CODE       0
#define PRE_CODE      1
#define COVER_CODE    2
#define POST_CODE     3

#define TYPE_CTRL     0
#define TYPE_DATA     1

struct header_spi_mem_op {
	struct {
		// pre post cover
		u8 stage : 2;
		// Distinguishing between data and ctrl
		u8 type  : 1;
		// data/ctrl index
		u8 index : 4;
		u8 __pad : 1;
	} __attribute__((packed)) cmd_type;

	struct {
		u16 opcode;
		u8 need_write_enable : 1;
		u8 need_delay : 1;
		u8 buswidth : 3;
		u8 nbytes : 2;
		u8 dtr : 1;
	} __attribute__((packed)) cmd;

	struct {
		u8 nbytes : 3;
		u8 buswidth : 3;
		u8 dtr : 1;
		u8 __pad : 1;
		u32 val;
	} __attribute__((packed)) addr;
	struct {
		u8 nbytes;
		u8 buswidth : 3;
		u8 dtr : 1;
		u8 skip_next: 1;
		u8 use_pre_data: 1;
		u8 __pad : 2;
	} __attribute__((packed)) dummy;

	struct {
		u8 buswidth : 3;
		u8 dtr : 1;
		u8 dir : 1;
		u8 nbytes : 3;
		/* buf.{in,out} must be DMA-able. */
		union {
			u16 val;
			u8 out[2];
		} __attribute__((packed)) buf;
	} __attribute__((packed)) data;
	union {
		u16 delay; // unit 10us
		u16 mask;
	} __attribute__((packed));
}__attribute__((packed));

int flash_exec_pre_cmd(u32 flash_type);
int flash_exec_post_cmd(u32 flash_type);
int flash_get_cover_cmd(u8 type, struct spi_mem_op *op, u8 len);

#define SPI_MEM_OP(__cmd, __addr, __dummy, __data)		\
	{							\
		.cmd = __cmd,					\
		.addr = __addr,					\
		.dummy = __dummy,				\
		.data = __data,					\
	}

#endif  // __SPI_MEM_H__
