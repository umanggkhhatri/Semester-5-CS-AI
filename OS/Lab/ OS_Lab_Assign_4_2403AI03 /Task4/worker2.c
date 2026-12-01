#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define N 1000000
#define QUERIES 10000000

int binary_search(int arr[], int n, int target) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr[mid] == target) return mid;
        if (arr[mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int main(void) {
    int *arr = malloc(N * sizeof(int));
    if (arr == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < N; i++) {
        arr[i] = i; 
    }

    long successful = 0;
    for (int q = 0; q < QUERIES; q++) {
        int target = q % N; 
        if (binary_search(arr, N, target) != -1) {
            successful++;
        }
    }

    printf("Worker 2: PID = %d, PPID = %d\n", getpid(), getppid());
    printf("Worker 2: Search completed.\n");
    printf("Worker 2: Successful searches = %ld\n", successful);
    fflush(stdout);

    free(arr);
    return EXIT_SUCCESS;
}