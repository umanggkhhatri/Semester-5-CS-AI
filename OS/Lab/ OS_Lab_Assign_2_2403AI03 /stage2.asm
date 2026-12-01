[bits 16]
[org 0x8000]

; 1. Stage 2 Magic Header (MUST be the very first 4 bytes at 0x8000)
db 'S', 'T', 'G', '2'

entry:
    ; 2. Reinitialize processor state (do not rely on Stage 1!)
    cli
    ; TODO: Set AX to zero, update DS, ES, SS, and set SP safely
    cld
    sti
    
    ; 3. Load Kernel (LBA 5, 32 sectors, to physical destination 0x10000)
    ; TODO: Implement bounded 3-attempt retry loop using INT 0x13 AH=0x42
    ; Hint: The kernel destination 0x10000 cannot be represented as a 16-bit offset 
    ; with segment zero. Use segment 0x1000 and offset 0x0000 in your DAP.
    
    ; 4. Validate Kernel Magic ('KRNL' at 0x10000)
    ; TODO: Check the first 4 bytes at physical 0x10000. Halt if validation fails.
    
    ; 5. Enable A20 Line (using the fast method via system control port 0x92)
    in al, 0x92
    or al, 2
    out 0x92, al
    
    ; 6. Load GDT and enter protected mode
    cli                     ; Maskable interrupts MUST be disabled before switching
    lgdt [gdtr]             ; Load the Global Descriptor Table
    
    ; Switch to Protected Mode by setting the PE (Protection Enable) bit in CR0
    ; TODO: Read CR0 into EAX, perform a bitwise OR to set bit 0, write EAX back to CR0
    
    ; Perform a far jump to clear the prefetch queue and load CS with the 32-bit selector
    jmp 0x08:protected_mode_entry   ; 0x08 is the code segment selector
        
[bits 32]
protected_mode_entry:
    ; 7. 32-bit Protected Mode Initialization
    ; TODO: Load the data segment selector (0x10) into DS, ES, FS, GS, and SS
    ; TODO: Set ESP to the required protected-mode stack address at 0x90000
    
    ; 8. Jump to Kernel Entry Point (Skip the 4-byte KRNL header at 0x10000)
    jmp 0x10004
    
; --- Data Section ---

; TODO: Define your kernel_dap structure here (Sector count = 32, Start LBA = 5)

; Global Descriptor Table (GDT) layout
gdt_start:
    ; Null descriptor (mandatory)
    dq 0x0
    ; 32-bit Code Descriptor (Selector 0x08)
    ; TODO: Define a flat 32-bit code descriptor here
    ; 32-bit Data Descriptor (Selector 0x10)
    ; TODO: Define a flat 32-bit data descriptor here
gdt_end:

gdtr:
    dw gdt_end - gdt_start - 1  ; Limit (Size of GDT minus 1)
    dd gdt_start                ; Base linear address of the GDT
