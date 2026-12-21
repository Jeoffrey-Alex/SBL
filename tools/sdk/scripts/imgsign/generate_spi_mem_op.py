import os
import sys
import rsa
import ctypes
import traceback
import struct
import subprocess
import re
import yaml
import ctypes
import math

STAGE_NO_CODE    = 0
STAGE_PRE_CODE   = 1
STAGE_COVER_CODE = 2
STAGE_POST_CODE  = 3

TYPE_CTRL        = 0
TYPE_DATA        = 1

# img_header capbility bit field */
MMC_BUSWIDTH_4                    = (1 << 0)
MMC_BUSWIDTH_8                    = (1 << 1)
SPI_NAND_BUSWIDTH_4               = (1 << 2)
SPI_NOR_BUSWIDTH_4                = (1 << 3)
#SPI_SLV_BUSWIDTH_RX_TX_1          = (1 << 4) # 未使用
#SPI_SLV_BUSWIDTH_4                = (1 << 5) # 未使用
SDCARD_BUSWIDTH_4                 = (1 << 6)
#SDIO_BUSWIDTH_4                   = (1 << 7) # 未使用
CPU_CLK_CONFIG                    = (1 << 8)
IMG_CHECK_ENABLE                  = (1 << 9) #to enable image checksum verify, if check fail, read the backup from flash
FW_CHECK_ENABLE                   = (1 << 10) # to enable FW image checksum verify, if check fail, read the backup from flash
MMC_BUSCLK_25M                    = (1 << 11)
MMC_BUSCLK_50M                    = (1 << 12)
SPI_NAND_BUSCLK_25M               = (1 << 13)
SPI_NAND_BUSCLK_50M               = (1 << 14)
SPI_NOR_BUSCLK_25M                = (1 << 15)
SPI_NOR_BUSCLK_50M                = (1 << 16)
SPI_NOR_BUSWIDTH_8                = (1 << 17)
#SPI_NOR_DDR_EN                    = (1 << 18) # 未使用
SPI_NAND_BUSWIDTH_8               = (1 << 19)
#SPI_NAND_DDR_EN                   = (1 << 20) # 未使用
SPI_DQS_EN                        = (1 << 21)
IMG_GZIP_EN                       = (1 << 22)
FLASH_TX_OPCODE_BYTEORDER_CONVERT = (1 << 23) # 当指令长度、地址长度和DFS配置成16bit或者32bit的时候,控制器发送cmd和addr是否进行字节序翻转
FLASH_DATA_BYTEORDER_CONVERT      = (1 << 24) # 当指令长度、地址长度和DFS配置成16bit或者32bit的时候,控制器发送和接收数据的时候，是否进行字节序翻转

SBL_USE_INDEPENDENT_OPTIMIZATIONS = (1 << 31) # 该配置用于控制sbl是否使用一些独立flash参数，1，使用独立flash参数；为0，则仍和romcode共用一套参数

SPINOR_OP_VOLATILE_WRITE          = (1 << 2) # Write Enable for Volatile Status Register
SPI_DYNAMIC_QE                    = (1 << 3) # exec header spi-mem op in BUS_WIDTH_4

# nand_nor_cfg
"""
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
"""
PAGE_SIZE             = 0
BLOCK_SIZE            = 2
OOB_SIZE              = 5
BAD_BLOCK_MARKER_SIZE = 7
QE_READ_CMD           = 8
QE_WRITE_CMD          = 16
QE_BIT_OFFSET         = 24

SPINAND_PLANES        = 0
"""
	/*
	 * [7:0]: Receive Data (rxd) Sample Delay
	 * [8:8]: Receive Data (rxd) Sampling Edge
	 * [15:9]: Reserved
	 * [23:16]: TXD Drive edge register which decided the driving edge of transmit data
	 * [31:17]: Reserved
	 */
"""
RX_SAMPLE_DELAY   = 0
RX_SAMPLE_EDGE    = 8
TX_DDR_DRIVE_EDGE = 16

