// gcc -Wall -Wextra banker.c -o banker -pthread*

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define N 5
#define M 3

int Available[M] = {3, 3, 2};
int Max[N][M] = {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}};
int Allocation[N][M] = {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}};
int Need[N][M];
pthread_mutex_t lock;

bool is_safe(int safe_sequence[]) {
  int work[M];
  bool finish[N] = {false};

  for (int i = 0; i < M; i++)
    work[i] = Available[i];

  int count = 0;
  while (count < N) {
    bool found = false;
    for (int i = 0; i < N; i++) {
      if (!finish[i]) {
        bool can_allocate = true;
        for (int j = 0; j < M; j++) {
          if (Need[i][j] > work[j]) {
            can_allocate = false;
            break;
          }
        }
        if (can_allocate) {
          for (int j = 0; j < M; j++)
            work[j] += Allocation[i][j];
          safe_sequence[count++] = i;
          finish[i] = true;
          found = true;
        }
      }
    }
    if (!found)
      return false;
  }
  return true;
}

void *process_thread(void *arg) {
  int id = *((int *)arg);
  int request[M];
  int safe_sequence[N];

  for (int j = 0; j < M; j++) {
    request[j] = rand() % (Need[id][j] + 1);
  }

  pthread_mutex_lock(&lock);
  printf("Process P%d requests: ", id);
  for (int j = 0; j < M; j++)
    printf("%d ", request[j]);
  printf("\n");

  bool within_need = true, available = true;
  for (int j = 0; j < M; j++) {
    if (request[j] > Need[id][j])
      within_need = false;
    if (request[j] > Available[j])
      available = false;
  }

  if (!within_need) {
    printf("Request exceeds the declared maximum need. Rejected.\n");
  } else if (!available) {
    printf("Requested resources are not currently available. Request "
           "postponed.\n");
  } else {
    printf("Request is within the declared maximum need\n");
    printf("Resources are temporarily allocated\n");

    for (int j = 0; j < M; j++) {
      Available[j] -= request[j];
      Allocation[id][j] += request[j];
      Need[id][j] -= request[j];
    }

    if (is_safe(safe_sequence)) {
      printf("System remains SAFE: ");
      for (int k = 0; k < N; k++) {
        printf("P%d%s", safe_sequence[k], (k == N - 1) ? "" : " -> ");
      }
      printf("\nRequest granted to P%d\n", id);

      for (int j = 0; j < M; j++) {
        Available[j] += Allocation[id][j];
        Allocation[id][j] = 0;
      }
    } else {
      for (int j = 0; j < M; j++) {
        Available[j] += request[j];
        Allocation[id][j] -= request[j];
        Need[id][j] += request[j];
      }
      printf("System is UNSAFE. Request postponed.\n");
    }
  }
  pthread_mutex_unlock(&lock);
  free(arg);
  return NULL;
}

int main() {
  pthread_t threads[N];
  pthread_mutex_init(&lock, NULL);

  printf("Initial State:\n");
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < M; j++) {
      Need[i][j] = Max[i][j] - Allocation[i][j];
    }
  }

  for (int i = 0; i < N; i++) {
    int *id = malloc(sizeof(int));
    *id = i;
    pthread_create(&threads[i], NULL, process_thread, id);
    usleep(100000);
  }

  for (int i = 0; i < N; i++) {
    pthread_join(threads[i], NULL);
  }

  printf("\nFinal Available Resources: ");
  for (int j = 0; j < M; j++)
    printf("%d ", Available[j]);
  printf("\n");
  pthread_mutex_destroy(&lock);
  return 0;
}
