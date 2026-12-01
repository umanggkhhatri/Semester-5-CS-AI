#include <stdio.h>
int n, m, adj[10][10];

typedef struct { 
    int seq; 
    int cost[10]; 
} LSA;
LSA own[10], db[10][10];          
int qf[10000], qt[10000], qo[10000], head, tail;

void topology() {
    int i, j;
    printf("Adjacency Matrix:\n");
    for(i = 0; i < n; i++) {
        for(j = 0; j < n; j++) printf("%d ", adj[i][j]);
        printf("\n");
    }
}

void hello() {
    int i, j;
    for(i = 0; i < n; i++)
        for(j = 0; j < n; j++)
            if(adj[i][j]) {
                printf("Router %d sends HELLO to Router %d\n", i, j);
                printf("Router %d receives HELLO from Router %d\n", j, i);
            }
    printf("\nNeighbors:\n");
    for(i = 0; i < n; i++) {
        printf("Router %d: ", i);
        for(j = 0; j < n; j++) if (adj[i][j]) printf("%d ", j);
        printf("\n");
    }
}

void show(LSA *l, int o) {
    int j;
    printf("  Origin: %d  Seq: %d  Links: ", o, l->seq);
    for(j = 0; j < n; j++) if (l->cost[j]) printf("(R%d, cost %d) ", j, l->cost[j]);
    printf("\n");
}

void gen() {
    int i, j;
    for(i = 0; i < n; i++) {
        own[i].seq = 1;
        for(j = 0; j < n; j++) own[i].cost[j] = adj[i][j];
        printf("LSA of Router %d:\n", i);
        show(&own[i], i);
    }
}

void flood() {
    int i, j, f, t, o;
    for(i = 0; i < n; i++) for (j = 0; j < n; j++) db[i][j].seq = 0;
    head = tail = 0;
    for(i = 0; i < n; i++) {
        db[i][i] = own[i];
        for(j = 0; j < n; j++)
            if(adj[i][j]) {
                printf("Router %d sends LSA(origin %d, seq 1) to Router %d\n", i, i, j);
                qf[tail] = i; qt[tail] = j; qo[tail] = i; tail++;
            }
    }
    while(head < tail) {
        f = qf[head]; 
        t = qt[head]; 
        o = qo[head]; 
        head++;
        printf("Router %d receives LSA(origin %d, seq 1) from Router %d\n", t, o, f);
        if(own[o].seq > db[t][o].seq) {
            db[t][o] = own[o];
            printf("  Router %d accepts it\n", t);
            for(j = 0; j < n; j++)
                if(adj[t][j] && j != f) {
                    printf("  Router %d forwards LSA(origin %d) to Router %d\n", t, o, j);
                    qf[tail] = t; 
                    qt[tail] = j; 
                    qo[tail] = o; 
                    tail++;
                }
        } 
        else printf("  Router %d rejects duplicate LSA of Router %d\n", t, o);
    }
}

void display() {
    int r, o;
    printf("Enter router: ");
    scanf("%d", &r);
    printf("LSDB of Router %d:\n", r);
    for (o = 0; o < n; o++) show(&db[r][o], o);
}

int main() {
    int i, u, v, c, ch;
    printf("Enter N and M: ");
    scanf("%d %d", &n, &m);
    printf("Enter links (u v cost):\n");
    for (i = 0; i < m; i++) {
        scanf("%d %d %d", &u, &v, &c);
        adj[u][v] = adj[v][u] = c;
    }
    while (1) {
        printf("\n1. Display Network Topology\n2. Simulate Hello Packet Exchange\n3. Generate LSAs\n"
               "4. Simulate LSA Flooding\n5. Display Received LSAs at a Router\n6. Exit\nChoice: ");
        scanf("%d", &ch);
        if (ch == 1) topology();
        else if (ch == 2) hello();
        else if (ch == 3) gen();
        else if (ch == 4) flood();
        else if (ch == 5) display();
        else break;
    }
    return 0;
}