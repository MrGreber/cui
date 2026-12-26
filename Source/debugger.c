#include <debugger.h>

#include <stdio.h>
#include <stdarg.h>
#include <signal.h>
#include <stdlib.h>

#include <glad.h>

const char* glGetErrorString(u32 err) {
    switch (err) {
        case GL_NO_ERROR: return "No Error";
        case GL_INVALID_ENUM:                  return "Invalid enum";
        case GL_INVALID_VALUE:                 return "Invalid value";
        case GL_INVALID_OPERATION:             return "Invalid operation";
        case GL_STACK_OVERFLOW:                return "Stack overflow";
        case GL_STACK_UNDERFLOW:               return "Stack underflow";
        case GL_OUT_OF_MEMORY:                 return "Out of memory";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "Invalid framebuffer operation";
        default:                               return "Unknown error";    
    }
}


#define STACK_DEPTH 32
static _Thread_local error_frame_t __error_stack[STACK_DEPTH] = { 0 };
static _Thread_local u8 __stack_head = 0;
static _Thread_local u8 __stack_count = 0;
static FILE* stream = NULL;

static const char* const __error_code_strings[] = {
    [ERR_NONE]              = "None",
    [ERR_INVALID_PARAM]     = "Invalid parameter",
    [ERR_FILE_OPEN]         = "File open failure",
    [ERR_FILE_READ]         = "File read failure",
    [ERR_HEAP_ALLOC]        = "Heap allocation failure",
    [ERR_HEAP_REALLOC]      = "Heap reallocation failure",
    [ERR_OPENGL]            = "OpenGL failure",
    [ERR_SHADER]            = "Shader failure",
    [ERR_GEOMETRY]          = "Geometry failure",
};
static const char* const __error_level_strings[] = {
    [__DEBUG__] = "Debug",
    [__WARN__]  = "Warn",
    [__ERROR__] = "Error",
    [__FATAL__] = "Fatal"
};

void debugger_push_error(
    const error_level_t level, 
    const error_code_t code, 
    const char* function, 
    const char* file, 
    const u32 line, 
    const char* format, ...
) {
    error_frame_t* error = &__error_stack[__stack_head & (STACK_DEPTH - 1)];
    va_list args;
    va_start(args, format);
    if (vsnprintf(error->message, sizeof(error->message), format, args) == -1) return;
    va_end(args);

    error->file = file;
    error->line = line;
    error->code = code;
    error->level = level;
    error->function = function;
    __stack_head = (__stack_head + 1) & (STACK_DEPTH - 1);
    if (__stack_count < STACK_DEPTH) __stack_count++;
}
error_frame_t* debugger_catch(void) {
    return &__error_stack[(__stack_head - 1 + STACK_DEPTH) & (STACK_DEPTH - 1)];
}
u8 debugger_depth(void) { return __stack_count; }

void debugger_clear(void) {
    __stack_count = 0;
    __stack_head = 0;
}
static void debugger_crash_handler(int sig) {
    debugger_dump();
    fflush(stream);
    close_debugger();
    signal(sig, SIG_DFL);
    raise(sig);
}
void new_debugger(const char* path) {
    stream = fopen(path, "w");
    if (!stream) stream = stderr;
    signal(SIGSEGV, debugger_crash_handler);
    signal(SIGABRT, debugger_crash_handler);
    signal(SIGILL, debugger_crash_handler);
    signal(SIGFPE, debugger_crash_handler);
    atexit(close_debugger);
}

void close_debugger(void) {
    if (stream != stderr && stream != NULL) {
        fclose(stream);
        stream = NULL;
    }
}

void debugger_dump(void) {
    FILE* out = stream ? stream : stderr;

    for (u8 i = 0; i < __stack_count; i++) {
        const error_frame_t* error = &__error_stack[(__stack_head - __stack_count + i + STACK_DEPTH) & (STACK_DEPTH - 1)];
        fprintf(out, "%s:\n\t%s\n%s\n%s:%u - %s\n\n",
            __error_level_strings[error->level],
            __error_code_strings[error->code],
            error->message,
            error->file,
            error->line,
            error->function
        );
    }
}




