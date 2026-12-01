// alloc.c
#include "alloc.h"
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PAGE_SIZE 4096

typedef struct chunk {
    size_t offset;
    size_t size;
    int free;
    struct chunk *next;
    struct chunk *prev;
} chunk_t;

static void *base = NULL;
static chunk_t *head = NULL;

int init_alloc() {
    if (base != NULL) return 0;
    base = mmap(NULL, PAGE_SIZE, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        perror("mmap");
        return -1;
    }

    head = malloc(sizeof(chunk_t));
    head->offset = 0;
    head->size = PAGE_SIZE;
    head->free = 1;
    head->next = head->prev = NULL;
    return 0;
}

static chunk_t *find_fit(size_t size) {
    chunk_t *cur = head;
    while (cur) {
        if (cur->free && cur->size >= size)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

char *alloc(int size) {
    if (!base || size <= 0 || size % 8 != 0) return NULL;

    chunk_t *fit = find_fit(size);
    if (!fit) return NULL;

    if (fit->size > size) {
        chunk_t *newchunk = malloc(sizeof(chunk_t));
        newchunk->offset = fit->offset + size;
        newchunk->size = fit->size - size;
        newchunk->free = 1;
        newchunk->next = fit->next;
        newchunk->prev = fit;
        if (fit->next) fit->next->prev = newchunk;
        fit->next = newchunk;
        fit->size = size;
    }

    fit->free = 0;
    return (char *)base + fit->offset;
}

static void coalesce(chunk_t *node) {
    if (node->next && node->next->free) {
        chunk_t *nxt = node->next;
        node->size += nxt->size;
        node->next = nxt->next;
        if (nxt->next) nxt->next->prev = node;
        free(nxt);
    }
    if (node->prev && node->prev->free) {
        chunk_t *prv = node->prev;
        prv->size += node->size;
        prv->next = node->next;
        if (node->next) node->next->prev = prv;
        free(node);
    }
}

void dealloc(char *ptr) {
    if (!ptr || !base) return;
    size_t offset = ptr - (char *)base;
    chunk_t *cur = head;
    while (cur) {
        if (cur->offset == offset) {
            cur->free = 1;
            coalesce(cur);
            return;
        }
        cur = cur->next;
    }
}

int cleanup() {
    if (!base) return 0;
    munmap(base, PAGE_SIZE);
    base = NULL;

    chunk_t *cur = head;
    while (cur) {
        chunk_t *tmp = cur;
        cur = cur->next;
        free(tmp);
    }
    head = NULL;
    return 0;
}
void mm_debug_dump() {
    printf("\n--- Memory Manager Debug Dump ---\n");
    if (!head) {
        printf("Memory not initialized or already cleaned up.\n");
        return;
    }

    chunk_t *cur = head;
    int i = 0;
    while (cur) {
        printf("Chunk %d: offset=%zu, size=%zu, %s\n",
               i, cur->offset, cur->size,
               cur->free ? "FREE" : "ALLOCATED");
        cur = cur->next;
        i++;
    }
    printf("----------------------------------\n");
}

