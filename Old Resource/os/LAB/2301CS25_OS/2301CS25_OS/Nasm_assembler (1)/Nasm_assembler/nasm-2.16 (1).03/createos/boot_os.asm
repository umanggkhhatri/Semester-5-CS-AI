[BITS 16]
[ORG 0x7C00]

start:
    cli
    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7C00

    mov si, msg_welcome
    call print_string

    ; ——— Load kernel at 0x0000:0x1000 ———
    mov ax, 0x0000
    mov es, ax          ; ES = 0x0000
    mov bx, 0x1000      ; BX = 0x1000
    mov ah, 0x02        ; BIOS read sectors
    mov al, 20          ; read 20 sectors
    mov ch, 0           ; cylinder 0
    mov dh, 0           ; head 0
    mov dl, 0           ; drive A:
    mov cx, 2           ; start at sector 2
.read:
    int 0x13
    jc .disk_error
    inc cx
    dec al
    jnz .read

    ; ——— Jump to 0x0000:0x1000 where the kernel lives ———
    jmp 0x0000:0x1000

.disk_error:
    mov si, err_msg
    call print_string
    hlt

;─────────────────────────────────────────────────────────────────────────────
; print_string: DS:SI → zero-terminated string → int 0x10 TTY
print_string:
    pusha
.next_char:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp .next_char
.done:
    popa
    ret

msg_welcome:
    db "Loading kernel...", 0x0D,0x0A, 0
err_msg:
    db "Disk read error!", 0x0D,0x0A, 0

times 510-($-$$) db 0
dw 0xAA55
