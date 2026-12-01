#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define SIZE 5
#define G 2
#define P 2
#define N 20

int q[SIZE];
int in = 0;
int out = 0;

sem_t empty;
sem_t full;
pthread_mutex_t m;

int generated = 0;
int processed = 0;

void *generator(void *arg)
{
    int id = *(int *)arg;

    for(int i = 0; i < N; i++)
    {
        int x = id * N + i + 1;

        sem_wait(&empty);

        pthread_mutex_lock(&m);

        q[in] = x;
        in = (in + 1) % SIZE;

        generated++;

        printf("Generator %d generated request %d\n", id, x);

        pthread_mutex_unlock(&m);

        sem_post(&full);
    }

    return NULL;
}

void *processor(void *arg)
{
    int id = *(int *)arg;

    for(int i = 0; i < N; i++)
    {
        int x;

        sem_wait(&full);

        pthread_mutex_lock(&m);

        x = q[out];
        out = (out + 1) % SIZE;

        processed++;

        printf("Processor %d processed request %d\n", id, x);

        pthread_mutex_unlock(&m);

        sem_post(&empty);
    }

    return NULL;
}

int main()
{
    pthread_t g[G], p[P];
    int gid[G] = {1, 2};
    int pid[P] = {1, 2};

    sem_init(&empty, 0, SIZE);
    sem_init(&full, 0, 0);

    pthread_mutex_init(&m, NULL);

    for(int i = 0; i < G; i++)
        pthread_create(&g[i], NULL, generator, &gid[i]);

    for(int i = 0; i < P; i++)
        pthread_create(&p[i], NULL, processor, &pid[i]);

    for(int i = 0; i < G; i++)
        pthread_join(g[i], NULL);

    for(int i = 0; i < P; i++)
        pthread_join(p[i], NULL);

    printf("\nGenerated requests : %d\n", generated);
    printf("Processed requests : %d\n", processed);
    printf("Requests remaining : %d\n", generated - processed);
    printf("Queue capacity : %d\n", SIZE);

    pthread_mutex_destroy(&m);
    sem_destroy(&empty);
    sem_destroy(&full);

    return 0;
}