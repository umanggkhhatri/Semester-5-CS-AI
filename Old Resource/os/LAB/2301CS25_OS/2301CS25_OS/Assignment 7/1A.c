
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define N 5  

sem_t forks[N];     
pthread_t phil[N];
int philosopher_ids[N] = {0, 1, 2, 3, 4};

void think(int id) {
    printf("Philosopher %d is thinking\n", id);
    usleep(rand() % 1000000);
}

void eat(int id) {
    printf("Philosopher %d starts eating\n", id);
    usleep(rand() % 1000000);
    printf("Philosopher %d ends eating\n", id);
}

void* philosopher(void* num) {
    int id = *(int*)num;
    int left = id;
    int right = (id + 1) % N;

    while (1) {
        think(id);

        if (id % 2 == 0) {
            sem_wait(&forks[left]);
            sem_wait(&forks[right]);
        } else {
            sem_wait(&forks[right]);
            sem_wait(&forks[left]);
        }

        eat(id);

        sem_post(&forks[left]);
        sem_post(&forks[right]);
    }
}

int main() {
    srand(time(NULL));
    for (int i = 0; i < N; i++)
        sem_init(&forks[i], 0, 1);

    for (int i = 0; i < N; i++)
        pthread_create(&phil[i], NULL, philosopher, &philosopher_ids[i]);

    for (int i = 0; i < N; i++)
        pthread_join(phil[i], NULL);

    return 0;
}

