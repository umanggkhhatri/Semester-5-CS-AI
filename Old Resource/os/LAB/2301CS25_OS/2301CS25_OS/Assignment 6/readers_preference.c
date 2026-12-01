#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

sem_t mutex;     
sem_t wrt;       
int read_count = 0;
int manuscript_data = 0;

int num_students, num_librarians, num_accesses;

void *student(void *arg) {
    int id = *(int *)arg;
    free(arg);
    for (int i = 0; i < num_accesses; ++i) {
        printf("Student %d is waiting to read.\n", id);
        sem_wait(&mutex);
        read_count++;
        if (read_count == 1)      
            sem_wait(&wrt);
        sem_post(&mutex);
        printf("Student %d is now reading (version: %d).\n", id, manuscript_data);
        sleep(1); 
        printf("Student %d has finished reading.\n", id);

        sem_wait(&mutex);
        read_count--;
        if (read_count == 0)      
            sem_post(&wrt);
        sem_post(&mutex);
        sleep(1); 
    }
    return NULL;
}

void *librarian(void *arg) {
    int id = *(int *)arg;
    free(arg);

    for (int i = 0; i < num_accesses; ++i) {
        printf("Librarian %d is waiting to write.\n", id);

        sem_wait(&wrt);
        printf("Librarian %d is now writing.\n", id);
        manuscript_data++; 
        sleep(1); 
        printf("Librarian %d has finished writing (new version: %d).\n", id, manuscript_data);
        sem_post(&wrt);

        sleep(1); 
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <#students> <#librarians> <#accesses_each>\n", argv[0]);
        return EXIT_FAILURE;
    }

    num_students = atoi(argv[1]);
    num_librarians = atoi(argv[2]);
    num_accesses = atoi(argv[3]);

    sem_init(&mutex, 0, 1);
    sem_init(&wrt, 0, 1);

    pthread_t *stud_threads = malloc(sizeof(pthread_t) * num_students);
    pthread_t *lib_threads = malloc(sizeof(pthread_t) * num_librarians);

   
    for (int i = 0; i < num_students; ++i) {
        int *id = malloc(sizeof(int)); *id = i + 1;
        if (pthread_create(&stud_threads[i], NULL, student, id) != 0) {
            perror("pthread_create student");
            return EXIT_FAILURE;
        }
    }

    
    for (int i = 0; i < num_librarians; ++i) {
        int *id = malloc(sizeof(int)); *id = i + 1;
        if (pthread_create(&lib_threads[i], NULL, librarian, id) != 0) {
            perror("pthread_create librarian");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < num_students; ++i) pthread_join(stud_threads[i], NULL);
    for (int i = 0; i < num_librarians; ++i) pthread_join(lib_threads[i], NULL);

    printf("All threads have completed their tasks.\n");

    sem_destroy(&mutex);
    sem_destroy(&wrt);

    free(stud_threads);
    free(lib_threads);

    return 0;
}

