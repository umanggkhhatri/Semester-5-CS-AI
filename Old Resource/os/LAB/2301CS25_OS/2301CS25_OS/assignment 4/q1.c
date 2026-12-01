#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <ctype.h>

void reverse_case(char *str)
{
    for (int i = 0; str[i]; i++) 
    {
        if (isupper(str[i]))
            str[i] = tolower(str[i]);
        else if (islower(str[i]))
            str[i] = toupper(str[i]);
    }
}

int main() {
    int p2c[2], c2p[2];  
    if (pipe(p2c) == -1 || pipe(c2p) == -1) 
    {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) 
    {
        perror("fork");
        return 1;
    }

    if (pid == 0) 
    { 
        close(p2c[1]); 
        close(c2p[0]); 

        char buf[100];
        read(p2c[0], buf, sizeof(buf));
        reverse_case(buf);
        write(c2p[1], buf, strlen(buf) + 1);

        close(p2c[0]);
        close(c2p[1]);
    } 
    else 
    { 
        close(p2c[0]); 
        close(c2p[1]); 

        char msg[100];
        printf("Enter a message: ");
        fgets(msg, sizeof(msg), stdin);
        msg[strcspn(msg, "\n")] = '\0'; 

        write(p2c[1], msg, strlen(msg) + 1);

        char result[100];
        read(c2p[0], result, sizeof(result));
        printf("Modified message from child: %s\n", result);

        close(p2c[1]);
        close(c2p[0]);
        wait(NULL);
    }

    return 0;
}

