#include <geometry.h>
#include <debugger.h>
#include <utils.h>

#include <glad.h>

vert_buf_t new_vertex_buffer(const bool dynamic, const void* vertices, const u32 size) {
    vert_buf_t vb = { 0 };
    u32 id;
    glGenBuffers(1, &id);

    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to allocate vertex buffer, with error:\n%s", glGetErrorString(err));
        return (vert_buf_t){ 0 };
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, id);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to bind vertex buffer, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }
    glBufferData(GL_ARRAY_BUFFER, size, vertices, dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to initialize vertex buffer, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }

    vb.id = id;
    vb.dynamic = dynamic;
    return vb;
cleanup:
    glDeleteBuffers(1, &id);
    return (vert_buf_t){ 0 };
}

void del_vertex_buffer(vert_buf_t* vb) {
    const u32 id = vb->gl_id;
    glDeleteBuffers(1, &id);
    vb->gl_id = 0;
}

void bind_vertex_buffer(vert_buf_t vb) {
    glBindBuffer(GL_ARRAY_BUFFER, vb.gl_id);
}
void unbind_vertex_buffer(void) {
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


elem_buf_t new_element_buffer(const bool dynamic, const void* indices, const u32 size) {
    elem_buf_t eb = { 0 };
    u32 id;
    glGenBuffers(1, &id);

    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to allocate vertex buffer, with error:\n%s", glGetErrorString(err));
        return (elem_buf_t){ 0 };
    }
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to bind vertex buffer, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, indices, dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        logError(ERR_OPENGL, "Failed to initialize vertex buffer, with error:\n%s", glGetErrorString(err));
        goto cleanup;
    }

    eb.id = id;
    eb.dynamic = dynamic;
    return eb;
cleanup:
    glDeleteBuffers(1, &id);
    return (elem_buf_t){ 0 };
}

void del_element_buffer(elem_buf_t* eb) {
    const u32 id = eb->gl_id;
    glDeleteBuffers(1, &id);
    eb->gl_id = 0;
}

void bind_element_buffer(elem_buf_t eb) {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eb.gl_id);
}
void unbind_element_buffer(void) {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}


vert_array_t* new_vertex_array(u32 capacity) {
    capacity = __closest_pow2(capacity);
    
    vert_array_t* va = tag_malloc(sizeof(vert_array_t), MEMTAG_VERTEX_ARRAY, 0);
    if (!va) {
        logError(ERR_GEOMETRY, "Failed to allocate memory for vertex array.");
        return NULL;
    }

    glGenVertexArrays(1, &va->id);
    u32 err = glGetError();
    if (err != GL_NO_ERROR) {
        tag_free(va);
        logError(ERR_GEOMETRY, "Failed to allocate memory for vertex array.");
        return NULL;
    }

    va->elems = tag_malloc(sizeof(vert_elem_t) * capacity, MEMTAG_VERTEX_ARRAY_ELEMENT, 0);
    if (!va->elems) {
        tag_free(va);
        glDeleteVertexArrays(1, &va->id);
        logError(ERR_GEOMETRY, "Failed to allocate memory for vertex array items.");
        return NULL;
    }

    va->count = 0;
    va->stride = 0 ;
    va->capacity = capacity;
    return va;
}

void del_vertex_array(vert_array_t* va) {
    if (!va) return;

    glDeleteVertexArrays(1, &va->id);
    glBindVertexArray(0);

    tag_free(va->elems);
    tag_free(va);
}

void bind_vertex_array(vert_array_t* va) {
    glBindVertexArray(va->id);
}

void unbind_vertex_array(void) {
    glBindVertexArray(0);
}


static bool resize_vertex_array(vert_array_t* va) { 
    if (va->capacity >= (1u << 31)) {
        logFatal(ERR_GEOMETRY, "Reached maximum memory capacity for vertex array items.");
        return false;
    }

    u32 new_capacity = va->capacity << 1;
    vert_elem_t* items = tag_realloc(va->elems, new_capacity * sizeof(vert_elem_t));
    if (!items) {
        logError(ERR_GEOMETRY, "Failed to reallocate memory for vertex array items.");
        return false;
    }
        
    va->elems = items;
    va->capacity = new_capacity;
    return true;
}


void vertex_array_push_f32(vert_array_t* va, const u32 count) {
    if (!va || !count) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter %s.", !va ? "'va' is 0x0" : "'count' is 0");
        return;
    }

    if (va->count >= va->capacity && !resize_vertex_array(va)) {
        logError(ERR_GEOMETRY, "Failed to resize vertex array.");
        return;
    }

    vert_elem_t* elem = &va->elems[va->count++];
    elem->count = count;
    elem->gl_type = GL_FLOAT;
    elem->normalized = false;
    va->stride += sizeof(f32) * count;
}

