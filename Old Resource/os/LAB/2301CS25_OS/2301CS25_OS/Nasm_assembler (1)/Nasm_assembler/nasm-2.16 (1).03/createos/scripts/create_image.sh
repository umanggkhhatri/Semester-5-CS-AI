#!/bin/bash
set -e

IMG=floppy.img
# 1.44MB blank
dd if=/dev/zero of=$IMG bs=512 count=2880

# write bootloader
dd if=boot_os.bin of=$IMG bs=512 count=1 conv=notrunc

# write kernel (20 sectors = 20×512 = 10240 B)
dd if=kernel.bin of=$IMG bs=512 seek=1 conv=notrunc

echo "Created $IMG (1.44 MB) with bootloader + kernel."
