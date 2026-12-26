#include <shader.h>

#include <debugger.h>
#include <utils.h>

#include <rapidhash.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glad.h>


static u32 compile_shader(const char* path, const u32 type) {
    if (!path) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter 'path' is 0x0.");
        return 0;
    }

    u64 size;
    byte* data = map_file(path, &size);
    if (!data) {
        logError(ERR_FILE_READ, "Failed to read shader %s contant.", path);
        return 0;
    }
    
    u32 id = glCreateShader(type);
    if (!id) {
        logFatal(ERR_OPENGL, "Failed to create shader %s with error:\n%s", path, glGetErrorString(glGetError()));
        return 0;
    }
    
    glShaderSource(id, 1, (const GLchar**)&data, &(i32){ size });
    unmap_file(data);
    data = NULL;
    u32 err = glGetError(); 
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to load shader %s contant, with error:\n%s", path, glGetErrorString(err));
        return 0;
    }

    glCompileShader(id);
    err = glGetError(); 
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to compile shader %s, with error:\n%s", path, glGetErrorString(err));
        goto cleanup;
    }
    
    i32 compiled;
    glGetShaderiv(id, GL_COMPILE_STATUS, &compiled);
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to get shader %s compilation status, with error:\n%s", path, glGetErrorString(err));
        goto cleanup;
    }
    if (!compiled) {
        i32 length;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
        if (length > 0) {
            char* msg = malloc((u64)length);
            if (msg) {
                glGetShaderInfoLog(id, length, NULL, msg);
                logFatal(ERR_OPENGL, "Failed to link shader with error:\n%s", msg);
                free(msg);
            }
        }
        goto cleanup;
    }
    
    return id;
cleanup:
    glDeleteShader(id);
    return 0;
}


