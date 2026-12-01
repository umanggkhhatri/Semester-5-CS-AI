/*
 * Compilation Command:
 * gcc -Wall -Wextra -std=c11 replacement.c -o replacement
 *
 * Usage:
 * ./replacement <input-file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

typedef enum {
    ALGO_FIFO,
    ALGO_LRU,
    ALGO_OPT
} ReplacementAlgo;

void print_frames(int num_frames, const int* frames) {
    printf("[");
    for (int i = 0; i < num_frames; ++i) {
        if (frames[i] == -1) {
            printf("-");
        } else {
            printf("%d", frames[i]);
        }
        if (i < num_frames - 1) {
            printf(", ");
        }
    }
    printf("]");
}

bool verify_frames(int num_frames, const int* frames) {
    for (int i = 0; i < num_frames; ++i) {
        if (frames[i] == -1) continue;
        for (int j = i + 1; j < num_frames; ++j) {
            if (frames[i] == frames[j]) {
                fprintf(stderr, "Invariant Violated: Duplicate page %d in frames %d and %d!\n",
                        frames[i], i, j);
                return false;
            }
        }
    }
    return true;
}

int run_simulation(ReplacementAlgo algo, int num_frames, int ref_len, const int* refs, bool verbose) {
    int* frames = (int*)malloc((size_t)num_frames * sizeof(int));
    int* meta = (int*)malloc((size_t)num_frames * sizeof(int)); // FIFO: load time; LRU: last access time

    for (int i = 0; i < num_frames; ++i) {
        frames[i] = -1;
        meta[i] = -1;
    }

    int hits = 0;
    int faults = 0;
    const char* name = (algo == ALGO_FIFO) ? "FIFO" : (algo == ALGO_LRU ? "LRU" : "Optimal");

    for (int t = 0; t < ref_len; ++t) {
        int page = refs[t];
        int hit_idx = -1;

        for (int i = 0; i < num_frames; ++i) {
            if (frames[i] == page) {
                hit_idx = i;
                break;
            }
        }

        if (hit_idx != -1) {
            hits++;
            if (algo == ALGO_LRU) {
                meta[hit_idx] = t;
            }
            if (verbose) {
                printf("%s Reference %d: ", name, page);
                print_frames(num_frames, frames);
                printf(" HIT\n");
            }
        } else {
            faults++;
            int empty_idx = -1;
            for (int i = 0; i < num_frames; ++i) {
                if (frames[i] == -1) {
                    empty_idx = i;
                    break;
                }
            }

            if (empty_idx != -1) {
                frames[empty_idx] = page;
                meta[empty_idx] = t; 
            } else {
                int victim_idx = 0;

                if (algo == ALGO_FIFO) {
                    int oldest_time = meta[0];
                    for (int i = 1; i < num_frames; ++i) {
                        if (meta[i] < oldest_time) {
                            oldest_time = meta[i];
                            victim_idx = i;
                        }
                    }
                } else if (algo == ALGO_LRU) {
                    int least_recent = meta[0];
                    for (int i = 1; i < num_frames; ++i) {
                        if (meta[i] < least_recent) {
                            least_recent = meta[i];
                            victim_idx = i;
                        }
                    }
                } else if (algo == ALGO_OPT) {
                    int farthest_next = -1;
                    for (int i = 0; i < num_frames; ++i) {
                        int next_use = -1;
                        for (int k = t + 1; k < ref_len; ++k) {
                            if (refs[k] == frames[i]) {
                                next_use = k;
                                break;
                            }
                        }
                        if (next_use == -1) {
                            victim_idx = i;
                            break; 
                        }
                        if (next_use > farthest_next) {
                            farthest_next = next_use;
                            victim_idx = i;
                        }
                    }
                }

                frames[victim_idx] = page;
                meta[victim_idx] = t;
            }

            if (verbose) {
                printf("%s Reference %d: ", name, page);
                print_frames(num_frames, frames);
                printf(" PAGE FAULT\n");
            }
        }

        verify_frames(num_frames, frames);
    }

    if (verbose) {
        double hit_rate = (double)hits / (double)ref_len;
        double fault_rate = (double)faults / (double)ref_len;
        printf("%s summary: hits = %d, faults = %d, hit rate %.3f, fault rate %.3f\n\n",
               name, hits, faults, hit_rate, fault_rate);
    }

    free(frames);
    free(meta);
    return faults;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input-file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE* fp = fopen(argv[1], "r");
    if (!fp) {
        perror("Error opening input file");
        return EXIT_FAILURE;
    }

    int num_frames = 0;
    int ref_len = 0;
    if (fscanf(fp, "%d %d", &num_frames, &ref_len) != 2 || num_frames <= 0 || ref_len <= 0) {
        fprintf(stderr, "Invalid header in input file.\n");
        fclose(fp);
        return EXIT_FAILURE;
    }

    int* refs = (int*)malloc((size_t)ref_len * sizeof(int));
    if (!refs) {
        perror("Memory allocation error");
        fclose(fp);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < ref_len; ++i) {
        if (fscanf(fp, "%d", &refs[i]) != 1 || refs[i] < 0) {
            fprintf(stderr, "Invalid page reference at position %d\n", i);
            free(refs);
            fclose(fp);
            return EXIT_FAILURE;
        }
    }
    fclose(fp);

    int fifo_faults = run_simulation(ALGO_FIFO, num_frames, ref_len, refs, true);
    run_simulation(ALGO_LRU, num_frames, ref_len, refs, true);
    run_simulation(ALGO_OPT, num_frames, ref_len, refs, true);

    int fifo_faults_plus_one = run_simulation(ALGO_FIFO, num_frames + 1, ref_len, refs, false);

    printf("Belady anomaly check: ");
    if (fifo_faults_plus_one > fifo_faults) {
        printf("OBSERVED! (Faults increased from %d with %d frames to %d with %d frames)\n",
               fifo_faults, num_frames, fifo_faults_plus_one, num_frames + 1);
    } else {
        printf("not observed for this reference string (Faults with %d frames: %d, with %d frames: %d)\n",
               num_frames, fifo_faults, num_frames + 1, fifo_faults_plus_one);
    }

    free(refs);
    return EXIT_SUCCESS;
}