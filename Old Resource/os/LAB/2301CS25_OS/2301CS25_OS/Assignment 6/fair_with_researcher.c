#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

sem_t serviceQueue;      
sem_t resource;          
sem_t rmutex;            
sem_t qmutex;            
sem_t researcher_sem;    
sem_t rwait_mutex;       

int read_count = 0;
int manuscript_data = 0;
int queue_len = 0;            
int researchers_waiting = 0;  

int num_students, num_librarians, num_researchers;

void arrive_and_count_in() {
    sem_wait(&qmutex);
    queue_len++;
    sem_post(&qmutex);
}

void leave_and_count_out() {
    sem_wait(&qmutex);
    queue_len--;
    if (queue_len == 0) {
       
        sem_wait(&rwait_mutex);
        if (researchers_waiting > 0)
            sem_post(&researcher_sem);
        sem_post(&rwait_mutex);
    }
    sem_post(&qmutex);
}

void *student(void *arg) {
    int id = *(int *)arg;
    free(arg);
    while (1) {
        printf("Student %d is waiting to read.\n", id);
        arrive_and_count_in();

        sem_wait(&serviceQueue);
        sem_wait(&rmutex);
        read_count++;
        if (read_count == 1)
            sem_wait(&resource);
        sem_post(&rmutex);
        sem_post(&serviceQueue);

        printf("Student %d is now reading (version: %d).\n", id, manuscript_data);
        sleep(1);
        printf("Student %d has finished reading.\n", id);

        sem_wait(&rmutex);
        read_count--;
        if (read_count == 0)
            sem_post(&resource);
        sem_post(&rmutex);

        leave_and_count_out();
        sleep(1);
    }
    return NULL;
}

void *librarian(void *arg) {
    int id = *(int *)arg;
    free(arg);
    while (1) {
        printf("Librarian %d is waiting to write.\n", id);
        arrive_and_count_in();

        sem_wait(&serviceQueue);
        sem_wait(&resource);
        sem_post(&serviceQueue);

        printf("Librarian %d is now writing.\n", id);
        manuscript_data++;
        sleep(1);
        printf("Librarian %d has finished writing (new version: %d).\n", id, manuscript_data);

        sem_post(&resource);
        leave_and_count_out();
        sleep(1);
    }
    return NULL;
}

void *researcher(void *arg) {
    int id = *(int *)arg;
    free(arg);
    while (1) {
        sem_wait(&qmutex);
        if (queue_len > 0) {
            sem_post(&qmutex);
            sem_wait(&rwait_mutex);
            researchers_waiting++;
            sem_post(&rwait_mutex);

            printf("Researcher %d is waiting to write.\n", id);
            sem_wait(&researcher_sem);

            sem_wait(&rwait_mutex);
            researchers_waiting--;
            sem_post(&rwait_mutex);
        } else {
            sem_post(&qmutex);
        }

        sem_wait(&resource);
        printf("Researcher %d is now writing.\n", id);
        manuscript_data++;
        sleep(2);
        printf("Researcher %d has finished writing (new version: %d).\n", id, manuscript_data);
        sem_post(&resource);

        sleep(1);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <#students> <#librarians> <#researchers>\n", argv[0]);
        return EXIT_FAILURE;
    }

    num_students = atoi(argv[1]);
    num_librarians = atoi(argv[2]);
    num_researchers = atoi(argv[3]);

    sem_init(&serviceQueue, 0, 1);
    sem_init(&resource, 0, 1);
    sem_init(&rmutex, 0, 1);
    sem_init(&qmutex, 0, 1);
    sem_init(&researcher_sem, 0, 0);
    sem_init(&rwait_mutex, 0, 1);

    pthread_t s[num_students], l[num_librarians], r[num_researchers];

    for (int i = 0; i < num_students; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&s[i], NULL, student, id);
    }
    for (int i = 0; i < num_librarians; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&l[i], NULL, librarian, id);
    }
    for (int i = 0; i < num_researchers; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&r[i], NULL, researcher, id);
    }

    for (int i = 0; i < num_students; i++) pthread_join(s[i], NULL);
    for (int i = 0; i < num_librarians; i++) pthread_join(l[i], NULL);
    for (int i = 0; i < num_researchers; i++) pthread_join(r[i], NULL);
    return 0;
}

