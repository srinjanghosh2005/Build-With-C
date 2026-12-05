#ifndef ALLOC_H
#define ALLOC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HEAP_SIZE (1024U * 1024U * 1024U)

void *alloc(size_t bytes);
bool destroy(void *address);
void show(void);

#endif