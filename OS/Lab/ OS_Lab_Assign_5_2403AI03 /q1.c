#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>
#include <errno.h>

typedef struct {
    int uppers;
    int lowers;
    int digits;
    int words;
} Stats;

ssize_t read_all(int fd, void *buf, size_t n) {
    size_t total = 0;
    while (total < n) {
        ssize_t r = read(fd, (char*)buf + total, n - total);
        if (r == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) break; 
        total += r;
    }
    return total;
}

ssize_t write_all(int fd, const void *buf, size_t n) {
    size_t total = 0;
    while (total < n) {
        ssize_t w = write(fd, (const char*)buf + total, n - total);
        if (w == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += w;
    }
    return total;
}

void do_process(const char *in, char *out, Stats *s) {
    s->uppers = 0;
    s->lowers = 0;
    s->digits = 0;
    s->words = 0;

    int len = strlen(in);
    for (int i = 0; i < len; i++) {
        if (isupper(in[i])) s->uppers++;
        else if (islower(in[i])) s->lowers++;
        else if (isdigit(in[i])) s->digits++;
    }

    char tmp[257];
    for (int i = 0; i < len; i++) {
        if (isupper(in[i])) tmp[i] = tolower(in[i]);
        else if (islower(in[i])) tmp[i] = toupper(in[i]);
        else tmp[i] = in[i];
    }
    tmp[len] = '\0';

    char *w_arr[256];
    int wc = 0;
    char *p = tmp;
    
    while (*p != '\0') {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        
        char *start = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        
        char ch = *p;
        *p = '\0';
        w_arr[wc++] = strdup(start);
        *p = ch;
    }

    s->words = wc;
    out[0] = '\0';

    for (int i = wc - 1; i >= 0; i--) {
        strcat(out, w_arr[i]);
        if (i > 0) strcat(out, " ");
        free(w_arr[i]);
    }
}

int main() {
    int p2c[2], c2p[2];

    if (pipe(p2c) < 0 || pipe(c2p) < 0) {
        perror("pipe error");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork error");
        return 1;
    }

    if (pid == 0) {
        close(p2c[1]);
        close(c2p[0]);

        while (1) {
            int len;
            if (read_all(p2c[0], &len, sizeof(len)) <= 0) break;

            char buf[257];
            if (read_all(p2c[0], buf, len) <= 0) break;
            buf[len] = '\0';

            if (strcmp(buf, "exit") == 0) break;

            Stats s;
            char out_buf[512];
            do_process(buf, out_buf, &s);

            int out_len = strlen(out_buf);
            write_all(c2p[1], &out_len, sizeof(out_len));
            write_all(c2p[1], out_buf, out_len);
            write_all(c2p[1], &s, sizeof(Stats));
        }

        close(p2c[0]);
        close(c2p[1]);
        return 0;
    } else {
        close(p2c[0]);
        close(c2p[1]);

        printf("Parent PID: %d\n", getpid());
        printf("Child PID: %d\n", pid);

        char in[257];
        while (1) {
            printf("Enter a message: ");
            if (!fgets(in, sizeof(in), stdin)) break;

            in[strcspn(in, "\n")] = '\0';
            int len = strlen(in);

            write_all(p2c[1], &len, sizeof(len));
            write_all(p2c[1], in, len);

            if (strcmp(in, "exit") == 0) break;

            int out_len;
            if (read_all(c2p[0], &out_len, sizeof(out_len)) <= 0) break;

            char out_buf[512];
            if (read_all(c2p[0], out_buf, out_len) <= 0) break;
            out_buf[out_len] = '\0';

            Stats s;
            if (read_all(c2p[0], &s, sizeof(Stats)) <= 0) break;

            printf("Transformed message: %s\n", out_buf);
            printf("Uppercase letters: %d\n", s.uppers);
            printf("Lowercase letters: %d\n", s.lowers);
            printf("Digits: %d\n", s.digits);
            printf("Words: %d\n", s.words);
        }

        close(p2c[1]);
        close(c2p[0]);

        waitpid(pid, NULL, 0);
        printf("Parent terminating.\n");
    }

    return 0;
}
