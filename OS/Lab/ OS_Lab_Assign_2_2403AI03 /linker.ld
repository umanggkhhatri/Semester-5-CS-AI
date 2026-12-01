/* Set the entry point to our assembly label */
ENTRY(kernel_entry)

SECTIONS
{
    /* 1. The kernel image begins at physical address 0x10000[cite: 1, 2] */
    . = 0x10000;

    /* 2. The KRNL header occupies exactly four bytes at 0x10000–0x10003[cite: 1, 2] */
    .krnl_header : {
        KEEP(*(.krnl_header))
    }

    /* 3 & 4. kernel_entry begins at 0x10004, placed before remaining .text[cite: 1, 2] */
    .text : {
        *(.entry_text)
        *(.text)
    }

    /* 5. The .rodata, .data, and .bss sections are placed correctly[cite: 1, 2] */
    .rodata : {
        *(.rodata)
    }

    .data : {
        *(.data)
    }

    .bss : {
        /* Define symbols for kernel_entry.asm to clear this memory area[cite: 1] */
        _bss_start = .;
        *(.bss)
        *(COMMON)
        _bss_end = .;
    }

    /* 6. Unnecessary hosted-runtime sections are discarded[cite: 1, 2] */
    /DISCARD/ : {
        *(.note.gnu.build-id)
        *(.comment)
        *(.eh_frame)
    }
}
