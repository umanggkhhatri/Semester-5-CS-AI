#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

typedef enum {
    NOT_ARRIVED,
    THINKING,
    HUNGRY,
    EATING,
    LEFT
} PhilosopherState;

typedef struct {
    int id;
    PhilosopherState state;
    double arrival_time;
    double departure_time;
    struct timespec request_ts;
    unsigned long long ticket;
    int fork1;
    int fork2;
    bool grant_flag;
    unsigned int seed;
    pthread_cond_t grant_cv;

    int requests;
    int meals;
    int cancellations;
    int threshold_crossings;
    double total_wait_time;
    double max_wait_time;
} Philosopher;

static int N = 0;
static int F = 0;
static double D = 0.0;
static double T_thresh = 0.0;

static struct timespec banquet_start_ts;
static bool *forks_free = NULL;
static Philosopher *phils = NULL;

static pthread_mutex_t monitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t waiter_cv;
static unsigned long long next_ticket = 1;
static bool banquet_closed = false;
static int active_meals = 0;
static int fairness_violations = 0;

static double get_elapsed_sec(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec - banquet_start_ts.tv_sec) + (now.tv_nsec - banquet_start_ts.tv_nsec) / 1e9;
}

static double ts_diff_sec(struct timespec t1, struct timespec t0) {
    return (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
}

static void sleep_ms(int ms) {
    struct timespec req;
    req.tv_sec = ms / 1000;
    req.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&req, NULL);
}

void* philosopher_thread(void *arg) {
    Philosopher *p = (Philosopher*)arg;

    // Simulate arrival
    double now = get_elapsed_sec();
    if (p->arrival_time > now) {
        sleep_ms((int)((p->arrival_time - now) * 1000));
    }

    pthread_mutex_lock(&monitor_mutex);
    p->state = THINKING;
    pthread_mutex_unlock(&monitor_mutex);

    while (1) {
        // Thinking outside monitor
        int think_ms = 100 + (rand_r(&p->seed) % 301);
        sleep_ms(think_ms);

        pthread_mutex_lock(&monitor_mutex);
        now = get_elapsed_sec();
        if (now >= p->departure_time || banquet_closed) {
            p->state = LEFT;
            pthread_cond_signal(&waiter_cv);
            pthread_mutex_unlock(&monitor_mutex);
            break;
        }

        // Become HUNGRY
        p->state = HUNGRY;
        p->requests++;
        clock_gettime(CLOCK_MONOTONIC, &p->request_ts);
        p->ticket = next_ticket++;
        p->grant_flag = false;
        p->fork1 = -1;
        p->fork2 = -1;

        pthread_cond_signal(&waiter_cv);

        while (!p->grant_flag && !banquet_closed && get_elapsed_sec() < p->departure_time) {
            struct timespec wait_until = banquet_start_ts;
            double target = p->departure_time < D ? p->departure_time : D;
            long long sec = (long long)target;
            long long nsec = (long long)((target - sec) * 1e9);
            wait_until.tv_sec += sec;
            wait_until.tv_nsec += nsec;
            if (wait_until.tv_nsec >= 1000000000L) {
                wait_until.tv_sec += 1;
                wait_until.tv_nsec -= 1000000000L;
            }
            pthread_cond_timedwait(&p->grant_cv, &monitor_mutex, &wait_until);
        }

        if (!p->grant_flag) {
            p->cancellations++;
            p->state = LEFT;
            pthread_cond_signal(&waiter_cv);
            pthread_mutex_unlock(&monitor_mutex);
            break;
        }

        // Grant received
        struct timespec granted_ts;
        clock_gettime(CLOCK_MONOTONIC, &granted_ts);
        double wait = ts_diff_sec(granted_ts, p->request_ts);
        p->total_wait_time += wait;
        if (wait > p->max_wait_time) p->max_wait_time = wait;
        if (wait >= T_thresh) p->threshold_crossings++;

        int f1 = p->fork1;
        int f2 = p->fork2;
        pthread_mutex_unlock(&monitor_mutex);

        // Eat outside monitor
        int eat_ms = 100 + (rand_r(&p->seed) % 201);
        sleep_ms(eat_ms);

        pthread_mutex_lock(&monitor_mutex);
        forks_free[f1] = true;
        forks_free[f2] = true;
        active_meals--;
        p->meals++;

        now = get_elapsed_sec();
        if (now >= p->departure_time || banquet_closed) {
            p->state = LEFT;
            pthread_cond_signal(&waiter_cv);
            pthread_mutex_unlock(&monitor_mutex);
            break;
        } else {
            p->state = THINKING;
            pthread_cond_signal(&waiter_cv);
            pthread_mutex_unlock(&monitor_mutex);
        }
    }

    return NULL;
}

