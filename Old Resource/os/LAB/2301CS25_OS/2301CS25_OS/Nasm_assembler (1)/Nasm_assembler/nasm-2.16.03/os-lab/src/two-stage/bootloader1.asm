; -------------------------------------------------
; Stage-1 boot sector (512 B, executes at 0000:7C00)
; -------------------------------------------------
[org 0x7C00]          ; BIOS loads the first sector here
bits 16

start:
    ; ── Print "Loading Stage 2..." ─────────────────
    mov si, load_msg
    call puts

    ; ── Read 1 sector (LBA 1 → CHS 0/0/2) to 0000:7E00 ─
    mov ax, 0x0000     ; ES = 0000
    mov es, ax
    mov bx, 0x7E00     ; offset where stage-2 will live

    mov ah, 0x02       ; INT 13h: read sectors
    mov al, 1          ; sectors = 1
    mov ch, 0          ; cylinder 0
    mov cl, 2          ; sector 2  (sector numbers start at 1)
    mov dh, 0          ; head 0
    ; drive number already in DL from BIOS
    int 0x13
    jc disk_error      ; CF = 1  ⇒ read failed

    ; ── Jump to the loaded stage-2 ─────────────────
    jmp 0x0000:0x7E00

disk_error:             ; very simple error halt
    mov si, err_msg
    call puts
    hlt
    jmp disk_error

; -----------------------------------------------
;  Real-mode helper: print ASCIIZ at DS:SI
; -----------------------------------------------
puts:
    mov ah, 0x0E       ; teletype output
.next:
    lodsb              ; AL ← [DS:SI] , SI++
    cmp al, 0
    je .done
    int 0x10
    jmp .next
.done:
    ret

; ── Strings ─────────────────────────────────────
load_msg db 'Loading Stage 2...', 13, 10, 0
err_msg  db 'Disk read error!', 13, 10, 0

; ── Boot-signature padding ──────────────────────
times 510-($-$$) db 0
dw 0xAA55
