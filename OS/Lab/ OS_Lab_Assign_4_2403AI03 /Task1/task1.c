#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

void print_info(const char *name) {
  char buf[128];
  int len = snprintf(buf, sizeof(buf), "Process: %s PID: %d PPID: %d\n", name,
                     getpid(), getppid());
  write(STDOUT_FILENO, buf, len);
}

int main(void) {
  pid_t p1, p2;

  print_info("P0");

  p1 = fork();
  if (p1 < 0) {
    perror("fork failed for P1");
    exit(EXIT_FAILURE);
  }

  if (p1 == 0) {
    print_info("P1");

    pid_t p3, p4;

    p3 = fork();
    if (p3 < 0) {
      perror("fork failed for P3");
      exit(EXIT_FAILURE);
    }
    if (p3 == 0) {
      print_info("P3");
      sleep(2);
      printf("P3: Computation completed.\n");
      fflush(stdout);
      exit(EXIT_SUCCESS);
    }

    p4 = fork();
    if (p4 < 0) {
      perror("fork failed for P4");
      exit(EXIT_FAILURE);
    }
    if (p4 == 0) {
      print_info("P4");
      sleep(3);
      printf("P4: Computation completed.\n");
      fflush(stdout);
      exit(EXIT_SUCCESS);
    }

    sleep(1);
    printf("P1: Computation completed.\n");
    fflush(stdout);

    if (waitpid(p3, NULL, 0) < 0) {
      perror("waitpid failed for P3 (in P1)");
    }
    if (waitpid(p4, NULL, 0) < 0) {
      perror("waitpid failed for P4 (in P1)");
    }

    printf("P1: All children have terminated.\n");
    fflush(stdout);
    exit(EXIT_SUCCESS);
  }

  p2 = fork();
  if (p2 < 0) {
    perror("fork failed for P2");
    exit(EXIT_FAILURE);
  }

  if (p2 == 0) {
    print_info("P2");

    pid_t p5;

    p5 = fork();
    if (p5 < 0) {
      perror("fork failed for P5");
      exit(EXIT_FAILURE);
    }
    if (p5 == 0) {
      print_info("P5");
      sleep(2);
      printf("P5: Computation completed.\n");
      fflush(stdout);
      exit(EXIT_SUCCESS);
    }

    sleep(1);
    printf("P2: Computation completed.\n");
    fflush(stdout);

    if (waitpid(p5, NULL, 0) < 0) {
      perror("waitpid failed for P5 (in P2)");
    }

    printf("P2: All children have terminated.\n");
    fflush(stdout);
    exit(EXIT_SUCCESS);
  }

  sleep(1);
  printf("P0: Computation completed.\n");
  fflush(stdout);

  if (waitpid(p1, NULL, 0) < 0) {
    perror("waitpid failed for P1 (in P0)");
  }
  if (waitpid(p2, NULL, 0) < 0) {
    perror("waitpid failed for P2 (in P0)");
  }

  printf("P0: All processes have terminated.\n");
  fflush(stdout);

  return EXIT_SUCCESS;
}