#ifndef HCC_ARENA_H
#define HCC_ARENA_H

#include <stddef.h>
#include <stdint.h>

typedef struct arena_t {
    uint8_t *buffer;
    size_t capacity;
    size_t offset;
} arena_t;

arena_t arena_create(size_t capacity);
void arena_destroy(arena_t *arena);
void *arena_alloc(arena_t *arena, size_t size);
void *arena_alloc_aligned(arena_t *arena, size_t size, size_t alignment);
void arena_reset(arena_t *arena);

#endif