# sbl_opt_param
SBL_OPT_PARAM_FIELDS = {
    'bus_clk': (0, 0xff),  # 位域起始位置和掩码
    'pll_sel': (8, 0x3),
    'dqs_en': (10, 0x1),
    'dqs_inverted': (11, 0x1),
    'cmd_convert': (12, 0x1),
    'data_convert': (13, 0x1),
    'reserved': (14, 0x3),
    'rx_sample_delay': (16, 0xff),
    'rx_sample_edge': (24, 0x1),
    'rxds_sample_delay': (25, 0x7f)
}

class HeaderSPIMemOp(ctypes.Structure):
    _pack_ = 1  # 强制结构体按 1 字节对齐
    class CmdType(ctypes.Structure):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        _fields_ = [
            ("stage", ctypes.c_uint8, 2),
            ("type", ctypes.c_uint8, 1),
            ("index", ctypes.c_uint8, 4),
            ("__pad", ctypes.c_uint8, 1)
        ]

    class Cmd(ctypes.Structure):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        _fields_ = [
            ("opcode", ctypes.c_uint16),
            ("need_write_enable", ctypes.c_uint8, 1),
            ("need_delay", ctypes.c_uint8, 1),
            ("buswidth", ctypes.c_uint8, 3),
            ("nbytes", ctypes.c_uint8, 2),
            ("dtr", ctypes.c_uint8, 1)
        ]

    class Addr(ctypes.Structure):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        _fields_ = [
            ("nbytes", ctypes.c_uint8, 3),
            ("buswidth", ctypes.c_uint8, 3),
            ("dtr", ctypes.c_uint8, 1),
            ("__pad", ctypes.c_uint8, 1),
            ("val", ctypes.c_uint32)
        ]

    class Dummy(ctypes.Structure):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        _fields_ = [
            ("nbytes", ctypes.c_uint8),
            ("buswidth", ctypes.c_uint8, 3),
            ("dtr", ctypes.c_uint8, 1),
            ("skip_next", ctypes.c_uint8, 1),
            ("use_pre_data", ctypes.c_uint8, 1),
            ("__pad", ctypes.c_uint8, 2)
        ]

    class Data(ctypes.Structure):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        class Buf(ctypes.Union):
            _pack_ = 1  # 强制结构体按 1 字节对齐
            _fields_ = [
                ("val", ctypes.c_uint16),
                ("out", ctypes.c_uint8 * 2)
            ]

        _fields_ = [
            ("buswidth", ctypes.c_uint8, 3),
            ("dtr", ctypes.c_uint8, 1),
            ("dir", ctypes.c_uint8, 1),
            ("nbytes", ctypes.c_uint8, 3),
            ("buf", Buf)
        ]

    class Extend(ctypes.Union):
        _pack_ = 1  # 强制结构体按 1 字节对齐
        _fields_ = [
            ("delay", ctypes.c_uint16),
            ("mask", ctypes.c_uint16)
        ]

    _fields_ = [
        ("cmd_type", CmdType),
        ("cmd", Cmd),
        ("addr", Addr),
        ("dummy", Dummy),
        ("data", Data),
        ("extend", Extend),  # 或者 mask，根据需要
    ]

def print_struct(struct_instance, indent=0):
    indent_str = ' ' * (indent * 4)  # 每级缩进4个空格
    for field in struct_instance._fields_:
        # 检查字段是否为元组并处理
        if isinstance(field, tuple) and len(field) == 2:
            field_name, field_type = field
            field_value = getattr(struct_instance, field_name)

            if isinstance(field_value, ctypes.Structure):
                print(f"{indent_str}{field_name}:")
                print_struct(field_value, indent + 1)  # 递归打印嵌套结构体
            elif isinstance(field_value, ctypes.Union):
                print(f"{indent_str}{field_name}: (Union, handle accordingly)")
                # 处理联合体中的具体字段
                for union_field in field_value._fields_:
                    union_field_name, _ = union_field
                    union_field_value = getattr(field_value, union_field_name)
                    if isinstance(union_field_value, (ctypes.Array, bytes)):
                        values = ' '.join(hex(union_field_value[i]) for i in range(len(union_field_value)))
                        print(f"{indent_str}    {union_field_name}: {values}")
                    else:
                        print(f"{indent_str}    {union_field_name}: {hex(union_field_value)}")
            else:
                print(f"{indent_str}{field_name}: {hex(field_value)}")
        else:
            print(f"{indent_str}{field[0]}: 0")


