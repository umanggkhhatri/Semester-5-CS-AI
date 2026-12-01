[BITS 16]
[ORG 0x7C00]

start:
    cli
    mov ax, 0x0000
    mov ds, ax      ; <— make sure DS also points at segment 0
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov si, msg

print:
    lodsb           ; <-- corrected mnemonic
    cmp al, 0
    je done
    mov ah, 0x0E
    int 0x10
    jmp print

done:
    cli
.hang:
    hlt
    jmp .hang       ; <-- keep the CPU halted here forever

msg:
    db "Hello World!", 0

; pad to 512 bytes, then boot signature
times 510-($-$$) db 0
dw 0xAA55

