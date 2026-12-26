#pragma once

#ifndef UTILS_H
#define UTILS_H

#include <defines.h>

byte* map_file(const char* path, u64* size);
#if defined(WINDOWS)
void unmap_file(void* buffer);
#else
void unmap_file(void* buffer, u64 size);
#endif

typedef enum memory_tag {
    MEMTAG_BYTE,
    MEMTAG_SHADER,
    MEMTAG_VERTEX_ARRAY,
    MEMTAG_VERTEX_ARRAY_ELEMENT,
    __MEMTAG_TAGS__
} mem_tag_t;

#define MEM_FLAG_IS_ZERO (1u << 0)

void* tag_malloc(u64 size, mem_tag_t tag, u32 flags);
void* tag_realloc(void* addr, u64 size);
void tag_free(void* addr);

__forceinline u32 __closest_pow2(u32 n) {
    if (n == 0) return 1;
    n++;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n++;
    return n;
}

#endif // UTILS_H

