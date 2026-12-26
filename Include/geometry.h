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

typedef enum mesh_tag : u16 {
    RECT_MESH = 0,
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
        
    u32 indices_count;
    u32 indices_capacity;
    u32* indices;
    
    u32 vertices_count;
    u32 vertices_capacity;
    f32* vertices;
} dynamic_mesh_t, mesh_t;




#endif // GEOMETRY_H
