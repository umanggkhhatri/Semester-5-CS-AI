/* Compilation: gcc -Wall -Wextra -std=c11 -o segment segment.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct {
    int defined;
    int base;
    int limit;
    char perms[4];
} Segment;

int main(int argc, char *argv[]) {
    if (argc != 2) { printf("Usage: ./segment <input-file>\n"); return 1; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror("Failed to open file"); return 1; }

    int mem_size, max_segs, num_defs;
    if (fscanf(f, "%d %d %d", &mem_size, &max_segs, &num_defs) != 3) {
        fprintf(stderr, "Invalid header\n"); return 1;
    }

    Segment *seg_table = calloc(max_segs, sizeof(Segment));
    if (!seg_table) { fprintf(stderr, "Allocation failed\n"); return 1; }

    // Read definitions
    for (int i = 0; i < num_defs; i++) {
        int sno, base, limit; char perms[4];
        if (fscanf(f, "%d %d %d %3s", &sno, &base, &limit, perms) != 4) break;
        
        if (sno < 0 || sno >= max_segs) { printf("Definition %d rejected: segment out of bounds\n", i); continue; }
        if (seg_table[sno].defined) { printf("Definition %d rejected: already defined\n", i); continue; }
        if (limit <= 0 || base < 0 || base > mem_size - limit) { printf("Definition %d rejected: invalid bounds\n", i); continue; }
        
        bool overlap = false;
        for (int j = 0; j < max_segs; j++) {
            if (seg_table[j].defined) {
                if (!(base + limit - 1 < seg_table[j].base || base > seg_table[j].base + seg_table[j].limit - 1)) {
                    overlap = true; break;
                }
            }
        }
        if (overlap) { printf("Definition %d rejected: segment overlaps an existing segment\n", i); continue; }
        
        seg_table[sno].defined = 1;
        seg_table[sno].base = base;
        seg_table[sno].limit = limit;
        strcpy(seg_table[sno].perms, perms);
    }

    int num_reqs;
    if (fscanf(f, "%d", &num_reqs) != 1) { return 1; }

    int c_ok = 0, c_sf = 0, c_lv = 0, c_pv = 0, c_mal = 0;

    // Read requests
    for (int i = 0; i < num_reqs; i++) {
        int sno, offset; char access;
        if (fscanf(f, "%d %d %c", &sno, &offset, &access) != 3) break;

        printf("Request %d: <s=%d, d=%d, %c> -> ", i+1, sno, offset, access);

        if (access != 'R' && access != 'W' && access != 'X') {
            printf("malformed request\n"); c_mal++; continue;
        }
        if (sno < 0 || sno >= max_segs || !seg_table[sno].defined) {
            printf("segment fault (segment %d is not defined)\n", sno); c_sf++; continue;
        }
        if (offset < 0 || offset >= seg_table[sno].limit) {
            printf("limit violation (offset %d outside [0,%d))\n", offset, seg_table[sno].limit); c_lv++; continue;
        }
        
        bool perm_ok = false;
        if (access == 'R' && seg_table[sno].perms[0] == 'R') perm_ok = true;
        if (access == 'W' && seg_table[sno].perms[1] == 'W') perm_ok = true;
        if (access == 'X' && seg_table[sno].perms[2] == 'X') perm_ok = true;
        
        if (!perm_ok) {
            printf("protection violation (segment %d has %s)\n", sno, seg_table[sno].perms); c_pv++; continue;
        }

        int pa = seg_table[sno].base + offset;
        printf("physical address %d (base %d offset %d)\n", pa, seg_table[sno].base, offset);
        c_ok++;
    }

    printf("Translations: %d; segment faults: %d; limit violations: %d; protection violations: %d; malformed: %d\n", 
           c_ok, c_sf, c_lv, c_pv, c_mal);

    free(seg_table);
    fclose(f);
    return 0;
}