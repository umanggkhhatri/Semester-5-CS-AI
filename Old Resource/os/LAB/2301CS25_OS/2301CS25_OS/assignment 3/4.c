#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <string.h>
#include <errno.h>
 
#define MAX_PROCS 3
 
typedef struct 
{
    pid_t pid;
    char name[16];
} Process;
 
Process readyQueue[MAX_PROCS];
int front = 0, rear = 0, count = 0;
 
void enqueue(Process p) 
{
    if (count == MAX_PROCS) return;
    readyQueue[rear] = p;
    rear = (rear + 1) % MAX_PROCS;
    count++;
}
 
Process dequeue() 
{
    Process p = {0};
    if (count == 0) return p;
    p = readyQueue[front];
    front = (front + 1) % MAX_PROCS;
    count--;
    return p;
}
 
int isQueueEmpty() 
{
    return count == 0;
}
 
void childP1() 
{
    for (int i = 0; i <= 16; i += 2) 
    {
        printf("[P1 - Even] %d\n", i);
        fflush(stdout);
        sleep(1);
    }
}
 
void childP2() 
{
    for (int i = 1; i <= 16; i += 2) 
    {
        printf("[P2 - Odd] %d\n", i);
        fflush(stdout);
        sleep(1);
    }
}
 
void childP3() 
{
    for (char c = 'A'; c <= 'J'; c++) 
    {
        printf("[P3 - Char] %c\n", c);
        fflush(stdout);
        sleep(1);
    }
}
 
void childProcess(int which) 
{
    kill(getpid(), SIGSTOP);
    if (which == 1) childP1();
    else if (which == 2) childP2();
    else if (which == 3) childP3();
    exit(0);
}
 
int main() 
{
    Process procs[MAX_PROCS];
    int i;
 
    for (i = 0; i < MAX_PROCS; i++) 
    {
        pid_t pid = fork();
        if (pid < 0) exit(1);
        else if (pid == 0) childProcess(i + 1);
        else 
        {
            procs[i].pid = pid;
            snprintf(procs[i].name, sizeof(procs[i].name), "P%d", i + 1);
        }
    }
 
    for (i = 0; i < MAX_PROCS; i++) enqueue(procs[i]);

    int finishedCount = 0;
 
    while (finishedCount < MAX_PROCS) 
    {
        if (isQueueEmpty()) 
        {
            usleep(100000);
            continue;
        }
 
        Process current = dequeue();
 
        int status;
        pid_t w = waitpid(current.pid, &status, WNOHANG);
        if (w > 0) {
            printf("[%s] Finished\n", current.name);
            fflush(stdout);
            finishedCount++;
            continue;
        }
 
        kill(current.pid, SIGCONT);
        printf("--- Press Enter to BLOCK the process (or let it finish)---\n");
        fflush(stdout);
 
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
 
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
 
        int enterPressed = 0;
        int childDone = 0;
 
        while (!enterPressed && !childDone) 
        {
            fd_set fds_copy = readfds;
            struct timeval t_copy = timeout;
            int sel = select(STDIN_FILENO + 1, &fds_copy, NULL, NULL, &t_copy);
            if (sel == -1) exit(1);
            else if (sel == 0) 
            {
                w = waitpid(current.pid, &status, WNOHANG);
                if (w > 0) 
                {
                    childDone = 1;
                    printf("[%s] Finished\n", current.name);
                    fflush(stdout);
                    finishedCount++;
                    break;
                }
            } 
            else 
            {
                char buf[10];
                ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
                if (n == -1) exit(1);
                for (ssize_t j = 0; j < n; j++) 
                {
                    if (buf[j] == '\n')
                     {
                        enterPressed = 1;
                        break;
                    }
                }
            }
        }
 
        if (enterPressed && !childDone) 
        {
            kill(current.pid, SIGSTOP);
            printf("Scheduler: %s blocked re-enqueued\n", current.name);
            fflush(stdout);
            enqueue(current);
        }
    }
 
    printf("All processes finished.\n");
    return 0;
}
