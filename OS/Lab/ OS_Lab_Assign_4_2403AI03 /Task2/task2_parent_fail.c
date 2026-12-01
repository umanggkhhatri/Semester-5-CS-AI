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
    printf("Child: PID = %d\n", getpid());
    printf("Child: PPID = %d\n", getppid());
    fflush(stdout);

    execl("./task5_exec", "task5_exec", (char *)NULL);

    perror("execl");
    exit(EXIT_FAILURE);
  }

  int status;
  pid_t result = waitpid(pid, &status, 0);

  if (result < 0) {
    perror("waitpid");
    exit(EXIT_FAILURE);
  }

  if (WIFEXITED(status)) {
    printf("Parent: Child %d terminated normally.\n", result);
    printf("Parent: Child exit status = %d\n", WEXITSTATUS(status));
  } else if (WIFSIGNALED(status)) {
    printf("Parent: Child %d terminated abnormally (killed by signal %d).\n",
           result, WTERMSIG(status));
  } else {
    printf("Parent: Child %d terminated with unknown status.\n", result);
  }
  fflush(stdout);

  printf("Parent: Child execution completed.\n");
  fflush(stdout);

  return EXIT_SUCCESS;
}