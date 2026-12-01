#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct {
    int start;
    int size;
    int allocated;
} Block;

int main() {
    int total, ops;
    printf("Enter total memory size (KB): ");
    scanf("%d", &total);
    printf("Enter number of operations: ");
    scanf("%d", &ops);

    Block blocks[100];
    int blockCount = 1;
    blocks[0] = (Block){0, total, 0};

    srand(time(NULL));
    for (int i = 0; i < ops; i++) {
        int op = rand() % 2;
        if (op == 0) { // allocate
            int size = (rand() % 200) + 50;
            for (int j = 0; j < blockCount; j++) {
                if (!blocks[j].allocated && blocks[j].size >= size) {
                    int remaining = blocks[j].size - size;
                    blocks[j].allocated = 1;
                    blocks[j].size = size;
                    if (remaining > 0) {
                        for (int k = blockCount; k > j + 1; k--)
                            blocks[k] = blocks[k - 1];
                        blocks[j + 1] = (Block){blocks[j].start + size, remaining, 0};
                        blockCount++;
                    }
                    printf("Allocated %d KB\n", size);
                    break;
                }
            }
        } else { // deallocate random block
            int idx = rand() % blockCount;
            if (blocks[idx].allocated) {
                blocks[idx].allocated = 0;
                printf("Deallocated block of %d KB\n", blocks[idx].size);
            }
        }
    }

    int totalFree = 0, largest = 0;
    for (int i = 0; i < blockCount; i++) {
        if (!blocks[i].allocated) {
            totalFree += blocks[i].size;
            if (blocks[i].size > largest) largest = blocks[i].size;
        }
    }

    int external = totalFree - largest;
    printf("\nTotal free = %d KB\n", totalFree);
    printf("Largest free block = %d KB\n", largest);
    printf("External fragmentation = %d KB\n", external);
    printf("Fragmentation ratio = %.2f\n", (float)external / totalFree);

    return 0;
}

