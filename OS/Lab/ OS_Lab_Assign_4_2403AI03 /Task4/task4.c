#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


#define NUM_WORKERS 3

int main(void) {
  pid_t child_pids[NUM_WORKERS];
  const char *worker_paths[NUM_WORKERS] = {"./worker1", "./worker2",
                                           "./worker3"};
  const char *worker_names[NUM_WORKERS] = {"worker1", "worker2", "worker3"};

  printf("Parent: PID = %d\n\n", getpid());
  fflush(stdout);

  for (int i = 0; i < NUM_WORKERS; i++) {
    pid_t pid = fork();

    if (pid < 0) {
      perror("fork");
      exit(EXIT_FAILURE);
    }

    if (pid == 0) {

      printf("Child %d before exec: PID = %d, PPID = %d\n", i + 1, getpid(),
             getppid());
      fflush(stdout);

      execl(worker_paths[i], worker_names[i], (char *)NULL);

      perror("execl");
      exit(EXIT_FAILURE);
    }

    child_pids[i] = pid;
  }

  printf("\n");
  fflush(stdout);

  int completed = 0;
  pid_t completion_order[NUM_WORKERS];
  int exit_statuses[NUM_WORKERS];
  int normal_exit[NUM_WORKERS];

  while (completed < NUM_WORKERS) {
    int status;
    pid_t result = waitpid(-1, &status, WNOHANG);

    if (result < 0) {
      perror("waitpid");
      exit(EXIT_FAILURE);
    } else if (result == 0) {
      sleep(1);
    } else {
      completion_order[completed] = result;

      if (WIFEXITED(status)) {
        normal_exit[completed] = 1;
        exit_statuses[completed] = WEXITSTATUS(status);
      } else {
        normal_exit[completed] = 0;
        exit_statuses[completed] = -1;
      }

      const char *name = "unknown";
      for (int i = 0; i < NUM_WORKERS; i++) {
        if (child_pids[i] == result) {
          name = worker_names[i];
          break;
        }
      }

      printf("Parent: %s terminated.\n", name);
      printf("Parent: PID = %d\n", result);
      printf("Parent: %s termination.\n",
             normal_exit[completed] ? "Normal" : "Abnormal");
      if (normal_exit[completed]) {
        printf("Parent: Exit status = %d\n", exit_statuses[completed]);
      }
      printf("\n");
      fflush(stdout);

      completed++;
    }
  }

  printf("Parent: Final Completion Order\n");

  for (int i = 0; i < NUM_WORKERS; i++) {
    const char *name = "unknown";
    for (int j = 0; j < NUM_WORKERS; j++) {
      if (child_pids[j] == completion_order[i]) {
        name = worker_names[j];
        break;
      }
    }
    printf("%d. %s (PID = %d)\n", i + 1, name, completion_order[i]);
  }

  printf("\nParent: All children have terminated.\n");
  fflush(stdout);

  return EXIT_SUCCESS;
}