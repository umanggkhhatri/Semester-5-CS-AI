#include <stdio.h>

#define MAX_FRAMES 10
#define MAX_PAGES 100

int fifo(int pages[], int n, int frames) {
    int frame[MAX_FRAMES];
    int i, j, k = 0, fault = 0, flag;

    for (i = 0; i < frames; i++)
        frame[i] = -1;

    for (i = 0; i < n; i++) {
        flag = 0;
        for (j = 0; j < frames; j++) {
            if (frame[j] == pages[i]) {
                flag = 1; // Page hit
                break;
            }
        }

        if (flag == 0) {
            frame[k] = pages[i];
            k = (k + 1) % frames; // circular queue
            fault++;
        }
    }

    return fault;
}

int findLRU(int time[], int n) {
    int i, min = time[0], pos = 0;
    for (i = 1; i < n; ++i) {
        if (time[i] < min) {
            min = time[i];
            pos = i;
        }
    }
    return pos;
}

int lru(int pages[], int n, int frames) {
    int frame[MAX_FRAMES], time[MAX_FRAMES];
    int counter = 0, fault = 0;
    int i, j, pos, flag1, flag2;

    for (i = 0; i < frames; i++)
        frame[i] = -1;

    for (i = 0; i < n; i++) {
        flag1 = flag2 = 0;

        // check if page already present
        for (j = 0; j < frames; j++) {
            if (frame[j] == pages[i]) {
                counter++;
                time[j] = counter;
                flag1 = flag2 = 1;
                break;
            }
        }

        // if not found
        if (flag1 == 0) {
            for (j = 0; j < frames; j++) {
                if (frame[j] == -1) {
                    counter++;
                    fault++;
                    frame[j] = pages[i];
                    time[j] = counter;
                    flag2 = 1;
                    break;
                }
            }
        }

        // replace LRU page
        if (flag2 == 0) {
            pos = findLRU(time, frames);
            counter++;
            fault++;
            frame[pos] = pages[i];
            time[pos] = counter;
        }
    }

    return fault;
}

int main() {
    int pages[MAX_PAGES] = {3,6,7,5,3,5,6,2,9,1,2,7,0,9,3,6,0,6,2,6};
    int n = 20;
    int frames, f_faults, l_faults;

    printf("Page Reference String: ");
    for (int i = 0; i < n; i++)
        printf("%d ", pages[i]);
    printf("\n\nFrame\tFIFO\tLRU\n");

    for (frames = 1; frames <= 7; frames++) {
        f_faults = fifo(pages, n, frames);
        l_faults = lru(pages, n, frames);
        printf("%d\t%d\t%d\n", frames, f_faults, l_faults);
    }

    return 0;
}

