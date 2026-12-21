import os
import sys
import json
import rsa
import ctypes
import traceback
import struct
import subprocess
import re
import ctypes
from generate_spi_mem_op import GenerateSpiMemOp

def print_usage():
    print('\nsbl_sign.py -i <sbl_file> -pub <public_key_file(*.pem)> -prv <private_key_file(*.pem)> -o <out_file>')
    print('  -i   :  input original sbl file path, the file size must be less than 155K bytes')
    print('  -pub :  input rsa public key file (*.pem) path')
    print('  -prv :  input rsa private key file (*.pem) path')
    print('  -o   :  output new sbl file\n')
    print('  -fw  :  input original fw file path\n')
    print('  -t   :  input ax_gzip_tool path\n')
    print('  -cap  :  input capability of header field\n')
    print('  -sec  :  input security attribute of header field\n')
    print('  -flash:  input flash name\n')
    print('  -partitions:  input partitions json file path\n')

'''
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
    u32 nand_nor_cfg;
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
    u32 reserved0[26];
    /* location is 512 byte */
    u32 key_n_header;
    u32 rsa_key_n[96];
    u32 key_e_header;
    u32 rsa_key_e;
    u32 sig_header;
    u32 signature[96];
    u32 reserved1[60];
}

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
'''

FIRST_HEAD_SIZE=0x200
IMG_HEADER_SIZE=0x600
CE_FW_SIZE=0x14800
PKG_SIZE=0x20000
NAND_PKG_SIZE=0x40000
OCM_ADDR=0x200000
OCM_SIZE=0x200000
IMG_LOAD_ZIP_ADDR=0x240000
GPT_RESERVED_SIZE=0x100000

#non-AB scene:
NAND_AUTOSAR_FLASH_ADDR=0x340000
NAND_AUTOSAR_SIZE=0x400000
NOR_AUTOSAR_FLASH_ADDR=0x100000
HYPER_AUTOSAR_FLASH_ADDR=0x180000
MMC_AUTOSAR_FLASH_ADDR=0x200000

#AB scene:
NAND_AUTOSAR_A_FLASH_ADDR=0x500000
NAND_AUTOSAR_B_FLASH_ADDR=0x900000
NOR_AUTOSAR_A_FLASH_ADDR=0x1c0000
NOR_AUTOSAR_B_FLASH_ADDR=0x3c0000
HYPER_AUTOSAR_A_FLASH_ADDR=0x280000
HYPER_AUTOSAR_B_FLASH_ADDR=0x480000
MMC_AUTOSAR_A_FLASH_ADDR=0x2c0000
MMC_AUTOSAR_B_FLASH_ADDR=0x4c0000

AUTOSAR_LOAD_ADDR=0x260000
#AUTOSAR_LOAD_ADDR=0x0

CE_FW_OFFSET=0x40000
NAND_CE_FW_OFFSET=0x20000
HYPER_CE_FW_OFFSET=0x80000

class uart_stat_info_t(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("disable", ctypes.c_uint32, 1),  # 1bit  : 0 is rom enable uart log. 1 is rom disable uart log
        ("timeout", ctypes.c_uint32, 7),  # 7bit  : uart download timeout ms, when boot
        ("logbps", ctypes.c_uint32, 24),  # 24bit : uart bps for log print
    ]

class sbl_header(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("check_sum", ctypes.c_uint),
        ("magic_data", ctypes.c_uint),
        ("capability", ctypes.c_uint),
        ("img_size", ctypes.c_uint),
        ("img_check_sum", ctypes.c_uint),
        ("fw_size", ctypes.c_uint),
        ("fw_check_sum", ctypes.c_uint),
        ("fw_flash_offset", ctypes.c_uint),
        ("img_load_zip_addr", ctypes.c_uint),
        ("autosar_flash_addr", ctypes.c_uint*2),
        ("autosar_load_addr", ctypes.c_uint),
        ("nand_nor_cfg", ctypes.c_uint),
        ("nand_ext_cfg", ctypes.c_uint),
        ("flash_delay_setting", ctypes.c_uint*2),
        ("emmc_phy_legacy_delayline", ctypes.c_uint),
        ("emmc_phy_hs_delayline", ctypes.c_uint),
        ("sd_phy_default_delayline", ctypes.c_uint),
        ("security_attr", ctypes.c_uint),
        ("uart_stat_info", uart_stat_info_t),
        ("header_spi_mem_op", ctypes.c_uint*80),
        ("sbl_opt_param", ctypes.c_uint),
        ("reserved0", ctypes.c_uint*26),
        ("key_n_header", ctypes.c_uint),
        ("rsa_key_n", ctypes.c_uint8*384),
        ("key_e_header", ctypes.c_uint),
        ("rsa_key_e", ctypes.c_uint8*4),
        ("sig_header", ctypes.c_uint),
        ("signature", ctypes.c_uint8*384),
        ("reserved1", ctypes.c_uint*60)
    ]


