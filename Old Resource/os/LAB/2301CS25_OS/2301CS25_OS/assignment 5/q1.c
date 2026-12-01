#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define BUFFER_SIZE 10
#define N 50  

/
int buffer1[BUFFER_SIZE], buffer2[BUFFER_SIZE];
int in1 = 0, out1 = 0, count1 = 0;
int in2 = 0, out2 = 0, count2 = 0;


pthread_mutex_t lock1 = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full1 = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty1 = PTHREAD_COND_INITIALIZER;

pthread_mutex_t lock2 = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full2 = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty2 = PTHREAD_COND_INITIALIZER;


int produced = 0, processed = 0, consumed = 0;

void* producer(void* arg) {
    int id = *(int*)arg;
    while (1) {
        pthread_mutex_lock(&lock1);

        if (produced >= N) {
            pthread_cond_broadcast(&not_empty1); 
            pthread_mutex_unlock(&lock1);
            break;
        }

        while (count1 == BUFFER_SIZE && produced < N)
            pthread_cond_wait(&not_full1, &lock1);

        if (produced >= N) {
            pthread_cond_broadcast(&not_empty1);
            pthread_mutex_unlock(&lock1);
            break;
        }

        int item = rand() % 100;
        buffer1[in1] = item;
        in1 = (in1 + 1) % BUFFER_SIZE;
        count1++;
        produced++;
        printf("Producer %d produced: %d (total produced: %d)\n", id, item, produced);

        pthread_cond_signal(&not_empty1);
        pthread_mutex_unlock(&lock1);
        usleep(100000);
    }
    return NULL;
}

void* processor(void* arg) {
    int id = *(int*)arg;
    while (1) {
        pthread_mutex_lock(&lock1);

        while (count1 == 0 && processed < N && produced < N)
            pthread_cond_wait(&not_empty1, &lock1);

        if (count1 == 0 && produced >= N) {
            pthread_cond_broadcast(&not_empty1); 
            pthread_mutex_unlock(&lock1);
            break;
        }

        int item = buffer1[out1];
        out1 = (out1 + 1) % BUFFER_SIZE;
        count1--;
        pthread_cond_signal(&not_full1);
        pthread_mutex_unlock(&lock1);

        int result = item * item;

        pthread_mutex_lock(&lock2);
        while (count2 == BUFFER_SIZE && processed < N)
            pthread_cond_wait(&not_full2, &lock2);

        if (processed >= N) {
            pthread_cond_broadcast(&not_empty2);
            pthread_mutex_unlock(&lock2);
            break;
        }

        buffer2[in2] = result;
        in2 = (in2 + 1) % BUFFER_SIZE;
        count2++;
        processed++;
        printf("Processor %d processed %d -> %d (total processed: %d)\n", id, item, result, processed);

        pthread_cond_signal(&not_empty2);
        pthread_mutex_unlock(&lock2);
        usleep(100000);
    }
    return NULL;
}

void* consumer(void* arg) {
    FILE* log = fopen("log.txt", "w");
    if (!log) {
        perror("log.txt open failed");
        return NULL;
    }

    while (1) {
        pthread_mutex_lock(&lock2);

        while (count2 == 0 && consumed < N && processed < N)
            pthread_cond_wait(&not_empty2, &lock2);

        if (count2 == 0 && processed >= N) {
            pthread_cond_broadcast(&not_empty2); 
            pthread_mutex_unlock(&lock2);
            break;
        }

        int item = buffer2[out2];
        out2 = (out2 + 1) % BUFFER_SIZE;
        count2--;
        consumed++;
        fprintf(log, "%d\n", item);
        printf("Consumer consumed: %d (total consumed: %d)\n", item, consumed);

        pthread_cond_signal(&not_full2);
        pthread_mutex_unlock(&lock2);
        usleep(100000);
    }
    fclose(log);
    return NULL;
}

int main() {
    pthread_t prod[2], proc[2], cons;
    int ids[2] = {1, 2};

    pthread_create(&prod[0], NULL, producer, &ids[0]);
    pthread_create(&prod[1], NULL, producer, &ids[1]);
    pthread_create(&proc[0], NULL, processor, &ids[0]);
    pthread_create(&proc[1], NULL, processor, &ids[1]);
    pthread_create(&cons, NULL, consumer, NULL);

    pthread_join(prod[0], NULL);
    pthread_join(prod[1], NULL);
    pthread_join(proc[0], NULL);
    pthread_join(proc[1], NULL);
    pthread_join(cons, NULL);

    printf(" Simulation Complete \nProduced: %d | Processed: %d | Consumed: %d\n",
           produced, processed, consumed);
    return 0;
}

