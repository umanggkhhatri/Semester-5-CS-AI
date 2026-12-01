#include <stdio.h>
#include <pthread.h>

#define N 100000
#define T 4

int cnt = 0;
pthread_mutex_t m;

void *work(void *arg)
{
    for(int i = 0; i < N; i++)
        cnt++;

    return NULL;
}

void *work_mutex(void *arg)
{
    for(int i = 0; i < N; i++)
    {
        pthread_mutex_lock(&m);
        cnt++;
        pthread_mutex_unlock(&m);
    }

    return NULL;
}

void run_unsync()
{
    pthread_t th[T];

    cnt = 0;

    for(int i = 0; i < T; i++)
        pthread_create(&th[i], NULL, work, NULL);

    for(int i = 0; i < T; i++)
        pthread_join(th[i], NULL);

    printf("Final Count = %d\n", cnt);
}

void run_sync()
{
    pthread_t th[T];

    cnt = 0;
    pthread_mutex_init(&m, NULL);

    for(int i = 0; i < T; i++)
        pthread_create(&th[i], NULL, work_mutex, NULL);

    for(int i = 0; i < T; i++)
        pthread_join(th[i], NULL);

    printf("Final Count = %d\n", cnt);

    pthread_mutex_destroy(&m);
}

int main()
{
    printf("Expected Count = %d\n\n", T * N);

    printf("Unsynchronized runs:\n");

    for(int i = 1; i <= 5; i++)
    {
        printf("Run %d: ", i);
        run_unsync();
    }

    printf("\nSynchronized runs:\n");

    for(int i = 1; i <= 5; i++)
    {
        printf("Run %d: ", i);
        run_sync();
    }

    return 0;
}