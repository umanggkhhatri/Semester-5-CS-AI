#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
    printf("Process: Generating page requests.\n");
    srand(time(NULL));
    for (int i = 0; i < 10; i++) {
        int page = rand() % 5;
        printf("Process: Requesting page %d\n", page);
    }
    printf("Process completed.\n");
    return 0;
}

