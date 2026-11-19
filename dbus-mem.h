#ifndef __DBUS_MEM_H
#define __DBUS_MEM_H

#include <stdint.h>

const uint64_t DBUS_ARENA_DEFAULT_CAPACITY = 1024 * 1024 * 256;

typedef struct {
    uint8_t *memory;
    size_t offset;
    size_t capacity;
    uint8_t alignment;
} DBUS_Arena;

bool DBUS_arena_init(DBUS_Arena *arena);
void* DBUS_arena_alloc(DBUS_Arena *arena, size_t size);
void DBUS_arena_reset(DBUS_Arena *arena);
void DBUS_arena_free(DBUS_Arena *arena);

size_t DBUS_alignment(size_t operand, uint8_t align);

#if defined(DBUS_IMPLEMENTATION)
#include <sys/mman.h>

size_t DBUS_alignment(size_t operand, uint8_t align) {
    return (operand + (align - 1)) & ~(align - 1);
}

bool DBUS_arena_init(DBUS_Arena *arena) {
    if (arena->capacity == 0) arena->capacity = DBUS_ARENA_DEFAULT_CAPACITY;
    if (arena->alignment == 0) arena->alignment = 8;
    if (arena->memory == NULL) arena->memory = mmap(
        0, arena->capacity,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        0, 0
    );

    if (arena->memory == MAP_FAILED) return false;

    arena->offset = 0;
    return true;
}

void* DBUS_arena_alloc(DBUS_Arena *arena, size_t size) {
    size_t offset = DBUS_alignment(arena->offset + size, arena->alignment);
    if (offset > arena->capacity) return NULL;

    void* ptr = (void*) ((uintptr_t) arena->memory + arena->offset);
    arena->offset = offset;
    return ptr;
}

inline void DBUS_arena_reset(DBUS_Arena *arena) {
    arena->offset = 0;
}

void DBUS_arena_free(DBUS_Arena *arena) {
    munmap(arena->memory, arena->capacity);
}
#endif

#endif
