#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef enum { NEW, READY, RUNNING, BLOCKED, FINISHED } State;

typedef struct Process {
    int pid;
    int cpuTime;
    int eventId;
    State state;
    struct Process* next;
} Process;

Process* readyQueue = NULL;
Process* blockedQueue = NULL;
Process* running = NULL;

Process* createProcess(int pid) {
    Process* newProcess = (Process*)malloc(sizeof(Process));
    newProcess->pid = pid;
    newProcess->cpuTime = 0;
    newProcess->eventId = -1;
    newProcess->state = NEW;
    newProcess->next = NULL;
    return newProcess;
}

void newProcess(int pid) {
    Process* proc = createProcess(pid);
    if (readyQueue == NULL)
        readyQueue = proc;
    else {
        Process* temp = readyQueue;
        while (temp->next != NULL) temp = temp->next;
        temp->next = proc;
    }
    proc->state = READY;
    printf("New: Process %d created and added to READY queue\n", pid);
}

void cpuEvent() {
    if (running == NULL) {
        if (readyQueue == NULL) return;
        running = readyQueue;
        readyQueue = readyQueue->next;
        running->next = NULL;
        running->state = RUNNING;
        printf("Dispatch: Process %d is now RUNNING\n", running->pid);
    }
    if (running != NULL) {
        running->cpuTime++;
        printf("CPU: Process %d ran for 1 cycle (total: %d)\n", running->pid, running->cpuTime);
    }
}

void blockEvent(int eventId) {
    if (running != NULL) {
        running->eventId = eventId;
        running->state = BLOCKED;
        if (blockedQueue == NULL)
            blockedQueue = running;
        else {
            Process* temp = blockedQueue;
            while (temp->next != NULL) temp = temp->next;
            temp->next = running;
        }
        running = NULL;
        printf("Block: Process is BLOCKED on event %d\n", eventId);
    }
}

void unblockEvent(int eventId) {
    Process* prev = NULL;
    Process* temp = blockedQueue;
    
    while (temp != NULL && temp->eventId != eventId) {
        prev = temp;
        temp = temp->next;
    }
    
    if (temp != NULL) {
        if (prev == NULL)
            blockedQueue = temp->next;
        else
            prev->next = temp->next;
        
        temp->state = READY;
        temp->next = NULL;
        if (readyQueue == NULL)
            readyQueue = temp;
        else {
            Process* tempReady = readyQueue;
            while (tempReady->next != NULL) tempReady = tempReady->next;
            tempReady->next = temp;
        }
        printf("Unblock: Process %d moved to READY queue\n", temp->pid);
    }
}

void doneEvent() {
    if (running != NULL) {
        printf("Done: Process %d has finished execution\n", running->pid);
        free(running);
        running = NULL;
    }

Terminal 1

gedit 1.c
gcc 1.c
./a.out
PID: 6316

Terminal 2

cat /proc/6316/status
}

void printState() {
    printf("Running: ");
    if (running != NULL)
        printf("Process %d\n", running->pid);
    else
        printf("None\n");
    
    printf("READY Queue: ");
    Process* temp = readyQueue;
    while (temp != NULL) {
        printf("%d ", temp->pid);
        temp = temp->next;
    }
    printf("\nBLOCKED Queue: ");
    temp = blockedQueue;
    while (temp != NULL) {
        printf("%d ", temp->pid);
        temp = temp->next;
    }
    printf("\n");
}

int main() {
    int pidCounter = 1;

    newProcess(pidCounter++);
    newProcess(pidCounter++);
    newProcess(pidCounter++);

    cpuEvent();
    cpuEvent();

    blockEvent(101);

    newProcess(pidCounter++);

    cpuEvent();
    doneEvent();

    unblockEvent(101);
    cpuEvent();
    doneEvent();

    cpuEvent();
    doneEvent();

    cpuEvent();
    doneEvent();

    printf("All processes finished.\n");
    return 0;
}

