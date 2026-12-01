// fair_readers_writers.c
// Question 3 - Part A: Fair (FCFS) Readers–Writers
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

sem_t serviceQueue;  
sem_t resource;      
sem_t rmutex;        

int read_count = 0;
int manuscript_data = 0;
int num_students, num_librarians;

void *student(void *arg) {
    int id = *(int *)arg;
    free(arg);

    while (1) {
        printf("Student %d is waiting to read.\n", id);

       
        sem_wait(&serviceQueue);
        sem_wait(&rmutex);
        read_count++;
        if (read_count == 1)
            sem_wait(&resource);  
        sem_post(&rmutex);
        sem_post(&serviceQueue);

       
        printf("Student %d is reading (version: %d).\n", id, manuscript_data);
        sleep(1);
        printf("Student %d has finished reading.\n", id);

        
        sem_wait(&rmutex);
        read_count--;
        if (read_count == 0)
            sem_post(&resource);
        sem_post(&rmutex);

        sleep(1); 
    }
    return NULL;
}

void *librarian(void *arg) {
    int id = *(int *)arg;
    free(arg);

    while (1) {
        printf("Librarian %d is waiting to write.\n", id);

        sem_wait(&serviceQueue);
        sem_wait(&resource); 
        sem_post(&serviceQueue);

        printf("Librarian %d is writing.\n", id);
        manuscript_data++;
        sleep(1);
        printf("Librarian %d has finished writing (new version: %d).\n", id, manuscript_data);

        sem_post(&resource);
        sleep(1);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <#students> <#librarians>\n", argv[0]);
        return EXIT_FAILURE;
    }

    num_students = atoi(argv[1]);
    num_librarians = atoi(argv[2]);

    sem_init(&serviceQueue, 0, 1);
    sem_init(&resource, 0, 1);
    sem_init(&rmutex, 0, 1);

    pthread_t s[num_students], l[num_librarians];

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

    for (int i = 0; i < num_students; i++) pthread_join(s[i], NULL);
    for (int i = 0; i < num_librarians; i++) pthread_join(l[i], NULL);

    return 0;
}

