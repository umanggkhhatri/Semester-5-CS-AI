#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MY_AS 100
#define MAX_R 100
#define MAX_AS 32

typedef struct {
    unsigned net;     
    int len;      
    unsigned nh;        
    int path[MAX_AS];   
    int plen;            
    int pref;           
} Route;

Route tbl[MAX_R];
int cnt = 0;

unsigned mask_of(int len) {
    return len == 0 ? 0 : 0xFFFFFFFFu << (32 - len);
}

void trim(char *s) {
    s[strcspn(s, "\r\n")] = '\0';
}

void ask(const char *msg, char *buf, int n) {
    printf("%s", msg);
    if (!fgets(buf, n, stdin)) { buf[0] = '\0'; return; }
    trim(buf);
}

int get_ip(const char *s, unsigned *ip) {
    unsigned a, b, c, d;
    char x;
    if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &x) != 4) return 0;
    if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
    *ip = (a << 24) | (b << 16) | (c << 8) | d;
    return 1;
}

int get_cidr(const char *s, unsigned *net, int *len) {
    char tmp[64], *slash, *end;
    unsigned ip;
    long l;
    strncpy(tmp, s, sizeof tmp - 1);
    tmp[sizeof tmp - 1] = '\0';
    slash = strchr(tmp, '/');
    if (!slash) return 0;
    *slash = '\0';
    if (!get_ip(tmp, &ip)) return 0;
    l = strtol(slash + 1, &end, 10);
    if (*end != '\0' || end == slash + 1 || l < 0 || l > 32) return 0;
    *len = (int)l;
    *net = ip & mask_of(*len);
    return 1;
}

