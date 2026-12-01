// gcc -Wall -Wextra -pthread dining.c -o dining

#include <fcntl.h>
#include <semaphore.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define NUM_PHIL 5
#define MAX_MEALS 2

typedef enum {
  THINKING,
  HOLDING_LEFT,
  WAITING_RIGHT,
  EATING,
  DONE
} phil_state_t;

#ifdef __APPLE__
typedef struct {
  sem_t *ptr;
  char name[48];
} proc_sem_t;

static inline void sem_init_wrap(proc_sem_t *s, const char *tag, int id,
                                 unsigned int val) {
  snprintf(s->name, sizeof(s->name), "/dp_sem_%d_%s_%d", getpid(), tag, id);
  sem_unlink(s->name);
  s->ptr = sem_open(s->name, O_CREAT | O_EXCL, 0644, val);
}
static inline int sem_wait_wrap(proc_sem_t *s) { return sem_wait(s->ptr); }
static inline int sem_trywait_wrap(proc_sem_t *s) {
  return sem_trywait(s->ptr);
}
static inline int sem_post_wrap(proc_sem_t *s) { return sem_post(s->ptr); }
static inline void sem_destroy_wrap(proc_sem_t *s) {
  sem_close(s->ptr);
  sem_unlink(s->name);
}
#else
#endif

typedef struct {
  proc_sem_t fork[NUM_PHIL];
  proc_sem_t state_lock;
  proc_sem_t print_lock;

  phil_state_t state[NUM_PHIL];
  int fork_owner[NUM_PHIL];
  int meal_count[NUM_PHIL];
  int preempt[NUM_PHIL];
  int finished;
  int barrier;
} shared_mem_t;

static shared_mem_t *shared = NULL;

static void print_diag(const char *fmt, ...) {
  sem_wait_wrap(&shared->print_lock);
  va_list args;
  va_start(args, fmt);
  vprintf(fmt, args);
  va_end(args);
  fflush(stdout);
  sem_post_wrap(&shared->print_lock);
}

static void philosopher(int id) {
  int left = id;
  int right = (id + 1) % NUM_PHIL;

  srand((unsigned int)(time(NULL) ^ (getpid() << 8)));

  while (1) {
    sem_wait_wrap(&shared->state_lock);
    if (shared->meal_count[id] >= MAX_MEALS) {
      shared->state[id] = DONE;
      shared->finished++;
      sem_post_wrap(&shared->state_lock);
      break;
    }
    shared->state[id] = THINKING;
    sem_post_wrap(&shared->state_lock);

    print_diag("Philosopher %d starts thinking\n", id);
    usleep(40000 + (rand() % 60000));

    sem_wait_wrap(&shared->fork[left]);

    sem_wait_wrap(&shared->state_lock);
    shared->fork_owner[left] = id;
    shared->state[id] = HOLDING_LEFT;
    shared->barrier++;
    sem_post_wrap(&shared->state_lock);

    print_diag("Philosopher %d acquires Fork %d (left)\n", id, left);

    if (shared->meal_count[id] == 0) {
      while (1) {
        sem_wait_wrap(&shared->state_lock);
        int count = shared->barrier;
        sem_post_wrap(&shared->state_lock);
        if (count >= NUM_PHIL)
          break;
        usleep(10000);
      }
    }
    usleep(30000);

    sem_wait_wrap(&shared->state_lock);
    shared->state[id] = WAITING_RIGHT;
    sem_post_wrap(&shared->state_lock);

    print_diag("Philosopher %d waits for Fork %d (right)\n", id, right);

    int got_both = 0;
    while (!got_both) {
      if (sem_trywait_wrap(&shared->fork[right]) == 0) {
        sem_wait_wrap(&shared->state_lock);
        shared->fork_owner[right] = id;
        shared->state[id] = EATING;
        sem_post_wrap(&shared->state_lock);

        got_both = 1;
        break;
      }

      sem_wait_wrap(&shared->state_lock);
      int need_preempt = shared->preempt[id];
      if (need_preempt) {
        shared->preempt[id] = 0;
        shared->fork_owner[left] = -1;
        shared->state[id] = THINKING;
        sem_post_wrap(&shared->state_lock);

        sem_post_wrap(&shared->fork[left]);
        print_diag("Philosopher %d releases Fork %d and retries\n", id, left);
        usleep(100000);
        break;
      }
      sem_post_wrap(&shared->state_lock);

      usleep(15000);
    }

    if (!got_both)
      continue;

    print_diag("Philosopher %d starts eating\n", id);
    usleep(120000 + (rand() % 80000));
    print_diag("Philosopher %d finishes eating\n", id);

    sem_wait_wrap(&shared->state_lock);
    shared->fork_owner[right] = -1;
    shared->fork_owner[left] = -1;
    shared->meal_count[id]++;
    if (shared->meal_count[id] >= MAX_MEALS) {
      shared->state[id] = DONE;
      shared->finished++;
    } else {
      shared->state[id] = THINKING;
    }
    sem_post_wrap(&shared->state_lock);

    sem_post_wrap(&shared->fork[right]);
    sem_post_wrap(&shared->fork[left]);

    usleep(30000);
  }

  exit(0);
}