static shader_id_t link_shaders(const char* vertex_path, const char* fragment_path) {
    const u32 vert_id = compile_shader(vertex_path, GL_VERTEX_SHADER);
    const u32 frag_id = compile_shader(fragment_path, GL_FRAGMENT_SHADER);
    if (!vert_id || !frag_id) {
        logWarn(ERR_OPENGL, "Failed to compile %s shader.", !vert_id ? "vertex" : "fragment");
        goto cleanup;
    }

    const shader_id_t id = glCreateProgram();
    if (!id) {
        logFatal(ERR_OPENGL, "Failed to create shader program, with error:\n%s", glGetErrorString(glGetError()));
        goto cleanup;
    }
    
    glAttachShader(id, vert_id);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        glDeleteProgram(id);
        logFatal(ERR_OPENGL, "Failed attach vertex shader, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }

    glAttachShader(id, frag_id);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        glDeleteProgram(id);
        logFatal(ERR_OPENGL, "Failed attach fragment shader, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }

    i32 linked;
    glGetProgramiv(id, GL_LINK_STATUS, &linked);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        glDeleteProgram(id);
        logFatal(ERR_OPENGL, "Failed to get shader linking status, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }
    if (!linked) {
        i32 length;
        glGetProgramiv(id, GL_INFO_LOG_LENGTH, &length);
        if (length > 0) {
            char* msg = malloc((u64)length);
            if (msg) {
                glGetProgramInfoLog(id, length, NULL, msg);
                logFatal(ERR_OPENGL, "Failed to link shader with error:\n%s", msg);
                free(msg);
            }
        }
        goto cleanup;
    }

    glDeleteShader(vert_id);
    glDeleteShader(frag_id);
    return id;
cleanup:
    if (vert_id) glDeleteShader(vert_id);
    if (frag_id) glDeleteShader(frag_id);
    return 0;
}

#define SHADER_DIR __DIR__"\\Shader\\"
static struct {
    char* vertex;
    char* fragment;
    char* label;
} shader_paths[__SHADER_TAGS__] = {
    {SHADER_DIR"__comp__.vert", SHADER_DIR"__comp__.frag", "COMP"},
    {SHADER_DIR"__text__.vert", SHADER_DIR"__text__.frag", "TEXT"},
    {SHADER_DIR"__rect__.vert", SHADER_DIR"__rect__.frag", "RECT"}
};

typedef struct uniform {
    u64 hash;
    i32 location;
    u8 psl;
    shader_tag_t tag;
} uniform_t;

typedef struct uniform_hashmap {
    void* shader_base;

    uniform_t* uniforms;
    u32 count;
    u32 capacity;

    shader_tag_t binded;
} uniform_map_t;

#define INVALID_SHADER (__SHADER_TAGS__)
bool new_shader_cache(shader_cache_t* cache) {
    printf(
        "Jerking off shader\n"
        "------------------\n"
    );

    uniform_map_t* map = tag_malloc(sizeof(uniform_map_t), MEMTAG_SHADER, 0);
    if (!map) {
        logError(ERR_HEAP_ALLOC, "Failed to allocate memory for uniforms hashmap.");
        return false;
    }
    map->shader_base = cache->shaders;
    map->capacity = 32;
    map->count = 0;
    map->binded = INVALID_SHADER;
    map->uniforms = tag_malloc(sizeof(uniform_t) * 32, MEMTAG_SHADER, MEM_FLAG_IS_ZERO);
    if (!map->uniforms) {
        tag_free(map);
        logError(ERR_HEAP_ALLOC, "Failed to allocate memory for uniforms hsahmap slots.");
        return false;
    }
    cache->map = map;
    

    for (u32 tag = 0; tag < __SHADER_TAGS__; tag++) {
        __auto_type* entry = &shader_paths[tag];
        const char* vertex_path = entry->vertex;
        const char* fragment_path = entry->fragment;
        const char* tag_label = entry->label;
        
        shader_id_t id = link_shaders(vertex_path, fragment_path);
        if (!id) {
            tag_free(map->uniforms);
            tag_free(map);
            for (u32 i = 0; i < tag; i++) {
                shader_t* shader = &cache->shaders[i];
                glDeleteShader(shader->id);
                memset(shader, 0, sizeof(shader_t));
            }
            logFatal(ERR_SHADER, "Failed to jerk off shaders.");
            return false;
        }
        cache->shaders[tag] = (shader_t){
           .id = id,
           .map = cache->map
        };

        printf("[%u/%u] Jerked off %s shader\n", tag + 1, __SHADER_TAGS__, tag_label);
    }

    return true;    
}

void del_shader_cache(shader_cache_t* cache) {
    tag_free(cache->map->uniforms);
    tag_free(cache->map);

    for (u32 i = 0; i < __SHADER_TAGS__; i++) {
        shader_t* shader = &cache->shaders[i];
        glDeleteShader(shader->id);
        memset(shader, 0, sizeof(shader_t));
    }
}

static bool uniform_map_resize(uniform_map_t* map) {
    if (map->capacity >= (1u << 31)) {
        logFatal(ERR_HEAP_REALLOC, "Reached maximum memory capacity for uniforms hashmap.");
        return false;
    }
    const u32 new_capacity = map->capacity << 1;
    const u32 new_mask = new_capacity - 1;

    uniform_t* new_uniforms = tag_malloc(new_capacity * sizeof(uniform_t), MEMTAG_SHADER, MEM_FLAG_IS_ZERO);
    if (!new_uniforms) {
        logFatal(ERR_HEAP_ALLOC, "Failed to reallocate memory for uniforms hashmap.");
        return false;
    }

    uniform_t* old_uniforms = map->uniforms;

    uniform_t temp;
    for (u32 i = 0; i < map->capacity; i++) {
        uniform_t uniform = old_uniforms[i];
        if (!uniform.hash) continue;

        uniform.psl = 0;
        u64 index = uniform.hash & new_mask;
        while (new_uniforms[index].hash) {
            if (uniform.psl > new_uniforms[index].psl) {
                uniform_t* dst = &new_uniforms[index];
                temp = *dst;
                *dst = uniform;
                uniform = temp;
            }
            index = (index + 1) & new_mask;
            uniform.psl++;
        }
        new_uniforms[index] = uniform;
    }

    tag_free(old_uniforms);
    map->uniforms = new_uniforms;
    map->capacity = new_capacity;
    return true;
}

__forceinline shader_tag_t get_shader_tag(shader_t* shader) {
    return (shader_tag_t)((byte*)shader - (byte*)shader->map->shader_base);
}

static bool uniform_map_push(shader_t* shader, const char* name, const u32 length, const i32 location) {
    uniform_map_t* map = shader->map;
    if (map->count >= map->capacity - (map->capacity >> 2) && !uniform_map_resize(map)) {
        logError(ERR_SHADER, "Failed to resize uniforms hashmap.");
        return false;
    } 
    
    u64 mask = (u64)(map->capacity - 1);
    u64 hash = rapidhashNano(name, length);
    uniform_t* uniforms = map->uniforms;

    uniform_t temp;
    uniform_t uniform = { 
        hash, 
        location, 
        0, 
        get_shader_tag(shader)
    };
    
    u64 index = hash & mask;
    while (uniforms[index].hash) {
        if (uniform.psl > uniforms[index].psl) {
            uniform_t* dst = &uniforms[index];
            temp = *dst;
            *dst = uniform;
            uniform = temp;
        }
        index = (index + 1) & mask;
        uniform.psl++;
    }
    uniforms[index] = uniform;
    map->count++;
    return true;
}

#define INVALID_UNIFORM (-1)

static i32 uniform_map_search(shader_t* shader, const char* name, const u32 length) {
    uniform_map_t* map = shader->map;
    u64 mask = (u64)(map->capacity - 1);
    u64 hash = rapidhashNano(name, length);
    
    u8 psl = 0;
    u32 index = hash & mask;
    uniform_t* uniform = &map->uniforms[index];
    shader_tag_t tag = get_shader_tag(shader);

    while (uniform->hash && psl <= uniform->psl) {
        if (uniform->hash == hash && uniform->tag == tag) 
            return uniform->location;
        
        index = (index + 1) & mask;
        psl++;

        uniform = &map->uniforms[index];
    }

    return NULL;
}


static i32 get_uniform(shader_t* shader, const char* name) {
    const u64 length = strlen(name);

    i32 location = uniform_map_search(shader, name, length);
    if (location == INVALID_UNIFORM) {
        location = glGetUniformLocation(shader->id, name);
        if (location == -1) {
            logFatal(ERR_OPENGL, "Failed to find uniform %s.", name);
            return INVALID_UNIFORM;
        }

        if (!uniform_map_push(shader, name, length, location)) 
            return INVALID_UNIFORM;
    }

    if (shader->map->binded != get_shader_tag(shader)) {
        glUseProgram(shader->id);
    }

    return location;
}

void unbind_shader(uniform_map_t* map) {
    map->binded = INVALID_SHADER;
    glUseProgram(0);
}

bool set_mat4_array_uniform(shader_t* shader, const char* name, const u32 count, const bool transpose, const f32* elements) {
    i32 location = get_uniform(shader, name);
    if (location == INVALID_UNIFORM) return false;

    glUniformMatrix4fv(location, count, transpose, elements);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to set matrix array uniform, with error:\n%s", glGetErrorString(err));
        return false;
    }
    return true;
}

bool set_float_uniform(shader_t* shader, const char* name, const f32 value) {
    i32 location = get_uniform(shader, name);
    if (location == INVALID_UNIFORM) return false;

    glUniform1f(location, value);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to set float uniform, with error:\n%s", glGetErrorString(err));
        return false;
    }
    return true;
}


bool set_vec2_array_uniform(shader_t* shader, const char* name, const u32 count, const f32* elements) {
    i32 location = get_uniform(shader, name);
    if (location == INVALID_UNIFORM) return false;

    glUniform2fv(location, count, elements);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to set vector uniform, with error:\n%s", glGetErrorString(err));
        return false;
    }
    return true;
}

bool set_vec4_array_uniform(shader_t* shader, const char* name, const u32 count, const f32* elements) {
    i32 location = get_uniform(shader, name);
    if (location == INVALID_UNIFORM) return false;

    glUniform4fv(location, count, elements);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logFatal(ERR_OPENGL, "Failed to set vector uniform, with error:\n%s", glGetErrorString(err));
        return false;
    }
    return true;
}
