#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

typedef struct {
    int id;
    int art_num;
    char topic[100];
    char text[200];
} Msg;

typedef struct { 
    int type; 
} CtrlMsg;

typedef struct {
    int art_num;
    char topic[100];
} TItem;

typedef struct {
    TItem items[3];
    int head, tail, count;
} TQueue;

typedef struct {
    Msg items[3];
    int head, tail, count;
} AQueue;

int j_id, a_fd, c_fd;
TQueue tq = {0};
AQueue aq = {0};

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t tq_nf = PTHREAD_COND_INITIALIZER;
pthread_cond_t tq_ne = PTHREAD_COND_INITIALIZER;
pthread_cond_t aq_nf = PTHREAD_COND_INITIALIZER;
pthread_cond_t aq_ne = PTHREAD_COND_INITIALIZER;

int stop = 0;

ssize_t read_all(int fd, void *b, size_t n) {
    size_t t = 0;
    while (t < n) {
        ssize_t r = read(fd, (char*)b + t, n - t);
        if (r <= 0) return r;
        t += r;
    }
    return t;
}

ssize_t write_all(int fd, const void *b, size_t n) {
    size_t t = 0;
    while (t < n) {
        ssize_t w = write(fd, (const char*)b + t, n - t);
        if (w <= 0) return w;
        t += w;
    }
    return t;
}

void* researcher(void* arg) {
    int num = 1;
    while (1) {
        pthread_mutex_lock(&m);
        while (tq.count == 3 && !stop) {
            pthread_cond_wait(&tq_nf, &m);
        }
        
        if (stop) {
            pthread_mutex_unlock(&m);
            break;
        }

        TItem item;
        item.art_num = num;
        sprintf(item.topic, "Topic %d from Journalist %d", num, j_id);
        
        tq.items[tq.tail] = item;
        tq.tail = (tq.tail + 1) % 3;
        tq.count++;
        num++;
        
        pthread_cond_signal(&tq_ne);
        pthread_mutex_unlock(&m);
    }
    return NULL;
}

void* writer(void* arg) {
    while (1) {
        pthread_mutex_lock(&m);
        while ((tq.count == 0 || aq.count == 3) && !stop) {
            if (tq.count == 0) {
                pthread_cond_wait(&tq_ne, &m);
            } else if (aq.count == 3) {
                pthread_cond_wait(&aq_nf, &m);
            }
        }
        
        if (stop) {
            pthread_mutex_unlock(&m);
            break;
        }

        TItem ti = tq.items[tq.head];
        tq.head = (tq.head + 1) % 3;
        tq.count--;
        
        pthread_cond_signal(&tq_nf);

        Msg am;
        am.id = j_id;
        am.art_num = ti.art_num;
        strcpy(am.topic, ti.topic);
        sprintf(am.text, "This is the content for %s", ti.topic);
        
        aq.items[aq.tail] = am;
        aq.tail = (aq.tail + 1) % 3;
        aq.count++;

        pthread_cond_signal(&aq_ne);
        pthread_mutex_unlock(&m);
    }
    return NULL;
}

void* submitter(void* arg) {
    while (1) {
        pthread_mutex_lock(&m);
        while (aq.count == 0 && !stop) {
            pthread_cond_wait(&aq_ne, &m);
        }
        
        if (stop) {
            pthread_mutex_unlock(&m);
            break;
        }

        Msg msg = aq.items[aq.head];
        aq.head = (aq.head + 1) % 3;
        aq.count--;
        
        pthread_cond_signal(&aq_nf);
        pthread_mutex_unlock(&m);

        write_all(a_fd, &msg, sizeof(Msg));
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 4) return 1;

    j_id = atoi(argv[1]);
    a_fd = atoi(argv[2]);
    c_fd = atoi(argv[3]);

    pthread_t rt, wt, st;
    
    pthread_create(&rt, NULL, researcher, NULL);
    pthread_create(&wt, NULL, writer, NULL);
    pthread_create(&st, NULL, submitter, NULL);

    CtrlMsg cm;
    while (read_all(c_fd, &cm, sizeof(cm)) > 0) {
        if (cm.type == 1) {
            pthread_mutex_lock(&m);
            stop = 1;
            pthread_cond_broadcast(&tq_nf);
            pthread_cond_broadcast(&tq_ne);
            pthread_cond_broadcast(&aq_nf);
            pthread_cond_broadcast(&aq_ne);
            pthread_mutex_unlock(&m);
            break;
        }
    }

    pthread_join(rt, NULL);
    pthread_join(wt, NULL);
    pthread_join(st, NULL);

    close(a_fd);
    close(c_fd);

    return 0;
}
