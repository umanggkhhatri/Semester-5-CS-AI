[bits 16]
[org 0x7C00]

entry:
    ; 1. Initialize processor state (similar to Task 1)
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    cld
    sti

    ; 2. Save the BIOS boot drive immediately!
    mov [boot_drive], dl

    ; 3. Bounded retry state machine (max 3 attempts)
    mov cx, 3           ; attempt_count = 3

read_again:
    ; TODO: Point DS:SI to the 'dap' structure below
    ; TODO: Set AH to 0x42 (BIOS extended read)
    ; TODO: Load DL from [boot_drive]
    ; TODO: Call INT 0x13
    
    jnc validate_stage2 ; If carry flag is clear, read succeeded!

    ; Read failed: reset disk controller and retry
    ; TODO: Save AH (error code) somewhere safe
    ; TODO: Call INT 0x13 with AH=0x00 to reset disk controller
    
    dec cx
    jnz read_again      ; If attempts remain, loop back to read_again

    ; If we fall through here, all 3 attempts failed.
    ; TODO: Print error message and halt
    jmp halt_loop

validate_stage2:
    ; 4. Check for 'STG2' magic bytes at 0x8000
    mov ax, 0x8000
    mov es, ax
    
    ; TODO: Compare bytes at ES:0x0000 with 'S', 'T', 'G', '2'
    ; TODO: If they don't match, print error and halt
    
    ; 5. Transfer control to Stage 2 (immediately after the 4-byte header)
    ; The header is at 0x8000, so executable code starts at 0x8004
    jmp 0x0000:0x8004

halt_loop:
    cli
    hlt
    jmp halt_loop

; --- Data Section ---

boot_drive: db 0

; 16-byte Disk Address Packet (DAP)
dap:
    db 0x10             ; Packet size (16 bytes)
    db 0                ; Reserved (always 0)
    dw 4                ; Sector count (read 4 sectors)
    dw 0x0000           ; Destination offset (0x0000)
    dw 0x0800           ; Destination segment (0x0800 evaluates to 0x8000)
    dq 1                ; Starting LBA (LBA 1)

; Padding and magic signature
times 510 - ($ - $$) db 0
dw 0xAA55
