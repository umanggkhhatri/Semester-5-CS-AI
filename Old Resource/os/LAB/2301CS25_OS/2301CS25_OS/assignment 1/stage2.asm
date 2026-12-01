; stage2.asm
; Secondary bootloader, loaded by primary bootloader

org 0x7e00              ; same load address as primary loads to

start:
    mov si, welcome_msg

.print_char:
    lodsb
    cmp al, 0
    je .hang
    mov ah, 0x0e
    int 0x10
    jmp .print_char

.hang:
    cli
    hlt

welcome_msg db 'Welcome to Stage 2!', 0

times 512 - ($ - $$) db 0   ; pad sector to 512 bytes

