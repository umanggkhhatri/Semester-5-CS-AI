[bits 32]

; Tell the assembler that these symbols exist in other files (linker will resolve them)
extern kernel_main
extern _bss_start
extern _bss_end

; 1. Define a four-byte section containing KRNL[cite: 1, 2]
; Placing this in a dedicated section allows the linker script to put it exactly at 0x10000[cite: 1]
section .krnl_header
    db 'K', 'R', 'N', 'L'

; 2. Define the entry-text section immediately afterward[cite: 1]
section .entry_text
global kernel_entry     ; Make the symbol visible to the linker[cite: 2]

kernel_entry:
    ; 3. Clear the direction flag so string operations move forward[cite: 1, 2]
    cld

    ; 4. Clear the complete .bss section (global/static zero-initialized variables)[cite: 1, 2]
    ; The linker script will provide the _bss_start and _bss_end addresses[cite: 1]
    mov edi, _bss_start     ; Destination pointer
    mov ecx, _bss_end       ; End address
    sub ecx, edi            ; Calculate size in bytes (Count)
    xor al, al              ; Value to write (0)
    rep stosb               ; Write AL to [EDI], increment EDI, decrement ECX, repeat until ECX is 0

    ; 5. Call the C function kernel_main[cite: 1, 2]
    call kernel_main

    ; 6. Halt safely if kernel_main unexpectedly returns[cite: 1, 2]
halt_loop:
    cli
    hlt
    jmp halt_loop
