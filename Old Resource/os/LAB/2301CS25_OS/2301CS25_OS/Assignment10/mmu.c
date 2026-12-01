#include <stdio.h>
#include <stdlib.h>

#define MAX_FRAMES 3
int frames[MAX_FRAMES];
int last_used[MAX_FRAMES];
int time = 0;

int findLRU() {
    int min = last_used[0], pos = 0;
    for (int i = 1; i < MAX_FRAMES; i++) {
        if (last_used[i] < min) {
            min = last_used[i];
            pos = i;
        }
    }
    return pos;
}

void accessPage(int page) {
    time++;
    for (int i = 0; i < MAX_FRAMES; i++) {
        if (frames[i] == page) {
            last_used[i] = time;
            printf("MMU: Page %d already in Frame %d\n", page, i);
            return;
        }
    }
    int pos = findLRU();
    printf("MMU: Page Fault! Replacing Frame %d with Page %d\n", pos, page);
    frames[pos] = page;
    last_used[pos] = time;
}

int main() {
    for (int i = 0; i < MAX_FRAMES; i++) frames[i] = -1;
    int reference_string[] = {1, 2, 3, 2, 4, 1, 5, 2, 3, 1};
    int n = sizeof(reference_string) / sizeof(reference_string[0]);
    printf("MMU started.\n");
    for (int i = 0; i < n; i++)
        accessPage(reference_string[i]);
    printf("MMU terminating.\n");
    return 0;
}

