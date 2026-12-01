/*
 * Compilation Command:
 * gcc -Wall -Wextra -std=c11 allocator.c -o allocator
 *
 * Usage:
 * ./allocator <input-file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

typedef enum {
    POLICY_FIRST_FIT,
    POLICY_BEST_FIT,
    POLICY_WORST_FIT
} Policy;

typedef struct Partition {
    long start_addr;
    long size;
    bool is_free;
    int alloc_id;
    struct Partition* next;
} Partition;

typedef struct {
    char type; 
    int id;
    long size;
} Operation;

Partition* create_partition(long start_addr, long size, bool is_free, int alloc_id) {
    Partition* p = (Partition*)malloc(sizeof(Partition));
    if (!p) {
        perror("Failed to allocate memory for partition node");
        exit(EXIT_FAILURE);
    }
    p->start_addr = start_addr;
    p->size = size;
    p->is_free = is_free;
    p->alloc_id = alloc_id;
    p->next = NULL;
    return p;
}

void free_list(Partition* head) {
    while (head) {
        Partition* tmp = head;
        head = head->next;
        free(tmp);
    }
}

bool verify_invariants(Partition* head, long total_configured_memory) {
    long current_addr = 0;
    long accumulated_size = 0;
    Partition* curr = head;

    while (curr) {
        if (curr->size <= 0) {
            fprintf(stderr, "Invariant Violated: Partition size must be positive (got %ld).\n", curr->size);
            return false;
        }
        if (curr->start_addr != current_addr) {
            fprintf(stderr, "Invariant Violated: Gap/overlap detected. Expected start %ld, got %ld.\n",
                    current_addr, curr->start_addr);
            return false;
        }
        if (curr->is_free && curr->next && curr->next->is_free) {
            fprintf(stderr, "Invariant Violated: Uncoalesced adjacent free partitions detected.\n");
            return false;
        }
        if (!curr->is_free) {
            Partition* check = curr->next;
            while (check) {
                if (!check->is_free && check->alloc_id == curr->alloc_id) {
                    fprintf(stderr, "Invariant Violated: Duplicate allocation ID %d detected.\n", curr->alloc_id);
                    return false;
                }
                check = check->next;
            }
        }
        accumulated_size += curr->size;
        current_addr += curr->size;
        curr = curr->next;
    }

    if (accumulated_size != total_configured_memory) {
        fprintf(stderr, "Invariant Violated: Total partition sizes sum (%ld) != configured memory (%ld).\n",
                accumulated_size, total_configured_memory);
        return false;
    }
    return true;
}

void coalesce(Partition* head) {
    Partition* curr = head;
    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            Partition* to_merge = curr->next;
            curr->size += to_merge->size;
            curr->next = to_merge->next;
            free(to_merge);
        } else {
            curr = curr->next;
        }
    }
}

void print_state(Partition* head) {
    printf("Layout: ");
    Partition* curr = head;
    long total_free = 0;
    long largest_free = 0;

    while (curr) {
        long end_addr = curr->start_addr + curr->size - 1;
        if (curr->is_free) {
            printf("[%ld,%ld] Free ", curr->start_addr, end_addr);
            total_free += curr->size;
            if (curr->size > largest_free) {
                largest_free = curr->size;
            }
        } else {
            printf("[%ld,%ld] Allocated(%d) ", curr->start_addr, end_addr, curr->alloc_id);
        }
        curr = curr->next;
    }
    printf("\n");

    printf("Total free: %ld; largest free partition: %ld; external fragmentation: ",
           total_free, largest_free);
    if (total_free > 0) {
        double ext_frag = 1.0 - ((double)largest_free / (double)total_free);
        printf("%.3f\n", ext_frag);
    } else {
        printf("undefined\n");
    }
}

bool allocate_partition(Partition* head, int id, long req_size, Policy policy) {
    Partition* target = NULL;
    Partition* curr = head;

    while (curr) {
        if (curr->is_free && curr->size >= req_size) {
            if (policy == POLICY_FIRST_FIT) {
                target = curr;
                break;
            } else if (policy == POLICY_BEST_FIT) {
                if (!target || curr->size < target->size) {
                    target = curr;
                }
            } else if (policy == POLICY_WORST_FIT) {
                if (!target || curr->size > target->size) {
                    target = curr;
                }
            }
        }
        curr = curr->next;
    }

    if (!target) {
        return false;
    }

    if (target->size > req_size) {
        Partition* remainder = create_partition(
            target->start_addr + req_size,
            target->size - req_size,
            true,
            -1
        );
        remainder->next = target->next;
        target->next = remainder;
        target->size = req_size;
    }

    target->is_free = false;
    target->alloc_id = id;
    return true;
}

bool deallocate_partition(Partition* head, int id) {
    Partition* curr = head;
    while (curr) {
        if (!curr->is_free && curr->alloc_id == id) {
            curr->is_free = true;
            curr->alloc_id = -1;
            coalesce(head);
            return true;
        }
        curr = curr->next;
    }
    return false;
}

const char* policy_name(Policy p) {
    switch (p) {
        case POLICY_FIRST_FIT: return "First Fit";
        case POLICY_BEST_FIT:  return "Best Fit";
        case POLICY_WORST_FIT: return "Worst Fit";
    }
    return "Unknown";
}

void run_simulation(Policy policy, long mem_size, int num_ops, Operation* ops) {
    printf("Running Simulation: %s\n", policy_name(policy));

    Partition* head = create_partition(0, mem_size, true, -1);
    verify_invariants(head, mem_size);

    for (int i = 0; i < num_ops; ++i) {
        if (ops[i].type == 'A') {
            bool success = allocate_partition(head, ops[i].id, ops[i].size, policy);
            if (success) {
                Partition* p = head;
                long addr = 0;
                while (p) {
                    if (!p->is_free && p->alloc_id == ops[i].id) {
                        addr = p->start_addr;
                        break;
                    }
                    p = p->next;
                }
                printf("%s: allocation %d of size %ld succeeded at address %ld\n",
                       policy_name(policy), ops[i].id, ops[i].size, addr);
            } else {
                printf("%s: allocation %d of size %ld failed (no suitable partition)\n",
                       policy_name(policy), ops[i].id, ops[i].size);
            }
        } else if (ops[i].type == 'F') {
            bool success = deallocate_partition(head, ops[i].id);
            if (success) {
                printf("%s: deallocation %d succeeded\n", policy_name(policy), ops[i].id);
            } else {
                printf("%s: deallocation %d failed (unknown or already-freed ID)\n",
                       policy_name(policy), ops[i].id);
            }
        }

        verify_invariants(head, mem_size);
        print_state(head);
        printf("\n");
    }

    free_list(head);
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

    long mem_size = 0;
    int num_ops = 0;
    if (fscanf(fp, "%ld %d", &mem_size, &num_ops) != 2 || mem_size <= 0 || num_ops < 0) {
        fprintf(stderr, "Invalid input file header.\n");
        fclose(fp);
        return EXIT_FAILURE;
    }

    Operation* ops = (Operation*)malloc(sizeof(Operation) * (size_t)num_ops);
    if (!ops && num_ops > 0) {
        perror("Memory allocation error");
        fclose(fp);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < num_ops; ++i) {
        char type_str[16];
        if (fscanf(fp, "%s", type_str) != 1) {
            fprintf(stderr, "Unexpected end of input reading operation %d\n", i + 1);
            free(ops);
            fclose(fp);
            return EXIT_FAILURE;
        }
        ops[i].type = type_str[0];
        if (ops[i].type == 'A') {
            if (fscanf(fp, "%d %ld", &ops[i].id, &ops[i].size) != 2 || ops[i].id <= 0 || ops[i].size <= 0) {
                fprintf(stderr, "Invalid allocation parameters at operation %d\n", i + 1);
                free(ops);
                fclose(fp);
                return EXIT_FAILURE;
            }
        } else if (ops[i].type == 'F') {
            if (fscanf(fp, "%d", &ops[i].id) != 1 || ops[i].id <= 0) {
                fprintf(stderr, "Invalid deallocation parameter at operation %d\n", i + 1);
                free(ops);
                fclose(fp);
                return EXIT_FAILURE;
            }
        } else {
            fprintf(stderr, "Unknown operation type '%c' at index %d\n", ops[i].type, i + 1);
            free(ops);
            fclose(fp);
            return EXIT_FAILURE;
        }
    }
    fclose(fp);

    run_simulation(POLICY_FIRST_FIT, mem_size, num_ops, ops);
    run_simulation(POLICY_BEST_FIT, mem_size, num_ops, ops);
    run_simulation(POLICY_WORST_FIT, mem_size, num_ops, ops);

    free(ops);
    return EXIT_SUCCESS;
}