def to_bytes(n, length, byteorder='big'):
    if sys.version > '3':
        return n.to_bytes(length, byteorder=byteorder, signed=False)
    else:
        if byteorder == 'big':
            data = b''
            for i in reversed(range(length)):
                d = (n >> i * 8) & 0xff
                data += struct.pack("B", d)
            return data
        else:
            data = b''
            for i in range(length):
                d = (n >> i * 8) & 0xff
                data += struct.pack("B", d)
            return data

def copy_data_by_bytes(src, dst, length, dst_offset= 0, revers=False, flag=False):
    if sys.version > '3':
        for i in range(length):
            if revers:
                dst[dst_offset + i] = ctypes.c_uint8(src[length - i - 1])
            else:
                dst[dst_offset + i] = ctypes.c_uint8(src[i])
    else:
        for i in range(length):
            if revers:
                dst[dst_offset + i] = ctypes.c_uint8(ord(src[length - i - 1]))
            else:
                if flag:
                    dst[dst_offset + i] = ctypes.c_uint8((src[i]))
                else:
                    dst[dst_offset + i] = ctypes.c_uint8(ord(src[i]))

def parse_size(size):
    return int(str(size), 0)

def get_unit_multiplier(unit):
    unit_mapping = {
        "1": 1,
        "1K": 1024,
        "512K": 512 * 1024,
        "1M": 1024 * 1024,
        "1G": 1024 * 1024 * 1024,
        "1Sector": 512,
    }
    if unit not in unit_mapping:
        raise ValueError("unsupported partitions unit: {}".format(unit))
    return unit_mapping[unit]

def load_partition_layout(partitions_json):
    with open(partitions_json, 'r') as f:
        data = json.load(f)

    partitions = None
    unit = "1"
    for item in data:
        if isinstance(item, dict):
            if "partitions" in item:
                partitions = item["partitions"]
            if "unit" in item:
                unit = item["unit"]

    if partitions is None:
        raise ValueError("partitions not found in {}".format(partitions_json))

    unit_multiplier = get_unit_multiplier(unit)
    offset = 0
    layout = {}
    for partition in partitions:
        name = partition.get("name")
        size = parse_size(partition.get("size", 0)) * unit_multiplier
        if name:
            layout[name] = {
                "offset": offset,
                "size": size,
            }
        offset += size
    return layout

def get_autosar_flash_addr(partitions_json, flash_type):
    layout = load_partition_layout(partitions_json)
    flash_addr_offset = GPT_RESERVED_SIZE if flash_type == "mmc" else 0
    if "rtos_a" in layout:
        if "rtos_b" not in layout:
            raise ValueError("rtos_b not found in {}".format(partitions_json))
        return layout["rtos_a"]["offset"] + flash_addr_offset, layout["rtos_b"]["offset"] + flash_addr_offset

    if "rtos" not in layout:
        raise ValueError("rtos partition not found in {}".format(partitions_json))

    rtos = layout["rtos"]
    backup_addr = rtos["offset"] + rtos["size"] if flash_type == "nand" else 0
    return rtos["offset"] + flash_addr_offset, backup_addr

