/* kernel.ld */
OUTPUT_FORMAT("binary")
ENTRY(kernel_main)
SECTIONS {
  . = 0x1000;         /* load address (offset from segment 0) */
  .text : { *(.text) }
  .rodata : { *(.rodata) }
  .data : { *(.data) }
  .bss  : { *(.bss)  }
}
