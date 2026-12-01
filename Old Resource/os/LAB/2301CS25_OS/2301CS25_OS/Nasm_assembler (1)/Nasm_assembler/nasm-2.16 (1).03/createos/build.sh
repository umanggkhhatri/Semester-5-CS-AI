#!/bin/bash
set -e

# 1) Assemble bootloader
nasm -f bin boot_os.asm -o boot_os.bin

# 2) Compile kernel → 32-bit object, disable PIC/PIE
gcc -m32 -ffreestanding -O2 \
    -fno-pic -fno-pie -no-pie \
    -c kernel.c -o kernel.o

# 3) Link to flat binary at 0x1000
ld -m elf_i386 \
   -T kernel.ld \
   --oformat binary \
   kernel.o -o kernel.bin

echo "Built os_boot.bin and kernel.bin successfully."

