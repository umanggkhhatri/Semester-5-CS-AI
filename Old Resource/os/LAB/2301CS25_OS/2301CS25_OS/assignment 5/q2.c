#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define M 3
#define K 3
#define N 3

int A[M][K], B[K][N], C[M][N];

typedef struct {
    int row;
    int col;
} cell;

void* compute_cell(void* arg) {
    cell* c = (cell*) arg;
    int sum = 0;
    for(int k = 0; k < K; k++) {
        sum += A[c->row][k] * B[k][c->col];
    }
    C[c->row][c->col] = sum;
    free(c);
    pthread_exit(NULL);
}

int main() {
    pthread_t threads[M*N];
    int t=0;

    // Initialize A and B (as per assignment)
    for(int i=0; i<M; i++) {
        for(int j=0; j<K; j++) {
            A[i][j] = i + j;   // A[i][j] = i+j
        }
    }

    for(int i=0; i<K; i++) {
        for(int j=0; j<N; j++) {
            B[i][j] = i + 1;   // B[i][j] = i+1
        }
    }

    // Create threads
    for(int i=0; i<M; i++) {
        for(int j=0; j<N; j++) {
            cell* c = malloc(sizeof(cell));
            c->row = i; c->col = j;
            pthread_create(&threads[t++], NULL, compute_cell, c);
        }
    }

    // Join threads
    for(int i=0; i<M*N; i++) {
        pthread_join(threads[i], NULL);
    }

    // Print result
    printf("Result matrix C:\n");
    for(int i=0; i<M; i++) {
        for(int j=0; j<N; j++) {
            printf("%d ", C[i][j]);
        }
        printf("\n");
    }

    return 0;
}

