#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <signal.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <num_journalists> <num_articles>\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);
    int M = atoi(argv[2]);
    int published = 0;

    int pipes[N][2];
    pid_t pids[N];

   
    for (int i = 0; i < N; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            exit(1);
        }
        pids[i] = fork();
        if (pids[i] == 0) { 
            close(pipes[i][0]); 
            char fd_str[10], id_str[10];
            sprintf(fd_str, "%d", pipes[i][1]);
            sprintf(id_str, "%d", i + 1);
            execl("./journalist", "journalist", id_str, fd_str, NULL);
            perror("exec");
            exit(1);
        }
        close(pipes[i][1]); 
    }

    printf("Editor: Newsroom open. Waiting for %d articles from %d journalists.\n", M, N);

    fd_set readfds;
    while (published < M) {
        FD_ZERO(&readfds);
        int maxfd = -1;
        for (int i = 0; i < N; i++) {
            FD_SET(pipes[i][0], &readfds);
            if (pipes[i][0] > maxfd) maxfd = pipes[i][0];
        }

        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) > 0) {
            for (int i = 0; i < N && published < M; i++) { 
                if (FD_ISSET(pipes[i][0], &readfds)) {
                    char buf[256];
                    int n = read(pipes[i][0], buf, sizeof(buf) - 1);
                    if (n > 0 && published < M) {
                        buf[n] = '\0';
                        published++;
                        printf("Editor: Published article! [%d/%d] -> \"%s\"\n",
                               published, M, buf);
                    }
                }
            }
        }
    }

    printf("Editor: Deadline met! Published %d articles. Shutting down newsroom.\n", M);

    // Kill all journalist processes
    for (int i = 0; i < N; i++)
        kill(pids[i], SIGTERM);

    // Wait for them to exit
    for (int i = 0; i < N; i++)
        wait(NULL);

    printf("Editor: All journalists have exited. Newsroom closed.\n");
    return 0;
}

