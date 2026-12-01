#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define N 6            
#define FORKS 4        
#define T 2            
#define DURATION 60    


pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;


int forks_available = FORKS;

int eatingCount[N] = {0};
double waitTime[N] = {0};
double maxWait[N] = {0};

time_t requestTime[N] = {0};

int active[N] = {0};   

void* philosopher(void* arg) {
    int id = *(int*)arg;
    srand(time(NULL) + id);

    time_t start = time(NULL);

    while (time(NULL) - start < DURATION) {
        if (!active[id]) { 
            sleep(1);
            continue;
        }

        printf("Philosopher %d is thinking...\n", id);
        sleep(rand()%2 + 1);

        // Request forks
        time_t req = time(NULL);
        pthread_mutex_lock(&lock);
        requestTime[id] = req;

        while (1) {
            if (!active[id]) { 
                pthread_mutex_unlock(&lock);
                return NULL;
            }

            if (forks_available >= 2) {
                // Fairness check
                time_t now = time(NULL);
                int priority = (difftime(now, requestTime[id]) >= T);

                if (!priority) {
                    int someone_priority = 0;
                    for (int i = 0; i < N; i++) {
                        if (i != id && active[i] && requestTime[i] > 0 &&
                            difftime(now, requestTime[i]) >= T) {
                            someone_priority = 1;
                            break;
                        }
                    }
                    if (someone_priority) {
                        pthread_cond_wait(&cond, &lock);
                        continue;
                    }
                }

                forks_available -= 2;
                break;
            }
            pthread_cond_wait(&cond, &lock);
        }
        pthread_mutex_unlock(&lock);

        double wait = difftime(time(NULL), req);
        waitTime[id] += wait;
        if (wait > maxWait[id]) maxWait[id] = wait;

        
        printf("Philosopher %d is eating (waited %.2fs)\n", id, wait);
        eatingCount[id]++;
        sleep(rand()%2 + 1);

        pthread_mutex_lock(&lock);
        forks_available += 2;
        requestTime[id] = 0;
        pthread_cond_broadcast(&cond);
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

int main() {
    pthread_t ph[N];
    int ids[N];

    for (int i = 0; i < 5; i++) {
        ids[i] = i;
        active[i] = 1;
        pthread_create(&ph[i], NULL, philosopher, &ids[i]);
    }

    sleep(5);
    printf("Philosopher 5 arrives late to the banquet!\n");
    ids[5] = 5;
    active[5] = 1;
    pthread_create(&ph[5], NULL, philosopher, &ids[5]);

    sleep(10);
    printf("Philosopher 3 leaves the banquet early!\n");
    pthread_mutex_lock(&lock);
    active[3] = 0;
    pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&lock);

    for (int i = 0; i < N; i++)
        pthread_join(ph[i], NULL);

    
    printf("\n Royal Banquet Report \n");
    for (int i = 0; i < N; i++) {
        if (!eatingCount[i] && !waitTime[i]) continue;
        double avg = eatingCount[i] ? waitTime[i] / eatingCount[i] : 0;
        printf("Philosopher %d: Ate %d times | Avg Wait: %.2fs | Max Wait: %.2fs\n",
               i, eatingCount[i], avg, maxWait[i]);
    }

    return 0;
}

