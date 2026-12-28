#ifndef MAG_MEMORY_H
#define MAG_MEMORY_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint8_t* base;
    size_t size;
    size_t used;
    int temp_count;
} MemoryArena;

typedef struct {
    MemoryArena* arena;
    size_t used_at_start;
} TempMemory;

void Arena_Init(MemoryArena* arena, void* base_memory, size_t size);

#define PushStruct(arena, type) (type*)Arena_PushSize_(arena, sizeof(type))
#define PushArray(arena, count, type) (type*)Arena_PushSize_(arena, (count) * sizeof(type))
void* Arena_PushSize_(MemoryArena* arena, size_t size);

void Arena_Clear(MemoryArena* arena);

TempMemory BeginTempMemory(MemoryArena* arena);
void EndTempMemory(TempMemory temp_mem);

#endif