// ealloc.c
#include "ealloc.h"
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define PAGE_SIZE 4096

// ----- Data Structures -----

typedef struct chunk {
    size_t offset;
    size_t size;
    int free;
    struct chunk *next;
    struct chunk *prev;
} chunk_t;

typedef struct page {
    void *addr;
    chunk_t *chunks;
    struct page *next;
} page_t;

static page_t *pages = NULL;

// ----- Function Implementations -----

// Initializes allocator metadata (does NOT mmap any page yet)
void init_alloc(void) {
    pages = NULL;
}

// Helper: find a free chunk in a page
static chunk_t *find_fit(page_t *pg, size_t size) {
    chunk_t *c = pg->chunks;
    while (c) {
        if (c->free && c->size >= size)
            return c;
        c = c->next;
    }
    return NULL;
}

// Helper: create a new 4KB page and add to the list
static page_t *create_page() {
    page_t *pg = malloc(sizeof(page_t));
    if (!pg) return NULL;

    pg->addr = mmap(NULL, PAGE_SIZE, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (pg->addr == MAP_FAILED) {
        perror("mmap");
        free(pg);
        return NULL;
    }

    pg->chunks = malloc(sizeof(chunk_t));
    pg->chunks->offset = 0;
    pg->chunks->size = PAGE_SIZE;
    pg->chunks->free = 1;
    pg->chunks->next = pg->chunks->prev = NULL;

    pg->next = pages;
    pages = pg;
    return pg;
}

// Allocate a block of memory
char *alloc(int size) {
    if (size <= 0 || size > PAGE_SIZE) return NULL;
    if (size % 8 != 0) return NULL;

    // Look for an existing free block
    page_t *pg = pages;
    chunk_t *fit = NULL;
    while (pg && !(fit = find_fit(pg, size)))
        pg = pg->next;

    // If none found, create a new page
    if (!fit) {
        pg = create_page();
        if (!pg) return NULL;
        fit = pg->chunks;
    }

    // Split the chunk if it's larger than needed
    if (fit->size > size) {
        chunk_t *newc = malloc(sizeof(chunk_t));
        newc->offset = fit->offset + size;
        newc->size = fit->size - size;
        newc->free = 1;
        newc->next = fit->next;
        newc->prev = fit;
        if (fit->next) fit->next->prev = newc;
        fit->next = newc;
        fit->size = size;
    }

    fit->free = 0;
    return (char *)pg->addr + fit->offset;
}

// Helper: coalesce adjacent free chunks
static void coalesce(chunk_t *node) {
    // Merge right
    if (node->next && node->next->free) {
        chunk_t *nxt = node->next;
        node->size += nxt->size;
        node->next = nxt->next;
        if (nxt->next) nxt->next->prev = node;
        free(nxt);
    }
    // Merge left
    if (node->prev && node->prev->free) {
        chunk_t *prv = node->prev;
        prv->size += node->size;
        prv->next = node->next;
        if (node->next) node->next->prev = prv;
        free(node);
    }
}

// Free a previously allocated block
void dealloc(char *ptr) {
    if (!ptr) return;

    page_t *pg = pages;
    while (pg) {
        if (ptr >= (char *)pg->addr && ptr < (char *)pg->addr + PAGE_SIZE) {
            size_t offset = ptr - (char *)pg->addr;
            chunk_t *c = pg->chunks;
            while (c) {
                if (c->offset == offset) {
                    c->free = 1;
                    coalesce(c);
                    return;
                }
                c = c->next;
            }
        }
        pg = pg->next;
    }
}

// Cleans up metadata (does NOT unmap pages)
void cleanup(void) {
    page_t *pg = pages;
    while (pg) {
        chunk_t *c = pg->chunks;
        while (c) {
            chunk_t *tmp = c;
            c = c->next;
            free(tmp);
        }
        page_t *tmpg = pg;
        pg = pg->next;
        free(tmpg);
    }
    pages = NULL;
}

// Optional debug function (used by test_ealloc.c)
void mm_debug_dump(void) {
    printf("\n=== Elastic Allocator Debug Dump ===\n");
    if (!pages) {
        printf("No pages mapped yet.\n");
        printf("====================================\n");
        return;
    }

    page_t *pg = pages;
    int pgnum = 0;
    while (pg) {
        printf("Page %d @ %p\n", pgnum, pg->addr);
        chunk_t *c = pg->chunks;
        int i = 0;
        while (c) {
            printf("  Chunk %d: offset=%zu, size=%zu, %s\n",
                   i, c->offset, c->size,
                   c->free ? "FREE" : "ALLOCATED");
            c = c->next;
            i++;
        }
        pg = pg->next;
        pgnum++;
    }
    printf("====================================\n");
}