def do_gzip(gzip_tool, file):
    if not os.path.exists(gzip_tool):
        print("gzip_tool not exit")
        return False
    if not os.path.exists(file):
        print("gzip file not exit")
        return False

    command = f"{gzip_tool} -9 {file}"

    process = subprocess.Popen(command, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    output, error = process.communicate()

    match = re.search(r"output file: (.*)", output.decode())
    if match:
        #print("zipfile:",match.group(1))
        return match.group(1)
    else:
        print("gzip fial")
        return False


def do_sbl(in_file, pub_file, prv_file, out_file, fw_file, capability, security_attr, gzip_tool_file=None, flash_config=None, partitions_json=None):
    # load pub and private key file
    try:
        with open(pub_file, 'rb') as f:
            pub_key = rsa.PublicKey.load_pkcs1(f.read())

        with open(prv_file, 'rb') as f:
            prv_key = rsa.PrivateKey.load_pkcs1(f.read())
    except:
        print('[error] load public or private key file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    try:
        with open(in_file, 'rb') as f:
            file_data = f.read()
    except:
        print('[error] load image file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    # calc img check sum
    in_size = os.path.getsize(in_file)
    check_sum = ctypes.c_uint32(0)
    for i in range(0, in_size//4):
        data = file_data[4*i] + (file_data[4*i + 1] << 8) + (file_data[4*i + 2] << 16) + (file_data[4*i + 3] << 24)
        check_sum.value += ctypes.c_uint32(data).value

    hdr = sbl_header()
    nand_nor_cfg = 0x06010504
    hdr.autosar_flash_addr[0] = NOR_AUTOSAR_A_FLASH_ADDR
    hdr.autosar_flash_addr[1] = NOR_AUTOSAR_B_FLASH_ADDR
    is_nand_flash = False
    is_hyper_flash = False
    is_emmc_boot_flash = False
    flash_type = None
    if flash_config != None:
        current_script_dir = os.path.dirname(os.path.abspath(__file__))
        parent_dir = os.path.dirname(current_script_dir)
        flash_config_path = os.path.join(os.path.dirname(current_script_dir), "flash_config", flash_config) + ".yaml"
        spi_mem_ops = GenerateSpiMemOp(flash_config_path, 20)
        spi_mem_ops.ParseMemOps()
        ctypes.memmove(ctypes.byref(hdr.header_spi_mem_op), ctypes.byref(spi_mem_ops.spi_ops), ctypes.sizeof(hdr.header_spi_mem_op))
        capability = spi_mem_ops.GetCapability(capability)
        nand_nor_cfg = spi_mem_ops.GetNand_nor_cfg(nand_nor_cfg)
        hdr.nand_ext_cfg = spi_mem_ops.GetNand_ext_cfg(0)
        hdr.flash_delay_setting[0] = spi_mem_ops.GetFlash_delay_setting(0, 0)
        hdr.flash_delay_setting[1] = spi_mem_ops.GetFlash_delay_setting(1, 0)
        hdr.sbl_opt_param = spi_mem_ops.GetSbl_opt_param()
        flash_type = spi_mem_ops.GetFlashType()
        if flash_type == "nor":
            if capability & (1 << 30): #AB
                hdr.autosar_flash_addr[0] = NOR_AUTOSAR_A_FLASH_ADDR
                hdr.autosar_flash_addr[1] = NOR_AUTOSAR_B_FLASH_ADDR
            else: #non-AB
                hdr.autosar_flash_addr[0] = NOR_AUTOSAR_FLASH_ADDR
                hdr.autosar_flash_addr[1] = 0x0
        if flash_type == "nand":
            if capability & (1 << 30): #AB
                hdr.autosar_flash_addr[0] = NAND_AUTOSAR_A_FLASH_ADDR
                hdr.autosar_flash_addr[1] = NAND_AUTOSAR_B_FLASH_ADDR
            else: #non-AB
                hdr.autosar_flash_addr[0] = NAND_AUTOSAR_FLASH_ADDR
                hdr.autosar_flash_addr[1] = NAND_AUTOSAR_FLASH_ADDR + NAND_AUTOSAR_SIZE
            is_nand_flash = True
        if flash_type == "hyper":
            if capability & (1 << 30): #AB
                hdr.autosar_flash_addr[0] = HYPER_AUTOSAR_A_FLASH_ADDR
                hdr.autosar_flash_addr[1] = HYPER_AUTOSAR_B_FLASH_ADDR
            else: #non-AB
                hdr.autosar_flash_addr[0] = HYPER_AUTOSAR_FLASH_ADDR
                hdr.autosar_flash_addr[1] = 0x0
            is_hyper_flash = True
        if flash_type == "mmc":
            if capability & (1 << 30): #AB
                hdr.autosar_flash_addr[0] = MMC_AUTOSAR_A_FLASH_ADDR
                hdr.autosar_flash_addr[1] = MMC_AUTOSAR_B_FLASH_ADDR
            else: #non-AB
                hdr.autosar_flash_addr[0] = MMC_AUTOSAR_FLASH_ADDR
                hdr.autosar_flash_addr[1] = 0x0
        if flash_type == "mmc_boot":
            is_emmc_boot_flash = True
    if partitions_json != None:
        try:
            hdr.autosar_flash_addr[0], hdr.autosar_flash_addr[1] = get_autosar_flash_addr(partitions_json, flash_type)
        except Exception:
            print('[error] parse partitions json failed\n')
            print(sys.exc_info())
            print(traceback.format_exc())
            return False
    hdr.capability = capability
    hdr.nand_nor_cfg = nand_nor_cfg

    # gzip img
    if (capability & 0x400000) > 0:
        gzip_file = do_gzip(gzip_tool_file, in_file)
        if gzip_file == False:
            print('gzip img fail\n')
            return False
        in_file = gzip_file
        try:
            with open(in_file, 'rb') as f:
                file_data = f.read()
        except:
            print('[error] load image gzip file failed\n')
            print(sys.exc_info())
            print(traceback.format_exc())
            return False

    # load in file data
    header_size = IMG_HEADER_SIZE
    in_size = os.path.getsize(in_file)

    #if in_size is an odd number, take it upwards to become an even number
    if in_size % 2 != 0:
        in_size += 1
        file_data += b'\x00'

    max_img_size = PKG_SIZE - header_size                                # max fdl1 img = 128K -1.5K = 126.5K
    if is_emmc_boot_flash:
        max_img_size = PKG_SIZE - header_size - CE_FW_SIZE

    if in_size > max_img_size:
        print('[error] file size({}) too big, must not be larger than %d'.format(in_size), max_img_size)
        return False

    if is_nand_flash:
        out_data = (ctypes.c_uint8 * NAND_PKG_SIZE)(0) #清0
    else:
        out_data = (ctypes.c_uint8 * PKG_SIZE)(0) #清0

    if fw_file != None:
        # load fw file data
        fw_size = os.path.getsize(fw_file)
        if fw_size > CE_FW_SIZE:
            print('[error] file size({}) too big, must not be larger than 82K'.format(fw_size))
            return False

        try:
            with open(fw_file, 'rb') as f:
                fw_data = f.read()
        except:
            print('[error] load fw file failed\n')
            print(sys.exc_info())
            print(traceback.format_exc())
            return False

        img_size = in_size #bin的大小
        if is_nand_flash:
            fw_flash_offset = NAND_CE_FW_OFFSET            #nand ce fw offset 0x20000
            copy_data_by_bytes(fw_data, out_data, fw_size, fw_flash_offset)
        elif is_hyper_flash:
            fw_flash_offset = HYPER_CE_FW_OFFSET           #hyper ce fw offset 0x80000
            if not (capability & (1 << 30)):               #when nonAB: need to /2
                fw_flash_offset //= 2
        elif is_emmc_boot_flash:
            fw_flash_offset = PKG_SIZE - CE_FW_SIZE
            copy_data_by_bytes(fw_data, out_data, fw_size, fw_flash_offset)
        else:
            fw_flash_offset = CE_FW_OFFSET                 #other flash ce fw offset 0x40000
            if not (capability & (1 << 30)):               #when nonAB: need to /2
                fw_flash_offset //= 2

        # calc fw check sum
        fw_check_sum = ctypes.c_uint32(0)
        for i in range(0, fw_size//4):
            data = fw_data[4*i] + (fw_data[4*i + 1] << 8) + (fw_data[4*i + 2] << 16) + (fw_data[4*i + 3] << 24)
            fw_check_sum.value += ctypes.c_uint32(data).value

    # create 80k buffer and put the file data offset 1K
    copy_data_by_bytes(file_data, out_data, in_size, header_size)

    # construct sbl_header
    rsa_3072_mode = security_attr & 0x1
    hdr.magic_data = 0x55543322
    if rsa_3072_mode == 1:
        hdr.key_n_header = 0x02000c00
        hdr.sig_header = 0x01000c00
    else:
        hdr.key_n_header = 0x02000800
        hdr.sig_header = 0x01000800
    hdr.key_e_header = 0x02010020
    hdr.img_size = in_size
    hdr.img_check_sum = check_sum.value

    if fw_file != None:
        hdr.fw_size = fw_size
        hdr.fw_check_sum = fw_check_sum.value
        hdr.fw_flash_offset = fw_flash_offset

    # romcode ce clk up enable
    hdr.security_attr = security_attr | (1 << 3)
    hdr.img_load_zip_addr = IMG_LOAD_ZIP_ADDR
    hdr.autosar_load_addr = AUTOSAR_LOAD_ADDR
    if is_emmc_boot_flash:
        hdr.autosar_load_addr = 0
    if flash_type == "nand" and (capability & (1 << 2)):
        hdr.autosar_load_addr = 0x0
    hdr.uart_stat_info.disable = 0
    hdr.uart_stat_info.timeout = 0
    hdr.uart_stat_info.logbps = 921600

    key_e_header = (ctypes.c_uint8 * 4)(0)
    for i in range(4):
        key_e_header[i] = (hdr.key_e_header >> (i*8)) & 0xff
    pub_e = to_bytes(pub_key.e, 4, byteorder='little')
    if rsa_3072_mode == 1:
        pub_n = to_bytes(pub_key.n, 384, byteorder='little')
        copy_data_by_bytes(pub_n, hdr.rsa_key_n, 384)
        copy_data_by_bytes(pub_e, hdr.rsa_key_e, 4)
    else:
        pub_n = to_bytes(pub_key.n, 256, byteorder='little')
        copy_data_by_bytes(pub_n, hdr.rsa_key_n, 256)
        copy_data_by_bytes(key_e_header, hdr.rsa_key_n, 4, 256)
        copy_data_by_bytes(pub_e, hdr.rsa_key_n, 4, 260)
        hdr.key_e_header = 0

    # sign data
    _message = file_data
    signature = rsa.sign(_message, prv_key, 'SHA-256')
    if rsa_3072_mode == 1:
        copy_data_by_bytes(signature, hdr.signature, 384, 0, True)
    else:
        copy_data_by_bytes(signature, hdr.signature, 256, 0, True)

    # verify test
    try:
        ret = rsa.verify(_message, signature, pub_key)
    except Exception:
        print('[error] verify failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        exit(-1)

    # put hdr in first 1.5k
    p = ctypes.cast(ctypes.pointer(hdr), ctypes.POINTER(ctypes.c_uint8 * header_size))
    for i in range(header_size):
        out_data[i] = p.contents[i]

    # calc first header check sum
    header_check_sum = ctypes.c_uint32(0)
    for i in range(2, (FIRST_HEAD_SIZE-8)//4):
        data = out_data[4*i] + (out_data[4*i + 1] << 8) + (out_data[4*i + 2] << 16) + (out_data[4*i + 3] << 24)
        header_check_sum.value += ctypes.c_uint32(data).value

    # update check sum in buffer
    p = ctypes.cast(ctypes.pointer(header_check_sum), ctypes.POINTER(ctypes.c_uint8 * 4))
    for i in range(4):
        out_data[i] = p.contents[i]

    # save data to out file
    try:
        with open(out_file, 'wb') as f:
            f.write(out_data)
    except:
        print('[error] create spl file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False
    return True


if __name__ == '__main__':

    in_file = None
    pub_file = None
    prv_file = None
    out_file = None
    fw_file = None
    gzip_tool_file = None
    capability=0
    security_attr=0
    flash_config=None
    partitions_json=None

    if len(sys.argv) < 13:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)

    for i in range(1, len(sys.argv)):
        if sys.argv[i] == '-i':
            in_file = sys.argv[i+1]
        elif sys.argv[i] == '-pub':
            pub_file = sys.argv[i+1]
        elif sys.argv[i] == '-prv':
            prv_file = sys.argv[i+1]
        elif sys.argv[i] == '-o':
            out_file = sys.argv[i + 1]
        elif sys.argv[i] == '-fw':
            fw_file = sys.argv[i + 1]
        elif sys.argv[i] == '-t':
            gzip_tool_file = sys.argv[i + 1]
        elif sys.argv[i] == '-cap':
            capability = int(sys.argv[i + 1], 16)
        elif sys.argv[i] == '-sec':
            security_attr = int(sys.argv[i + 1], 16)
        elif sys.argv[i] == '-flash':
            try:
                flash_config = sys.argv[i + 1]
            except:
                flash_config = None
        elif sys.argv[i] == '-partitions':
            try:
                partitions_json = sys.argv[i + 1]
            except:
                partitions_json = None

    if in_file is None or pub_file is None or prv_file is None or out_file is None:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)
    if (not os.path.exists(in_file)) or (not os.path.exists(pub_file)) or (not os.path.exists(prv_file)):
        print('[error] sign input file does not exist\n')
        exit(-1)
    '''
    # test
    in_file = 'D:/fdl1.bin'
    pub_file = 'D:/public.pem'
    prv_file = 'D:/private.pem'
    out_file = 'D:/fdl1_sign.bin'
    '''
    ret = do_sbl(in_file, pub_file, prv_file, out_file, fw_file, capability, security_attr, gzip_tool_file, flash_config, partitions_json)
    if ret:
        print('sign complete')
