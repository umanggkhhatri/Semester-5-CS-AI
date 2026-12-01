#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>

#ifdef __APPLE__
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int count;
    int trip_count;
} pthread_barrier_t;

static int pthread_barrier_init(pthread_barrier_t *barrier, const void *attr, unsigned int count) {
    if (count == 0) return EINVAL;
    if (pthread_mutex_init(&barrier->mutex, 0) < 0) return -1;
    if (pthread_cond_init(&barrier->cond, 0) < 0) return -1;
    barrier->trip_count = count;
    barrier->count = 0;
    return 0;
}

static int pthread_barrier_destroy(pthread_barrier_t *barrier) {
    pthread_cond_destroy(&barrier->cond);
    pthread_mutex_destroy(&barrier->mutex);
    return 0;
}

static int pthread_barrier_wait(pthread_barrier_t *barrier) {
    pthread_mutex_lock(&barrier->mutex);
    ++(barrier->count);
    if (barrier->count >= barrier->trip_count) {
        barrier->count = 0;
        pthread_cond_broadcast(&barrier->cond);
        pthread_mutex_unlock(&barrier->mutex);
        return 1;
    } else {
        pthread_cond_wait(&barrier->cond, &barrier->mutex);
        pthread_mutex_unlock(&barrier->mutex);
        return 0;
    }
}
#endif

typedef struct {
    int thread_id;
    int T;
    int M;
    int K;
    int N;
    const long long *A;
    const long long *B;
    long long *BT;
    long long *C_parallel;
    pthread_barrier_t *barrier;
    pthread_mutex_t *sched_mutex;
    int *next_row;
    pthread_mutex_t *gate_mutex;
    pthread_cond_t *gate_cv;
    const bool *start_flag;
    const bool *abort_flag;
    int rows_computed;
} WorkerArgs;

void* worker_thread(void *arg) {
    WorkerArgs *w = (WorkerArgs*)arg;

    // Safe Start Gate wait
    pthread_mutex_lock(w->gate_mutex);
    while (!(*w->start_flag) && !(*w->abort_flag)) {
        pthread_cond_wait(w->gate_cv, w->gate_mutex);
    }
    if (*w->abort_flag) {
        pthread_mutex_unlock(w->gate_mutex);
        return NULL;
    }
    pthread_mutex_unlock(w->gate_mutex);

    // Phase 1: Parallel Transposition of B (K x N) -> BT (N x K)
    for (int j = w->thread_id; j < w->N; j += w->T) {
        for (int p = 0; p < w->K; p++) {
            w->BT[(size_t)j * w->K + p] = w->B[(size_t)p * w->N + j];
        }
    }

    // Phase 2: Barrier synchronization
    pthread_barrier_wait(w->barrier);

    // Phase 3: Dynamic Row Scheduling
    while (1) {
        int r = -1;
        pthread_mutex_lock(w->sched_mutex);
        if (*w->next_row < w->M) {
            r = (*w->next_row)++;
        }
        pthread_mutex_unlock(w->sched_mutex);

        if (r == -1) break;

        // Computation strictly outside scheduler lock
        for (int j = 0; j < w->N; j++) {
            long long sum = 0;
            const long long *a_row = &w->A[(size_t)r * w->K];
            const long long *bt_col = &w->BT[(size_t)j * w->K];
            for (int p = 0; p < w->K; p++) {
                sum += a_row[p] * bt_col[p];
            }
            w->C_parallel[(size_t)r * w->N + j] = sum;
        }
        w->rows_computed++;
    }

    return NULL;
}

static double elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_nsec - start.tv_nsec) / 1000000.0;
}

static void print_matrix(const char *name, const long long *mat, int rows, int cols) {
    printf("Matrix %s (%dx%d):\n", name, rows, cols);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%4lld ", mat[(size_t)i * cols + j]);
        }
        printf("\n");
    }
}