class GenerateSpiMemOp(object):
    def __init__(self, file_path, num):
        # 从文件加载 YAML
        self.file_path = file_path
        self.index = 0
        self.spi_ops = (HeaderSPIMemOp * num)()

        with open(file_path, 'r', encoding='utf-8') as file:
            self.config = yaml.safe_load(file)


    def GetHeaderSPIMemOp(self, values, stage, type = 0):
        op = HeaderSPIMemOp()
        op.cmd_type.stage = stage
        op.cmd_type.type = type
        #print(values)
        if len(values['protocol'].split('-')) == 3:
            protocol = values['protocol'].split('-')
            op.cmd.buswidth = int(protocol[0][0]) - 1
            op.cmd.dtr = 1 if protocol[0][1] == 'D' else 0 if protocol[0][1] == 'S' else 0
            op.addr.buswidth = int(protocol[1][0]) - 1
            op.addr.dtr = 1 if protocol[1][1] == 'D' else 0 if protocol[1][1] == 'S' else 0
            op.dummy.buswidth = op.cmd.buswidth
            op.dummy.dtr = op.cmd.dtr
            op.data.buswidth = int(protocol[2][0]) - 1
            op.data.dtr = 1 if protocol[2][1] == 'D' else 0 if protocol[2][1] == 'S' else 0
        else:
            return False, op
        if len(values['op_length'].split('-')) == 4:
            op_length = values['op_length'].split('-')
            op.cmd.nbytes = int(op_length[0])
            op.addr.nbytes = int(op_length[1])
            op.dummy.nbytes = int(op_length[2])
            op.data.nbytes = int(op_length[3])
        else:
            return False, op
        if len(values['data'].split('-')) == 3:
            data = values['data'].split('-')
            op.cmd.opcode = int(data[0], 16)
            op.addr.val = int(data[1], 16)
            op.data.buf.out[0] = int(data[2], 16) & 0xff
            op.data.buf.out[1] = int(data[2], 16) >> 8
        else:
            return False, op

        if 'data' not in values:
            return False, op

        if 'index' in values:
            op.cmd_type.index = values["index"]
        if 'delay' in values:
            op.extend.delay = values["delay"]
            if op.extend.delay != 0:
                op.cmd.need_delay = 1
        if 'write_enable' in values:
            op.cmd.need_write_enable = values["write_enable"]
        if "dir" in values:
            op.data.dir = values['dir']
            if "use_pre_data" in values:
                op.dummy.use_pre_data = values['use_pre_data']
                op.extend.mask = values['mask']
            if op.data.dir == 1:
                if "skip_next" in values:
                    op.dummy.skip_next = values['skip_next']
                if "wait_status" in values:
                    op.extend.mask = values['wait_status']['mask']
                    op.data.buf.val = values['wait_status']['val']
        return True, op

    def ParseMemOp(self, config, stage, type = 0):
        for cmd in (config):
            for values in cmd.values():
                ret, op = self.GetHeaderSPIMemOp(values, stage, type)
                if ret:
                    ctypes.memmove(ctypes.byref(self.spi_ops[self.index]), ctypes.byref(op), ctypes.sizeof(op))
                    self.index = self.index + 1
                else:
                    print("%s error!" % os.path.basename(self.file_path))
                    sys.exit(-1)

    def ParseMemOps(self):
        if "pre_cmd" in self.config:
            self.ParseMemOp(self.config['pre_cmd'], STAGE_PRE_CODE)
        if "post_cmd" in self.config:
            self.ParseMemOp(self.config['post_cmd'], STAGE_POST_CODE)
        if "cover_cmd" in self.config:
            if "data" in self.config['cover_cmd']:
                self.ParseMemOp(self.config['cover_cmd']['data'], STAGE_COVER_CODE, TYPE_DATA)
            if "ctrl" in self.config['cover_cmd']:
                self.ParseMemOp(self.config['cover_cmd']['ctrl'], STAGE_COVER_CODE, TYPE_CTRL)

    def SetInfo(self, info, val, shift, mask):
        if val is not None:
            info &= ~(mask << shift)
            info |= (val << shift)
        return info

    def SetBit(self, info, val, mask):
        if val is not None:
            info &= ~(mask)
            if val == 1:
                info |= mask
        return info

    def GetCapability(self, capability):
        config = self.config['config']
        mmc_buswidth = config.get('mmc_buswidth')
        if mmc_buswidth is not None:
            capability &= ~(MMC_BUSWIDTH_4 | MMC_BUSWIDTH_8)
            capability |= MMC_BUSWIDTH_4 if mmc_buswidth == 4 else MMC_BUSWIDTH_8 if mmc_buswidth == 8 else 0

        nand_buswidth = config.get('nand_buswidth')
        if nand_buswidth is not None:
            capability &= ~(SPI_NAND_BUSWIDTH_4 | SPI_NAND_BUSWIDTH_8)
            capability |= SPI_NAND_BUSWIDTH_4 if nand_buswidth == 4 else SPI_NAND_BUSWIDTH_8 if nand_buswidth == 8 else 0

        nor_buswidth = config.get('nor_buswidth')
        if nor_buswidth is not None:
            capability &= ~(SPI_NOR_BUSWIDTH_4 | SPI_NOR_BUSWIDTH_8)
            capability |= SPI_NOR_BUSWIDTH_4 if nor_buswidth == 4 else SPI_NOR_BUSWIDTH_8 if nor_buswidth == 8 else 0

        sd_buswidth = config.get('sd_buswidth')
        if sd_buswidth is not None:
            capability &= ~(SDCARD_BUSWIDTH_4)
            capability |= SDCARD_BUSWIDTH_4 if sd_buswidth == 4 else 0

        capability = self.SetBit(capability, config.get('cpu_clk_config'), CPU_CLK_CONFIG)
        capability = self.SetBit(capability, config.get('img_check_enable'), IMG_CHECK_ENABLE)
        capability = self.SetBit(capability, config.get('fw_check_enable'), FW_CHECK_ENABLE)
        capability = self.SetBit(capability, config.get('img_gzip_en'), IMG_GZIP_EN)

        mmc_busclk = config.get('mmc_busclk')
        if mmc_busclk is not None:
            capability &= ~(MMC_BUSCLK_25M | MMC_BUSCLK_50M)
            capability |= MMC_BUSCLK_25M if mmc_busclk == 25 else MMC_BUSCLK_50M if mmc_busclk == 50 else 0

        nand_busclk = config.get('nand_busclk')
        if nand_busclk is not None:
            capability &= ~(SPI_NAND_BUSCLK_25M | SPI_NAND_BUSCLK_50M)
            capability |= SPI_NAND_BUSCLK_25M if nand_busclk == 25 else SPI_NAND_BUSCLK_50M if nand_busclk == 50 else 0

        nor_busclk = config.get('nor_busclk')
        if nor_busclk is not None:
            capability &= ~(SPI_NOR_BUSCLK_25M | SPI_NOR_BUSCLK_50M)
            capability |= SPI_NOR_BUSCLK_25M if nor_busclk == 25 else SPI_NOR_BUSCLK_50M if nor_busclk == 50 else 0

        sbl_opt_en = config.get('sbl_opt_en', 0)
        capability &= ~(SBL_USE_INDEPENDENT_OPTIMIZATIONS)
        flash_type = config.get('flash_type')
        if flash_type and flash_type != 'mmc':
            capability = self.SetBit(capability, sbl_opt_en, SBL_USE_INDEPENDENT_OPTIMIZATIONS)

        config = self.config['flash']
        capability = self.SetBit(capability, config.get('dqs'), SPI_DQS_EN)
        capability = self.SetBit(capability, config.get('cmd_convert'), FLASH_TX_OPCODE_BYTEORDER_CONVERT)
        capability = self.SetBit(capability, config.get('data_convert'), FLASH_DATA_BYTEORDER_CONVERT)
        capability = self.SetBit(capability, config.get('sbl_opt_en'), SBL_USE_INDEPENDENT_OPTIMIZATIONS)
        return capability

    def GetNand_nor_cfg(self, nand_nor_cfg):
        config = self.config['flash']
        nand_nor_cfg &= ~(0xff)
        page_size = self.config['flash'].get('page_size')
        if page_size is not None:
            page_size = page_size.bit_length() - 1 - 11
            nand_nor_cfg = self.SetInfo(nand_nor_cfg, page_size, PAGE_SIZE, 0x3)
        block_size = self.config['flash'].get('block_size')
        if block_size is not None:
            block_size = block_size.bit_length() - 1 - 16
            nand_nor_cfg = self.SetInfo(nand_nor_cfg, block_size, BLOCK_SIZE, 0x7)
        oob_size = self.config['flash'].get('oob_size')
        if oob_size is not None:
            oob_size = oob_size.bit_length() - 1 - 6
            nand_nor_cfg = self.SetInfo(nand_nor_cfg, oob_size, OOB_SIZE, 0x3)
        bad_block_marker_size = self.config['flash'].get('bad_block_marker_size')
        if bad_block_marker_size is not None:
            bad_block_marker_size -= 1
            nand_nor_cfg = self.SetInfo(nand_nor_cfg, bad_block_marker_size, BAD_BLOCK_MARKER_SIZE, 0x1)
        nand_nor_cfg = self.SetInfo(nand_nor_cfg, config.get('qe_read_cmd'), QE_READ_CMD, 0xff)
        nand_nor_cfg = self.SetInfo(nand_nor_cfg, config.get('qe_write_cmd'), QE_WRITE_CMD, 0xff)
        nand_nor_cfg = self.SetInfo(nand_nor_cfg, config.get('qe_bit_offset'), QE_BIT_OFFSET, 0xff)
        return nand_nor_cfg

    def GetNand_ext_cfg(self, nand_ext_cfg):
        config = self.config['flash']
        nand_ext_cfg = self.SetInfo(nand_ext_cfg, config.get('spinand_planes'), SPINAND_PLANES, 0x3)
        nand_ext_cfg = self.SetBit(nand_ext_cfg, config.get('volatile_write'), SPINOR_OP_VOLATILE_WRITE)
        nand_ext_cfg = self.SetBit(nand_ext_cfg, config.get('dynamic_qe'), SPI_DYNAMIC_QE)
        return nand_ext_cfg

    def GetFlash_delay_setting(self, index, delay):
        rx_sample_delay = self.config['flash'].get('rx_sample_delay')
        if rx_sample_delay is not None:
            delay = self.SetInfo(delay, rx_sample_delay[index], RX_SAMPLE_DELAY, 0xff)
        rx_sample_edge = self.config['flash'].get('rx_sample_edge')
        if rx_sample_edge is not None:
            delay = self.SetInfo(delay, rx_sample_edge[index], RX_SAMPLE_EDGE, 0x1)
        tx_ddr_drive_edge = self.config['flash'].get('tx_ddr_drive_edge')
        if tx_ddr_drive_edge is not None:
            delay = self.SetInfo(delay, tx_ddr_drive_edge[index], TX_DDR_DRIVE_EDGE, 0xff)
        return delay

    def GetSbl_opt_param(self):
        if 'sbl_opt_param' not in self.config:
            print("Warning: 'sbl_opt_param' not found in config. Using default value 0x00030132.")
            return 0x00030132
        param = 0
        for field, (shift, mask) in SBL_OPT_PARAM_FIELDS.items():
            field_value = self.config['sbl_opt_param'].get(field)
            if field_value is not None:
                param = self.SetInfo(param, field_value, shift, mask)
        return param

    def GetFlashType(self):
        return self.config['config'].get('flash_type')

if __name__ == '__main__':

    extend_op = []
    # 从文件加载 YAML
    file_path = 'flash.yaml'

    header = GenerateSpiMemOp(file_path, 20)
    header.ParseConfigs()
    sys.exit(0)
    with open(file_path, 'r', encoding='utf-8') as file:
        config = yaml.safe_load(file)
    #print(config["pre_cmd"])
    print("======= pre ========")
    for cmd in (config["pre_cmd"]):
        for st in cmd.values():
            header = HeaderSPIMemOp()
            print(st)

    sys.exit(0)
