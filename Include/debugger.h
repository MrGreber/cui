#pragma once

#ifndef DEBUG_H
#define DEBUG_H
#include <defines.h>

typedef enum error_level {
    __DEBUG__ = 0,
    __WARN__,
    __ERROR__,
    __FATAL__
} error_level_t;

typedef enum error_code {
    ERR_NONE = 0,
    ERR_INVALID_PARAM,
    ERR_FILE_OPEN,
    ERR_FILE_READ,
    ERR_HEAP_ALLOC,
    ERR_HEAP_REALLOC,
    ERR_OPENGL,
    ERR_SHADER,
    ERR_GEOMETRY,
} error_code_t;

typedef struct error_frame {
    error_level_t level;
    error_code_t code;
    const char* function;
    const char* file;
    u32 line;
    char message[256];
} error_frame_t;

void debugger_push_error(
    const error_level_t level, 
    const error_code_t code, 
    const char* function, 
    const char* file, 
    const u32 line, 
    const char* format, ...
);

u8 debugger_depth(void);
error_frame_t* debugger_catch(void);
void debugger_clear(void);
void debugger_dump(void);

void new_debugger(const char* path);
void close_debugger(void);

#define logDebug(code, fmt, ...) \
    debugger_push_error(__DEBUG__, code, __func__, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define logWarn(code, fmt, ...) \
    debugger_push_error(__WARN__, code, __func__, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define logError(code, fmt, ...) \
    debugger_push_error(__ERROR__, code, __func__, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define logFatal(code, fmt, ...) \
    debugger_push_error(__FATAL__, code, __func__, __FILE__, __LINE__, fmt, ##__VA_ARGS__)


// void glClearError(void);
const char* glGetErrorString(u32 err);

#endif // DEBUG_H
