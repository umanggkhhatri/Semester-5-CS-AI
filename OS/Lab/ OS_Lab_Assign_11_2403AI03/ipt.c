/* Compilation: gcc -Wall -Wextra -std=c11 -o ipt ipt.c */
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int pid;
    int page;
    int next;
    int is_free;
} IPTEntry;

int hash_func(int pid, int p, int N, int H) {
    return (pid * N + p) % H;
}

int main(int argc, char *argv[]) {
    if (argc != 2) return 1;
    FILE *f = fopen(argv[1], "r");
    if (!f) return 1;

    int p_size, num_frames, H, as_size, num_procs, pte_size, ipte_size;
    fscanf(f, "%d %d %d %d %d %d %d", &p_size, &num_frames, &H, &as_size, &num_procs, &pte_size, &ipte_size);

    int N = as_size / p_size + (as_size % p_size != 0);

    IPTEntry *ipt = calloc(num_frames, sizeof(IPTEntry));
    int *hash_heads = calloc(H, sizeof(int));
    for(int i=0; i<H; i++) hash_heads[i] = -1;
    for(int i=0; i<num_frames; i++) { ipt[i].is_free = 1; ipt[i].next = -1; }

    int *fifo_q = calloc(num_frames, sizeof(int));
    int q_head = 0, q_tail = 0, q_count = 0;

    int num_reqs;
    fscanf(f, "%d", &num_reqs);

    for (int i = 0; i < num_reqs; i++) {
        int pid, la;
        fscanf(f, "%d %d", &pid, &la);
        printf("Request %d: pid=%d LA=%d -> ", i+1, pid, la);

        if (pid < 0 || pid >= num_procs) { printf("invalid process id\n"); continue; }
        if (la < 0 || la >= as_size) { printf("invalid logical address\n"); continue; }

        int p = la / p_size;
        int w = la % p_size;
        int bucket = hash_func(pid, p, N, H);

        int hash_probes = 0, linear_probes = 0;
        int hash_hit_fno = -1, linear_hit_fno = -1;

        // Hash lookup
        int curr = hash_heads[bucket];
        while (curr != -1) {
            hash_probes++;
            if (!ipt[curr].is_free && ipt[curr].pid == pid && ipt[curr].page == p) {
                hash_hit_fno = curr; break;
            }
            curr = ipt[curr].next;
        }

        // Linear lookup
        for (int j = 0; j < num_frames; j++) {
            linear_probes++;
            if (!ipt[j].is_free && ipt[j].pid == pid && ipt[j].page == p) {
                linear_hit_fno = j; break;
            }
        }

        if (hash_hit_fno != -1) {
            printf("page=%d, offset=%d: HIT in frame %d, physical address = %d (probes: linear %d, hash %d)\n", 
                   p, w, hash_hit_fno, hash_hit_fno * p_size + w, linear_probes, hash_probes);
        } else {
            // Page fault processing
            int fno = -1;
            for(int j=0; j<num_frames; j++) {
                if(ipt[j].is_free) { fno = j; break; }
            }
            
            if(fno == -1) { // FIFO replacement
                fno = fifo_q[q_head];
                q_head = (q_head + 1) % num_frames;
                q_count--;
                
                int old_bucket = hash_func(ipt[fno].pid, ipt[fno].page, N, H);
                if (hash_heads[old_bucket] == fno) {
                    hash_heads[old_bucket] = ipt[fno].next;
                } else {
                    int temp = hash_heads[old_bucket];
                    while(temp != -1 && ipt[temp].next != fno) temp = ipt[temp].next;
                    if(temp != -1) ipt[temp].next = ipt[fno].next;
                }
            }

            ipt[fno].pid = pid;
            ipt[fno].page = p;
            ipt[fno].is_free = 0;
            ipt[fno].next = hash_heads[bucket];
            hash_heads[bucket] = fno;
            
            fifo_q[q_tail] = fno;
            q_tail = (q_tail + 1) % num_frames;
            q_count++;

            printf("page=%d, offset=%d: PAGE FAULT, loaded in frame %d, physical address = %d (probes: linear %d, hash %d)\n",
                   p, w, fno, fno * p_size + w, linear_probes, hash_probes);
        }
    }

    free(ipt);
    free(hash_heads);
    free(fifo_q);
    fclose(f);
    return 0;
}