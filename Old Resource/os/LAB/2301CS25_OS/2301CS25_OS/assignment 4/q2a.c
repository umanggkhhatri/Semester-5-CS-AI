#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

void fibonacci(int n) {
    long a = 0, b = 1;
    for (int i = 0; i < n; i++) 
    {
        printf("%ld ", a);
        long next = a + b;
        a = b;
        b = next;
    }
    printf("\n");
}

int main(int argc, char *argv[]) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "Usage: %s <num_terms>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n < 0) 
    {
        fprintf(stderr, "Please enter a non-negative integer.\n");
        return 1;
    }

    pid_t pid = fork();
    if (pid == 0) fibonacci(n);
   else wait(NULL);
    
    return 0 ;
}

