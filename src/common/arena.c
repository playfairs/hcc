#include "arena.h"
#include <stdlib.h>
#include <string.h>

arena_t arena_create(size_t capacity) {
    arena_t arena = {
        .buffer = (uint8_t *)malloc(capacity),
        .capacity = capacity,
        .offset = 0,
    };
    return arena;
}

void arena_destroy(arena_t *arena) {
    if (arena->buffer) {
        free(arena->buffer);
        arena->buffer = NULL;
        arena->capacity = 0;
        arena->offset = 0;
    }
}

void *arena_alloc(arena_t *arena, size_t size) {
    return arena_alloc_aligned(arena, size, 1);
}

void *arena_alloc_aligned(arena_t *arena, size_t size, size_t alignment) {
    size_t aligned_offset = (arena->offset + alignment - 1) & ~(alignment - 1);
    
    if (aligned_offset + size > arena->capacity) {
        return NULL;
    }
    
    void *ptr = arena->buffer + aligned_offset;
    arena->offset = aligned_offset + size;
    return ptr;
}

void arena_reset(arena_t *arena) {
    arena->offset = 0;
}