static void monitor(void) {
  int chosen_victim = -1;

  while (1) {
    usleep(50000);

    sem_wait_wrap(&shared->state_lock);

    if (shared->finished >= NUM_PHIL) {
      sem_post_wrap(&shared->state_lock);
      break;
    }

    int wait_count = 0;
    int victim_candidate = -1;

    for (int i = 0; i < NUM_PHIL; i++) {
      int left = i;
      int right = (i + 1) % NUM_PHIL;
      if (shared->state[i] == WAITING_RIGHT && shared->fork_owner[left] == i &&
          shared->fork_owner[right] == right) {
        wait_count++;
        if (victim_candidate == -1)
          victim_candidate = i;
      }
    }

    if (wait_count == NUM_PHIL && chosen_victim == -1) {
      int victim = 2;
      if (shared->state[victim] != WAITING_RIGHT) {
        victim = victim_candidate;
      }

      shared->preempt[victim] = 1;
      chosen_victim = victim;
      sem_post_wrap(&shared->state_lock);

      print_diag("Parent detects a deadlock\n");
      print_diag("Parent selects Philosopher %d for recovery\n", victim);
    } else {
      if (chosen_victim != -1 && shared->preempt[chosen_victim] == 0) {
        chosen_victim = -1;
      }
      sem_post_wrap(&shared->state_lock);
    }
  }
}

int main(void) {
  printf("=================================================================\n");
  printf(" Dining Philosophers with Deadlock Detection (Lab Assignment 07)\n");
  printf(
      "=================================================================\n\n");

  shared =
      (shared_mem_t *)mmap(NULL, sizeof(shared_mem_t), PROT_READ | PROT_WRITE,
                           MAP_SHARED | MAP_ANON, -1, 0);

  if (shared == MAP_FAILED) {
    perror("mmap");
    return 1;
  }

  sem_init_wrap(&shared->state_lock, "state", 0, 1);
  sem_init_wrap(&shared->print_lock, "print", 0, 1);

  for (int i = 0; i < NUM_PHIL; i++) {
    sem_init_wrap(&shared->fork[i], "fork", i, 1);
    shared->state[i] = THINKING;
    shared->fork_owner[i] = -1;
    shared->meal_count[i] = 0;
    shared->preempt[i] = 0;
  }
  shared->finished = 0;
  shared->barrier = 0;

  pid_t pids[NUM_PHIL];
  for (int i = 0; i < NUM_PHIL; i++) {
    pids[i] = fork();
    if (pids[i] == 0) {
      philosopher(i);
    }
  }

  monitor();

  for (int i = 0; i < NUM_PHIL; i++) {
    waitpid(pids[i], NULL, 0);
  }

  printf("\nAll philosophers have eaten %d times. Cleaning up.\n", MAX_MEALS);

  sem_destroy_wrap(&shared->state_lock);
  sem_destroy_wrap(&shared->print_lock);
  for (int i = 0; i < NUM_PHIL; i++) {
    sem_destroy_wrap(&shared->fork[i]);
  }
  munmap(shared, sizeof(shared_mem_t));

  return 0;
}
