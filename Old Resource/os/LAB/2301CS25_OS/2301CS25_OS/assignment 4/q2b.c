#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>

#define MAX_SEQUENCE 10

typedef struct 
{
    long fib_sequence[MAX_SEQUENCE];
    int sequence_size;
} shared_data;

void fibonacci(shared_data *data) 
{
    data->fib_sequence[0] = 0;
    if (data->sequence_size > 1)
        data->fib_sequence[1] = 1;

    for (int i = 2; i < data->sequence_size; i++) 
    {
        data->fib_sequence[i] =
            data->fib_sequence[i - 1] + data->fib_sequence[i - 2];
    }
}

int main(int argc, char *argv[]) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "Usage: %s <num_terms>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n < 0 || n > MAX_SEQUENCE) 
    {
        fprintf(stderr, "Please enter a value between 0 and %d.\n", MAX_SEQUENCE);
        return 1;
    }

    int fd = shm_open("/shm_fib", O_CREAT | O_RDWR, 0666);
    ftruncate(fd, sizeof(shared_data));
    shared_data *data = mmap(NULL, sizeof(shared_data),
                             PROT_READ | PROT_WRITE,
                             MAP_SHARED, fd, 0);

    data->sequence_size = n;

    pid_t pid = fork();
    if (pid == 0)
    { 
        fibonacci(data);
        munmap(data, sizeof(shared_data));
        close(fd);
        exit(0);
    } 
    else 
    { 
        wait(NULL);
        for (int i = 0; i < data->sequence_size; i++)
            printf("%ld ", data->fib_sequence[i]);
        printf("\n");

        munmap(data, sizeof(shared_data));
        close(fd);
        shm_unlink("/shm_fib");
    }

    return 0;
}