char *ip_str(unsigned ip, char *out) {
    sprintf(out, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return out;
}

void show_path(const Route *r) {
    for (int i = 0; i < r->plen; i++)
        printf("%d%s", r->path[i], i < r->plen - 1 ? " " : "");
}

int better(const Route *a, const Route *b) {
    if (a->pref != b->pref) return a->pref > b->pref;
    if (a->plen != b->plen) return a->plen < b->plen;
    return a->nh < b->nh;
}

int best_of(unsigned net, int len) {
    int best = -1;
    for (int i = 0; i < cnt; i++) {
        if (tbl[i].net != net || tbl[i].len != len) continue;
        if (best < 0 || better(&tbl[i], &tbl[best])) best = i;
    }
    return best;
}


void add_route(void) {
    char buf[256], ipb[20];
    Route r;
    memset(&r, 0, sizeof r);

    ask("Prefix (e.g. 10.10.20.0/24): ", buf, sizeof buf);
    if (!get_cidr(buf, &r.net, &r.len)) { printf("Invalid prefix.\n"); return; }

    ask("Next Hop: ", buf, sizeof buf);
    if (!get_ip(buf, &r.nh)) { printf("Invalid next hop.\n"); return; }

    ask("AS_PATH (space separated): ", buf, sizeof buf);
    char *p = strtok(buf, " \t");
    while (p) {
        char *end;
        long as = strtol(p, &end, 10);
        if (*end != '\0' || as <= 0) { printf("Invalid AS number '%s'.\n", p); return; }
        if (r.plen >= MAX_AS) { printf("AS_PATH too long.\n"); return; }
        r.path[r.plen++] = (int)as;
        p = strtok(NULL, " \t");
    }

    ask("LOCAL_PREF: ", buf, sizeof buf);
    r.pref = atoi(buf);
    if (r.pref <= 0) { printf("LOCAL_PREF must be a positive integer.\n"); return; }

    /* loop check */
    for (int i = 0; i < r.plen; i++)
        if (r.path[i] == MY_AS) {
            printf("Route rejected: AS_PATH contains local AS%d.\n", MY_AS);
            return;
        }

    for (int i = 0; i < cnt; i++)
        if (tbl[i].net == r.net && tbl[i].len == r.len && tbl[i].nh == r.nh) {
            tbl[i] = r;
            printf("Existing advertisement updated.\n");
            return;
        }

    if (cnt >= MAX_R) { printf("Routing table full.\n"); return; }
    tbl[cnt++] = r;
    printf("Route added (%s/%d via %s).\n", ip_str(r.net, buf), r.len, ip_str(r.nh, ipb));
}

void show_all(void) {
    char a[20], b[20];
    if (cnt == 0) { printf("Routing table is empty.\n"); return; }
    printf("\n%-3s %-18s %-15s %-10s %s\n", "#", "Prefix", "Next Hop", "LOCAL_PREF", "AS_PATH");
    for (int i = 0; i < cnt; i++) {
        sprintf(a, "%s/%d", ip_str(tbl[i].net, b), tbl[i].len);
        printf("%-3d %-18s %-15s %-10d ", i + 1, a, ip_str(tbl[i].nh, b), tbl[i].pref);
        show_path(&tbl[i]);
        printf("\n");
    }
    printf("Total: %d advertisement(s)\n", cnt);
}

void show_best(void) {
    char a[20], b[20];
    int n = 0;
    if (cnt == 0) { printf("Routing table is empty.\n"); return; }

    for (int i = 0; i < cnt; i++) {
        int seen = 0;
        for (int j = 0; j < i; j++)
            if (tbl[j].net == tbl[i].net && tbl[j].len == tbl[i].len) { seen = 1; break; }
        if (seen) continue;

        int w = best_of(tbl[i].net, tbl[i].len);

        int lvl = 0, rivals = 0;
        for (int j = 0; j < cnt; j++) {
            if (j == w || tbl[j].net != tbl[w].net || tbl[j].len != tbl[w].len) continue;
            rivals++;
            int l = tbl[j].pref != tbl[w].pref ? 1 : tbl[j].plen != tbl[w].plen ? 2 : 3;
            if (l > lvl) lvl = l;
        }
        const char *why = !rivals ? "Only available route." :
                          lvl == 1 ? "Higher LOCAL_PREF." :
                          lvl == 2 ? "Shorter AS_PATH." :
                                     "Numerically smaller next-hop IP address.";

        printf("%d. Prefix: %s/%d\n", ++n, ip_str(tbl[w].net, a), tbl[w].len);
        printf("   Best Next Hop: %s\n", ip_str(tbl[w].nh, b));
        printf("   LOCAL_PREF: %d   AS_PATH: ", tbl[w].pref);
        show_path(&tbl[w]);
        printf("\n   Reason: %s\n", why);
    }
}

void forward(void) {
    char buf[64], a[20], b[20];
    unsigned ip;
    ask("Destination IP: ", buf, sizeof buf);
    if (!get_ip(buf, &ip)) { printf("Invalid IP address.\n"); return; }

    int len = -1;
    unsigned net = 0;
    for (int i = 0; i < cnt; i++)
        if ((ip & mask_of(tbl[i].len)) == tbl[i].net && tbl[i].len > len) {
            len = tbl[i].len;
            net = tbl[i].net;
        }

    if (len < 0) { printf("No route found.\n"); return; }

    int w = best_of(net, len);
    printf("Matched Prefix: %s/%d\n", ip_str(net, a), len);
    printf("Selected Next Hop: %s\n", ip_str(tbl[w].nh, b));
    printf("LOCAL_PREF: %d\n", tbl[w].pref);
    printf("AS_PATH: ");
    show_path(&tbl[w]);
    printf("\n");
}

void withdraw(void) {
    char buf[64];
    unsigned net, nh;
    int len;

    ask("Destination Prefix: ", buf, sizeof buf);
    if (!get_cidr(buf, &net, &len)) { printf("Invalid prefix.\n"); return; }
    ask("Next Hop: ", buf, sizeof buf);
    if (!get_ip(buf, &nh)) { printf("Invalid next hop.\n"); return; }

    for (int i = 0; i < cnt; i++)
        if (tbl[i].net == net && tbl[i].len == len && tbl[i].nh == nh) {
            for (int j = i; j < cnt - 1; j++) tbl[j] = tbl[j + 1];
            cnt--;
            printf("Route withdrawn successfully.\n");
            return;
        }
    printf("Route not found.\n");
}

int main(void) {
    char buf[32];
    for (;;) {
        printf("\nBGP Simulator (AS%d)\n", MY_AS);
        printf("1. Add BGP Route\n2. Display All Routes\n3. Display Best Routes\n");
        printf("4. Forward Packet\n5. Withdraw Route\n6. Exit\n");
        ask("Choice: ", buf, sizeof buf);
        switch (atoi(buf)) {
            case 1: add_route(); break;
            case 2: show_all();  break;
            case 3: show_best(); break;
            case 4: forward();   break;
            case 5: withdraw();  break;
            case 6: printf("Bye!\n"); return 0;
            default: printf("Invalid choice.\n");
        }
    }
}