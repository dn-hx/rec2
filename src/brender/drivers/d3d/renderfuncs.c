#include "renderfuncs.h"

#include "backend.h"
#include "match.h"

// FUNCTION: D3D 0x10007030
void C2_HOOK_CDECL FUN_10007030(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb4);
    QUEUE_RENDER_STATE(9, 2);
    QUEUE_RENDER_STATE(0x15, 2);
}

// FUNCTION: D3D 0x10007080
void C2_HOOK_CDECL FUN_10007080(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb0);
    QUEUE_RENDER_STATE(0x15, gINT_1001bbf0);
    QUEUE_RENDER_STATE(4, 0);
}

// FUNCTION: D3D 0x100070e0
void C2_HOOK_CDECL FUN_100070e0(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb0);
    QUEUE_RENDER_STATE(0x15, gINT_1001bbf0);
    /* FIXME: different relative to d3d.bdd */
    if (gRegister_flags & 8) {
        QUEUE_RENDER_STATE(2, 1);
    }
}

/* Queues one textured vertex */
#ifndef _WIN32
extern int gRec2_tri_counter;
extern int gRec2_bad_counter;
#define REC2_COUNT_TRI() (gRec2_tri_counter += 1)
#define REC2_COUNT_BAD() (gRec2_bad_counter += 1)
extern int gRec2_cur_track;
extern float gRec2_track_mm[128][6];
static void Rec2Track(const brp_vertex* v)
{
    if (gRec2_cur_track >= 0) {
        float* mm = gRec2_track_mm[gRec2_cur_track];
        float x = v->comp_f[C_SX], y = v->comp_f[C_SY], z = v->comp_f[C_SZ] / 65536.f;

        if (mm[0] > mm[1]) { mm[0] = x; mm[1] = x; mm[2] = y; mm[3] = y; mm[4] = z; mm[5] = z; }
        mm[0] = x < mm[0] ? x : mm[0]; mm[1] = x > mm[1] ? x : mm[1];
        mm[2] = y < mm[2] ? y : mm[2]; mm[3] = y > mm[3] ? y : mm[3];
        mm[4] = z < mm[4] ? z : mm[4]; mm[5] = z > mm[5] ? z : mm[5];
    }
}
#else
#define REC2_COUNT_TRI() ((void)0)
#define REC2_COUNT_BAD() ((void)0)
#define Rec2Track(V) ((void)0)
#endif

static void Rec2CheckVertex(const brp_vertex* v)
{
    float sx = v->comp_f[C_SX], sy = v->comp_f[C_SY], sz = v->comp_f[C_SZ] / 65536.f, w = v->comp_f[C_W];

    if (!(sx > -4000.f && sx < 4000.f) || !(sy > -4000.f && sy < 4000.f) || !(sz >= 0.f && sz <= 1.f) || !(w > 1e-6f && w < 1e6f)) {
        REC2_COUNT_BAD();
    }
}

static void QueueTexturedVertex(const brp_vertex* v, br_uint_32 colour) {
    Rec2CheckVertex(v);
    Rec2Track(v);
    gQueued_vertices_indices[gCount_queued_vertices_indices] = (WORD)gCount_queued_vertices;
    gQueued_vertices[gCount_queued_vertices].sx = v->comp_f[C_SX];
    gQueued_vertices[gCount_queued_vertices].sy = v->comp_f[C_SY];
    gQueued_vertices[gCount_queued_vertices].sz = v->comp_f[C_SZ] / 65536.f;
    gQueued_vertices[gCount_queued_vertices].tu = v->comp_f[C_U];
    gQueued_vertices[gCount_queued_vertices].tv = v->comp_f[C_V];
    gQueued_vertices[gCount_queued_vertices].rhw = 1.f / v->comp_f[C_W];
    gQueued_vertices[gCount_queued_vertices].color = colour;
    gQueued_vertices[gCount_queued_vertices].specular = 0;
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;
}

#define PACK_VERTEX_COLOUR(V) (((((br_uint_32)(V)->comp_i[C_R] << 8) | (br_uint_32)(V)->comp_i[C_G]) << 8) | (br_uint_32)(V)->comp_i[C_B])

