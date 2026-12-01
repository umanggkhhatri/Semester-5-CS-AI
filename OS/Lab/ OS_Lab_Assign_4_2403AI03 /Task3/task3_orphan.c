#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>


int main(void) {
  int fd[2];

  if (pipe(fd) == -1) {
    perror("pipe");
    exit(EXIT_FAILURE);
  }

  pid_t pid = fork();

  if (pid < 0) {
    perror("fork");
    exit(EXIT_FAILURE);
  }

  if (pid == 0) {
    close(fd[0]);
    printf("Child: PID = %d, PPID = %d\n", getpid(), getppid());
    fflush(stdout);

    char signal = 'X';
    if (write(fd[1], &signal, 1) != 1) {
      perror("write");
      exit(EXIT_FAILURE);
    }
    close(fd[1]);

    sleep(3);

    printf("Child: After parent termination\n");
    printf("Child: PID = %d, PPID = %d\n", getpid(), getppid());
    fflush(stdout);

    sleep(5);

    exit(EXIT_SUCCESS);
  }

  close(fd[1]);

  char signal;
  if (read(fd[0], &signal, 1) != 1) {
    perror("read");
    exit(EXIT_FAILURE);
  }
  close(fd[0]);

  printf("Parent: PID = %d\n", getpid());
  printf("Parent: Child PID = %d\n", pid);
  printf("Parent: Terminating now.\n");
  fflush(stdout);

  exit(EXIT_SUCCESS);
}