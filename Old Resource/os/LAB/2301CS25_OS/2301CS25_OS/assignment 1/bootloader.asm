; bootloader.asm
; Primary bootloader: print message, load sector 2 into memory, jump to it

org 0x7c00              ; origin at boot sector start

start:
    ; Store boot drive number from BIOS
    mov [boot_drive], dl

    ; Print "Loading Stage 2..."
    mov si, msg
.print_char:
    lodsb
    cmp al, 0
    je .load_stage2
    mov ah, 0x0e
    int 0x10
    jmp .print_char

.load_stage2:
    ; Set ES:BX = 0x0000:0x7e00 (memory to load stage2)
    mov ax, 0x0000
    mov es, ax
    mov bx, 0x7e00

    ; BIOS Disk Read (int 0x13)
    mov ah, 0x02       ; read sectors function
    mov al, 1          ; number of sectors to read
    mov ch, 0          ; cylinder 0
    mov cl, 2          ; sector 2 (start from 1)
    mov dh, 0          ; head 0
    mov dl, [boot_drive]

    int 0x13           ; call BIOS disk service

    jc .error          ; if carry set, error

    ; Jump to loaded secondary bootloader code
    jmp 0x0000:0x7e00

.error:
    ; Print 'E' to show error and hang
    mov ah, 0x0e
    mov al, 'E'
    int 0x10
    cli
    hlt

msg db 'Loading Stage 2...', 0

boot_drive db 0        ; variable to store boot drive

times 510 - ($ - $$) db 0
dw 0xaa55              ; boot signature

