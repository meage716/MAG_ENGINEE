// Arena bellegi: Arena_Init / Arena_PushSize_ / gecici bellek (BeginTempMemory, EndTempMemory). Durum tutmaz.
#include "memory.h"

static inline size_t AlignSize(size_t size, size_t alignment) {
    // 10 + 15 = 25. 25 & ~15 = 25 & 0xFFFFFFF0 = 16.
    return (size + (alignment - 1)) & ~(alignment - 1);
}

void Arena_Init(MemoryArena* arena, void* base_memory, size_t size) {
    arena->base = (uint8_t*)base_memory;
    arena->size = size;
    arena->used = 0;
    arena->temp_count = 0;
}

void* Arena_PushSize_(MemoryArena* arena, size_t size) {
    size_t aligned_size = AlignSize(size, 16);

    // Out of Memory
    if (arena->used + aligned_size > arena->size) {
        // T Logging sistemi eklenecek. Şimdilik NULL dön.
        // kritik bir hata ise assert() tetiklenmeli.
        return NULL;
    }

    void* result = arena->base + arena->used;
    arena->used += aligned_size;

    uint8_t* ptr = (uint8_t*)result;
    for (size_t i = 0; i < aligned_size; ++i) {
        ptr[i] = 0;
    }

    return result;
}

void Arena_Clear(MemoryArena* arena) {
    arena->used = 0;
}

TempMemory BeginTempMemory(MemoryArena* arena) {
    TempMemory result;
    result.arena = arena;
    result.used_at_start = arena->used;
    arena->temp_count++;
    return result;
}

void EndTempMemory(TempMemory temp_mem) {
    MemoryArena* arena = temp_mem.arena;
    if (arena->used >= temp_mem.used_at_start) {
        arena->used = temp_mem.used_at_start;
    }
    arena->temp_count--;
}