void vertex_array_push_u32(vert_array_t* va, const u32 count) {
    if (!va || !count) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter %s.", !va ? "'va' is 0x0" : "'count' is 0");
        return;
    }

    if (va->count >= va->capacity && !resize_vertex_array(va)) {
        logError(ERR_GEOMETRY, "Failed to resize vertex array.");
        return;
    }

    vert_elem_t* elem = &va->elems[va->count++];
    elem->count = count;
    elem->gl_type = GL_UNSIGNED_INT;
    elem->normalized = false;
    va->stride += sizeof(u32) * count;
}

void vertex_array_push_u8(vert_array_t* va, const u32 count) {
    if (!va || !count) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter %s.", !va ? "'va' is 0x0" : "'count' is 0");
        return;
    }

    if (va->count >= va->capacity && !resize_vertex_array(va)) {
        logError(ERR_GEOMETRY, "Failed to resize vertex array.");
        return;
    }

    vert_elem_t* elem = &va->elems[va->count++];
    elem->count = count;
    elem->gl_type = GL_UNSIGNED_BYTE;
    elem->normalized = false;
    va->stride += sizeof(u32) * count;
}

__forceinline u32 glSizeOf(u32 gl_type) {
    switch (gl_type) {
        case GL_FLOAT:
        case GL_UNSIGNED_INT: return 4;
        case GL_UNSIGNED_BYTE: return 1;
        default: return 0;
    }
}

void vertex_array_set_attributes(vert_array_t* va, vert_buf_t vb) {
    if (!va || !vb.id) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter %s.", !va ? "'va' is 0x0" : "'vb' is 0");
        return;
    }
    
    bind_vertex_array(va);
    bind_vertex_buffer(vb);

    vert_elem_t* elements = va->elems;
    u32 offset = 0;
    for (u32 i = 0; i < va->count; i++) {
        vert_elem_t* elem = &elements[i];
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(
            i,
            elem->count,
            elem->gl_type,
            elem->normalized,
            va->stride,
            (const void*)(u64)offset
        );
        offset += elem->count * glSizeOf(elem->gl_type);
    }
}


const static char* static_mesh_labels[__MESH_TAGS__] = {
    [RECT_MESH] = "rectangle",
};

struct mesh_range {
    struct { u32 offset, count; } vertex;
    struct { u32 offset, count; } index;
    u64 attributes;
};

const static struct mesh_range mesh_range_table[__MESH_TAGS__] = {
    {
        0, 16, 0, 6, 
        MESH_2D | MESH_UV0 | MESH_EB 
    },
};

const static struct { 
    u64 attribute; 
    u32 count; 
} mesh_attribute_table[] = {
    { MESH_2D, 2 },
    { MESH_3D, 3 },
    { MESH_UV0, 2 },
    { MESH_UV1, 2 },
    { MESH_TEX_IDX, 1 },
    { MESH_COLOR, 4 },
    { MESH_NORM, 3 }
};

#include "mesh.h"

static static_mesh_t* new_static_mesh(mesh_cache_t* cache, mesh_tag_t tag) {
    static_mesh_t* mesh = &cache->statics.meshes[tag];
    if (mesh->va) return mesh;

    mesh->va = new_vertex_array(2);
    if (!mesh->va) {
        logFatal(ERR_GEOMETRY, "Failed to create vertex array for static mesh %s.", static_mesh_labels[tag]);
        goto cleanup;
    }
    
    __auto_type range = &mesh_range_table[tag];
    for (u32 i = 0; i < sizeof(mesh_attribute_table) / sizeof(mesh_attribute_table[0]); i++) {
        if (range->attributes & (1ull << i)) {
            vertex_array_push_f32(mesh->va, mesh_attribute_table[i].count);
        }
    }
    
    f32* vertices = (f32*)__vertices + range->vertex.offset;
    u32 count = range->vertex.count;
    mesh->vb = new_vertex_buffer(false, vertices, count * sizeof(f32));
    if (mesh->vb.id) {
        logFatal(ERR_GEOMETRY, "Failed to create vertex buffer for static mesh %s.", static_mesh_labels[tag]);
        goto cleanup;
    }
    bind_vertex_array(mesh->va);
    bind_vertex_buffer(mesh->vb);
    vertex_array_set_attributes(mesh->va, mesh->vb);
    if (!cache->statics.eb.id) {
        cache->statics.eb = new_element_buffer(false, __indices, sizeof(__indices));
        if (!cache->statics.eb.id) {
            logFatal(ERR_GEOMETRY, "Failed to creat element buffer for static mesh %s.", static_mesh_labels[tag]);
            goto cleanup;
        }
    }
    mesh->tag = tag;
    return mesh;
cleanup:
    for (tag = RECT_MESH; tag < __MESH_TAGS__; tag++) {
        static_mesh_t* mesh = &cache->statics.meshes[tag];
        if (mesh->vb.id) {
            del_vertex_array(mesh->va);
            del_vertex_buffer(&mesh->vb);
        }
    }
    if (cache->statics.eb.id) del_element_buffer(&cache->statics.eb);
    return NULL;
}


//static dynamic_mesh_t* 
