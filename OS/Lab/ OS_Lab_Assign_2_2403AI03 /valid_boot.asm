[bits 16]         ; 16-bit mode directive
[org 0x7C00]      ; origin directive for BIOS load address

entry:
    ; 1. Disable interrupts while preparing stack
    cli
    
    ; 2. Initialize DS, ES, SS to 0, and SP to 0x7C00
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    
    ; 3. Clear direction flag so SI advances forward
    cld
    
    ; 4. Re-enable maskable interrupts
    sti

    ; 5. Point SI to the null-terminated message
    mov si, boot_message

print_loop:
    ; 6. Fetch one byte into AL, test for zero, print, repeat
    lodsb           ; Loads byte at DS:SI into AL and increments SI
    test al, al     ; Check if AL is 0 (end of string)
    jz halt_loop    ; If 0, jump to the end
    
    ; TODO: Set AH to the BIOS teletype output function number
    ; TODO: Call the BIOS video interrupt
    
    jmp print_loop  ; Repeat for the next character

halt_loop:
    ; 7. Safe halt loop
    cli
    hlt
    jmp halt_loop

; 8. Message bytes + terminating zero
boot_message: db "Welcome to Stage 1 Bootloader", 0

; 9. Padding expression to reach 510 bytes
times 510 - ($ - $$) db 0

; 10. Two-byte boot signature (Little-endian: 55 AA becomes 0xAA55 in memory)
dw 0xAA55
