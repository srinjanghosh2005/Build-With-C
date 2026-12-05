#include "alloc.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define SIZE_MASK UINT32_C(0x3fffffff)
#define ALLOCATED_MASK UINT32_C(0x40000000)

typedef struct {
    uint32_t fields;
} header;

static _Alignas(_Alignof(header)) unsigned char heap[HEAP_SIZE];
static bool initialized;

static header *first_header(void) {
    return (header *)heap;
}

static size_t block_size(const header *block) {
    return (size_t)(block->fields & SIZE_MASK);
}

static bool block_allocated(const header *block) {
    return (block->fields & ALLOCATED_MASK) != 0;
}

static void set_block(header *block, size_t size, bool allocated) {
    block->fields = (uint32_t)size;
    if (allocated)
        block->fields |= ALLOCATED_MASK;
}

static void initialize(void) {
    if (initialized)
        return;

    size_t payload_words = (HEAP_SIZE - sizeof(header)) / sizeof(uint32_t);
    set_block(first_header(), payload_words, false);
    initialized = true;
}

static header *next_header(header *block) {
    uintptr_t base = (uintptr_t)heap;
    uintptr_t address = (uintptr_t)block;
    size_t offset = (size_t)(address - base);
    size_t next_offset = offset + sizeof(header) + block_size(block) * sizeof(uint32_t);

    if (next_offset >= HEAP_SIZE)
        return NULL;
    return (header *)(heap + next_offset);
}

static header *find_block(size_t words) {
    header *block = first_header();

    while (block != NULL) {
        size_t size = block_size(block);
        if (size == 0)
            return NULL;
        if (!block_allocated(block) && size >= words)
            return block;
        block = next_header(block);
    }
    return NULL;
}

void *alloc(size_t bytes) {
    if (bytes == 0 || bytes > HEAP_SIZE)
        return NULL;

    initialize();
    size_t words = (bytes + sizeof(uint32_t) - 1) / sizeof(uint32_t);
    header *block = find_block(words);
    if (block == NULL)
        return NULL;

    size_t old_size = block_size(block);
    size_t allocated_words = words;
    if (old_size > words) {
        size_t remaining = old_size - words - 1;
        if (remaining > 0) {
            header *next = (header *)((unsigned char *)block +
                                      sizeof(header) + words * sizeof(uint32_t));
            set_block(next, remaining, false);
        } else {
            allocated_words = old_size;
        }
    }
    set_block(block, allocated_words, true);
    return (unsigned char *)block + sizeof(header);
}

bool destroy(void *address) {
    if (address == NULL)
        return false;

    initialize();
    header *block = NULL;
    for (header *current = first_header(); current != NULL;
         current = next_header(current)) {
        if ((unsigned char *)address ==
            (unsigned char *)current + sizeof(header)) {
            block = current;
            break;
        }
    }
    if (block == NULL || !block_allocated(block))
        return false;

    memset(address, 0, block_size(block) * sizeof(uint32_t));
    set_block(block, block_size(block), false);

    header *current = first_header();
    while (current != NULL) {
        header *next = next_header(current);
        if (next != NULL && !block_allocated(current) && !block_allocated(next)) {
            size_t merged = block_size(current) + 1 + block_size(next);
            set_block(current, merged, false);
            continue;
        }
        current = next;
    }

    return true;
}

void show(void) {
    initialize();
    size_t index = 1;

    for (header *block = first_header(); block != NULL;
         block = next_header(block), ++index) {
        size_t words = block_size(block);
        if (words == 0)
            break;

        printf("0x%08" PRIxPTR " Block %zu = %zu words, %s\n",
               (uintptr_t)((unsigned char *)block + sizeof(header)),
               index,
               words,
               block_allocated(block) ? "allocated" : "free");
    }
}

int main(void) {
    uint8_t *p = alloc(7);
    uint8_t *p2 = alloc(2000);
    uint8_t *p3 = alloc(10);

    if (p == NULL || p2 == NULL || p3 == NULL)
        return 1;

    destroy(p2);
    uint8_t *p4 = alloc(1996);
    if (p4 == NULL)
        return 1;

    show();
    destroy(p);
    destroy(p3);
    destroy(p4);
    return 0;
}