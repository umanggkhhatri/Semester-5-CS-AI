#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


int main(void) {
  printf("Parent: PID = %d\n", getpid());
  fflush(stdout);

  pid_t pid = fork();

  if (pid < 0) {
    perror("fork");
    exit(EXIT_FAILURE);
  }

  if (pid == 0) {
    printf("Child: PID = %d, PPID = %d\n", getpid(), getppid());
    printf("Child: Terminating now.\n");
    fflush(stdout);
    exit(42);
  }

  printf("Parent: Child PID = %d\n", pid);
  printf("Parent: Waiting before calling waitpid().\n");
  fflush(stdout);

  sleep(10);

  int status;
  pid_t result = waitpid(pid, &status, 0);

  if (result < 0) {
    perror("waitpid");
    exit(EXIT_FAILURE);
  }

  if (WIFEXITED(status)) {
    printf("Parent: Child terminated normally.\n");
    printf("Parent: Child exit status = %d\n", WEXITSTATUS(status));
  } else {
    printf("Parent: Child terminated abnormally.\n");
  }

  printf("Parent: Child termination status collected; zombie removed.\n");
  fflush(stdout);

  return EXIT_SUCCESS;
}