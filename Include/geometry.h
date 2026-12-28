#pragma once

#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <defines.h>


typedef union vertex_buffer {
    u32 id;
    struct {
        u32 gl_id : 1;
        u32 dynamic : 1;
    };
} vert_buf_t;

typedef union element_buffer {
    u32 id;
    struct {
        u32 gl_id : 31;
        u32 dynamic : 1;
    };
} elem_buf_t;

typedef struct vertex_array_element {
    u32 count;
    union {
        i32 type;
        struct {
            u32 gl_type : 31;
            u32 normalized : 1;
        };
    };
} vert_elem_t;

typedef struct vertex_array {
    u32 id;
    u32 stride;
    u32 count;
    u32 capacity;
    vert_elem_t* elems;
} vert_array_t;

vert_buf_t new_vertex_buffer(const bool dynamic, const void* vertices, const u32 size);
void del_vertex_buffer(vert_buf_t* vb);
void bind_vertex_buffer(vert_buf_t vb);
void unbind_vertex_buffer(void);

elem_buf_t new_element_buffer(const bool dynamic, const void* indices, const u32 size);
void bind_element_buffer(elem_buf_t eb);
void unbind_element_buffer(void);

vert_array_t* new_vertex_array(u32 capacity);
void del_vertex_array(vert_array_t* va);
void bind_vertex_array(vert_array_t* va);
void unbind_vertex_array(void);

void vertex_array_push_u8(vert_array_t* va, const u32 count); 
void vertex_array_push_f32(vert_array_t* va, const u32 count); 
void vertex_array_push_u32(vert_array_t* va, const u32 count);
void vertex_array_set_attributes(vert_array_t* va, vert_buf_t vb); 

typedef enum mesh_tag : u16 {
    RECT_MESH,
    __MESH_TAGS__,
} mesh_tag_t;

#define DYNAMIC_MESH (__MESH_TAGS__)

typedef struct mesh_metadata {
    vert_array_t* va;
    vert_buf_t vb;
    mesh_tag_t tag;

    u16 alignment;
} mesh_metadata_t, static_mesh_t;

typedef struct dynamic_mesh {
    mesh_metadata_t metadata;
    elem_buf_t eb;
        
    u32 index_count;
    u32 index_capacity;
    u32* indices;
    
    u32 vertex_count;
    u32 vertex_capacity;
    f32* vertex_data;
} dynamic_mesh_t, mesh_t;

typedef struct mesh_cache {
    struct {
        static_mesh_t meshes[__MESH_TAGS__];    
        elem_buf_t eb;
    } statics;
    struct {
        dynamic_mesh_t* meshes;
        u32 count;
        u32 capacity;
    } dynamics;
} mesh_cache_t;

#define MESH_2D             (1ull << 0)
#define MESH_3D             (1ull << 1)
#define MESH_UV0            (1ull << 2)
#define MESH_UV1            (1ull << 3)
#define MESH_TEX_IDX        (1ull << 4)
#define MESH_COLOR          (1ull << 5)
#define MESH_NORM           (1ull << 6)
#define MESH_EB             (1ull << 7)



#endif // GEOMETRY_H
