#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

typedef struct {
    long fib_arr[40];
    int size;
    long sum;
    int evens;
    int odds;
    int gen_done;
    int ana_done;
} ShmData;

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <n>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n < 1 || n > 40) {
        fprintf(stderr, "Error: n must be between 1 and 40.\n");
        return 1;
    }

    fflush(stdout);

    pid_t p_pid = getpid();
    printf("Parent PID: %d\n", p_pid);

    char name[64];
    snprintf(name, sizeof(name), "/fib_%d", p_pid);

    int fd = shm_open(name, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open");
        return 1;
    }

    ftruncate(fd, sizeof(ShmData));

    ShmData *shm = mmap(NULL, sizeof(ShmData), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    shm->size = 0;
    shm->sum = 0;
    shm->evens = 0;
    shm->odds = 0;
    shm->gen_done = 0;
    shm->ana_done = 0;

    printf("Shared-memory object created.\n");
    fflush(stdout);

    pid_t pid1 = fork();
    if (pid1 == 0) {
        printf("Generator child PID: %d\n", getpid());
        
        shm->size = n;
        if (n >= 1) shm->fib_arr[0] = 0;
        if (n >= 2) shm->fib_arr[1] = 1;
        
        for (int i = 2; i < n; i++) {
            shm->fib_arr[i] = shm->fib_arr[i-1] + shm->fib_arr[i-2];
        }

        shm->gen_done = 1;
        return 0;
    }

    waitpid(pid1, NULL, 0);

    if (!shm->gen_done) {
        fprintf(stderr, "Generator failed.\n");
        return 1;
    }
    
    printf("Generator completed successfully.\n");
    fflush(stdout);

    pid_t pid2 = fork();
    if (pid2 == 0) {
        printf("Analyser child PID: %d\n", getpid());

        long sum = 0;
        int evens = 0, odds = 0;
        
        for (int i = 0; i < shm->size; i++) {
            long v = shm->fib_arr[i];
            sum += v;
            if (v % 2 == 0) evens++;
            else odds++;
        }
        
        shm->sum = sum;
        shm->evens = evens;
        shm->odds = odds;
        
        shm->ana_done = 1;
        return 0;
    }

    waitpid(pid2, NULL, 0);

    if (!shm->ana_done) {
        fprintf(stderr, "Analyser failed.\n");
        return 1;
    }

    printf("Analyser completed successfully.\n");

    printf("Final result printed by parent:\n");
    printf("Fibonacci sequence:");
    for (int i = 0; i < shm->size; i++) {
        printf(" %ld", shm->fib_arr[i]);
    }
    printf("\n");
    
    printf("Sequence sum: %ld\n", shm->sum);
    printf("Even-valued terms: %d\n", shm->evens);
    printf("Odd-valued terms: %d\n", shm->odds);

    munmap(shm, sizeof(ShmData));
    close(fd);
    shm_unlink(name);
    
    printf("Shared-memory object removed.\n");
    return 0;
}
