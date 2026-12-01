#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <n>\n", argv[0]);
        return 1;
    }

    char *endptr;
    long n = strtol(argv[1], &endptr, 10);

    if (n < 1 || n > 40 || *endptr != '\0') {
        fprintf(stderr, "Error: Invalid argument. Must be an integer between 1 and 40.\n");
        return 1;
    }

    fflush(stdout);
    fflush(stderr);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        printf("Child process:\n");
        printf("Child PID: %d\n", getpid());
        printf("Parent PID: %d\n", getppid());

        long long fib[40];
        if (n >= 1) fib[0] = 0;
        if (n >= 2) fib[1] = 1;
        
        for (int i = 2; i < n; i++) {
            fib[i] = fib[i-1] + fib[i-2];
        }

        printf("Fibonacci sequence:");
        int evens = 0;
        for (int i = 0; i < n; i++) {
            printf(" %lld", fib[i]);
            if (fib[i] % 2 == 0) {
                evens++;
            }
        }
        printf("\n");
        printf("Even-valued terms: %d\n", evens);

        exit(evens);
    } else {
        printf("Parent process:\n");
        printf("Parent PID: %d\n", getpid());
        printf("Child PID: %d\n", pid);

        int status;
        waitpid(pid, &status, 0);

        printf("Parent process:\n");
        if (WIFEXITED(status)) {
            printf("Child %d terminated normally.\n", pid);
            printf("Even-term count returned by child: %d\n", WEXITSTATUS(status));
        } else {
            printf("Child %d terminated abnormally.\n", pid);
        }

        printf("Parent terminating.\n");
    }

    return 0;
}
