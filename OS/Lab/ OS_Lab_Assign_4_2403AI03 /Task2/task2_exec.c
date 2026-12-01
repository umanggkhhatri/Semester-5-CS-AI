#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main(void) {
    printf("Exec program: PID = %d\n", getpid());
    fflush(stdout);
    return EXIT_SUCCESS;
}