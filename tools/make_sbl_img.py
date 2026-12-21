"""
Build the flashable SBL image (sbl.img) from a built sbl.bin.

Wraps the SDK's own imgsign/sbl_sign.py with the same arguments the SDK Makefile
uses for PLAT=demo_nor_nand (SBL_FLASH=NOR, SUPPORT_AB=TRUE, SECURE_BOOT=FALSE),
with two local differences, because the SDK package ships without its tools/ folder:

  * RSA keys: SDK keys (tools/imgsign/*.pem) are missing. By default a local
    RSA-2048 test key pair is generated OUTSIDE this repo, in
    ~/.m57_sbl_test_keys/ (so no private key ends up in git). That is fine while
    secure boot is OFF (SECURE_BOOT=FALSE). Pass --pub/--prv to use other keys.
  * gzip: tools/ax_gzip_tool/ax_gzip is missing, so IMG_GZIP_EN is cleared and the
    image is stored uncompressed (ROM loads it raw). Size limit is 126.5 KB.

Self-contained: the SDK files it needs are in ./sdk next to this script, in the same
layout as the SDK "package/build/build" folder:
    sdk/scripts/imgsign/sbl_sign.py, generate_spi_mem_op.py, eip130_fw.bin
    sdk/scripts/flash_config/NOR.yaml
    sdk/platforms/axera/demo_nor_nand/partitions.json
So it runs on any PC (Windows or Linux) with Python 3 and the packages in
requirements.txt (pip install -r requirements.txt). No SDK install is needed.
--sdk <SDK>/package/build/build uses a full SDK instead of ./sdk.

Usage:
    python make_sbl_img.py -i <path>/sbl.bin                 # -> sbl.img next to sbl.bin
    python make_sbl_img.py -i <path>/sbl.bin -o <path>/sbl.img
    python make_sbl_img.py -i <path>/sbl.bin --pub X.pem --prv Y.pem
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
BUNDLED_SDK = os.path.join(HERE, "sdk")
DEFAULT_KEY_DIR = os.path.join(os.path.expanduser("~"), ".m57_sbl_test_keys")

# Same as SDK Makefile: CAPABILITY 0x7F57FE (SUPPORT_GZIPD) | 0x40000000 (CONFIG_MANAGE_AB)
CAPABILITY = 0x7F57FE | 0x40000000
SECURITY_ATTR = 0x0           # SECURE_BOOT=FALSE, RSA2048
SBL_FLASH = "NOR"
IMG_GZIP_EN = 1 << 22


def ensure_test_keys(key_dir):
    import rsa
    pub = os.path.join(key_dir, "public.pem")
    prv = os.path.join(key_dir, "private.pem")
    if not (os.path.exists(pub) and os.path.exists(prv)):
        os.makedirs(key_dir, exist_ok=True)
        print("generating RSA-2048 test key pair in", key_dir)
        pk, sk = rsa.newkeys(2048)
        with open(pub, "wb") as f:
            f.write(pk.save_pkcs1())
        with open(prv, "wb") as f:
            f.write(sk.save_pkcs1())
    return pub, prv


def main():
    ap = argparse.ArgumentParser(description="Sign sbl.bin into a flashable sbl.img")
    ap.add_argument("-i", required=True, help="input sbl.bin (SES output)")
    ap.add_argument("-o", help="output sbl.img (default: sbl.img next to the input)")
    ap.add_argument("--sdk", default=BUNDLED_SDK,
                    help="SDK package/build/build folder (default: ./sdk next to this script)")
    ap.add_argument("--pub", help="RSA public key (default: test key in %s)" % DEFAULT_KEY_DIR)
    ap.add_argument("--prv", help="RSA private key (default: test key in %s)" % DEFAULT_KEY_DIR)
    a = ap.parse_args()

    imgsign = os.path.join(a.sdk, "scripts", "imgsign")
    parts_json = os.path.join(a.sdk, "platforms", "axera", "demo_nor_nand", "partitions.json")
    hsm_fw = os.path.join(imgsign, "eip130_fw.bin")
    for p in (imgsign, parts_json, hsm_fw, a.i):
        if not os.path.exists(p):
            sys.exit("not found: " + p)

    out = a.o or os.path.join(os.path.dirname(os.path.abspath(a.i)), "sbl.img")

    if a.pub and a.prv:
        pub, prv = a.pub, a.prv
    else:
        pub, prv = ensure_test_keys(DEFAULT_KEY_DIR)

    sys.dont_write_bytecode = True   # no __pycache__ inside sdk/ (keeps the repo clean)
    sys.path.insert(0, imgsign)
    import sbl_sign
    import generate_spi_mem_op

    # no ax_gzip tool available -> force IMG_GZIP_EN off (NOR.yaml turns it on)
    orig = generate_spi_mem_op.GenerateSpiMemOp.GetCapability
    generate_spi_mem_op.GenerateSpiMemOp.GetCapability = lambda self, c: orig(self, c) & ~IMG_GZIP_EN

    ok = sbl_sign.do_sbl(a.i, pub, prv, out, hsm_fw, CAPABILITY & ~IMG_GZIP_EN, SECURITY_ATTR,
                         None, SBL_FLASH, parts_json)
    if not ok:
        sys.exit("sbl.img generation FAILED")
    print("sign complete ->", out, "(%d bytes)" % os.path.getsize(out))


if __name__ == "__main__":
    main()