int main(int argc, char *argv[]) {
    if (argc != 6) {
        fprintf(stderr, "Usage: %s <M> <K> <N> <threads> <seed>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *endptr;
    errno = 0;
    long M = strtol(argv[1], &endptr, 10);
    if (errno || *endptr || M < 1 || M > 500) return EXIT_FAILURE;

    long K = strtol(argv[2], &endptr, 10);
    if (errno || *endptr || K < 1 || K > 500) return EXIT_FAILURE;

    long N = strtol(argv[3], &endptr, 10);
    if (errno || *endptr || N < 1 || N > 500) return EXIT_FAILURE;

    long max_T = M < 32 ? M : 32;
    long T = strtol(argv[4], &endptr, 10);
    if (errno || *endptr || T < 1 || T > max_T) return EXIT_FAILURE;

    unsigned long seed = strtoul(argv[5], &endptr, 10);
    if (errno || *endptr) return EXIT_FAILURE;

    size_t sz_A = (size_t)M * K;
    size_t sz_B = (size_t)K * N;
    size_t sz_BT = (size_t)N * K;
    size_t sz_C = (size_t)M * N;

    long long *A = (long long*)malloc(sz_A * sizeof(long long));
    long long *B = (long long*)malloc(sz_B * sizeof(long long));
    long long *BT = (long long*)malloc(sz_BT * sizeof(long long));
    long long *C_par = (long long*)malloc(sz_C * sizeof(long long));
    long long *C_seq = (long long*)malloc(sz_C * sizeof(long long));

    if (!A || !B || !BT || !C_par || !C_seq) {
        free(A); free(B); free(BT); free(C_par); free(C_seq);
        return EXIT_FAILURE;
    }

    // Deterministic pseudo-random generation
    unsigned int rseed = (unsigned int)seed;
    for (size_t i = 0; i < sz_A; i++) A[i] = rand_r(&rseed) % 10;
    for (size_t i = 0; i < sz_B; i++) B[i] = rand_r(&rseed) % 10;

    // Sequential Multiplication Reference
    struct timespec seq_start, seq_end;
    clock_gettime(CLOCK_MONOTONIC, &seq_start);
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            long long sum = 0;
            for (int p = 0; p < K; p++) {
                sum += A[(size_t)i * K + p] * B[(size_t)p * N + j];
            }
            C_seq[(size_t)i * N + j] = sum;
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &seq_end);
    double seq_time = elapsed_ms(seq_start, seq_end);

    // Thread pool initialization
    pthread_barrier_t barrier;
    pthread_barrier_init(&barrier, NULL, (unsigned int)T);
    pthread_mutex_t sched_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_t gate_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t gate_cv = PTHREAD_COND_INITIALIZER;

    bool start_flag = false;
    bool abort_flag = false;
    int next_row = 0;

    pthread_t *threads = (pthread_t*)malloc((size_t)T * sizeof(pthread_t));
    WorkerArgs *args = (WorkerArgs*)calloc((size_t)T, sizeof(WorkerArgs));

    int created = 0;
    for (int t = 0; t < T; t++) {
        args[t].thread_id = t;
        args[t].T = (int)T;
        args[t].M = (int)M;
        args[t].K = (int)K;
        args[t].N = (int)N;
        args[t].A = A;
        args[t].B = B;
        args[t].BT = BT;
        args[t].C_parallel = C_par;
        args[t].barrier = &barrier;
        args[t].sched_mutex = &sched_mutex;
        args[t].next_row = &next_row;
        args[t].gate_mutex = &gate_mutex;
        args[t].gate_cv = &gate_cv;
        args[t].start_flag = &start_flag;
        args[t].abort_flag = &abort_flag;
        args[t].rows_computed = 0;

        if (pthread_create(&threads[t], NULL, worker_thread, &args[t]) != 0) {
            break;
        }
        created++;
    }

    if (created < T) {
        pthread_mutex_lock(&gate_mutex);
        abort_flag = true;
        pthread_cond_broadcast(&gate_cv);
        pthread_mutex_unlock(&gate_mutex);

        for (int i = 0; i < created; i++) pthread_join(threads[i], NULL);
        pthread_barrier_destroy(&barrier);
        free(threads); free(args);
        free(A); free(B); free(BT); free(C_par); free(C_seq);
        return EXIT_FAILURE;
    }

    // Start Gate release & timing
    struct timespec par_start, par_end;
    clock_gettime(CLOCK_MONOTONIC, &par_start);

    pthread_mutex_lock(&gate_mutex);
    start_flag = true;
    pthread_cond_broadcast(&gate_cv);
    pthread_mutex_unlock(&gate_mutex);

    for (int t = 0; t < T; t++) {
        pthread_join(threads[t], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &par_end);
    double par_time = elapsed_ms(par_start, par_end);

    printf("A: %ld x %ld\nB: %ld x %ld\nC: %ld x %ld\nWorkers: %ld\n", M, K, K, N, M, N, T);

    if (M <= 10 && K <= 10 && N <= 10) {
        print_matrix("A", A, (int)M, (int)K);
        print_matrix("B", B, (int)K, (int)N);
        print_matrix("BT", BT, (int)N, (int)K);
        print_matrix("C_parallel", C_par, (int)M, (int)N);
    }

    int total_rows_counted = 0;
    for (int t = 0; t < T; t++) {
        printf("Thread %d computed %d rows.\n", t, args[t].rows_computed);
        total_rows_counted += args[t].rows_computed;
    }

    printf("Sequential time: %.3f ms\n", seq_time);
    printf("Parallel time  : %.3f ms\n", par_time);
    printf("Speedup        : %.3f\n", par_time > 0.0 ? (seq_time / par_time) : 0.0);

    long long checksum = 0;
    int mismatches = 0;
    for (size_t i = 0; i < sz_C; i++) {
        checksum += C_par[i];
        if (C_par[i] != C_seq[i]) {
            mismatches++;
            printf("Mismatch at index %zu: Par=%lld, Seq=%lld\n", i, C_par[i], C_seq[i]);
        }
    }

    printf("Result checksum: %lld\n", checksum);
    printf("Mismatched elements: %d\n", mismatches);
    bool passed = (mismatches == 0) && (total_rows_counted == M);
    printf("Result verification: %s\n", passed ? "PASSED" : "FAILED");

    pthread_barrier_destroy(&barrier);
    free(threads);
    free(args);
    free(A); free(B); free(BT); free(C_par); free(C_seq);

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}