#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>

typedef struct {
    int id;
    int art_num;
    char topic[100];
    char text[200];
} Msg;

typedef struct { 
    int type; 
} CtrlMsg;

ssize_t read_all(int fd, void *b, size_t n) {
    size_t t = 0;
    while (t < n) {
        ssize_t r = read(fd, (char*)b + t, n - t);
        if (r == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) break;
        t += r;
    }
    return t;
}

ssize_t write_all(int fd, const void *b, size_t n) {
    size_t t = 0;
    while (t < n) {
        ssize_t w = write(fd, (const char*)b + t, n - t);
        if (w == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        t += w;
    }
    return t;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <N> <M>\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);
    int M = atoi(argv[2]);

    if (N < 1 || N > 10 || M < 1 || M > 100) {
        fprintf(stderr, "Invalid inputs\n");
        return 1;
    }

    int a_pipes[10][2];
    int c_pipes[10][2];
    pid_t pids[10];
    int counts[10] = {0};

    for (int i = 0; i < N; i++) {
        pipe(a_pipes[i]);
        pipe(c_pipes[i]);

        pid_t pid = fork();

        if (pid == 0) {
            for (int j = 0; j <= i; j++) {
                if (j < i) {
                    close(a_pipes[j][0]);
                    close(a_pipes[j][1]);
                    close(c_pipes[j][0]);
                    close(c_pipes[j][1]);
                }
            }
            close(a_pipes[i][0]);
            close(c_pipes[i][1]);
            
            char id_s[16], art_s[16], ctrl_s[16];
            sprintf(id_s, "%d", i + 1);
            sprintf(art_s, "%d", a_pipes[i][1]);
            sprintf(ctrl_s, "%d", c_pipes[i][0]);

            char *args[] = {"./journalist", id_s, art_s, ctrl_s, NULL};
            execvp(args[0], args);
            return 1;
        } else {
            pids[i] = pid;
            close(a_pipes[i][1]);
            close(c_pipes[i][0]);
        }
    }

    int pub = 0;
    while (pub < M) {
        fd_set fds;
        FD_ZERO(&fds);
        int m_fd = -1;

        for (int i = 0; i < N; i++) {
            if (a_pipes[i][0] != -1) {
                FD_SET(a_pipes[i][0], &fds);
                if (a_pipes[i][0] > m_fd) {
                    m_fd = a_pipes[i][0];
                }
            }
        }

        if (m_fd == -1) break;

        select(m_fd + 1, &fds, NULL, NULL, NULL);

        for (int i = 0; i < N; i++) {
            if (a_pipes[i][0] != -1 && FD_ISSET(a_pipes[i][0], &fds)) {
                Msg msg;
                if (read_all(a_pipes[i][0], &msg, sizeof(Msg)) == sizeof(Msg)) {
                    if (pub < M) {
                        pub++;
                        counts[msg.id - 1]++;
                        printf("Published Article %d by Journalist %d: %s\n", pub, msg.id, msg.topic);
                    }
                } else {
                    close(a_pipes[i][0]);
                    a_pipes[i][0] = -1;
                }
            }
            if (pub >= M) break;
        }
    }

    CtrlMsg cmsg = {1};
    for (int i = 0; i < N; i++) {
        write_all(c_pipes[i][1], &cmsg, sizeof(cmsg));
        close(c_pipes[i][1]);
    }

    for (int i = 0; i < N; i++) {
        if (a_pipes[i][0] != -1) {
            fcntl(a_pipes[i][0], F_SETFL, fcntl(a_pipes[i][0], F_GETFL, 0) | O_NONBLOCK);
            char d[512];
            while (read(a_pipes[i][0], d, sizeof(d)) > 0);
            close(a_pipes[i][0]);
        }
    }

    int ok = 1;
    for (int i = 0; i < N; i++) {
        int st;
        waitpid(pids[i], &st, 0);
        if (!WIFEXITED(st)) ok = 0;
    }

    printf("\nNewsroom summary:\n");
    printf("Total articles published: %d\n", pub);
    
    int max_c = 0;
    for (int i = 0; i < N; i++) {
        printf("Journalist %d: %d\n", i + 1, counts[i]);
        if (counts[i] > max_c) max_c = counts[i];
    }

    printf("Highest contribution:");
    int f = 1;
    for (int i = 0; i < N; i++) {
        if (counts[i] == max_c && max_c > 0) {
            if (!f) printf(",");
            printf(" Journalist %d", i + 1);
            f = 0;
        }
    }
    printf("\n");

    if (ok) {
        printf("All journalists exited normally.\n");
    } else {
        printf("Some journalists did not exit normally.\n");
    }

    return 0;
}
