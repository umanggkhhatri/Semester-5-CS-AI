#include <stdio.h>
#include <unistd.h>

int main() {
    printf("Scheduler: Using FCFS scheduling.\n");
    sleep(1);
    printf("Scheduler: Dispatching process to CPU.\n");
    sleep(1);
    printf("Scheduler: Process completed.\n");
    return 0;
}

