#pragma once

#ifndef DEFINES_H
#define DEFINES_H

#include <stdbool.h>
#include <stdint.h>

#define wchar wchar_t
#define byte uint8_t
#define u8 uint8_t
#define i8 int8_t

#define u16 uint16_t
#define i16 int16_t

#define u32 uint32_t
#define i32 int32_t

#define u64 uint64_t
#define i64 int64_t

#define f32 float
#define f64 double

#define uptr uintptr_t
#define iptr intptr_t

#if defined(_WIN32) || defined(_WIN64)
#define WINDOWS
#define finline __forceinline
#define char_t wchar_t
#elif defined(__linux__)
#define LINUX
#define finline inline
#define char_t char
#else
#error "Unknown/Unsupported operating system"
#endif

#ifndef NULL
#define NULL (void*)0
#endif

#endif // DEFINES_H