void* waiter_thread(void *arg) {
    (void)arg;

    pthread_mutex_lock(&monitor_mutex);
    while (1) {
        double now = get_elapsed_sec();
        if (now >= D && !banquet_closed) {
            banquet_closed = true;
            for (int i = 0; i < N; i++) {
                pthread_cond_signal(&phils[i].grant_cv);
            }
        }

        if (banquet_closed && active_meals == 0) {
            break;
        }

        // Check for eligible hungry requests
        int free_count = 0;
        int free_indices[2] = {-1, -1};
        for (int i = 0; i < F; i++) {
            if (forks_free[i]) {
                if (free_count < 2) free_indices[free_count] = i;
                free_count++;
            }
        }

        if (!banquet_closed && free_count >= 2) {
            int best_urgent = -1;
            int best_normal = -1;

            for (int i = 0; i < N; i++) {
                if (phils[i].state == HUNGRY && !phils[i].grant_flag) {
                    struct timespec cur;
                    clock_gettime(CLOCK_MONOTONIC, &cur);
                    double w = ts_diff_sec(cur, phils[i].request_ts);

                    if (w >= T_thresh) {
                        if (best_urgent == -1) {
                            best_urgent = i;
                        } else {
                            double d = ts_diff_sec(phils[i].request_ts, phils[best_urgent].request_ts);
                            if (d < -1e-6 || (abs((int)(d*1e6)) == 0 && phils[i].ticket < phils[best_urgent].ticket)) {
                                best_urgent = i;
                            }
                        }
                    } else {
                        if (best_normal == -1) {
                            best_normal = i;
                        } else {
                            if (phils[i].meals < phils[best_normal].meals) {
                                best_normal = i;
                            } else if (phils[i].meals == phils[best_normal].meals) {
                                double d = ts_diff_sec(phils[i].request_ts, phils[best_normal].request_ts);
                                if (d < -1e-6 || (abs((int)(d*1e6)) == 0 && phils[i].ticket < phils[best_normal].ticket)) {
                                    best_normal = i;
                                }
                            }
                        }
                    }
                }
            }

            int selected = -1;
            if (best_urgent != -1) {
                selected = best_urgent;
            } else if (best_normal != -1) {
                selected = best_normal;
            }

            if (selected != -1) {
                if (best_urgent != -1 && selected != best_urgent) {
                    fairness_violations++;
                }

                forks_free[free_indices[0]] = false;
                forks_free[free_indices[1]] = false;
                phils[selected].fork1 = free_indices[0];
                phils[selected].fork2 = free_indices[1];
                phils[selected].grant_flag = true;
                phils[selected].state = EATING;
                active_meals++;

                printf("Waiter grants forks %d and %d to Philosopher %d.\n",
                       free_indices[0], free_indices[1], phils[selected].id);

                pthread_cond_signal(&phils[selected].grant_cv);
                continue;
            }
        }

        struct timespec to;
        clock_gettime(CLOCK_MONOTONIC, &to);
        to.tv_nsec += 50000000L; // 50ms periodic wake-up for deadlines
        if (to.tv_nsec >= 1000000000L) {
            to.tv_sec += 1;
            to.tv_nsec -= 1000000000L;
        }
        pthread_cond_timedwait(&waiter_cv, &monitor_mutex, &to);
    }
    pthread_mutex_unlock(&monitor_mutex);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 6) {
        fprintf(stderr, "Usage: %s <philosophers> <forks> <duration> <fairness-threshold> <seed>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *endptr;
    errno = 0;
    long argN = strtol(argv[1], &endptr, 10);
    if (errno || *endptr || argN < 3 || argN > 20) return EXIT_FAILURE;
    N = (int)argN;

    long argF = strtol(argv[2], &endptr, 10);
    if (errno || *endptr || argF < 2 || argF >= N) return EXIT_FAILURE;
    F = (int)argF;

    double argD = strtod(argv[3], &endptr);
    if (errno || *endptr || argD < 5.0 || argD > 30.0) return EXIT_FAILURE;
    D = argD;

    double argT = strtod(argv[4], &endptr);
    if (errno || *endptr || argT < 0.1 || argT > 5.0) return EXIT_FAILURE;
    T_thresh = argT;

    unsigned long seed = strtoul(argv[5], &endptr, 10);
    if (errno || *endptr) return EXIT_FAILURE;

    pthread_condattr_t cattr;
    pthread_condattr_init(&cattr);
#ifndef __APPLE__
    pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);
#endif
    pthread_cond_init(&waiter_cv, &cattr);

    forks_free = (bool*)malloc((size_t)F * sizeof(bool));
    for (int i = 0; i < F; i++) forks_free[i] = true;

    phils = (Philosopher*)calloc((size_t)N, sizeof(Philosopher));
    unsigned int gen_seed = (unsigned int)seed;

    for (int i = 0; i < N; i++) {
        phils[i].id = i;
        phils[i].state = NOT_ARRIVED;
        phils[i].seed = gen_seed + (unsigned int)i * 37u + 1u;
        pthread_cond_init(&phils[i].grant_cv, &cattr);

        double max_A = (3.0 < D - 1.0) ? 3.0 : D - 1.0;
        phils[i].arrival_time = (i == 0) ? 0.0 : ((rand_r(&gen_seed) % ((int)(max_A * 10) + 1)) / 10.0);
        double min_L = phils[i].arrival_time + 2.0;
        if (min_L > D) min_L = D;
        phils[i].departure_time = min_L + (rand_r(&gen_seed) % ((int)((D - min_L) * 10) + 1)) / 10.0;
        if (phils[i].departure_time > D) phils[i].departure_time = D;
    }

    pthread_condattr_destroy(&cattr);

    printf("Royal Banquet opened: N=%d, F=%d, D=%.1f, T=%.3f\n", N, F, D, T_thresh);
    clock_gettime(CLOCK_MONOTONIC, &banquet_start_ts);

    pthread_t waiter_tid;
    pthread_create(&waiter_tid, NULL, waiter_thread, NULL);

    pthread_t *phil_tids = (pthread_t*)malloc((size_t)N * sizeof(pthread_t));
    for (int i = 0; i < N; i++) {
        pthread_create(&phil_tids[i], NULL, philosopher_thread, &phils[i]);
    }

    for (int i = 0; i < N; i++) {
        pthread_join(phil_tids[i], NULL);
    }
    pthread_join(waiter_tid, NULL);

    printf("===== Royal Banquet Report =====\n");
    int total_meals = 0;
    for (int i = 0; i < N; i++) {
        double avg_wait = phils[i].meals > 0 ? (phils[i].total_wait_time / phils[i].meals) : 0.0;
        printf("Philosopher %d: requests=%d, meals=%d, cancelled=%d, crossings=%d, avg_wait=%.3fs, max_wait=%.3fs\n",
               i, phils[i].requests, phils[i].meals, phils[i].cancellations,
               phils[i].threshold_crossings, avg_wait, phils[i].max_wait_time);
        total_meals += phils[i].meals;
    }

    int reserved_forks = 0;
    for (int i = 0; i < F; i++) {
        if (!forks_free[i]) reserved_forks++;
    }

    int integrity_failures = 0;
    if (reserved_forks != 0) integrity_failures++;
    if (fairness_violations != 0) integrity_failures++;
    for (int i = 0; i < N; i++) {
        if (phils[i].state != LEFT) integrity_failures++;
        if (phils[i].requests != phils[i].meals + phils[i].cancellations) integrity_failures++;
    }

    printf("Total meals                : %d\n", total_meals);
    printf("Fairness-policy violations : %d\n", fairness_violations);
    printf("Forks still reserved       : %d\n", reserved_forks);
    printf("Banquet integrity check    : %s\n", (integrity_failures == 0) ? "PASSED" : "FAILED");

    for (int i = 0; i < N; i++) {
        pthread_cond_destroy(&phils[i].grant_cv);
    }
    pthread_cond_destroy(&waiter_cv);
    pthread_mutex_destroy(&monitor_mutex);
    free(phils);
    free(forks_free);
    free(phil_tids);

    return (integrity_failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}