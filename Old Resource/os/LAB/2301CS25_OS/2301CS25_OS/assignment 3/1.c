#include <stdio.h>
#include <unistd.h>

int main() {
    printf("PID: %d\n", getpid());
    sleep(60);  
    return 0;
}

