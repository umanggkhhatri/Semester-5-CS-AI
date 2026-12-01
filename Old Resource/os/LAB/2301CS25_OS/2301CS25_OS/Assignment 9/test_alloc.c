// test_alloc.c
#include <stdio.h>
#include "alloc.h"

// declare the debug dump defined in alloc.c
extern void mm_debug_dump(void);

int main() {
    if (init_alloc() != 0) {
        printf("init_alloc failed\n");
        return 1;
    }

    printf("== After init ==\n");
    mm_debug_dump();

    char *A = alloc(512);   // 8-byte aligned
    char *B = alloc(256);
    char *C = alloc(128);

    printf("== After A(512), B(256), C(128) ==\n");
    printf("A=%p B=%p C=%p\n", (void*)A, (void*)B, (void*)C);
    mm_debug_dump();

    printf("== Free B ==\n");
    dealloc(B);
    mm_debug_dump();

    printf("== Free A (should merge A<->B) ==\n");
    dealloc(A);
    mm_debug_dump();

    printf("== Free C (should merge with the big free block) ==\n");
    dealloc(C);
    mm_debug_dump();

    cleanup();
    return 0;
}
