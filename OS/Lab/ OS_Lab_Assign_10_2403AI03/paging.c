/*
 * Compilation Command:
 * gcc -Wall -Wextra -std=c11 paging.c -o paging
 *
 * Usage:
 * ./paging <input-file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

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

    long logical_space_size = 0;
    long page_size = 0;
    int num_frames = 0;

    if (fscanf(fp, "%ld %ld %d", &logical_space_size, &page_size, &num_frames) != 3 ||
        logical_space_size <= 0 || page_size <= 0 || num_frames <= 0) {
        fprintf(stderr, "Invalid header values in input file.\n");
        fclose(fp);
        return EXIT_FAILURE;
    }

    long num_pages = (logical_space_size + page_size - 1) / page_size;

    int* page_table = (int*)malloc((size_t)num_pages * sizeof(int));
    int* frame_owner = (int*)malloc((size_t)num_frames * sizeof(int));
    if (!page_table || !frame_owner) {
        perror("Memory allocation failure");
        fclose(fp);
        return EXIT_FAILURE;
    }

    for (long i = 0; i < num_pages; ++i) page_table[i] = -1;
    for (int i = 0; i < num_frames; ++i) frame_owner[i] = -1;

    int num_mappings = 0;
    if (fscanf(fp, "%d", &num_mappings) != 1 || num_mappings < 0) {
        fprintf(stderr, "Invalid number of page-frame mappings.\n");
        free(page_table);
        free(frame_owner);
        fclose(fp);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_mappings; ++i) {
        long p = 0;
        int f = 0;
        if (fscanf(fp, "%ld %d", &p, &f) != 2) {
            fprintf(stderr, "Failed reading page mapping index %d\n", i);
            free(page_table);
            free(frame_owner);
            fclose(fp);
            return EXIT_FAILURE;
        }

        if (p < 0 || p >= num_pages) {
            fprintf(stderr, "Error: Invalid page number %ld (valid: 0 to %ld)\n", p, num_pages - 1);
            continue;
        }
        if (f < 0 || f >= num_frames) {
            fprintf(stderr, "Error: Invalid frame number %d (valid: 0 to %d)\n", f, num_frames - 1);
            continue;
        }
        if (page_table[p] != -1) {
            fprintf(stderr, "Error: Duplicate mapping for page %ld rejected.\n", p);
            continue;
        }
        if (frame_owner[f] != -1) {
            fprintf(stderr, "Error: Frame %d is already assigned to page %d. Rejected.\n", f, frame_owner[f]);
            continue;
        }

        page_table[p] = f;
        frame_owner[f] = (int)p;
    }

    int num_addresses = 0;
    if (fscanf(fp, "%d", &num_addresses) != 1 || num_addresses < 0) {
        fprintf(stderr, "Invalid number of addresses.\n");
        free(page_table);
        free(frame_owner);
        fclose(fp);
        return EXIT_FAILURE;
    }

    long successful_translations = 0;
    long not_present_pages = 0;
    long invalid_addresses = 0;
    long valid_addresses_count = 0;

    for (int i = 0; i < num_addresses; ++i) {
        long la = 0;
        if (fscanf(fp, "%ld", &la) != 1) {
            fprintf(stderr, "Error reading address at index %d\n", i);
            break;
        }

        if (la < 0 || la >= logical_space_size) {
            printf("Logical address %ld: invalid logical address\n", la);
            invalid_addresses++;
        } else {
            valid_addresses_count++;
            long page_num = la / page_size;
            long offset = la % page_size;

            if (page_table[page_num] == -1) {
                printf("Logical address %ld: page %ld is not present (page fault)\n", la, page_num);
                not_present_pages++;
            } else {
                int frame_num = page_table[page_num];
                long pa = (long)frame_num * page_size + offset;
                printf("Logical address %ld: page=%ld, offset=%ld, frame=%d, physical address=%ld\n",
                       la, page_num, offset, frame_num, pa);
                successful_translations++;
            }
        }
    }

    long internal_frag = 0;
    if (logical_space_size % page_size != 0) {
        internal_frag = (num_pages * page_size) - logical_space_size;
    }

    printf("\nPaging Summary:\n");
    printf("Total valid logical addresses checked: %ld\n", valid_addresses_count);
    printf("Translations: %ld; not-present pages: %ld; invalid addresses: %ld\n",
           successful_translations, not_present_pages, invalid_addresses);
    printf("Internal fragmentation in final page: %ld bytes\n", internal_frag);

    free(page_table);
    free(frame_owner);
    fclose(fp);
    return EXIT_SUCCESS;
}