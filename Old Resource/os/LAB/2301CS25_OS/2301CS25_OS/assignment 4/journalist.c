#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_writer = PTHREAD_COND_INITIALIZER;
pthread_cond_t cond_submitter = PTHREAD_COND_INITIALIZER;

char topic[100];
char article[200];
int topic_ready = 0, article_ready = 0;
volatile sig_atomic_t running = 1;   
int journalist_id, pipe_fd;

void* researcher(void* arg) {
    int count = 1;
    while (running) {
        pthread_mutex_lock(&lock);
        if (!running) { pthread_mutex_unlock(&lock); break; }

        snprintf(topic, sizeof(topic), "Story %d from Journalist %d", count++, journalist_id);
        printf("Journalist %d, Researcher: Found topic \"%s\"\n", journalist_id, topic);

        topic_ready = 1;
        pthread_cond_signal(&cond_writer);
        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}

void* writer(void* arg) {
    while (running) {
        pthread_mutex_lock(&lock);
        while (!topic_ready && running)
            pthread_cond_wait(&cond_writer, &lock);

        if (!running) { pthread_mutex_unlock(&lock); break; }

        snprintf(article, sizeof(article), "Article on %s", topic);
        printf("Journalist %d, Writer: Writing article on \"%s\"\n", journalist_id, topic);

        topic_ready = 0;
        article_ready = 1;
        pthread_cond_signal(&cond_submitter);
        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}

void* submitter(void* arg) {
    while (running) {
        pthread_mutex_lock(&lock);
        while (!article_ready && running)
            pthread_cond_wait(&cond_submitter, &lock);

        if (!running) { pthread_mutex_unlock(&lock); break; }

        write(pipe_fd, article, strlen(article));
        printf("Journalist %d, Submitter: Submitting article.\n", journalist_id);

        article_ready = 0;
        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}

void sigterm_handler(int sig) {
    running = 0;
    // Wake up all waiting threads so they can exit
    pthread_cond_broadcast(&cond_writer);
    pthread_cond_broadcast(&cond_submitter);
    printf("Journalist %d: Received termination signal. Exiting.\n", journalist_id);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <id> <pipe_fd>\n", argv[0]);
        return 1;
    }

    journalist_id = atoi(argv[1]);
    pipe_fd = atoi(argv[2]);

    signal(SIGTERM, sigterm_handler);

    pthread_t t1, t2, t3;
    pthread_create(&t1, NULL, researcher, NULL);
    pthread_create(&t2, NULL, writer, NULL);
    pthread_create(&t3, NULL, submitter, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    return 0;
}

