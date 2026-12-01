#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

#define CAPACITY 10

typedef struct {
    int task_id;
    int input_value;
    int squared_value;
    int producer_id;
    int processor_id;
} WorkItem;

typedef struct {
    WorkItem items[CAPACITY];
    int front;
    int rear;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
} BoundedBuffer;

static int N = 0;
static unsigned int base_seed = 0;

static BoundedBuffer q1;
static BoundedBuffer q2;

static pthread_mutex_t id_mutex = PTHREAD_MUTEX_INITIALIZER;
static int next_task_id = 1;

static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;
static int producers_finished = 0;
static int processors_finished = 0;
static bool abort_flag = false;

static int prod_counts[2] = {0, 0};
static int proc_counts[2] = {0, 0};
static int consumer_consumed = 0;

static FILE *log_fp = NULL;

static void buffer_init(BoundedBuffer *q) {
    q->front = 0;
    q->rear = 0;
    q->count = 0;
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->not_empty, NULL);
    pthread_cond_init(&q->not_full, NULL);
}

static void buffer_destroy(BoundedBuffer *q) {
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->not_empty);
    pthread_cond_destroy(&q->not_full);
}

void* producer_worker(void *arg) {
    int pid = *(int*)arg;
    unsigned int seed = base_seed + (unsigned int)pid * 10007u + 1u;

    while (1) {
        int tid = 0;
        pthread_mutex_lock(&id_mutex);
        if (next_task_id <= N) {
            tid = next_task_id++;
        }
        pthread_mutex_unlock(&id_mutex);

        if (tid == 0) break;

        int val = rand_r(&seed) % 100;
        WorkItem item;
        item.task_id = tid;
        item.input_value = val;
        item.squared_value = 0;
        item.producer_id = pid;
        item.processor_id = -1;

        pthread_mutex_lock(&q1.mutex);
        while (q1.count == CAPACITY && !abort_flag) {
            pthread_cond_wait(&q1.not_full, &q1.mutex);
        }
        if (abort_flag) {
            pthread_mutex_unlock(&q1.mutex);
            break;
        }

        q1.items[q1.rear] = item;
        q1.rear = (q1.rear + 1) % CAPACITY;
        q1.count++;
        prod_counts[pid - 1]++;
        printf("Producer %d produced task %d: value=%d\n", pid, item.task_id, item.input_value);

        pthread_cond_signal(&q1.not_empty);
        pthread_mutex_unlock(&q1.mutex);
    }

    pthread_mutex_lock(&state_mutex);
    producers_finished++;
    if (producers_finished == 2) {
        pthread_mutex_lock(&q1.mutex);
        pthread_cond_broadcast(&q1.not_empty);
        pthread_mutex_unlock(&q1.mutex);
    }
    pthread_mutex_unlock(&state_mutex);

    return NULL;
}

void* processor_worker(void *arg) {
    int pid = *(int*)arg;

    while (1) {
        WorkItem item;
        pthread_mutex_lock(&q1.mutex);
        while (q1.count == 0) {
            pthread_mutex_lock(&state_mutex);
            int prod_done = producers_finished;
            bool stop = abort_flag;
            pthread_mutex_unlock(&state_mutex);

            if ((prod_done >= 2 && q1.count == 0) || stop) break;
            pthread_cond_wait(&q1.not_empty, &q1.mutex);
        }

        pthread_mutex_lock(&state_mutex);
        int prod_done = producers_finished;
        bool stop = abort_flag;
        pthread_mutex_unlock(&state_mutex);

        if (q1.count == 0 && (prod_done >= 2 || stop)) {
            pthread_mutex_unlock(&q1.mutex);
            break;
        }

        item = q1.items[q1.front];
        q1.front = (q1.front + 1) % CAPACITY;
        q1.count--;
        pthread_cond_signal(&q1.not_full);
        pthread_mutex_unlock(&q1.mutex);

        // Computation strictly outside buffer locks
        item.squared_value = item.input_value * item.input_value;
        item.processor_id = pid;

        pthread_mutex_lock(&q2.mutex);
        while (q2.count == CAPACITY && !abort_flag) {
            pthread_cond_wait(&q2.not_full, &q2.mutex);
        }
        if (abort_flag) {
            pthread_mutex_unlock(&q2.mutex);
            break;
        }

        q2.items[q2.rear] = item;
        q2.rear = (q2.rear + 1) % CAPACITY;
        q2.count++;
        proc_counts[pid - 1]++;
        printf("Processor %d processed task %d: %d^2 = %d\n", pid, item.task_id, item.input_value, item.squared_value);

        pthread_cond_signal(&q2.not_empty);
        pthread_mutex_unlock(&q2.mutex);
    }

    pthread_mutex_lock(&state_mutex);
    processors_finished++;
    if (processors_finished == 2) {
        pthread_mutex_lock(&q2.mutex);
        pthread_cond_broadcast(&q2.not_empty);
        pthread_mutex_unlock(&q2.mutex);
    }
    pthread_mutex_unlock(&state_mutex);

    return NULL;
}

