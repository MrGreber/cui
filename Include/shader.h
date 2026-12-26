#pragma once

#ifndef SHADER_H
#define SHADER_H
#include <defines.h>

typedef struct uniform_hashmap uniform_map_t;

typedef enum shader_tag : u8 {
    COMP_SHADER,
    FONT_SHADER,
    RECT_SHADER,
    __SHADER_TAGS__,
} shader_tag_t;

typedef u32 shader_id_t;

typedef struct shader {
    uniform_map_t* map;
    shader_id_t id;
} shader_t;

typedef struct shader_cache {
    uniform_map_t* map;
    shader_t shaders[__SHADER_TAGS__];
} shader_cache_t;

bool new_shader_cache(shader_cache_t* cache);
void del_shader_cache(shader_cache_t* cache);<F3>
void unbind_shader(uniform_map_t* map);

bool set_mat4_array_uniform(shader_t* shader, const char* name, const u32 count, const bool transpose, const f32* elements);
__forceinline bool set_mat4_uniform(shader_t* shader, const char* name, bool transpose, const f32* elements) {
    return set_mat4_array_uniform(shader, name, 1, transpose, elements);
}

bool set_float_uniform(shader_t* shader, const char* name, const f32 value);

bool set_vec2_array_uniform(shader_t* shader, const char* name, const u32 count, const f32* elements);
__forceinline bool set_vec2_uniform(shader_t* shader, const char* name, const f32* elements) {
    return set_vec2_array_uniform(shader, name, 1, elements);
}

bool set_vec4_array_uniform(shader_t* shader, const char* name, const u32 count, const f32* elements);
__forceinline bool set_vec4_uniform(shader_t* shader, const char* name, const f32* elements) {
    return set_vec4_array_uniform(shader, name, 1, elements);
}

#endif // SHADER_H
