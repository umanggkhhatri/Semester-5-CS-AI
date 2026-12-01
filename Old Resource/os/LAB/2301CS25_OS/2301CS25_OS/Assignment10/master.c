#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/wait.h>

int main() {
    int shm_id = shmget(IPC_PRIVATE, 1024, IPC_CREAT | 0666);
    int msg_id = msgget(IPC_PRIVATE, IPC_CREAT | 0666);

    if (shm_id < 0 || msg_id < 0) {
        perror("IPC creation failed");
        exit(1);
    }

    printf("Master: Shared memory and message queue created.\n");

    pid_t scheduler = fork();
    if (scheduler == 0) {
        execlp("./scheduler", "scheduler", NULL);
        perror("execlp scheduler failed");
        exit(1);
    }

    pid_t mmu = fork();
    if (mmu == 0) {
        execlp("./mmu", "mmu", NULL);
        perror("execlp mmu failed");
        exit(1);
    }

    pid_t process = fork();
    if (process == 0) {
        execlp("./process", "process", NULL);
        perror("execlp process failed");
        exit(1);
    }

    wait(NULL); wait(NULL); wait(NULL);
    shmctl(shm_id, IPC_RMID, NULL);
    msgctl(msg_id, IPC_RMID, NULL);
    printf("Master: All modules terminated and IPC removed.\n");

    return 0;
}

