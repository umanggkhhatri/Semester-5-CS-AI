#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>

#define P 5   
#define R 3   

int allocation[5][3] = {
    {0, 1, 0},
    {2, 0, 0},
    {3, 0, 3},
    {2, 1, 1},
    {0, 0, 2}
};

int max[5][3] = {
    {7, 5, 3},
    {3, 2, 2},
    {9, 0, 2},
    {4, 2, 2},
    {4, 3, 3}
};

int available[3] = {0, 1, 0}; 
int need[P][R];

pthread_mutex_t lock;  


void calculate_need() {
    for (int i = 0; i < P; i++) {
        for (int j = 0; j < R; j++) {
            need[i][j] = max[i][j] - allocation[i][j];
        }
    }
}


bool is_safe() {
    int work[R];
    bool finish[P] = {false};

    for (int i = 0; i < R; i++)
        work[i] = available[i];

    int count = 0;
    while (count < P) {
        bool found = false;

        for (int p = 0; p < P; p++) {
            if (!finish[p]) {
                int j;
                for (j = 0; j < R; j++)
                    if (need[p][j] > work[j])
                        break;

                if (j == R) {
                    for (int k = 0; k < R; k++)
                        work[k] += allocation[p][k];
                    finish[p] = true;
                    found = true;
                    count++;
                }
            }
        }

        if (!found)
            return false; 
    }
    return true;
}


void* process_thread(void* arg) {
    int p = *(int*)arg;

    pthread_mutex_lock(&lock);
    printf("Process %d requesting resources...\n", p);


    if (is_safe())
        printf("System is in SAFE state for process %d\n", p);
    else
        printf("System is UNSAFE if process %d runs now\n", p);

    pthread_mutex_unlock(&lock);
    fflush(stdout); 
    return NULL;
}

int main() {
    pthread_t threads[P];
    int ids[P];

    pthread_mutex_init(&lock, NULL);

    calculate_need();


    for (int i = 0; i < P; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, process_thread, &ids[i]);
    }


    for (int i = 0; i < P; i++)
        pthread_join(threads[i], NULL);

    pthread_mutex_destroy(&lock);

    return 0;
}

