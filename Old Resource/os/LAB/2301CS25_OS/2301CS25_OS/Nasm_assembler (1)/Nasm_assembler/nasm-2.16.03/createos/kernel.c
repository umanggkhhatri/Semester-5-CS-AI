
// kernel.c
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

static inline int strncmp(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++, a++, b++) {
        if (!*a || *a != *b)
            return (unsigned char)*a - (unsigned char)*b;
    }
    return 0;
}


// BIOS print character
// BIOS print character
static inline void bios_putc(char c) {
    // AH = 0x0E, AL = c
    // "a" puts that 16-bit value into AX for us.
    asm volatile(
        "int $0x10"
        : /* no outputs */
        : "a"((0x0E << 8) | (unsigned char)c)
        : "cc", "memory"
    );
}
// Print C-string
void print(const char *s) {
    while (*s) bios_putc(*s++);
}

// Read one character (blocking)
static inline char bios_getc(void) {
    unsigned short ax;
    asm volatile(
        "int $0x16"
        : "=a"(ax)      // AX out
        : "a"(0x0000)   // AH=0x00, AL ignored
        : "cc", "memory"
    );
    return (char)(ax & 0xFF);
}
// Clear screen (80×25, color attribute 0x07)
void clear_screen() {
    u16 *vid = (u16*)0xB8000;
    for (int i = 0; i < 80*25; i++) {
        vid[i] = 0x0720;
    }
}

// Read a line into buf (max len-1); echo input
void read_line(char *buf, int max) {
    int i = 0;
    while (1) {
        char c = bios_getc();
        if (c == '\r') {
            print("\r\n");
            break;
        } else if (c == '\b') {
            if (i > 0) {
                i--;
                print("\b \b");
            }
        } else if (i < max-1) {
            buf[i++] = c;
            bios_putc(c);
        }
    }
    buf[i] = 0;
}

// Compare strings
int strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return *(const unsigned char*)a - *(const unsigned char*)b;
}

// Main shell loop
void kernel_main() {
    char line[64];

    print("Welcome to DummyOS Shell!\r\n");
    while (1) {
        print("DummyOS> ");
        read_line(line, sizeof(line));

        if (strcmp(line, "exit") == 0) {
            print("Goodbye!\r\n");
            break;
        }
        else if (strcmp(line, "help") == 0) {
            print("Commands: echo clear help exit\r\n");
        }
        else if (strcmp(line, "clear") == 0) {
            clear_screen();
        }
        else if (strncmp(line, "echo ", 5) == 0) {
            print(line + 5);
            print("\r\n");
        }
        else {
            print("Unknown: ");
            print(line);
            print("\r\n");
        }
    }

    for (;;);  // hang
}