void* consumer_worker(void *arg) {
    (void)arg;
    WorkItem *collected = (WorkItem*)calloc(N + 1, sizeof(WorkItem));
    bool *seen = (bool*)calloc(N + 1, sizeof(bool));
    if (!collected || !seen) {
        free(collected); free(seen);
        return NULL;
    }

    while (1) {
        WorkItem item;
        pthread_mutex_lock(&q2.mutex);
        while (q2.count == 0) {
            pthread_mutex_lock(&state_mutex);
            int proc_done = processors_finished;
            bool stop = abort_flag;
            pthread_mutex_unlock(&state_mutex);

            if ((proc_done >= 2 && q2.count == 0) || stop) break;
            pthread_cond_wait(&q2.not_empty, &q2.mutex);
        }

        pthread_mutex_lock(&state_mutex);
        int proc_done = processors_finished;
        bool stop = abort_flag;
        pthread_mutex_unlock(&state_mutex);

        if (q2.count == 0 && (proc_done >= 2 || stop)) {
            pthread_mutex_unlock(&q2.mutex);
            break;
        }

        item = q2.items[q2.front];
        q2.front = (q2.front + 1) % CAPACITY;
        q2.count--;
        pthread_cond_signal(&q2.not_full);
        pthread_mutex_unlock(&q2.mutex);

        printf("Consumer received task %d.\n", item.task_id);
        if (item.task_id >= 1 && item.task_id <= N) {
            collected[item.task_id] = item;
            seen[item.task_id] = true;
            consumer_consumed++;
        }
    }

    // Write ordered log
    for (int i = 1; i <= N; i++) {
        if (seen[i] && log_fp) {
            fprintf(log_fp, "Task %d: input=%d, square=%d, producer=%d, processor=%d\n",
                    collected[i].task_id, collected[i].input_value, collected[i].squared_value,
                    collected[i].producer_id, collected[i].processor_id);
        }
    }
    fflush(log_fp);

    free(seen);
    return (void*)collected;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <number-of-items> <random-seed>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *endptr = NULL;
    errno = 0;
    long items_arg = strtol(argv[1], &endptr, 10);
    if (errno != 0 || *endptr != '\0' || items_arg < 10 || items_arg > 500) {
        fprintf(stderr, "Error: number-of-items must be in range [10, 500]\n");
        return EXIT_FAILURE;
    }
    N = (int)items_arg;

    errno = 0;
    unsigned long seed_arg = strtoul(argv[2], &endptr, 10);
    if (errno != 0 || *endptr != '\0') {
        fprintf(stderr, "Error: seed must be a non-negative integer\n");
        return EXIT_FAILURE;
    }
    base_seed = (unsigned int)seed_arg;

    log_fp = fopen("log.txt", "w");
    if (!log_fp) {
        perror("fopen log.txt");
        return EXIT_FAILURE;
    }

    buffer_init(&q1);
    buffer_init(&q2);

    printf("Pipeline started: items=%d, capacity=%d, seed=%u\n", N, CAPACITY, base_seed);

    pthread_t prods[2], procs[2], cons;
    int prod_ids[2] = {1, 2};
    int proc_ids[2] = {1, 2};
    int threads_created = 0;

    if (pthread_create(&prods[0], NULL, producer_worker, &prod_ids[0]) == 0) threads_created++;
    if (pthread_create(&prods[1], NULL, producer_worker, &prod_ids[1]) == 0) threads_created++;
    if (pthread_create(&procs[0], NULL, processor_worker, &proc_ids[0]) == 0) threads_created++;
    if (pthread_create(&procs[1], NULL, processor_worker, &proc_ids[1]) == 0) threads_created++;
    if (pthread_create(&cons, NULL, consumer_worker, NULL) == 0) threads_created++;

    if (threads_created < 5) {
        pthread_mutex_lock(&state_mutex);
        abort_flag = true;
        pthread_mutex_unlock(&state_mutex);

        pthread_mutex_lock(&q1.mutex);
        pthread_cond_broadcast(&q1.not_empty);
        pthread_cond_broadcast(&q1.not_full);
        pthread_mutex_unlock(&q1.mutex);

        pthread_mutex_lock(&q2.mutex);
        pthread_cond_broadcast(&q2.not_empty);
        pthread_cond_broadcast(&q2.not_full);
        pthread_mutex_unlock(&q2.mutex);

        fclose(log_fp);
        buffer_destroy(&q1);
        buffer_destroy(&q2);
        return EXIT_FAILURE;
    }

    pthread_join(prods[0], NULL);
    pthread_join(prods[1], NULL);
    pthread_join(procs[0], NULL);
    pthread_join(procs[1], NULL);

    void *ret_items = NULL;
    pthread_join(cons, &ret_items);
    fclose(log_fp);

    WorkItem *collected = (WorkItem*)ret_items;
    int total_produced = prod_counts[0] + prod_counts[1];
    int total_processed = proc_counts[0] + proc_counts[1];

    long long sum_input = 0;
    long long sum_square = 0;
    int integrity_failures = 0;

    if (!collected) {
        integrity_failures++;
    } else {
        for (int i = 1; i <= N; i++) {
            if (collected[i].task_id != i) integrity_failures++;
            if (collected[i].squared_value != collected[i].input_value * collected[i].input_value) integrity_failures++;
            sum_input += collected[i].input_value;
            sum_square += collected[i].squared_value;
        }
    }

    if (total_produced != N || total_processed != N || consumer_consumed != N) integrity_failures++;
    if (q1.count != 0 || q2.count != 0) integrity_failures++;

    printf("\n=== Pipeline Summary ===\n");
    printf("Requested/Produced/Processed/Consumed: %d/%d/%d/%d\n", N, total_produced, total_processed, consumer_consumed);
    printf("Producer counts: %d %d\n", prod_counts[0], prod_counts[1]);
    printf("Processor counts: %d %d\n", proc_counts[0], proc_counts[1]);
    printf("Input-value sum: %lld\n", sum_input);
    printf("Squared-value sum: %lld\n", sum_square);
    printf("Integrity failures: %d\n", integrity_failures);
    printf("Pipeline integrity check: %s\n", (integrity_failures == 0) ? "PASSED" : "FAILED");
    printf("Results written to log.txt\n");

    free(collected);
    buffer_destroy(&q1);
    buffer_destroy(&q2);

    return (integrity_failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}