; -----------------------------------------------
; Stage-2 loader (assembled for 0000:7E00)
; -----------------------------------------------
[org 0x7E00]
bits 16

    mov si, msg
    call puts
    hlt                 ; stay here forever
    jmp $

puts:
    mov ah, 0x0E
.next:
    lodsb
    cmp al, 0
    je .done
    int 0x10
    jmp .next
.done:
    ret

msg db 'Welcome to Stage 2!', 13, 10, 0
