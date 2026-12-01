#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define N 1000000

void merge(int arr[], int l, int m, int r) {
    int n1 = m - l + 1;
    int n2 = r - m;

    int *L = malloc(n1 * sizeof(int));
    int *R = malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[l + i];
    for (int j = 0; j < n2; j++) R[j] = arr[m + 1 + j];

    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        arr[k++] = (L[i] <= R[j]) ? L[i++] : R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
}

void merge_sort(int arr[], int l, int r) {
    if (l < r) {
        int m = l + (r - l) / 2;
        merge_sort(arr, l, m);
        merge_sort(arr, m + 1, r);
        merge(arr, l, m, r);
    }
}

int main(void) {
    int *arr = malloc(N * sizeof(int));
    if (arr == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    /* Initialize with descending values */
    for (int i = 0; i < N; i++) {
        arr[i] = N - i;
    }

    merge_sort(arr, 0, N - 1);

    /* Verify sorted */
    int sorted = 1;
    for (int i = 1; i < N; i++) {
        if (arr[i - 1] > arr[i]) {
            sorted = 0;
            break;
        }
    }

    printf("Worker 1: PID = %d, PPID = %d\n", getpid(), getppid());
    printf("Worker 1: Sorting completed.\n");
    printf("Worker 1: Sorted = %s\n", sorted ? "YES" : "NO");
    printf("Worker 1: First five values = %d %d %d %d %d\n",
           arr[0], arr[1], arr[2], arr[3], arr[4]);
    fflush(stdout);

    free(arr);
    return sorted ? EXIT_SUCCESS : EXIT_FAILURE;
}