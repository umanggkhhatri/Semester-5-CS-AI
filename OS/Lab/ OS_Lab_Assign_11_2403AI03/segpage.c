/* Compilation: gcc -Wall -Wextra -std=c11 -o segpage segpage.c */
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int defined;
    int size;
    int num_pages;
    int *page_table; 
} Segment;

typedef struct {
    int is_free;
    int owner_seg;
    int owner_page;
} Frame;

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: ./segpage <input-file>\n");
        return 1;
    }
    
    FILE *f = fopen(argv[1], "r");
    if (!f) {
        perror("Failed to open file");
        return 1;
    }

    int p_size, num_frames, max_segs, pte_size, num_segs;
    if (fscanf(f, "%d %d %d %d %d", &p_size, &num_frames, &max_segs, &pte_size, &num_segs) != 5) {
        fprintf(stderr, "Invalid header\n");
        return 1;
    }

    Segment *seg_table = calloc(max_segs, sizeof(Segment));
    Frame *frame_table = calloc(num_frames, sizeof(Frame));
    for (int i = 0; i < num_frames; i++) frame_table[i].is_free = 1;

    // Read Segment Definitions
    for (int i = 0; i < num_segs; i++) {
        int sno, size;
        if (fscanf(f, "%d %d", &sno, &size) != 2) break;
        
        if (sno < 0 || sno >= max_segs) {
            printf("Definition %d rejected: segment out of range\n", i);
            continue;
        }
        if (seg_table[sno].defined) {
            printf("Definition %d rejected: segment already defined\n", i);
            continue;
        }
        if (size <= 0) {
            printf("Definition %d rejected: size not positive\n", i);
            continue;
        }

        seg_table[sno].defined = 1;
        seg_table[sno].size = size;
        seg_table[sno].num_pages = (size / p_size) + (size % p_size != 0);
        seg_table[sno].page_table = malloc(seg_table[sno].num_pages * sizeof(int));
        for(int p = 0; p < seg_table[sno].num_pages; p++) {
            seg_table[sno].page_table[p] = -1;
        }
    }

    // Read Mappings
    int num_mappings;
    if (fscanf(f, "%d", &num_mappings) == 1) {
        for (int i = 0; i < num_mappings; i++) {
            int sno, pno, fno;
            if (fscanf(f, "%d %d %d", &sno, &pno, &fno) != 3) break;

            if (sno < 0 || sno >= max_segs || !seg_table[sno].defined) {
                printf("Mapping %d rejected: segment not defined\n", i);
                continue;
            }
            if (pno < 0 || pno >= seg_table[sno].num_pages) {
                printf("Mapping %d rejected: page outside range\n", i);
                continue;
            }
            if (fno < 0 || fno >= num_frames) {
                printf("Mapping %d rejected: frame out of range\n", i);
                continue;
            }
            if (seg_table[sno].page_table[pno] != -1) {
                printf("Mapping %d rejected: page already mapped\n", i);
                continue;
            }
            if (!frame_table[fno].is_free) {
                printf("Mapping %d rejected: frame already assigned to another page\n", i);
                continue;
            }

            seg_table[sno].page_table[pno] = fno;
            frame_table[fno].is_free = 0;
            frame_table[fno].owner_seg = sno;
            frame_table[fno].owner_page = pno;
        }
    }

    // Read Requests
    int num_reqs;
    int c_ok = 0, c_sf = 0, c_lv = 0, c_np = 0;
    
    if (fscanf(f, "%d", &num_reqs) == 1) {
        for (int i = 0; i < num_reqs; i++) {
            int sno, offset;
            if (fscanf(f, "%d %d", &sno, &offset) != 2) break;
            
            printf("Request %d: <s=%d, d=%d> -> ", i+1, sno, offset);

            if (sno < 0 || sno >= max_segs || !seg_table[sno].defined) {
                printf("segment fault (segment %d is not defined)\n", sno);
                c_sf++; 
                continue;
            }
            if (offset < 0 || offset >= seg_table[sno].size) {
                printf("limit violation (offset outside [0,%d))\n", seg_table[sno].size);
                c_lv++; 
                continue;
            }
            
            int pno = offset / p_size;
            int w = offset % p_size;
            int fno = seg_table[sno].page_table[pno];
            
            if (fno == -1) {
                printf("segment %d page %d is not present (page fault)\n", sno, pno);
                c_np++; 
                continue;
            }

            int pa = (fno * p_size) + w;
            printf("page %d, offset %d, frame %d, physical address = %d\n", pno, w, fno, pa);
            c_ok++;
        }
    }

    // Final Summary
    printf("Translations: %d; segment faults: %d; limit violations: %d; not-present pages: %d\n", 
           c_ok, c_sf, c_lv, c_np);

    int total_frag = 0, total_pte = 0, total_pte_bytes = 0, used_frames = 0;

    for (int i = 0; i < max_segs; i++) {
        if (seg_table[i].defined) {
            int resident = 0;
            for (int p = 0; p < seg_table[i].num_pages; p++) {
                if (seg_table[i].page_table[p] != -1) resident++;
            }
            int frag = (seg_table[i].num_pages * p_size) - seg_table[i].size;
            int pt_bytes = seg_table[i].num_pages * pte_size;
            
            printf("Segment %d: size %d, pages %d, resident %d, internal fragmentation %d, page table %d bytes\n",
                   i, seg_table[i].size, seg_table[i].num_pages, resident, frag, pt_bytes);
            
            total_frag += frag;
            total_pte += seg_table[i].num_pages;
            total_pte_bytes += pt_bytes;
        }
    }

    for (int i = 0; i < num_frames; i++) {
        if (!frame_table[i].is_free) used_frames++;
    }

    printf("Frames: used %d, free %d, total %d\n", used_frames, num_frames - used_frames, num_frames);

    // Cleanup
    for (int i = 0; i < max_segs; i++) {
        if (seg_table[i].defined) free(seg_table[i].page_table);
    }
    free(seg_table);
    free(frame_table);
    fclose(f);
    
    return 0;
}