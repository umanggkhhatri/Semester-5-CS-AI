
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define N 5

sem_t forks[N];
pthread_mutex_t lock;
int holding[N][N] = {0}; 
pthread_t phil[N], monitor_thread;

void print_state() {
    printf("\nCurrent Resource Graph:\n");
    for (int i = 0; i < N; i++) {
        printf("Philosopher %d: ", i);
        for (int j = 0; j < N; j++)
            printf("%d ", holding[i][j]);
        printf("\n");
    }
}

int detect_deadlock() {
    int count = 0;
    for (int i = 0; i < N; i++)
        if (holding[i][i]) count++;
    return (count == N);
}

void* philosopher(void* arg) {
    int id = *(int*)arg;
    int left = id;
    int right = (id + 1) % N;

    while (1) {
        printf("Philosopher %d starts thinking\n", id);
        usleep(rand() % 1000000);

        printf("Philosopher %d grabs left fork %d\n", id, left);
        sem_wait(&forks[left]);
        pthread_mutex_lock(&lock);
        holding[id][left] = 1;
        pthread_mutex_unlock(&lock);

        usleep(rand() % 500000);

        printf("Philosopher %d tries to grab right fork %d\n", id, right);
        sem_wait(&forks[right]);
        pthread_mutex_lock(&lock);
        holding[id][right] = 1;
        pthread_mutex_unlock(&lock);

        printf("Philosopher %d starts eating\n", id);
        usleep(rand() % 1000000);
        printf("Philosopher %d ends eating and releases forks\n", id);

        sem_post(&forks[left]);
        sem_post(&forks[right]);
        pthread_mutex_lock(&lock);
        holding[id][left] = holding[id][right] = 0;
        pthread_mutex_unlock(&lock);
    }
}

void* monitor(void* arg) {
    while (1) {
        sleep(2);
        pthread_mutex_lock(&lock);
        if (detect_deadlock()) {
            printf("\nParent detects deadlock, initiating recovery...\n");
            int victim = rand() % N;
            printf("Parent preempts Philosopher %d\n", victim);
            for (int i = 0; i < N; i++) {
                if (holding[victim][i]) {
                    sem_post(&forks[i]);
                    holding[victim][i] = 0;
                }
            }
        }
        pthread_mutex_unlock(&lock);
    }
}

int main() {
    srand(time(NULL));
    pthread_mutex_init(&lock, NULL);
    for (int i = 0; i < N; i++)
        sem_init(&forks[i], 0, 1);

    for (int i = 0; i < N; i++)
        pthread_create(&phil[i], NULL, philosopher, &i);

    pthread_create(&monitor_thread, NULL, monitor, NULL);

    for (int i = 0; i < N; i++)
        pthread_join(phil[i], NULL);
    pthread_join(monitor_thread, NULL);
    return 0;
}

