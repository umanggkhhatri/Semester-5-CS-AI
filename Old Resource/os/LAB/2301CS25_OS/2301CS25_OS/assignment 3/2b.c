#include <stdio.h>
#include <unistd.h>

int main() 
{
    printf("PREFORK ");
    fflush(stdout);  
    fork();  
    fork(); 
    sleep(1);  
    printf("Message from PID: %d | PPID: %d\n", getpid(), getppid());
}

