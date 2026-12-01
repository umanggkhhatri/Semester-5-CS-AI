#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#define T 5
#define N 3

pthread_mutex_t r[T];

int need[T][2] = {
    {0, 1},
    {1, 2},
    {2, 3},
    {3, 4},
    {4, 0}
};

void *work(void *arg)
{
    int id = *(int *)arg;

    int a = need[id][0];
    int b = need[id][1];

    if(a > b)
    {
        int temp = a;
        a = b;
        b = temp;
    }

    for(int i = 0; i < N; i++)
    {
        pthread_mutex_lock(&r[a]);

        printf("Task %d acquired R%d\n", id, a);

        pthread_mutex_lock(&r[b]);

        printf("Task %d acquired R%d\n", id, b);

        printf("Task %d performing operation %d\n", id, i + 1);

        usleep(10000);

        pthread_mutex_unlock(&r[b]);
        pthread_mutex_unlock(&r[a]);

        printf("Task %d completed operation %d\n", id, i + 1);

        usleep(5000);
    }

    return NULL;
}

int main()
{
    pthread_t th[T];
    int id[T];

    for(int i = 0; i < T; i++)
    {
        pthread_mutex_init(&r[i], NULL);
        id[i] = i;
    }

    for(int i = 0; i < T; i++)
        pthread_create(&th[i], NULL, work, &id[i]);

    for(int i = 0; i < T; i++)
        pthread_join(th[i], NULL);

    for(int i = 0; i < T; i++)
        pthread_mutex_destroy(&r[i]);

    printf("\nAll tasks completed without deadlock.\n");

    return 0;
}