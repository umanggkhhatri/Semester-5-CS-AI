#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#define R 4
#define W 2
#define N 10

int data = 0;
int rc = 0;

pthread_mutex_t rm;
pthread_mutex_t resource;
pthread_mutex_t turnstile;

void *reader(void *arg)
{
    int id = *(int *)arg;

    for(int i = 0; i < N; i++)
    {
        pthread_mutex_lock(&turnstile);
        pthread_mutex_unlock(&turnstile);

        pthread_mutex_lock(&rm);

        rc++;

        if(rc == 1)
            pthread_mutex_lock(&resource);

        pthread_mutex_unlock(&rm);

        printf("Reader %d started reading, value = %d\n", id, data);

        usleep(10000);

        pthread_mutex_lock(&rm);

        rc--;

        if(rc == 0)
            pthread_mutex_unlock(&resource);

        pthread_mutex_unlock(&rm);

        usleep(5000);
    }

    return NULL;
}

void *writer(void *arg)
{
    int id = *(int *)arg;

    for(int i = 0; i < N; i++)
    {
        printf("Updater %d waiting\n", id);

        pthread_mutex_lock(&turnstile);

        pthread_mutex_lock(&resource);

        printf("Updater %d acquired exclusive access\n", id);

        data++;

        usleep(20000);

        printf("Updater %d completed update, value = %d\n",
               id, data);

        pthread_mutex_unlock(&resource);

        pthread_mutex_unlock(&turnstile);

        usleep(10000);
    }

    return NULL;
}

int main()
{
    pthread_t readers[R], writers[W];

    int rid[R] = {1, 2, 3, 4};
    int wid[W] = {1, 2};

    pthread_mutex_init(&rm, NULL);
    pthread_mutex_init(&resource, NULL);
    pthread_mutex_init(&turnstile, NULL);

    for(int i = 0; i < R; i++)
        pthread_create(&readers[i], NULL, reader, &rid[i]);

    for(int i = 0; i < W; i++)
        pthread_create(&writers[i], NULL, writer, &wid[i]);

    for(int i = 0; i < R; i++)
        pthread_join(readers[i], NULL);

    for(int i = 0; i < W; i++)
        pthread_join(writers[i], NULL);

    printf("\nFinal value = %d\n", data);

    pthread_mutex_destroy(&rm);
    pthread_mutex_destroy(&resource);
    pthread_mutex_destroy(&turnstile);

    return 0;
}