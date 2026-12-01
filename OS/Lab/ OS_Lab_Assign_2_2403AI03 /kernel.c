/* Standard integer types (since standard headers are restricted)[cite: 1] */
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

/* --- Low-level I/O Helpers[cite: 1] --- */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) );
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ( "inb %1, %0" : "=a"(ret) : "Nd"(port) );
    return ret;
}

/* --- VGA Terminal State[cite: 1] --- */
volatile uint16_t* vga_buffer = (uint16_t*)0xB8000; /* VGA memory address[cite: 1, 2] */
uint8_t current_row = 0;
uint8_t current_col = 0;
uint8_t current_color = 0x0F; /* Default: White text on black background[cite: 1] */

/* --- VGA Terminal Functions[cite: 1, 2] --- */
void clear_screen() {
    /* TODO: Fill every one of the 80x25 cells with a space character using current_color[cite: 1, 2] */
    /* TODO: Reset current_row and current_col to 0[cite: 1] */
}

void print_char(char c) {
    /* TODO: Handle newline ('\n') and carriage return ('\r')[cite: 1, 2] */
    /* TODO: Write character and color attribute to vga_buffer[row * 80 + col][cite: 1] */
    /* TODO: Advance column, handle line wrapping, and scroll if row reaches 25[cite: 1, 2] */
}

void print_string(const char* str) {
    /* TODO: Loop through string and call print_char until '\0' is reached[cite: 1] */
}

/* --- PS/2 Keyboard Polling[cite: 1, 2] --- */
char read_keyboard() {
    /* TODO: Read status port 0x64 in a loop until output-buffer-full bit (bit 0) is set[cite: 1, 2] */
    /* TODO: Read scan code from data port 0x60[cite: 1, 2] */
    /* TODO: Translate Scan-Code Set 1 to ASCII[cite: 1, 2] */
    return 0; // Placeholder
}

/* --- Main Kernel Entry Point[cite: 1, 2] --- */
void kernel_main(void) {
    clear_screen();
    
    /* Display the required boot heading[cite: 2] */
    print_string("StudentOS 1.0\n");
    print_string("32-bit protected-mode mini kernel\n");
    print_string("Type 'help' to list commands.\n\n");
    print_string("student-os> ");

    /* Simple shell loop */
    while (1) {
        /* TODO: Poll keyboard, buffer input, and parse commands when Enter is pressed[cite: 1, 2] */
    }
}
