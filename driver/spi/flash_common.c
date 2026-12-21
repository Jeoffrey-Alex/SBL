#include <stdint.h>
#include "dw_spi.h"
#include "spi-mem.h"
#include "timer.h"
#include "boot.h"
#include "spinand.h"
#include "spinor.h"
#include "printf.h"

#define SPI_FLASH_WR_EN_DIS_OP(enable)					\
	SPI_MEM_OP(SPI_MEM_OP_CMD((enable) ? 0x06 : 0x04, 1),		\
		   SPI_MEM_OP_NO_ADDR,					\
		   SPI_MEM_OP_NO_DUMMY,					\
		   SPI_MEM_OP_NO_DATA)

static int spi_flash_write_enable_op(u32 flash_type)
{
	struct spi_mem_op op = SPI_FLASH_WR_EN_DIS_OP(1);
	return spi_mem_exec_op(flash_type, &op);
}

static void ax_get_spi_mem_op(struct spi_mem_op *op, struct header_spi_mem_op *header_op)
{
	static u8 in_buf[2];
	static u8 out_buf[2];
	u16 *in_val = (u16 *)in_buf;
	u16 *out_val = (u16 *)out_buf;
	ax_memset(op, 0, sizeof(struct spi_mem_op));
	op->cmd.nbytes = header_op->cmd.nbytes;
	op->cmd.buswidth = header_op->cmd.buswidth + 1;
	op->cmd.dtr = header_op->cmd.dtr;
	op->cmd.opcode = header_op->cmd.opcode;

	op->addr.nbytes = header_op->addr.nbytes;
	op->addr.buswidth = header_op->addr.buswidth + 1;
	op->addr.dtr = header_op->addr.dtr;
	op->addr.val = header_op->addr.val;

	op->dummy.nbytes = header_op->dummy.nbytes;
	op->dummy.buswidth = header_op->dummy.buswidth + 1;
	op->dummy.dtr = header_op->dummy.dtr;

	op->data.nbytes = header_op->data.nbytes;
	op->data.buswidth = header_op->data.buswidth + 1;
	op->data.dtr = header_op->data.dtr;
	op->data.dir = SPI_MEM_DATA_OUT;
	if (header_op->data.dir == 0) {
		op->data.dir = SPI_MEM_DATA_OUT;
		op->data.buf.out = out_buf;
		if (header_op->dummy.use_pre_data == 0) {
			out_buf[0] = header_op->data.buf.out[0];
			out_buf[1] = header_op->data.buf.out[1];
		} else {
			*out_val = *in_val & header_op->mask;
			*out_val = *out_val | header_op->data.buf.val;
		}
	} else {
		op->data.dir = SPI_MEM_DATA_IN;
		op->data.buf.in = in_buf;
	}
}

static int flash_exec_header_op(u32 flash_type, struct header_spi_mem_op *header_op,
				int *skip_next)
{
	int ret = 0;
	struct spi_mem_op op;
	u16 *val = NULL;
	u32 timeout = 10000; //MAX = 600us for page program(with ECC)

	*skip_next = 0;
	ax_get_spi_mem_op(&op, header_op);

	if (header_op->cmd.need_write_enable) {
		ret = spi_flash_write_enable_op(flash_type);
		if (ret)
			return ret;
	}
	do {
		ret = spi_mem_exec_op(flash_type, &op);
		if (ret) {
			printf("fail to exec header op: 0x%x\n", op.cmd.opcode);
			return ret;
		}
		if (op.data.dir != SPI_MEM_DATA_IN) {
			break;
		}

		val = op.data.buf.in;

		if (header_op->dummy.skip_next) {
			*skip_next = (*val & header_op->mask) == header_op->data.buf.val;
			break;
		}

		if ((*val & header_op->mask) == header_op->data.buf.val)
			break;
		udelay(10);
	} while (timeout-- > 0);

	if (timeout < 0)
		return -1;

	if (header_op->cmd.need_delay)
		udelay(header_op->delay * 10);

	return 0;
}

static int flash_exec_header_cmd(u32 flash_type, u8 type, struct header_spi_mem_op *header_op, u8 len)
{
	int ret = 0;
	int skip_next = 0;

	while (header_op < header_op + len) {
		if (header_op->cmd_type.stage == type) {
			ret = flash_exec_header_op(flash_type, header_op, &skip_next);
			if (ret)
				break;
		}
		if (header_op->cmd_type.stage == NO_CODE)
			break;
		if (skip_next)
			header_op++;
		header_op++;
	}

	return ret;
}

int flash_exec_pre_cmd(u32 flash_type)
{
	struct img_header *header = get_img_header();
	struct header_spi_mem_op *header_op = (struct header_spi_mem_op *)&header->extend_op;

	return flash_exec_header_cmd(flash_type, PRE_CODE, header_op, HEADER_SPI_OP_NUM);
}

int flash_exec_post_cmd(u32 flash_type)
{
	struct img_header *header = get_img_header();
	struct header_spi_mem_op *header_op = (struct header_spi_mem_op *)&header->extend_op;

	return flash_exec_header_cmd(flash_type, POST_CODE, header_op, HEADER_SPI_OP_NUM);
}

int flash_get_cover_cmd(u8 type, struct spi_mem_op *op, u8 len)
{
	struct img_header *header = get_img_header();
	struct header_spi_mem_op *header_op = (struct header_spi_mem_op *)&header->extend_op;
	int i = 0;
	int ret = 0;

	// traverse header_op
	for (i = 0; i < HEADER_SPI_OP_NUM; i++) {
		// If the type is coverage
		if (header_op->cmd_type.stage == COVER_CODE) {
			// Distinguishing between data and ctrl
			if (header_op->cmd_type.type == type) {
				if (header_op->cmd_type.index < len)
					ax_get_spi_mem_op(op + header_op->cmd_type.index, header_op);
				else
					return -1;
			}
			if (header_op->cmd_type.stage == NO_CODE)
				break;
		}
		header_op++;
	}

	return ret;
}