// FUNCTION: D3D 0x10007690
void C2_HOOK_CDECL FUN_10007690(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    REC2_COUNT_TRI();
    gINT_1001bbc4 += 1;
    QueueTexturedVertex(v0, PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8);
    QueueTexturedVertex(v1, PACK_VERTEX_COLOUR(v1) | gCOLOUR_100156e8);
    QueueTexturedVertex(v2, PACK_VERTEX_COLOUR(v2) | gCOLOUR_100156e8);
    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x10007850
void C2_HOOK_CDECL FUN_10007850(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    br_uint_32 colour;
    REC2_COUNT_TRI();

    gINT_1001bbc4 += 1;
    /* flat shading: the colour of the first vertex is used for the whole triangle */
    colour = PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8;
    QueueTexturedVertex(v0, colour);
    QueueTexturedVertex(v1, colour);
    QueueTexturedVertex(v2, colour);
    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x10007a00
void C2_HOOK_CDECL FUN_10007a00(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    REC2_COUNT_TRI();
    gINT_1001bbc4 += 1;
    gQueued_vertices_indices[gCount_queued_vertices_indices] = gCount_queued_vertices;
    gQueued_vertices[gCount_queued_vertices].sx = v0->comp_f[C_SX];
    gQueued_vertices[gCount_queued_vertices].sy = v0->comp_f[C_SY];
    gQueued_vertices[gCount_queued_vertices].sz = v0->comp_f[C_SZ] / 65536.f;
    gQueued_vertices[gCount_queued_vertices].tu = v0->comp_f[C_U];
    gQueued_vertices[gCount_queued_vertices].tv = v0->comp_f[C_V];
    gQueued_vertices[gCount_queued_vertices].rhw = 1.f / v0->comp_f[C_W];
    gQueued_vertices[gCount_queued_vertices].color = gCOLOUR_100156e8 | 0xffffff;
    gQueued_vertices[gCount_queued_vertices].specular = 0;
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;

    gQueued_vertices_indices[gCount_queued_vertices_indices] = gCount_queued_vertices;
    gQueued_vertices[gCount_queued_vertices].sx = v1->comp_f[C_SX];
    gQueued_vertices[gCount_queued_vertices].sy = v1->comp_f[C_SY];
    gQueued_vertices[gCount_queued_vertices].sz = v1->comp_f[C_SZ] / 65536.f;
    gQueued_vertices[gCount_queued_vertices].tu = v1->comp_f[C_U];
    gQueued_vertices[gCount_queued_vertices].tv = v1->comp_f[C_V];
    gQueued_vertices[gCount_queued_vertices].rhw = 1.f / v1->comp_f[C_W];
    gQueued_vertices[gCount_queued_vertices].color = gCOLOUR_100156e8 | 0xffffff;
    gQueued_vertices[gCount_queued_vertices].specular = 0;
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;

    gQueued_vertices[gCount_queued_vertices].sx = v2->comp_f[C_SX];
    gQueued_vertices[gCount_queued_vertices].sy = v2->comp_f[C_SY];
    gQueued_vertices[gCount_queued_vertices].sz = v2->comp_f[C_SZ] / 65536.f;
    gQueued_vertices[gCount_queued_vertices].tu = v2->comp_f[C_U];
    gQueued_vertices[gCount_queued_vertices].tv = v2->comp_f[C_V];
    gQueued_vertices[gCount_queued_vertices].rhw = 1.f / v2->comp_f[C_W];
    gQueued_vertices[gCount_queued_vertices].color = gCOLOUR_100156e8 | 0xffffff;
    gQueued_vertices[gCount_queued_vertices].specular = 0;
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;

    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

/* Queues one untextured vertex: the texture coordinates are the screen position scaled by 1/16 */
static void QueueColouredVertex(const brp_vertex* v, br_uint_32 colour) {
    Rec2CheckVertex(v);
    Rec2Track(v);

    gQueued_vertices_indices[gCount_queued_vertices_indices] = (WORD)gCount_queued_vertices;
    gQueued_vertices[gCount_queued_vertices].sx = v->comp_f[C_SX];
    gQueued_vertices[gCount_queued_vertices].sy = v->comp_f[C_SY];
    gQueued_vertices[gCount_queued_vertices].sz = v->comp_f[C_SZ] / 65536.f;
    gQueued_vertices[gCount_queued_vertices].rhw = 1.f / v->comp_f[C_W];
    gQueued_vertices[gCount_queued_vertices].color = colour;
    gQueued_vertices[gCount_queued_vertices].specular = 0;
    gQueued_vertices[gCount_queued_vertices].tu = (float)(gQueued_vertices[gCount_queued_vertices].sx * 0.0625);
    gQueued_vertices[gCount_queued_vertices].tv = (float)(gQueued_vertices[gCount_queued_vertices].sy * 0.0625);
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;
}


// FUNCTION: D3D 0x10007ba0
void C2_HOOK_CDECL FUN_10007ba0(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    REC2_COUNT_TRI();
    gINT_1001bbc4 += 1;
    QueueColouredVertex(v0, PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8);
    QueueColouredVertex(v1, PACK_VERTEX_COLOUR(v1) | gCOLOUR_100156e8);
    QueueColouredVertex(v2, PACK_VERTEX_COLOUR(v2) | gCOLOUR_100156e8);
    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x10007da0
void C2_HOOK_CDECL FUN_10007da0(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    br_uint_32 colour;
    REC2_COUNT_TRI();

    gINT_1001bbc4 += 1;
    /* flat shading: the colour of the first vertex is used for the whole triangle */
    colour = PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8;
    QueueColouredVertex(v0, colour);
    QueueColouredVertex(v1, colour);
    QueueColouredVertex(v2, colour);
    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

/* The l15/p15 primitive blocks share one terminal renderer per primitive type.
 * The textured variants convert U/V (convert_mask_f bits 8/9); the non-textured
 * ones do not, matching the split between QueueTexturedVertex/QueueColouredVertex. */
static br_boolean BlockIsTextured(const brp_block* block) {
    return (block->convert_mask_f & 0x300) == 0x300;
}

// FUNCTION: D3D 0x10007f80
void C2_HOOK_CDECL LineRender_d3d(brp_block* block, brp_vertex* v0, brp_vertex* v1) {
    gINT_1001bbc4 += 1;
    if (BlockIsTextured(block)) {
        QueueTexturedVertex(v0, PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8);
        QueueTexturedVertex(v1, PACK_VERTEX_COLOUR(v1) | gCOLOUR_100156e8);
    } else {
        QueueColouredVertex(v0, PACK_VERTEX_COLOUR(v0) | gCOLOUR_100156e8);
        QueueColouredVertex(v1, PACK_VERTEX_COLOUR(v1) | gCOLOUR_100156e8);
    }
    gPrimitive_type = D3DPT_LINELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x100080e0
void C2_HOOK_CDECL PointRender_d3d_RGB_555(brp_block* block, brp_vertex* vertex) {
    gINT_1001bbc4 += 1;
    if (BlockIsTextured(block)) {
        QueueTexturedVertex(vertex, PACK_VERTEX_COLOUR(vertex) | gCOLOUR_100156e8);
    } else {
        QueueColouredVertex(vertex, PACK_VERTEX_COLOUR(vertex) | gCOLOUR_100156e8);
    }
    gPrimitive_type = D3DPT_POINTLIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}
