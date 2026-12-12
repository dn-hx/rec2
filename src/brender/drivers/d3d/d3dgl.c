/*
 * DirectDraw / Direct3D 5 emulation over OpenGL and SDL, for the D3D BRender driver on non-Windows hosts.
 *
 * The driver draws pre-transformed screen-space triangles (D3DTLVERTEX) through IDirect3DDevice2 and does its
 * 2D work by locking the back buffer of a DirectDraw surface. This file provides the objects behind the method
 * names declared in d3dport.h:
 *
 *   - The back buffer is a 16-bit RGB565 CPU surface ("shadow") plus an RGBA8 OpenGL framebuffer. Locking the back
 *     buffer reads the framebuffer back into the shadow only when 3D drawing happened since the last sync; writing
 *     to the shadow marks it newer, and it is uploaded before the next 3D draw or flip. Consecutive 2D operations
 *     therefore cost one readback and one upload in total.
 *   - Textures keep a CPU copy in their original 16-bit format and are converted to RGBA8 (colour key to alpha 0)
 *     when first used after a change.
 *   - The OpenGL 3.2 core profile is used, so the same code runs on Mesa and on macOS.
 */
#ifndef _WIN32

#include "d3dport.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Measurement aid (REC2_PERF=1, printed by rec2-gfx.c). Counters: 0 draw calls, 1 vertices drawn, 2 back buffer
 * read-backs, 3 back buffer uploads, 4 texture hashes, 5 texture uploads, 6 locks of the back buffer, 7 colour fills,
 * 8 KB of texture data hashed, 9 DrawIndexedPrimitive calls, 10 HUD overlay
 * locks, 11 HUD overlay rows uploaded. Times in performance counter ticks (gRec2_gl_tick_hz per second): 0 DrawIndexedPrimitive
 * in total, 1 vertex conversion, 2 make current/bind target/viewport, 3 render state (incl. texture hash/upload),
 * 4 buffer upload + draw, 5 back buffer upload, 6 back buffer read-back, 7 texture hash, 8 texture upload, 9 Flip.
 */
extern int gRec2_gl_cnt[12];                /* defined in rec2-gfx.c */
extern int Rec2GfxRacing(void);             /* rec2-gfx.c: a race is running (multisampling allowed) */
extern unsigned long long gRec2_gl_t[11];
extern unsigned long long gRec2_gl_tick_hz;
#define PERF_T() SDL_GetPerformanceCounter()
#define PERF_ADD(pIndex, pStart) (gRec2_gl_t[pIndex] += PERF_T() - (pStart))

extern int gRec2_filter; /* defined by the game (rec2-gfx.c) */
extern int gRec2_hud_overlay_window; /* set by the game while it draws the race HUD (rec2-gfx.h) */

#define D3DGL_WIDTH 640
#define OVERLAY_MARKER 0x0001u /* see overlay_lock */
#define D3DGL_HEIGHT 480
#define D3DGL_MAX_HANDLES 4096

const GUID IID_IDirectDraw2 = { 0xB3A6F3E0, 0x2B43, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
const GUID IID_IDirect3D = { 0x3BBA0080, 0x2421, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
const GUID IID_IDirect3D2 = { 0x6AAE1EC1, 0x662A, 0x11D0, { 0x88, 0x9D, 0x00, 0xAA, 0x00, 0xBB, 0xB7, 0x6A } };
const GUID IID_IDirect3DTexture2 = { 0x93281502, 0x8CF8, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
const GUID IID_IDirect3DRampDevice = { 0xF2086B20, 0x259F, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
const GUID IID_IDirect3DMMXDevice = { 0x881949A1, 0xD6F3, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
const GUID IID_IDirect3DHALDevice = { 0x84E63DE0, 0x46AA, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };

enum {
    KIND_DDRAW = 1,
    KIND_SURFACE,
    KIND_D3D,
    KIND_DEVICE,
    KIND_VIEWPORT,
    KIND_MATERIAL
};

struct d3dgl_object {
    int kind;
    int refs;

    /* surfaces and textures */
    DWORD caps;
    DWORD width;
    DWORD height;
    DDPIXELFORMAT pf;
    uint8_t* pixels;
    LONG pitch;
    int is_primary;
    int is_back;
    int is_depth;
    int is_texture;
    int has_key;
    DDCOLORKEY key;
    unsigned gl_tex;
    int gl_dirty;
    uint64_t content_hash; /* hash of pixels + format + colour key, valid when hash_valid and !gl_dirty */
    int hash_valid;
    int cache_hint;
    int dyn; /* TEST-AID: last content change came through d3d_load's update path (buffer flagged updated) */
    GLint gl_mag; /* last filters set on gl_tex (0 = not set yet) */
    GLint gl_min;
    DWORD handle;
    struct d3dgl_object* back;
    struct d3dgl_object* depth;

    /* viewports and materials */
    D3DVIEWPORT2 viewport;
    D3DCOLORVALUE diffuse;
};

typedef struct {
    float x, y, z, rhw;
    uint8_t r, g, b, a;
    float u, v;
    float layer; /* layer of the texture in its pool (array texture) */
    float keyed; /* 1 = colour-keyed texture: texels with alpha < 0.5 are left out */
} tGLVertex;

/* Streaming vertex ring buffer size in bytes; must be a multiple of sizeof(tGLVertex). */
#define D3DGL_VBO_RING_SIZE ((GLsizeiptr)(sizeof(tGLVertex) * 262144))

/* ---- OpenGL entry points, loaded through SDL ---- */

#define GL_FUNCTIONS(X)                                                                                         \
    X(void, glClear, (GLbitfield))                                                                              \
    X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                                 \
    X(void, glClearDepth, (GLdouble))                                                                           \
    X(void, glViewport, (GLint, GLint, GLsizei, GLsizei))                                                       \
    X(void, glScissor, (GLint, GLint, GLsizei, GLsizei))                                                        \
    X(void, glEnable, (GLenum))                                                                                 \
    X(void, glDisable, (GLenum))                                                                                \
    X(void, glDepthFunc, (GLenum))                                                                              \
    X(void, glDepthMask, (GLboolean))                                                                           \
    X(void, glBlendFunc, (GLenum, GLenum))                                                                      \
    X(void, glCullFace, (GLenum))                                                                               \
    X(void, glFrontFace, (GLenum))                                                                              \
    X(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*))                              \
    X(void, glPixelStorei, (GLenum, GLint))                                                                     \
    X(void, glGenTextures, (GLsizei, GLuint*))                                                                  \
    X(void, glDeleteTextures, (GLsizei, const GLuint*))                                                         \
    X(void, glBindTexture, (GLenum, GLuint))                                                                    \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*))         \
    X(void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*))      \
    X(void, glTexParameteri, (GLenum, GLenum, GLint))                                                           \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei))                                                             \
    X(void, glFinish, (void))                                                                                   \
    X(GLuint, glCreateShader, (GLenum))                                                                         \
    X(void, glShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*))                              \
    X(void, glCompileShader, (GLuint))                                                                          \
    X(void, glGetShaderiv, (GLuint, GLenum, GLint*))                                                            \
    X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                           \
    X(void, glDeleteShader, (GLuint))                                                                           \
    X(GLuint, glCreateProgram, (void))                                                                          \
    X(void, glAttachShader, (GLuint, GLuint))                                                                   \
    X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar*))                                              \
    X(void, glLinkProgram, (GLuint))                                                                            \
    X(void, glGetProgramiv, (GLuint, GLenum, GLint*))                                                           \
    X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                          \
    X(void, glUseProgram, (GLuint))                                                                             \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar*))                                                     \
    X(void, glUniform1i, (GLint, GLint))                                                                        \
    X(void, glUniform1f, (GLint, GLfloat))                                                                      \
    X(void, glUniform2f, (GLint, GLfloat, GLfloat))                                                             \
    X(void, glUniform3f, (GLint, GLfloat, GLfloat, GLfloat))                                                    \
    X(void, glUniform1fv, (GLint, GLsizei, const GLfloat*))                                                     \
    X(void, glGenVertexArrays, (GLsizei, GLuint*))                                                              \
    X(void, glBindVertexArray, (GLuint))                                                                        \
    X(void, glGenBuffers, (GLsizei, GLuint*))                                                                   \
    X(void, glBindBuffer, (GLenum, GLuint))                                                                     \
    X(void, glBufferData, (GLenum, GLsizeiptr, const void*, GLenum))                                            \
    X(void, glBufferSubData, (GLenum, GLintptr, GLsizeiptr, const void*))                                       \
    X(void, glEnableVertexAttribArray, (GLuint))                                                                \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*))                    \
    X(void, glGenFramebuffers, (GLsizei, GLuint*))                                                              \
    X(void, glBindFramebuffer, (GLenum, GLuint))                                                                \
    X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                    \
    X(void, glGenRenderbuffers, (GLsizei, GLuint*))                                                             \
    X(void, glBindRenderbuffer, (GLenum, GLuint))                                                               \
    X(void, glRenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei))                                          \
    X(void, glRenderbufferStorageMultisample, (GLenum, GLsizei, GLenum, GLsizei, GLsizei))                      \
    X(void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum))   \
    X(void, glGetIntegerv, (GLenum, GLint*))                                                                    \
    X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat))                                           \
    X(void, glFramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint))                                        \
    X(GLenum, glCheckFramebufferStatus, (GLenum))                                                               \
    X(void, glActiveTexture, (GLenum))                                                                          \
    X(void, glProvokingVertex, (GLenum))                                                                        \
    X(void, glGenerateMipmap, (GLenum))                                                                         \
    X(void, glTexParameterf, (GLenum, GLenum, GLfloat))                                                         \
    X(GLenum, glGetError, (void))                                                                               \
    X(void, glTexImage3D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
    X(void, glTexSubImage3D, (GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const void*))

#define X(ret, name, args) static ret(*p_##name) args;
GL_FUNCTIONS(X)
#undef X

/* ---- Renderer state ---- */

static int gFrame_number;
int d3dgl_tracing_frame(void);

static struct {
    SDL_Window* window;
    SDL_GLContext context;
    int ready;
    int failed;

    GLuint fbo;
    GLuint color_tex;
    GLuint depth_rb;
    GLuint msaa_fbo;        /* multisampled 3D render target (0 = MSAA off) */
    GLuint msaa_color_rb;
    GLuint msaa_depth_rb;
    int msaa_samples;
    int in_msaa;            /* the newest picture is in the multisampled buffer, not in fbo/color_tex */
    GLint u_dfog;
    GLint u_dfog_colour;
    GLint u_skyfog;
    GLuint vao;
    GLuint vbo;
    GLuint scene_prog;
    GLuint present_prog;
    GLuint overlay_prog;    /* draws the HUD overlay over the picture */
    GLuint overlay_tex;     /* the HUD overlay, 16 bit integer texels */
    int overlay_active;     /* the back buffer lock hands out the overlay (see overlay_lock) */
    GLuint white_tex;
    GLint u_size;
    GLint u_textured;
    GLint u_flat;
    GLint u_blendmode;
    GLint u_specular;
    GLint u_fog;
    GLint u_fog_colour;
    GLint u_fog_table;
    DWORD fog_start;        /* D3DRENDERSTATE_FOGTABLESTART/END the table was built for */
    DWORD fog_end;
    int fog_table_valid;
    GLfloat fog_table[64];

    d3dgl_object* primary;
    d3dgl_object* back;
    uint16_t* shadow;       /* RGB565 copy of the framebuffer, the back buffer's pixels */
    int shadow_valid;       /* the shadow matches the framebuffer */
    int gpu_stale;          /* the shadow was written and is newer than the framebuffer */

    DWORD state[64];
    d3dgl_object* handles[D3DGL_MAX_HANDLES];
    int count_handles;
    float clear_color[4];
    DWORD background_handle;
    D3DVIEWPORT2 viewport;
    tGLVertex* vertex_buffer;
    int vertex_buffer_size;
    GLsizeiptr vbo_pos; /* write offset (bytes) into the streaming ring buffer */
    int mipmap;         /* REC2_MIPMAP: game textures get mipmaps and are minified through them */
    float aniso;        /* REC2_ANISO: anisotropic filtering level (0 = off) */
    int tex_linear;     /* REC2_TEX_LINEAR: bilinear filtering also for the textures the game draws point-sampled */
    int batching;       /* REC2_BATCH (default 1): consecutive draws with the same state go to the GPU as one draw */
    tGLVertex* batch_buf;
    int batch_size;     /* capacity of batch_buf in vertices */
    int batch_count;    /* vertices waiting in batch_buf (0 = no open batch) */
    GLenum batch_mode;
    DWORD batch_state[64];
    float batch_fog[10];
    int batch_pool;     /* texture pool of the open batch (-1 = untextured) */
    GLuint batch_array; /* array texture the open batch samples */
    struct tTexCacheEntry_s* cur_entry; /* texture of the draw being prepared (NULL = untextured) */
    float cur_layer;
    float cur_keyed;
    GLuint white_array; /* 1x1 white array texture for untextured draws */
} G;

#ifndef GL_TEXTURE_MAX_ANISOTROPY
#define GL_TEXTURE_MAX_ANISOTROPY 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY
#define GL_MAX_TEXTURE_MAX_ANISOTROPY 0x84FF
#endif

static int find_handle(d3dgl_object* obj) {
    int i;

    for (i = 1; i <= G.count_handles; i++) {
        if (G.handles[i] == obj) {
            return i;
        }
    }
    /* reuse the slot of a released object before growing the table */
    for (i = 1; i <= G.count_handles; i++) {
        if (G.handles[i] == NULL) {
            G.handles[i] = obj;
            return i;
        }
    }
    if (G.count_handles + 1 >= D3DGL_MAX_HANDLES) {
        return 0;
    }
    G.count_handles += 1;
    G.handles[G.count_handles] = obj;
    return G.count_handles;
}

static void forget_handle(d3dgl_object* obj) {
    int i;

    for (i = 1; i <= G.count_handles; i++) {
        if (G.handles[i] == obj) {
            G.handles[i] = NULL;
        }
    }
}

HWND d3dgl_get_window(void) {
    int count;
    SDL_Window** windows;

    if (G.window == NULL) {
        windows = SDL_GetWindows(&count);
        if (windows != NULL && count > 0) {
            G.window = windows[0];
        }
        SDL_free(windows);
    }
    return G.window;
}

/* ---- Shaders and GL setup ---- */

static const char* kSceneVertex =
    "#version 150\n"
    "in vec4 a_pos;\n"
    "in vec4 a_col;\n"
    "in vec2 a_uv;\n"
    "in vec2 a_tex;\n"
    "uniform vec2 u_size;\n"
    "out vec4 v_col;\n"
    "flat out vec4 v_colf;\n"
    "out vec2 v_uv;\n"
    "flat out vec2 v_tex;\n"
    "out float v_w;\n"
    "void main() {\n"
    "    float w = a_pos.w > 1e-9 ? 1.0 / a_pos.w : 1e9;\n"
    "    vec2 ndc = vec2(a_pos.x / u_size.x * 2.0 - 1.0, a_pos.y / u_size.y * 2.0 - 1.0);\n"
    "    float z = a_pos.z * 2.0 - 1.0;\n"
    "    gl_Position = vec4(ndc * w, z * w, w);\n"
    "    v_col = a_col;\n"
    "    v_colf = a_col;\n"
    "    v_uv = a_uv;\n"
    "    v_tex = a_tex;\n"
    "    v_w = w;\n"
    "}\n";

static const char* kSceneFragment =
    "#version 150\n"
    "in vec4 v_col;\n"
    "flat in vec4 v_colf;\n"
    "in vec2 v_uv;\n"
    "flat in vec2 v_tex;\n"
    "uniform sampler2DArray u_tex;\n"
    "uniform int u_textured;\n"
    "uniform int u_flat;\n"
    "uniform int u_blendmode;\n"
    "uniform int u_fog;\n"
    "uniform vec3 u_fog_colour;\n"
    "uniform float u_fog_table[64];\n"
    "uniform vec4 u_dfog;\n"
    "uniform vec3 u_dfog_colour;\n"
    "uniform vec4 u_skyfog;\n"
    "in float v_w;\n"
    "out vec4 o_color;\n"
    /* Glide table fog: entry i belongs to w = 2^(3 + i/4) / (8 - i%4) (guFogTableIndexToW); between two entries
     * the fog value is interpolated */
    "float fog_value(float w) {\n"
    "    if (w <= 1.0) {\n"
    "        return u_fog_table[0];\n"
    "    }\n"
    "    float e = floor(log2(w));\n"
    "    float m = w / exp2(e);\n"
    "    float lo = 1.0;\n"
    "    float hi = 8.0 / 7.0;\n"
    "    int j = 0;\n"
    "    if (m >= 1.6) { j = 3; lo = 1.6; hi = 2.0; }\n"
    "    else if (m >= 8.0 / 6.0) { j = 2; lo = 8.0 / 6.0; hi = 1.6; }\n"
    "    else if (m >= 8.0 / 7.0) { j = 1; lo = 8.0 / 7.0; hi = 8.0 / 6.0; }\n"
    "    int i = int(e) * 4 + j;\n"
    "    if (i >= 63) {\n"
    "        return u_fog_table[63];\n"
    "    }\n"
    "    return mix(u_fog_table[i], u_fog_table[i + 1], clamp((m - lo) / (hi - lo), 0.0, 1.0));\n"
    "}\n"
    "void main() {\n"
    "    vec4 c = (u_flat != 0) ? v_colf : v_col;\n"
    "    if (u_textured != 0) {\n"
    "        vec4 t = texture(u_tex, vec3(v_uv, v_tex.x));\n"
    "        if (v_tex.y > 0.5 && t.a < 0.5) {\n"
    "            discard;\n"
    "        }\n"
    "        if (u_blendmode == 1) {\n"
    "            c = t;\n"
    "        } else if (u_blendmode == 2) {\n"
    "            c = vec4(c.rgb * t.rgb, t.a);\n"
    "        } else if (u_blendmode == 3) {\n"
    "            c = vec4(t.rgb * t.a + c.rgb * (1.0 - t.a), c.a);\n"
    "        } else if (u_blendmode == 4) {\n"
    "            c = c * t;\n"
    "        } else {\n"
    "            c = t;\n"
    "        }\n"
    "    }\n"
    "    if (u_fog != 0) {\n"
    "        c.rgb = mix(c.rgb, u_fog_colour, fog_value(v_w) / 255.0);\n"
    "    }\n"
    "    if (u_dfog.y > u_dfog.x) {\n"
    "        c.rgb = mix(c.rgb, u_dfog_colour, clamp((v_w - u_dfog.x) / (u_dfog.y - u_dfog.x), 0.0, 1.0));\n"
    "    }\n"
    "    if (u_skyfog.x > 0.5) {\n"
    "        float prox = clamp(1.0 - (u_skyfog.y - v_uv.y) / u_skyfog.z, 0.0, 1.0);\n"
    "        c.rgb = mix(c.rgb, u_dfog_colour, u_skyfog.w + (1.0 - u_skyfog.w) * pow(prox, 1.5));\n"
    "    }\n"
    "    o_color = c;\n"
    "}\n";

static const char* kPresentVertex =
    "#version 150\n"
    "out vec2 v_uv;\n"
    "void main() {\n"
    "    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));\n"
    "    v_uv = p;\n"
    "    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
    "}\n";

static const char* kPresentFragment =
    "#version 150\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D u_tex;\n"
    "out vec4 o_color;\n"
    "void main() {\n"
    "    o_color = vec4(texture(u_tex, vec2(v_uv.x, 1.0 - v_uv.y)).rgb, 1.0);\n"
    "}\n";

/* The HUD overlay: texels holding the marker value are left out, the others are RGB565 colours, expanded like
 * expand_channel() does for the back buffer upload */
static const char* kOverlayFragment =
    "#version 150\n"
    "uniform usampler2D u_overlay;\n"
    "out vec4 o_color;\n"
    "void main() {\n"
    "    uint c = texelFetch(u_overlay, ivec2(gl_FragCoord.xy), 0).r;\n"
    "    if (c == 1u) {\n"
    "        discard;\n"
    "    }\n"
    "    o_color = vec4(float(((c >> 11) & 31u) * 255u / 31u), float(((c >> 5) & 63u) * 255u / 63u), float((c & 31u) * 255u / 31u), 255.0) / 255.0;\n"
    "}\n";

static GLuint compile_shader(GLenum type, const char* source) {
    GLuint shader;
    GLint ok;
    char log[1024];

    shader = p_glCreateShader(type);
    p_glShaderSource(shader, 1, &source, NULL);
    p_glCompileShader(shader);
    p_glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        p_glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "d3dgl: shader compile failed: %s\n", log);
        return 0;
    }
    return shader;
}

static GLuint link_program(const char* vertex_source, const char* fragment_source, int with_attributes) {
    GLuint vs;
    GLuint fs;
    GLuint program;
    GLint ok;
    char log[1024];

    vs = compile_shader(GL_VERTEX_SHADER, vertex_source);
    fs = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    if (vs == 0 || fs == 0) {
        return 0;
    }
    program = p_glCreateProgram();
    p_glAttachShader(program, vs);
    p_glAttachShader(program, fs);
    if (with_attributes) {
        p_glBindAttribLocation(program, 0, "a_pos");
        p_glBindAttribLocation(program, 1, "a_col");
        p_glBindAttribLocation(program, 2, "a_uv");
        p_glBindAttribLocation(program, 3, "a_tex");
    }
    p_glLinkProgram(program);
    p_glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        p_glGetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "d3dgl: program link failed: %s\n", log);
        return 0;
    }
    p_glDeleteShader(vs);
    p_glDeleteShader(fs);
    return program;
}

static int load_gl_functions(void) {
    int missing = 0;

#define X(ret, name, args)                                                  \
    p_##name = (ret(*) args)SDL_GL_GetProcAddress(#name);                   \
    if (p_##name == NULL) {                                                 \
        fprintf(stderr, "d3dgl: missing OpenGL function %s\n", #name);      \
        missing += 1;                                                       \
    }
    GL_FUNCTIONS(X)
#undef X
    return missing == 0;
}

/* ---- Redundant GL call filtering ----
 * Every GL call is expensive on the Switch's driver, and every draw re-applied the whole state. These wrappers
 * remember the last value of the hot state and skip calls that would not change anything. */
#define GLC_UNKNOWN 0xFFFFFFFFu
static GLuint c_program = GLC_UNKNOWN;
static GLuint c_fbo = GLC_UNKNOWN;
static GLuint c_vao = GLC_UNKNOWN;
static GLuint c_vbo = GLC_UNKNOWN;
static GLuint c_tex0 = GLC_UNKNOWN;
static GLenum c_active = GL_TEXTURE0;
static GLint c_vp[4];
static int c_vp_valid;
static int c_cap[4] = { -1, -1, -1, -1 }; /* depth test, cull face, blend, scissor test */
static GLenum c_depthfunc = GLC_UNKNOWN;
static GLenum c_cullface = GLC_UNKNOWN;
static GLenum c_bsrc = GLC_UNKNOWN;
static GLenum c_bdst = GLC_UNKNOWN;
static int c_depthmask = -1;

static void glc_reset(void) {
    int i;

    c_program = c_fbo = c_vao = c_vbo = c_tex0 = GLC_UNKNOWN;
    c_active = GL_TEXTURE0;
    c_vp_valid = 0;
    for (i = 0; i < 4; i++) {
        c_cap[i] = -1;
    }
    c_depthfunc = c_cullface = c_bsrc = c_bdst = GLC_UNKNOWN;
    c_depthmask = -1;
}

static int glc_cap_index(GLenum cap) {
    switch (cap) {
    case GL_DEPTH_TEST:
        return 0;
    case GL_CULL_FACE:
        return 1;
    case GL_BLEND:
        return 2;
    case GL_SCISSOR_TEST:
        return 3;
    default:
        return -1;
    }
}

static void glc_set_cap(GLenum cap, int on) {
    int i = glc_cap_index(cap);

    if (i >= 0) {
        if (c_cap[i] == on) {
            return;
        }
        c_cap[i] = on;
    }
    if (on) {
        (p_glEnable)(cap);
    } else {
        (p_glDisable)(cap);
    }
}

static void glc_Enable(GLenum cap) { glc_set_cap(cap, 1); }
static void glc_Disable(GLenum cap) { glc_set_cap(cap, 0); }

static void glc_UseProgram(GLuint p) {
    if (c_program != p) {
        c_program = p;
        (p_glUseProgram)(p);
    }
}

static void glc_BindFramebuffer(GLenum target, GLuint f) {
    if (target != GL_FRAMEBUFFER) {
        (p_glBindFramebuffer)(target, f);
    } else if (c_fbo != f) {
        c_fbo = f;
        (p_glBindFramebuffer)(target, f);
    }
}

static void glc_BindVertexArray(GLuint v) {
    if (c_vao != v) {
        c_vao = v;
        (p_glBindVertexArray)(v);
    }
}

static void glc_BindBuffer(GLenum target, GLuint b) {
    if (target != GL_ARRAY_BUFFER) {
        (p_glBindBuffer)(target, b);
    } else if (c_vbo != b) {
        c_vbo = b;
        (p_glBindBuffer)(target, b);
    }
}

static void glc_ActiveTexture(GLenum unit) {
    if (c_active != unit) {
        c_active = unit;
        (p_glActiveTexture)(unit);
    }
}

static void glc_BindTexture(GLenum target, GLuint t) {
    if (target != GL_TEXTURE_2D || c_active != GL_TEXTURE0) {
        (p_glBindTexture)(target, t);
    } else if (c_tex0 != t) {
        c_tex0 = t;
        (p_glBindTexture)(target, t);
    }
}

static void glc_DeleteTextures(GLsizei n, const GLuint* textures) {
    GLsizei i;

    for (i = 0; i < n; i++) {
        if (textures[i] == c_tex0) {
            c_tex0 = GLC_UNKNOWN;
        }
    }
    (p_glDeleteTextures)(n, textures);
}

static void glc_Viewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    if (c_vp_valid && c_vp[0] == x && c_vp[1] == y && c_vp[2] == w && c_vp[3] == h) {
        return;
    }
    c_vp[0] = x;
    c_vp[1] = y;
    c_vp[2] = w;
    c_vp[3] = h;
    c_vp_valid = 1;
    (p_glViewport)(x, y, w, h);
}

static void glc_DepthMask(GLboolean m) {
    if (c_depthmask != (int)m) {
        c_depthmask = (int)m;
        (p_glDepthMask)(m);
    }
}

static void glc_DepthFunc(GLenum f) {
    if (c_depthfunc != f) {
        c_depthfunc = f;
        (p_glDepthFunc)(f);
    }
}

static void glc_CullFace(GLenum f) {
    if (c_cullface != f) {
        c_cullface = f;
        (p_glCullFace)(f);
    }
}

static void glc_BlendFunc(GLenum s, GLenum d) {
    if (c_bsrc != s || c_bdst != d) {
        c_bsrc = s;
        c_bdst = d;
        (p_glBlendFunc)(s, d);
    }
}

#define p_glEnable(a) glc_Enable(a)
#define p_glDisable(a) glc_Disable(a)
#define p_glUseProgram(a) glc_UseProgram(a)
#define p_glBindFramebuffer(a, b) glc_BindFramebuffer(a, b)
#define p_glBindVertexArray(a) glc_BindVertexArray(a)
#define p_glBindBuffer(a, b) glc_BindBuffer(a, b)
#define p_glActiveTexture(a) glc_ActiveTexture(a)
#define p_glBindTexture(a, b) glc_BindTexture(a, b)
#define p_glDeleteTextures(a, b) glc_DeleteTextures(a, b)
#define p_glViewport(a, b, c, d) glc_Viewport(a, b, c, d)
#define p_glDepthMask(a) glc_DepthMask(a)
#define p_glDepthFunc(a) glc_DepthFunc(a)
#define p_glCullFace(a) glc_CullFace(a)
#define p_glBlendFunc(a, b) glc_BlendFunc(a, b)

static void batch_flush(void);
/* Texture surfaces are not part of the picture: collected draws use their copy in the texture pools, so locking,
 * writing or releasing a texture does not need the open batch sent first */
#define is_texture_object(pObj) ((pObj) != NULL && (pObj)->kind == KIND_SURFACE && (pObj)->is_texture)
static void bind_array(GLuint tex);

static void reset_render_state(void) {
    int i;

    for (i = 0; i < 64; i++) {
        G.state[i] = 0;
    }
    G.state[D3DRENDERSTATE_TEXTUREHANDLE] = 0;
    G.state[D3DRENDERSTATE_ZENABLE] = 1;
    G.state[D3DRENDERSTATE_ZWRITEENABLE] = 1;
    G.state[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD;
    G.state[D3DRENDERSTATE_CULLMODE] = D3DCULL_CCW;
    G.state[D3DRENDERSTATE_ZFUNC] = D3DCMP_LESSEQUAL;
    G.state[D3DRENDERSTATE_TEXTUREMAG] = 1;
    G.state[D3DRENDERSTATE_TEXTUREMIN] = 1;
    G.state[D3DRENDERSTATE_SRCBLEND] = 2;
    G.state[D3DRENDERSTATE_DESTBLEND] = 1;
    G.state[D3DRENDERSTATE_TEXTUREMAPBLEND] = 2;
    G.state[D3DRENDERSTATE_ALPHABLENDENABLE] = 0;
}

static int ensure_gl(void) {
    GLuint white;
    GLenum status;
    static const uint8_t kWhite[4] = { 255, 255, 255, 255 };

    if (G.ready) {
        return 1;
    }
    if (G.failed) {
        return 0;
    }
    G.failed = 1;
    d3dgl_get_window();
    if (G.window == NULL) {
        fprintf(stderr, "d3dgl: no SDL window to render into\n");
        return 0;
    }
    G.context = SDL_GL_CreateContext(G.window);
    if (G.context == NULL) {
        fprintf(stderr, "d3dgl: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return 0;
    }
    glc_reset();
    if (!load_gl_functions()) {
        return 0;
    }
    SDL_GL_SetSwapInterval(1);

    G.scene_prog = link_program(kSceneVertex, kSceneFragment, 1);
    G.present_prog = link_program(kPresentVertex, kPresentFragment, 0);
    G.overlay_prog = link_program(kPresentVertex, kOverlayFragment, 0);
    if (G.overlay_prog != 0) {
        p_glUseProgram(G.overlay_prog);
        p_glUniform1i(p_glGetUniformLocation(G.overlay_prog, "u_overlay"), 0);
    }
    if (G.scene_prog == 0 || G.present_prog == 0) {
        return 0;
    }
    G.u_size = p_glGetUniformLocation(G.scene_prog, "u_size");
    G.u_textured = p_glGetUniformLocation(G.scene_prog, "u_textured");
    G.u_flat = p_glGetUniformLocation(G.scene_prog, "u_flat");
    G.u_blendmode = p_glGetUniformLocation(G.scene_prog, "u_blendmode");
    G.u_fog = p_glGetUniformLocation(G.scene_prog, "u_fog");
    G.u_fog_colour = p_glGetUniformLocation(G.scene_prog, "u_fog_colour");
    G.u_fog_table = p_glGetUniformLocation(G.scene_prog, "u_fog_table");
    G.u_dfog = p_glGetUniformLocation(G.scene_prog, "u_dfog");
    G.u_dfog_colour = p_glGetUniformLocation(G.scene_prog, "u_dfog_colour");
    G.u_skyfog = p_glGetUniformLocation(G.scene_prog, "u_skyfog");
    G.fog_table_valid = 0;

    p_glGenVertexArrays(1, &G.vao);
    p_glBindVertexArray(G.vao);
    p_glGenBuffers(1, &G.vbo);
    p_glBindBuffer(GL_ARRAY_BUFFER, G.vbo);
    /* One streaming ring buffer, allocated once: per-draw glBufferData made the driver allocate a buffer per draw call. */
    p_glBufferData(GL_ARRAY_BUFFER, D3DGL_VBO_RING_SIZE, NULL, GL_STREAM_DRAW);
    G.vbo_pos = 0;
    p_glEnableVertexAttribArray(0);
    p_glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(tGLVertex), (const void*)offsetof(tGLVertex, x));
    p_glEnableVertexAttribArray(1);
    p_glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(tGLVertex), (const void*)offsetof(tGLVertex, r));
    p_glEnableVertexAttribArray(2);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(tGLVertex), (const void*)offsetof(tGLVertex, u));
    p_glEnableVertexAttribArray(3);
    p_glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(tGLVertex), (const void*)offsetof(tGLVertex, layer));

    p_glGenTextures(1, &G.color_tex);
    p_glBindTexture(GL_TEXTURE_2D, G.color_tex);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, D3DGL_WIDTH, D3DGL_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glGenTextures(1, &G.overlay_tex);
    p_glBindTexture(GL_TEXTURE_2D, G.overlay_tex);
    {
        /* starts out empty: every texel holds the marker */
        uint16_t* empty = malloc(sizeof(uint16_t) * D3DGL_WIDTH * D3DGL_HEIGHT);

        if (empty != NULL) {
            int i;

            for (i = 0; i < D3DGL_WIDTH * D3DGL_HEIGHT; i++) {
                empty[i] = (uint16_t)OVERLAY_MARKER;
            }
            p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
        }
        p_glTexImage2D(GL_TEXTURE_2D, 0, GL_R16UI, D3DGL_WIDTH, D3DGL_HEIGHT, 0, GL_RED_INTEGER, GL_UNSIGNED_SHORT, empty);
        if (empty == NULL) {
            G.overlay_prog = 0; /* no overlay without a defined texture */
        }
        free(empty);
    }
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glGenRenderbuffers(1, &G.depth_rb);
    p_glBindRenderbuffer(GL_RENDERBUFFER, G.depth_rb);
    p_glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, D3DGL_WIDTH, D3DGL_HEIGHT);
    p_glGenFramebuffers(1, &G.fbo);
    p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, G.color_tex, 0);
    p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, G.depth_rb);
    status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "d3dgl: framebuffer incomplete (0x%x)\n", status);
        return 0;
    }
    {
        /* REC2_MSAA=<n>: 3D drawing goes to an n-times multisampled buffer that is resolved before 2D work and presenting */
        const char* msaa = getenv("REC2_MSAA");
        int samples = (msaa != NULL) ? atoi(msaa) : 0;
        GLint max_samples = 0;

        if (samples > 1) {
            p_glGetIntegerv(GL_MAX_SAMPLES, &max_samples);
            if (samples > max_samples) {
                samples = max_samples;
            }
        }
        if (samples > 1) {
            p_glGenRenderbuffers(1, &G.msaa_color_rb);
            p_glBindRenderbuffer(GL_RENDERBUFFER, G.msaa_color_rb);
            p_glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, D3DGL_WIDTH, D3DGL_HEIGHT);
            p_glGenRenderbuffers(1, &G.msaa_depth_rb);
            p_glBindRenderbuffer(GL_RENDERBUFFER, G.msaa_depth_rb);
            p_glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, D3DGL_WIDTH, D3DGL_HEIGHT);
            p_glGenFramebuffers(1, &G.msaa_fbo);
            p_glBindFramebuffer(GL_FRAMEBUFFER, G.msaa_fbo);
            p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, G.msaa_color_rb);
            p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, G.msaa_depth_rb);
            if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
                G.msaa_samples = samples;
                fprintf(stderr, "d3dgl: MSAA %dx\n", samples);
            } else {
                fprintf(stderr, "d3dgl: MSAA framebuffer incomplete, disabled\n");
                G.msaa_fbo = 0;
            }
            p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
        }
    }

    p_glGenTextures(1, &white);
    p_glBindTexture(GL_TEXTURE_2D, white);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, kWhite);
    G.white_tex = white;
    p_glGenTextures(1, &G.white_array);
    bind_array(G.white_array);
    p_glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 1, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, kWhite);
    p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);

    p_glProvokingVertex(GL_FIRST_VERTEX_CONVENTION);
    p_glFrontFace(GL_CCW);
    p_glDisable(GL_DITHER);
    reset_render_state();
    G.clear_color[3] = 1.0f;
    G.viewport.dwWidth = D3DGL_WIDTH;
    G.viewport.dwHeight = D3DGL_HEIGHT;
    {
        /*
         * REC2_MIPMAP=1: mipmaps for the game textures, so distant textures are filtered instead of sampled one texel per
         * pixel (that shimmers while moving, very visible on a TV). REC2_ANISO=<n>: anisotropic filtering, n = 2..16,
         * needs MIPMAP; clamped to what the GPU offers and ignored without GL_EXT_texture_filter_anisotropic.
         */
        const char* text = getenv("REC2_MIPMAP");
        GLint max_aniso = 0;

        G.mipmap = (text != NULL && atoi(text) != 0);
        text = getenv("REC2_BATCH");
        G.batching = (text == NULL || atoi(text) != 0);
        text = getenv("REC2_TEX_LINEAR");
        G.tex_linear = (text != NULL && atoi(text) != 0);
        text = getenv("REC2_ANISO");
        G.aniso = (G.mipmap && text != NULL) ? (float)atof(text) : 0.0f;
        if (G.aniso > 1.0f) {
            while (p_glGetError() != GL_NO_ERROR) {
            }
            p_glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &max_aniso);
            if (p_glGetError() != GL_NO_ERROR || max_aniso <= 1) {
                G.aniso = 0.0f;
            } else if (G.aniso > (float)max_aniso) {
                G.aniso = (float)max_aniso;
            }
        } else {
            G.aniso = 0.0f;
        }
        fprintf(stderr, "d3dgl: mipmap %d, anisotropic filtering %.0f (GPU max %d), all textures bilinear %d, draw batching %d\n", G.mipmap, G.aniso, (int)max_aniso, G.tex_linear, G.batching);
    }

    G.ready = 1;
    G.failed = 0;
    gRec2_gl_tick_hz = SDL_GetPerformanceFrequency();
    return 1;
}

/* ---- Pixel format helpers ---- */

static void mask_info(DWORD mask, int* shift, int* bits) {
    int s = 0;
    int b = 0;

    if (mask == 0) {
        *shift = 0;
        *bits = 0;
        return;
    }
    while ((mask & 1) == 0) {
        mask >>= 1;
        s += 1;
    }
    while (mask & 1) {
        mask >>= 1;
        b += 1;
    }
    *shift = s;
    *bits = b;
}

static uint8_t expand_channel(DWORD value, int bits) {
    if (bits == 0) {
        return 255;
    }
    if (bits >= 8) {
        return (uint8_t)(value >> (bits - 8));
    }
    return (uint8_t)((value * 255) / ((1u << bits) - 1));
}

/* ---- Framebuffer synchronisation ---- */


/* RGB565 -> RGBA8888 (little endian: r, g, b, 255), built once */
static uint32_t shadow_lut[65536];
static int shadow_lut_ready;
static uint32_t shadow_rgba[D3DGL_WIDTH * D3DGL_HEIGHT];

static void sync_single(void);

static void upload_shadow(void) {
    int i;
    Uint64 t0 = PERF_T();

    if (!shadow_lut_ready) {
        for (i = 0; i < 65536; i++) {
            uint32_t r = expand_channel((i >> 11) & 0x1f, 5);
            uint32_t g = expand_channel((i >> 5) & 0x3f, 6);
            uint32_t b = expand_channel(i & 0x1f, 5);

            shadow_lut[i] = r | (g << 8) | (b << 16) | 0xff000000u;
        }
        shadow_lut_ready = 1;
    }
    for (i = 0; i < D3DGL_WIDTH * D3DGL_HEIGHT; i++) {
        shadow_rgba[i] = shadow_lut[G.shadow[i]];
    }
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    p_glBindTexture(GL_TEXTURE_2D, G.color_tex);
    sync_single();
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, shadow_rgba);
    G.gpu_stale = 0;
    gRec2_gl_cnt[3]++;
    PERF_ADD(5, t0);
}

/* Multisampling: the newest picture lives either in fbo (single sample) or in msaa_fbo. Everything except 3D drawing
 * uses the single-sample buffer (resolve first), 3D drawing the multisampled one (copy the single-sample picture in
 * first when 2D work changed it). */
static void sync_single(void) {
    if (G.msaa_fbo != 0 && G.in_msaa) {
        p_glDisable(GL_SCISSOR_TEST);
        p_glBindFramebuffer(GL_READ_FRAMEBUFFER, G.msaa_fbo);
        p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, G.fbo);
        p_glBlitFramebuffer(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, 0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        G.in_msaa = 0;
    }
}

static void bind_draw_target(void) {
    if (G.msaa_fbo == 0 || !Rec2GfxRacing()) {
        /* Multisampling only in races. The menus mix 2D pictures with small 3D draws (car preview) several times a
         * frame; each mix copies the picture into the multisampled buffer and resolves it back, and on the Switch
         * that round trip softens the whole menu. */
        sync_single();
        p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
        return;
    }
    if (!G.in_msaa) {
        p_glDisable(GL_SCISSOR_TEST);
        p_glBindFramebuffer(GL_READ_FRAMEBUFFER, G.fbo);
        p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, G.msaa_fbo);
        p_glBlitFramebuffer(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, 0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        G.in_msaa = 1;
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, G.msaa_fbo);
}

static void read_back_shadow(void) {
    int i;
    Uint64 t0 = PERF_T();

    sync_single();
    p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, shadow_rgba);
    for (i = 0; i < D3DGL_WIDTH * D3DGL_HEIGHT; i++) {
        uint32_t p = shadow_rgba[i];

        /* RGBA8888 to RGB565 by truncation */
        G.shadow[i] = (uint16_t)(((p & 0xf8u) << 8) | ((p >> 5) & 0x7e0u) | ((p >> 19) & 0x1fu));
    }
    G.shadow_valid = 1;
    gRec2_gl_cnt[2]++;
    PERF_ADD(6, t0);
}

static void make_gpu_current(void);

/*
 * HUD overlay (on by default, REC2_HUD_OVERLAY=0 turns it off): while the game draws the race HUD (gRec2_hud_overlay_window), a lock of the back
 * buffer does not read the picture back from the GPU. The game gets a buffer filled with a marker value instead, and at
 * the unlock every pixel it wrote is drawn over the picture by the GPU. This is what the original D3D driver did on
 * cards that cannot lock during a 3D scene (gNo_2d_during_3d_scene: the 2D went into gDevice_pixels, 0 = transparent,
 * merged at the flip): the game's 2D code only writes to the screen while it draws the HUD. The marker is 0x0001 instead
 * of 0, so black HUD pixels stay black.
 */

static int overlay_on(void) {
    static int on = -1;

    if (on < 0) {
        const char* env = getenv("REC2_HUD_OVERLAY");

        on = env == NULL || atoi(env) != 0; /* on unless REC2_HUD_OVERLAY=0 */
    }
    return on;
}

static void overlay_lock(void) {
    uint32_t* p = (uint32_t*)G.shadow;
    int i;

    make_gpu_current();
    for (i = 0; i < D3DGL_WIDTH * D3DGL_HEIGHT / 2; i++) {
        p[i] = OVERLAY_MARKER | (OVERLAY_MARKER << 16);
    }
    G.overlay_active = 1;
    G.shadow_valid = 0;
    gRec2_gl_cnt[10]++;
}

static int overlay_row_used(int pRow) {
    const uint32_t* p = (const uint32_t*)(G.shadow + pRow * D3DGL_WIDTH);
    int i;

    for (i = 0; i < D3DGL_WIDTH / 2; i++) {
        if (p[i] != (OVERLAY_MARKER | (OVERLAY_MARKER << 16))) {
            return 1;
        }
    }
    return 0;
}

/* Draws what the game wrote into the overlay over the picture. Only rows that hold HUD pixels now, or held some in the
 * texture from an earlier frame, are uploaded. */
static void overlay_composite(void) {
    static uint8_t texture_row_used[D3DGL_HEIGHT];
    uint8_t used[D3DGL_HEIGHT];
    int row;
    int any = 0;

    G.overlay_active = 0;
    for (row = 0; row < D3DGL_HEIGHT; row++) {
        used[row] = (uint8_t)overlay_row_used(row);
        any |= used[row];
    }
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, G.overlay_tex);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    row = 0;
    while (row < D3DGL_HEIGHT) {
        int first;
        int last;
        int gap = 0;

        while (row < D3DGL_HEIGHT && !used[row] && !texture_row_used[row]) {
            row++;
        }
        if (row == D3DGL_HEIGHT) {
            break;
        }
        first = row;
        last = row;
        /* a run ends after 16 rows that need no upload */
        while (row < D3DGL_HEIGHT && gap < 16) {
            if (used[row] || texture_row_used[row]) {
                last = row;
                gap = 0;
            } else {
                gap++;
            }
            row++;
        }
        p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, first, D3DGL_WIDTH, last + 1 - first, GL_RED_INTEGER, GL_UNSIGNED_SHORT, G.shadow + first * D3DGL_WIDTH);
        gRec2_gl_cnt[11] += last + 1 - first;
    }
    memcpy(texture_row_used, used, sizeof(used));
    if (!any) {
        return;
    }
    /* 2D pixels go where the newest picture is. When that is the single-sample picture (menus), do not copy it into
     * the multisampled buffer just for them: on the Switch that copy and the resolve back soften the whole picture
     * (menus turned blurry as soon as the cursor moved with MSAA on) */
    if (G.msaa_fbo != 0 && G.in_msaa) {
        bind_draw_target();
    } else {
        p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
    }
    p_glDisable(GL_SCISSOR_TEST);
    p_glViewport(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT);
    p_glUseProgram(G.overlay_prog);
    p_glDisable(GL_DEPTH_TEST);
    p_glDisable(GL_BLEND);
    p_glDisable(GL_CULL_FACE);
    p_glBindVertexArray(G.vao);
    p_glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* The framebuffer must be current before 3D drawing */
static void make_gpu_current(void) {
    if (G.gpu_stale) {
        upload_shadow();
    }
}

/* The shadow must be current before the CPU reads or writes the back buffer */
static void make_shadow_current(void) {
    if (G.overlay_active) {
        overlay_composite();
    }
    if (!G.shadow_valid) {
        read_back_shadow();
    }
}

/* ---- Textures ---- */

#ifndef GL_TEXTURE_2D_ARRAY
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#endif

/*
 * Texture pools: the game textures live as layers of array textures, one pool per texture size. Draws whose textures
 * share a pool differ only in the layer, which travels with the vertices, so consecutive draws with the same render
 * state go to the GPU as one draw even when the texture changes (see batch_flush).
 */
typedef struct {
    GLuint tex;
    DWORD width;
    DWORD height;
    int layers;
    int levels;
    int free_count;
    unsigned char* used;
    GLint mag;
    GLint min;
} tTexPool;

#define TEXPOOL_MAX 512
static tTexPool texpool[TEXPOOL_MAX];
static int texpool_count;
/* TEST-AID (PREWARMUSE): where the prewarm time goes, and how the in-race uploads relate to the game's update flag */
int gRec2_load_kind; /* set by backend.c around d3d_update_texture: 1 = update of a loaded buffer, 2 = new load */
static int warm_active;
static Uint64 warm_up_total; /* texpool_upload total ticks while prewarming (GL calls + CPU mips) */
static int warm_upd_calls;   /* d3d_load update-path calls after the prewarm */
static int warm_load_changes; /* tex_Load calls that really changed the pixels after the prewarm */
static int warm_load_changes_upd; /* ... of which in the update path */
static int warm_miss_dyn;    /* in-race uploads of textures whose last change came through the update path */
static int warm_done;
static GLuint texpool_bound; /* array texture bound to unit 0 (0 = unknown) */

static void bind_array(GLuint tex) {
    if (texpool_bound != tex) {
        p_glActiveTexture(GL_TEXTURE0);
        p_glBindTexture(GL_TEXTURE_2D_ARRAY, tex);
        texpool_bound = tex;
    }
}

static int mip_levels(DWORD width, DWORD height) {
    int levels = 1;

    while (width > 1 || height > 1) {
        width = width > 1 ? width / 2 : 1;
        height = height > 1 ? height / 2 : 1;
        levels++;
    }
    return levels;
}

/* Finds a free layer for a texture of this size, creating a new pool when all are full. Returns 0 on failure. */
static int texpool_alloc(DWORD width, DWORD height, int* pool_out, int* layer_out) {
    int i;
    int l;
    tTexPool* pool;
    DWORD w;
    DWORD h;

    for (i = 0; i < texpool_count; i++) {
        pool = &texpool[i];
        if (pool->width == width && pool->height == height && pool->free_count > 0) {
            for (l = 0; l < pool->layers; l++) {
                if (!pool->used[l]) {
                    pool->used[l] = 1;
                    pool->free_count--;
                    *pool_out = i;
                    *layer_out = l;
                    return 1;
                }
            }
        }
    }
    if (texpool_count >= TEXPOOL_MAX) {
        return 0;
    }
    pool = &texpool[texpool_count];
    memset(pool, 0, sizeof(*pool));
    pool->width = width;
    pool->height = height;
    /* about 2 million texels per pool: 32 layers of 256x256, 512 of 64x64 (clamped to 256) */
    pool->layers = (int)((2u * 1024u * 1024u) / (width * height));
    pool->layers = pool->layers < 8 ? 8 : pool->layers > 256 ? 256 : pool->layers;
    pool->levels = G.mipmap ? mip_levels(width, height) : 1;
    pool->used = calloc((size_t)pool->layers, 1);
    if (pool->used == NULL) {
        return 0;
    }
    p_glGenTextures(1, &pool->tex);
    bind_array(pool->tex);
    w = width;
    h = height;
    for (l = 0; l < pool->levels; l++) {
        p_glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, (GLsizei)w, (GLsizei)h, pool->layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, pool->levels - 1);
    p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
    p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    if (G.mipmap && G.aniso > 1.0f) {
        p_glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, G.aniso);
    }
    pool->free_count = pool->layers - 1;
    pool->used[0] = 1;
    *pool_out = texpool_count;
    *layer_out = 0;
    texpool_count++;
    return 1;
}

static void texpool_free(int pool, int layer) {
    if (pool >= 0 && pool < texpool_count && texpool[pool].used[layer]) {
        texpool[pool].used[layer] = 0;
        texpool[pool].free_count++;
    }
}

/* Staged upload (texture prewarm): every glTexSubImage3D costs 0.3-0.4 ms on the Switch whatever its size, so the
 * prewarm (about 840 textures x 7 levels) spent 2 s in GL calls. While warm_active, texpool_put_level copies the texels
 * of every level into a per-pool staging array (layer-major, so neighbouring layers are neighbours in memory) and
 * texpool_stage_flush (d3dgl_warm_end) sends each run of consecutive staged layers as ONE call per level. */
#define STAGE_LEVELS 12
typedef struct {
    uint8_t* buf[STAGE_LEVELS]; /* level l: layer * (w>>l) * (h>>l) * 4 bytes, grown to the highest staged layer */
    unsigned char* touched;     /* layers written since the last flush */
    int cap;                    /* layers the buffers hold */
} tTexStage;
static tTexStage texstage[TEXPOOL_MAX];
static int texstage_pools; /* highest staged pool + 1, for the flush */

static void texpool_put_level(int pool, int layer, int level, DWORD w, DWORD h, const uint8_t* data) {
    if (warm_active && level < STAGE_LEVELS) {
        tTexStage* st = &texstage[pool];
        size_t bytes = (size_t)w * h * 4;
        int l;

        if (layer >= st->cap) {
            int cap = st->cap == 0 ? 8 : st->cap;
            unsigned char* touched;

            while (cap <= layer) {
                cap *= 2;
            }
            if (cap > texpool[pool].layers) {
                cap = texpool[pool].layers;
            }
            touched = realloc(st->touched, (size_t)cap);
            if (touched != NULL) {
                memset(touched + st->cap, 0, (size_t)(cap - st->cap));
                st->touched = touched;
            }
            for (l = 0; l < texpool[pool].levels && l < STAGE_LEVELS && touched != NULL; l++) {
                DWORD lw = (DWORD)((texpool[pool].width >> l) > 0 ? (texpool[pool].width >> l) : 1);
                DWORD lh = (DWORD)((texpool[pool].height >> l) > 0 ? (texpool[pool].height >> l) : 1);
                uint8_t* nb = realloc(st->buf[l], (size_t)cap * lw * lh * 4);

                if (nb == NULL) {
                    touched = NULL;
                } else {
                    st->buf[l] = nb;
                }
            }
            if (touched == NULL) {
                goto direct; /* out of memory: upload this level directly instead */
            }
            st->cap = cap;
        }
        if (st->buf[level] != NULL) {
            memcpy(st->buf[level] + (size_t)layer * bytes, data, bytes);
            st->touched[layer] = 1;
            if (pool + 1 > texstage_pools) {
                texstage_pools = pool + 1;
            }
            return;
        }
    }
direct:
    bind_array(texpool[pool].tex);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    {
        Uint64 tg = PERF_T(); /* TEST-AID: time of the GL upload calls alone (texgl) */

        p_glTexSubImage3D(GL_TEXTURE_2D_ARRAY, level, 0, 0, layer, (GLsizei)w, (GLsizei)h, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);
        PERF_ADD(10, tg);
    }
}

/* Sends everything staged since the prewarm began: one glTexSubImage3D per run of consecutive layers and level. */
static void texpool_stage_flush(void) {
    int pool;
    int l;
    int calls = 0;
    int layers_sent = 0;
    Uint64 t0 = SDL_GetPerformanceCounter();

    for (pool = 0; pool < texstage_pools; pool++) {
        tTexStage* st = &texstage[pool];

        if (st->touched == NULL) {
            continue;
        }
        bind_array(texpool[pool].tex);
        p_glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        for (l = 0; l < texpool[pool].levels && l < STAGE_LEVELS; l++) {
            DWORD lw = (DWORD)((texpool[pool].width >> l) > 0 ? (texpool[pool].width >> l) : 1);
            DWORD lh = (DWORD)((texpool[pool].height >> l) > 0 ? (texpool[pool].height >> l) : 1);
            int i = 0;

            while (i < st->cap) {
                int run;

                if (!st->touched[i]) {
                    i++;
                    continue;
                }
                run = 1;
                while (i + run < st->cap && st->touched[i + run]) {
                    run++;
                }
                p_glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, i, (GLsizei)lw, (GLsizei)lh, run, GL_RGBA, GL_UNSIGNED_BYTE,
                    st->buf[l] + (size_t)i * lw * lh * 4);
                calls++;
                if (l == 0) {
                    layers_sent += run;
                }
                i += run;
            }
        }
        for (l = 0; l < STAGE_LEVELS; l++) {
            free(st->buf[l]);
            st->buf[l] = NULL;
        }
        free(st->touched);
        st->touched = NULL;
        st->cap = 0;
    }
    texstage_pools = 0;
    fprintf(stderr, "PREWARMUSE staged flush: %d layers in %d glTexSubImage3D calls, %.0f ms\n", layers_sent, calls,
        (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency());
}

/* Uploads RGBA8 pixels into a pool layer, with the smaller mip levels made on the CPU (2x2 box filter). Two scratch
 * buffers are reused for all levels; the common case (both sides > 1) runs without per-texel branches. */
static void texpool_upload_inner(int pool, int layer, uint8_t* rgba, DWORD width, DWORD height) {
    int level;
    int levels = texpool[pool].levels;
    DWORD w = width;
    DWORD h = height;
    uint8_t* cur = rgba;
    uint8_t* scratch[2] = { NULL, NULL };
    size_t half;

    texpool_put_level(pool, layer, 0, w, h, cur);
    if (levels <= 1) {
        return;
    }
    half = (size_t)(w > 1 ? w / 2 : 1) * (h > 1 ? h / 2 : 1) * 4;
    scratch[0] = malloc(half);
    scratch[1] = malloc(half);
    if (scratch[0] == NULL || scratch[1] == NULL) {
        free(scratch[0]);
        free(scratch[1]);
        return;
    }
    for (level = 1; level < levels; level++) {
        DWORD nw = w > 1 ? w / 2 : 1;
        DWORD nh = h > 1 ? h / 2 : 1;
        uint8_t* next = scratch[level & 1];
        DWORD x;
        DWORD y;
        int c;

        if (w > 1 && h > 1) {
            for (y = 0; y < nh; y++) {
                const uint8_t* r0 = cur + (size_t)(2 * y) * w * 4;
                const uint8_t* r1 = r0 + (size_t)w * 4;
                uint8_t* d = next + (size_t)y * nw * 4;

                for (x = 0; x < nw; x++) {
                    for (c = 0; c < 4; c++) {
                        d[c] = (uint8_t)((r0[c] + r0[4 + c] + r1[c] + r1[4 + c] + 2) >> 2);
                    }
                    r0 += 8;
                    r1 += 8;
                    d += 4;
                }
            }
        } else {
            for (y = 0; y < nh; y++) {
                for (x = 0; x < nw; x++) {
                    DWORD x0 = w > 1 ? 2 * x : 0;
                    DWORD y0 = h > 1 ? 2 * y : 0;
                    DWORD x1 = w > 1 ? x0 + 1 : x0;
                    DWORD y1 = h > 1 ? y0 + 1 : y0;

                    for (c = 0; c < 4; c++) {
                        next[4 * (y * nw + x) + c] = (uint8_t)((cur[4 * (y0 * w + x0) + c] + cur[4 * (y0 * w + x1) + c] + cur[4 * (y1 * w + x0) + c] + cur[4 * (y1 * w + x1) + c] + 2) / 4);
                    }
                }
            }
        }
        texpool_put_level(pool, layer, level, nw, nh, next);
        cur = next;
        w = nw;
        h = nh;
    }
    free(scratch[0]);
    free(scratch[1]);
}

static void texpool_upload(int pool, int layer, uint8_t* rgba, DWORD width, DWORD height) {
    Uint64 t0 = warm_active ? SDL_GetPerformanceCounter() : 0;

    texpool_upload_inner(pool, layer, rgba, width, height);
    if (warm_active) {
        warm_up_total += SDL_GetPerformanceCounter() - t0;
    }
}

/* 16-bit texel -> RGBA8 tables, one per pixel format + colour key (a race uses only a few); built on first use and
 * kept, so converting a texture is one table lookup per texel. */
#define TEXLUT_MAX 8
typedef struct {
    DDPIXELFORMAT pf;
    int has_key;
    DWORD key_lo;
    DWORD key_hi;
    uint8_t* rgba; /* 65536 * 4 bytes */
} tTexLut;
static tTexLut texlut[TEXLUT_MAX];
static int texlut_next;

static const uint8_t* texlut_get(const d3dgl_object* tex) {
    int i;
    int rs, rb, gs, gb, bs, bb, as, ab;
    DWORD p;
    tTexLut* l;
    DWORD key_lo = tex->has_key ? tex->key.dwColorSpaceLowValue : 0;
    DWORD key_hi = tex->has_key ? tex->key.dwColorSpaceHighValue : 0;

    for (i = 0; i < TEXLUT_MAX; i++) {
        l = &texlut[i];
        if (l->rgba != NULL && l->pf.dwRBitMask == tex->pf.dwRBitMask && l->pf.dwGBitMask == tex->pf.dwGBitMask && l->pf.dwBBitMask == tex->pf.dwBBitMask
            && l->pf.dwRGBAlphaBitMask == tex->pf.dwRGBAlphaBitMask && l->has_key == tex->has_key && l->key_lo == key_lo && l->key_hi == key_hi) {
            return l->rgba;
        }
    }
    l = &texlut[texlut_next];
    texlut_next = (texlut_next + 1) % TEXLUT_MAX;
    if (l->rgba == NULL) {
        l->rgba = malloc(65536u * 4u);
        if (l->rgba == NULL) {
            return NULL;
        }
    }
    l->pf = tex->pf;
    l->has_key = tex->has_key;
    l->key_lo = key_lo;
    l->key_hi = key_hi;
    mask_info(tex->pf.dwRBitMask, &rs, &rb);
    mask_info(tex->pf.dwGBitMask, &gs, &gb);
    mask_info(tex->pf.dwBBitMask, &bs, &bb);
    mask_info(tex->pf.dwRGBAlphaBitMask, &as, &ab);
    for (p = 0; p < 65536u; p++) {
        uint8_t* dst = l->rgba + 4 * p;

        dst[0] = expand_channel((p & tex->pf.dwRBitMask) >> rs, rb);
        dst[1] = expand_channel((p & tex->pf.dwGBitMask) >> gs, gb);
        dst[2] = expand_channel((p & tex->pf.dwBBitMask) >> bs, bb);
        dst[3] = expand_channel((p & tex->pf.dwRGBAlphaBitMask) >> as, ab);
        if (tex->has_key && p >= key_lo && p <= key_hi) {
            dst[3] = 0;
        }
    }
    return l->rgba;
}

static void upload_texture(d3dgl_object* tex, int pool, int layer) {
    DWORD x;
    DWORD y;
    uint8_t* rgba;
    const uint16_t* src;
    const uint8_t* lut;
    int any_clear = 0;

    if (tex->pixels == NULL || tex->width == 0 || tex->height == 0) {
        return;
    }
    rgba = malloc((size_t)tex->width * tex->height * 4);
    if (rgba == NULL) {
        return;
    }
    lut = texlut_get(tex);
    if (lut == NULL) {
        free(rgba);
        return;
    }
    for (y = 0; y < tex->height; y++) {
        uint8_t* dst = rgba + 4 * (size_t)y * tex->width;

        src = (const uint16_t*)(tex->pixels + y * tex->pitch);
        for (x = 0; x < tex->width; x++) {
            const uint8_t* e = lut + 4 * (DWORD)src[x];

            dst[0] = e[0];
            dst[1] = e[1];
            dst[2] = e[2];
            dst[3] = e[3];
            any_clear |= e[3] == 0;
            dst += 4;
        }
    }
    if (G.mipmap && any_clear) {
        /* The smaller mip levels average transparent texels in: give them the colour of their visible neighbours, so the
         * key colour does not bleed into the edges of fences, trees and windows. */
        for (y = 0; y < tex->height; y++) {
            for (x = 0; x < tex->width; x++) {
                uint8_t* dst = rgba + 4 * ((size_t)y * tex->width + x);
                unsigned sum[3] = { 0, 0, 0 };
                unsigned n = 0;
                int k;
                static const int dx[4] = { -1, 1, 0, 0 };
                static const int dy[4] = { 0, 0, -1, 1 };

                if (dst[3] != 0) {
                    continue;
                }
                for (k = 0; k < 4; k++) {
                    long nx = (long)x + dx[k];
                    long ny = (long)y + dy[k];
                    const uint8_t* q;

                    if (nx < 0 || ny < 0 || nx >= (long)tex->width || ny >= (long)tex->height) {
                        continue;
                    }
                    q = rgba + 4 * ((size_t)ny * tex->width + (size_t)nx);
                    if (q[3] != 0) {
                        sum[0] += q[0];
                        sum[1] += q[1];
                        sum[2] += q[2];
                        n++;
                    }
                }
                if (n != 0) {
                    dst[0] = (uint8_t)(sum[0] / n);
                    dst[1] = (uint8_t)(sum[1] / n);
                    dst[2] = (uint8_t)(sum[2] / n);
                }
            }
        }
    }
    {
        /* Debugging aid: REC2_DUMP_TEX=<handle> writes that texture's colour and alpha as PPM files */
        static int dump_handle = -2;

        if (dump_handle == -2) {
            const char* text = getenv("REC2_DUMP_TEX");

            dump_handle = (text != NULL) ? atoi(text) : -1;
        }
        if (dump_handle >= 0 && (DWORD)dump_handle == tex->handle) {
            char name[64];
            FILE* f;
            DWORD i;

            snprintf(name, sizeof(name), "tex_%u_rgb.ppm", (unsigned)tex->handle);
            f = fopen(name, "wb");
            if (f != NULL) {
                fprintf(f, "P6\n%u %u\n255\n", (unsigned)tex->width, (unsigned)tex->height);
                for (i = 0; i < tex->width * tex->height; i++) {
                    fwrite(rgba + 4 * i, 1, 3, f);
                }
                fclose(f);
            }
            snprintf(name, sizeof(name), "tex_%u_alpha.ppm", (unsigned)tex->handle);
            f = fopen(name, "wb");
            if (f != NULL) {
                fprintf(f, "P6\n%u %u\n255\n", (unsigned)tex->width, (unsigned)tex->height);
                for (i = 0; i < tex->width * tex->height; i++) {
                    fputc(rgba[4 * i + 3], f);
                    fputc(rgba[4 * i + 3], f);
                    fputc(rgba[4 * i + 3], f);
                }
                fclose(f);
            }
            fprintf(stderr, "d3dgl: dumped texture %u (%ux%u pf r=%04x g=%04x b=%04x a=%04x key=%d)\n", (unsigned)tex->handle, (unsigned)tex->width,
                (unsigned)tex->height, (unsigned)tex->pf.dwRBitMask, (unsigned)tex->pf.dwGBitMask, (unsigned)tex->pf.dwBBitMask, (unsigned)tex->pf.dwRGBAlphaBitMask, tex->has_key);
        }
    }
    texpool_upload(pool, layer, rgba, tex->width, tex->height);
    free(rgba);
    tex->gl_dirty = 0;
}

/* ---- Objects ---- */

static d3dgl_object* new_object(int kind) {
    d3dgl_object* obj;

    obj = calloc(1, sizeof(*obj));
    if (obj != NULL) {
        obj->kind = kind;
        obj->refs = 1;
    }
    return obj;
}

static void free_object(d3dgl_object* obj) {
    forget_handle(obj);
    if (obj->kind == KIND_SURFACE) {
        if (obj->gl_tex != 0 && G.ready) {
            p_glDeleteTextures(1, &obj->gl_tex);
        }
        if (obj == G.back) {
            G.back = NULL;
            G.shadow = NULL;
        }
        if (obj == G.primary) {
            G.primary = NULL;
        }
        free(obj->pixels);
    }
    free(obj);
}

ULONG d3dgl_Release(d3dgl_object* obj) {
    if (!is_texture_object(obj)) {
        batch_flush();
    }
    if (obj == NULL) {
        return 0;
    }
    obj->refs -= 1;
    if (obj->refs > 0) {
        return (ULONG)obj->refs;
    }
    if (obj->kind == KIND_SURFACE && obj->is_primary) {
        /* the primary surface owns its back buffer */
        if (obj->back != NULL) {
            d3dgl_Release(obj->back);
            obj->back = NULL;
        }
    }
    free_object(obj);
    return 0;
}

HRESULT d3dgl_QueryInterface(d3dgl_object* obj, REFIID iid, LPVOID* out) {
    batch_flush();
    if (obj == NULL || out == NULL) {
        return DDERR_GENERIC;
    }
    if (obj->kind == KIND_DDRAW) {
        if (memcmp(iid, &IID_IDirect3D, sizeof(GUID)) == 0 || memcmp(iid, &IID_IDirect3D2, sizeof(GUID)) == 0) {
            d3dgl_object* d3d = new_object(KIND_D3D);

            if (d3d == NULL) {
                return DDERR_GENERIC;
            }
            *out = d3d;
            return DD_OK;
        }
        if (memcmp(iid, &IID_IDirectDraw2, sizeof(GUID)) == 0) {
            obj->refs += 1;
            *out = obj;
            return DD_OK;
        }
    }
    if (obj->kind == KIND_SURFACE && memcmp(iid, &IID_IDirect3DTexture2, sizeof(GUID)) == 0) {
        obj->refs += 1;
        obj->is_texture = 1;
        *out = obj;
        return DD_OK;
    }
    return DDERR_UNSUPPORTED;
}

HRESULT d3dgl_DirectDrawCreate(GUID* guid, LPDIRECTDRAW* out, IUnknown* outer) {
    d3dgl_object* dd;

    (void)guid;
    (void)outer;
    dd = new_object(KIND_DDRAW);
    if (dd == NULL) {
        return DDERR_GENERIC;
    }
    *out = dd;
    return DD_OK;
}

HRESULT d3dgl_DirectDrawEnumerateA(LPDDENUMCALLBACKA callback, LPVOID context) {
    char name[] = "OpenGL";
    char description[] = "OpenGL (SDL)";

    callback(NULL, name, description, context);
    return DD_OK;
}

/* ---- IDirectDraw ---- */

HRESULT d3dgl_dd_GetCaps(d3dgl_object* dd, LPDDCAPS driver_caps, LPDDCAPS hel_caps) {
    batch_flush();
    (void)dd;
    driver_caps->dwCaps = 0;
    driver_caps->dwCaps2 = 0;
    hel_caps->dwCaps = 0;
    hel_caps->dwCaps2 = 0;
    return DD_OK;
}

HRESULT d3dgl_dd_SetCooperativeLevel(d3dgl_object* dd, HWND window, DWORD flags) {
    batch_flush();
    (void)dd;
    (void)flags;
    if (window != NULL) {
        G.window = window;
    }
    return DD_OK;
}

HRESULT d3dgl_dd_EnumDisplayModes(d3dgl_object* dd, DWORD flags, LPDDSURFACEDESC desc, LPVOID context, LPDDENUMMODESCALLBACK callback) {
    batch_flush();
    DDSURFACEDESC mode;

    (void)dd;
    (void)flags;
    (void)desc;
    memset(&mode, 0, sizeof(mode));
    mode.dwSize = sizeof(mode);
    mode.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    mode.dwWidth = D3DGL_WIDTH;
    mode.dwHeight = D3DGL_HEIGHT;
    mode.ddpfPixelFormat.dwSize = sizeof(mode.ddpfPixelFormat);
    mode.ddpfPixelFormat.dwFlags = DDPF_RGB;
    mode.ddpfPixelFormat.dwRGBBitCount = 16;
    mode.ddpfPixelFormat.dwRBitMask = 0xf800;
    mode.ddpfPixelFormat.dwGBitMask = 0x07e0;
    mode.ddpfPixelFormat.dwBBitMask = 0x001f;
    callback(&mode, context);
    return DD_OK;
}

HRESULT d3dgl_dd_SetDisplayMode(d3dgl_object* dd, DWORD width, DWORD height, DWORD bpp, DWORD refresh, DWORD flags) {
    batch_flush();
    (void)dd;
    (void)width;
    (void)height;
    (void)bpp;
    (void)refresh;
    (void)flags;
    return DD_OK;
}

HRESULT d3dgl_dd_FlipToGDISurface(d3dgl_object* dd) {
    batch_flush();
    (void)dd;
    return DD_OK;
}

static void fill_pixel_format_565(DDPIXELFORMAT* pf) {
    memset(pf, 0, sizeof(*pf));
    pf->dwSize = sizeof(*pf);
    pf->dwFlags = DDPF_RGB;
    pf->dwRGBBitCount = 16;
    pf->dwRBitMask = 0xf800;
    pf->dwGBitMask = 0x07e0;
    pf->dwBBitMask = 0x001f;
}

HRESULT d3dgl_dd_CreateSurface(d3dgl_object* dd, LPDDSURFACEDESC desc, LPDIRECTDRAWSURFACE* out, IUnknown* outer) {
    if (desc == NULL || !(desc->ddsCaps.dwCaps & DDSCAPS_TEXTURE)) {
        batch_flush(); /* a new texture does not touch the picture */
    }
    d3dgl_object* surface;

    (void)dd;
    (void)outer;
    if (desc->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) {
        d3dgl_object* back;

        if (!ensure_gl()) {
            return DDERR_GENERIC;
        }
        surface = new_object(KIND_SURFACE);
        back = new_object(KIND_SURFACE);
        if (surface == NULL || back == NULL) {
            return DDERR_GENERIC;
        }
        surface->is_primary = 1;
        surface->caps = desc->ddsCaps.dwCaps;
        surface->width = back->width = D3DGL_WIDTH;
        surface->height = back->height = D3DGL_HEIGHT;
        fill_pixel_format_565(&surface->pf);
        fill_pixel_format_565(&back->pf);
        back->is_back = 1;
        back->caps = DDSCAPS_BACKBUFFER;
        back->pitch = D3DGL_WIDTH * 2;
        back->pixels = calloc(D3DGL_WIDTH * D3DGL_HEIGHT, 2);
        if (back->pixels == NULL) {
            return DDERR_GENERIC;
        }
        surface->back = back;
        G.primary = surface;
        G.back = back;
        G.shadow = (uint16_t*)back->pixels;
        G.shadow_valid = 1;
        G.gpu_stale = 1;
        *out = surface;
        return DD_OK;
    }

    surface = new_object(KIND_SURFACE);
    if (surface == NULL) {
        return DDERR_GENERIC;
    }
    surface->caps = desc->ddsCaps.dwCaps;
    surface->width = (desc->dwFlags & DDSD_WIDTH) ? desc->dwWidth : D3DGL_WIDTH;
    surface->height = (desc->dwFlags & DDSD_HEIGHT) ? desc->dwHeight : D3DGL_HEIGHT;
    if (desc->ddsCaps.dwCaps & DDSCAPS_ZBUFFER) {
        surface->is_depth = 1;
        *out = surface;
        return DD_OK;
    }
    if (desc->dwFlags & DDSD_PIXELFORMAT) {
        surface->pf = desc->ddpfPixelFormat;
    } else {
        fill_pixel_format_565(&surface->pf);
    }
    if (surface->pf.dwRGBBitCount != 16) {
        free(surface);
        return DDERR_UNSUPPORTED;
    }
    surface->is_texture = (desc->ddsCaps.dwCaps & DDSCAPS_TEXTURE) != 0;
    surface->pitch = (LONG)(surface->width * 2);
    surface->pixels = calloc((size_t)surface->width * surface->height, 2);
    if (surface->pixels == NULL) {
        free(surface);
        return DDERR_GENERIC;
    }
    surface->gl_dirty = 1;
    *out = surface;
    return DD_OK;
}

/* ---- IDirectDrawSurface ---- */

HRESULT d3dgl_surf_Lock(d3dgl_object* surface, LPRECT rect, LPDDSURFACEDESC desc, DWORD flags, HANDLE event) {
    if (!is_texture_object(surface)) {
        batch_flush();
    }
    d3dgl_object* target = surface;

    (void)rect;
    (void)flags;
    (void)event;
    if (surface->is_primary && surface->back != NULL) {
        target = surface->back;
    }
    if (target->pixels == NULL) {
        return DDERR_GENERIC;
    }
    if (target == G.back) {
        gRec2_gl_cnt[6]++;
        if (G.overlay_active) {
            /* still the overlay of this HUD pass */
        } else if (overlay_on() && gRec2_hud_overlay_window && G.overlay_prog != 0) {
            overlay_lock();
        } else {
            make_shadow_current();
        }
    }
    memset(desc, 0, sizeof(*desc));
    desc->dwSize = sizeof(*desc);
    desc->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT;
    desc->dwWidth = target->width;
    desc->dwHeight = target->height;
    desc->lPitch = target->pitch;
    desc->lpSurface = target->pixels;
    desc->ddpfPixelFormat = target->pf;
    return DD_OK;
}

HRESULT d3dgl_surf_Unlock(d3dgl_object* surface, LPVOID rect) {
    if (!is_texture_object(surface)) {
        batch_flush();
    }
    d3dgl_object* target = surface;

    (void)rect;
    if (surface->is_primary && surface->back != NULL) {
        target = surface->back;
    }
    if (target == G.back && G.overlay_active) {
        overlay_composite();
    } else if (target == G.back) {
        G.gpu_stale = 1;
        G.shadow_valid = 1;
    } else {
        target->gl_dirty = 1;
    }
    return DD_OK;
}

HRESULT d3dgl_surf_Blt(d3dgl_object* surface, LPRECT dst_rect, LPDIRECTDRAWSURFACE src, LPRECT src_rect, DWORD flags, LPDDBLTFX fx) {
    if (!is_texture_object(surface)) {
        batch_flush();
    }
    d3dgl_object* target = surface;
    DWORD y;
    DWORD x;
    uint16_t colour;

    if (G.overlay_active) {
        overlay_composite();
    }
    (void)src;
    (void)src_rect;
    if (!(flags & DDBLT_COLORFILL) || fx == NULL) {
        return DDERR_UNSUPPORTED;
    }
    if (surface->is_primary && surface->back != NULL) {
        target = surface->back;
    }
    if (target->pixels == NULL) {
        return DDERR_UNSUPPORTED;
    }
    colour = (uint16_t)fx->dwFillColor;
    gRec2_gl_cnt[7]++;
    if (dst_rect == NULL) {
        for (y = 0; y < target->height; y++) {
            uint16_t* row = (uint16_t*)(target->pixels + y * target->pitch);

            for (x = 0; x < target->width; x++) {
                row[x] = colour;
            }
        }
        if (target == G.back) {
            G.shadow_valid = 1;
            G.gpu_stale = 1;
        } else {
            target->gl_dirty = 1;
        }
        return DD_OK;
    }
    if (target == G.back) {
        make_shadow_current();
    }
    for (y = (DWORD)dst_rect->top; y < (DWORD)dst_rect->bottom && y < target->height; y++) {
        uint16_t* row = (uint16_t*)(target->pixels + y * target->pitch);

        for (x = (DWORD)dst_rect->left; x < (DWORD)dst_rect->right && x < target->width; x++) {
            row[x] = colour;
        }
    }
    if (target == G.back) {
        G.gpu_stale = 1;
    } else {
        target->gl_dirty = 1;
    }
    return DD_OK;
}


HRESULT d3dgl_surf_SetColorKey(d3dgl_object* surface, DWORD flags, LPDDCOLORKEY key) {
    batch_flush();
    (void)flags;
    if (key == NULL) {
        surface->has_key = 0;
    } else {
        surface->has_key = 1;
        surface->key = *key;
    }
    surface->gl_dirty = 1;
    return DD_OK;
}

HRESULT d3dgl_surf_Restore(d3dgl_object* surface) {
    batch_flush();
    (void)surface;
    return DD_OK;
}

HRESULT d3dgl_surf_GetPixelFormat(d3dgl_object* surface, LPDDPIXELFORMAT format) {
    batch_flush();
    *format = surface->pf;
    return DD_OK;
}

HRESULT d3dgl_surf_GetAttachedSurface(d3dgl_object* surface, LPDDSCAPS caps, LPDIRECTDRAWSURFACE* out) {
    batch_flush();
    if ((caps->dwCaps & DDSCAPS_BACKBUFFER) && surface->back != NULL) {
        surface->back->refs += 1;
        *out = surface->back;
        return DD_OK;
    }
    return DDERR_GENERIC;
}

HRESULT d3dgl_surf_AddAttachedSurface(d3dgl_object* surface, LPDIRECTDRAWSURFACE attached) {
    batch_flush();
    surface->depth = attached;
    return DD_OK;
}

int gRec2_trace_frame = -2;

int d3dgl_tracing_frame(void) {
    return gRec2_trace_frame >= 0 && gFrame_number + 1 == gRec2_trace_frame;
}

/* Debugging aid: REC2_DUMP_FRAME=<n> writes the n-th presented frame to REC2_DUMP_PATH (default frame.ppm) */
static void dump_frame_if_requested(void) {
    static int frame_counter = 0;
    static int dump_frame = -2;
    static int trace_flips = -1;
    const char* text;
    const char* path;
    uint8_t* rgba;
    FILE* f;
    int y;

    if (dump_frame == -2) {
        text = getenv("REC2_DUMP_FRAME");
        dump_frame = (text != NULL) ? atoi(text) : -1;
    }
    frame_counter += 1;
    gFrame_number = frame_counter;
    if (trace_flips < 0) {
        trace_flips = (getenv("REC2_TRACE_FLIPS") != NULL);
    }
    if (trace_flips) {
        fprintf(stderr, "d3dgl: flip %d at %llu ms\n", frame_counter, (unsigned long long)SDL_GetTicks());
    }
    {
        /* REC2_DUMP_TRIGGER=<file>: when the file exists, dump the current frame next to it and remove it */
        const char* trigger = getenv("REC2_DUMP_TRIGGER");
        static char trigger_path[512];

        if (trigger != NULL && (frame_counter % 4) == 0) {
            FILE* t = fopen(trigger, "rb");

            if (t != NULL) {
                fclose(t);
                remove(trigger);
                snprintf(trigger_path, sizeof(trigger_path), "%s.%d.ppm", trigger, frame_counter);
                dump_frame = frame_counter + 4;
                gRec2_trace_frame = frame_counter + 4;
                setenv("REC2_DUMP_PATH", trigger_path, 1);
            }
        }
    }
    if (dump_frame < 0 || frame_counter != dump_frame) {
        return;
    }
    path = getenv("REC2_DUMP_PATH");
    if (path == NULL) {
        path = "frame.ppm";
    }
    rgba = malloc(D3DGL_WIDTH * D3DGL_HEIGHT * 4);
    f = fopen(path, "wb");
    if (rgba == NULL || f == NULL) {
        free(rgba);
        if (f != NULL) {
            fclose(f);
        }
        return;
    }
    sync_single();
    p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    fprintf(f, "P6\n%d %d\n255\n", D3DGL_WIDTH, D3DGL_HEIGHT);
    for (y = 0; y < D3DGL_HEIGHT; y++) {
        int x;
        const uint8_t* row = rgba + 4 * D3DGL_WIDTH * y; /* framebuffer row 0 is the top of the picture */

        for (x = 0; x < D3DGL_WIDTH; x++) {
            fwrite(row + 4 * x, 1, 3, f);
        }
    }
    fclose(f);
    free(rgba);
    fprintf(stderr, "d3dgl: wrote frame %d to %s\n", frame_counter, path);
}

/* F12 saves the 640x480 framebuffer as screenshot-NNNN.png in the current directory (uncompressed PNG, no zlib needed) */
static uint32_t png_crc(uint32_t crc, const uint8_t* p, size_t n) {
    size_t i;
    int k;

    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (k = 0; k < 8; k++) {
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
        }
    }
    return crc;
}

static void png_chunk(FILE* f, const char* type, const uint8_t* data, uint32_t len) {
    uint8_t hdr[8];
    uint8_t tail[4];
    uint32_t crc;

    hdr[0] = len >> 24; hdr[1] = len >> 16; hdr[2] = len >> 8; hdr[3] = len;
    memcpy(hdr + 4, type, 4);
    crc = png_crc(0xffffffffu, hdr + 4, 4);
    if (len != 0) {
        crc = png_crc(crc, data, len);
    }
    crc = ~crc;
    tail[0] = crc >> 24; tail[1] = crc >> 16; tail[2] = crc >> 8; tail[3] = crc;
    fwrite(hdr, 1, 8, f);
    if (len != 0) {
        fwrite(data, 1, len, f);
    }
    fwrite(tail, 1, 4, f);
}

static void save_screenshot_png(void) {
    static int number = 0;
    char path[64];
    uint8_t* rgba;
    uint8_t* raw;
    uint8_t* z;
    size_t raw_len, z_len, pos, off;
    uint32_t a = 1, b = 0;
    uint8_t ihdr[13];
    int x, y;
    FILE* f;
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };

    rgba = malloc(D3DGL_WIDTH * D3DGL_HEIGHT * 4);
    raw_len = (size_t)D3DGL_HEIGHT * (1 + 3 * D3DGL_WIDTH);
    raw = malloc(raw_len);
    z_len = 2 + raw_len + ((raw_len + 65534) / 65535) * 5 + 4;
    z = malloc(z_len);
    if (rgba == NULL || raw == NULL || z == NULL) {
        goto done;
    }
    sync_single();
    p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4);
    p_glReadPixels(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    for (y = 0; y < D3DGL_HEIGHT; y++) {
        raw[(size_t)y * (1 + 3 * D3DGL_WIDTH)] = 0;
        for (x = 0; x < D3DGL_WIDTH; x++) {
            memcpy(raw + (size_t)y * (1 + 3 * D3DGL_WIDTH) + 1 + 3 * x, rgba + 4 * ((size_t)y * D3DGL_WIDTH + x), 3);
        }
    }
    for (pos = 0; pos < raw_len; pos++) {
        a = (a + raw[pos]) % 65521u;
        b = (b + a) % 65521u;
    }
    z[0] = 0x78; z[1] = 0x01;
    off = 2;
    for (pos = 0; pos < raw_len;) {
        size_t n = raw_len - pos > 65535 ? 65535 : raw_len - pos;

        z[off++] = (pos + n == raw_len) ? 1 : 0;
        z[off++] = n & 0xff; z[off++] = n >> 8;
        z[off++] = ~n & 0xff; z[off++] = (~n >> 8) & 0xff;
        memcpy(z + off, raw + pos, n);
        off += n;
        pos += n;
    }
    b = (b << 16) | a;
    z[off++] = b >> 24; z[off++] = b >> 16; z[off++] = b >> 8; z[off++] = b;
    snprintf(path, sizeof(path), "screenshot-%04d.png", number++);
    f = fopen(path, "wb");
    if (f == NULL) {
        goto done;
    }
    ihdr[0] = 0; ihdr[1] = 0; ihdr[2] = D3DGL_WIDTH >> 8; ihdr[3] = D3DGL_WIDTH & 0xff;
    ihdr[4] = 0; ihdr[5] = 0; ihdr[6] = D3DGL_HEIGHT >> 8; ihdr[7] = D3DGL_HEIGHT & 0xff;
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    fwrite(sig, 1, 8, f);
    png_chunk(f, "IHDR", ihdr, 13);
    png_chunk(f, "IDAT", z, (uint32_t)off);
    png_chunk(f, "IEND", NULL, 0);
    fclose(f);
    fprintf(stderr, "d3dgl: wrote %s\n", path);
done:
    free(rgba);
    free(raw);
    free(z);
}

static void screenshot_key_check(void) {
    static int was_down = 0;
    const bool* keys = SDL_GetKeyboardState(NULL);
    int down = keys != NULL && keys[SDL_SCANCODE_F12];
    static int frames = 0;

    /* TEST-AID: no keyboard available (VM): touch /tmp/rec2-shot (or $REC2_SHOT_TRIGGER) and the next frames save a screenshot */
#ifdef __SWITCH__
    /* on the Switch only with SHOT_TRIGGER set: no SD card access every few frames */
    if ((++frames % 8) == 0 && getenv("REC2_SHOT_TRIGGER") != NULL) {
#else
    if ((++frames % 8) == 0) {
#endif
        const char* trigger = getenv("REC2_SHOT_TRIGGER");
        FILE* t = fopen(trigger != NULL ? trigger : "/tmp/rec2-shot", "rb");

        if (t != NULL) {
            fclose(t);
            remove(trigger != NULL ? trigger : "/tmp/rec2-shot");
            down = 1;
            was_down = 0;
        }
    }
    if ((frames % 8) == 4) {
        FILE* t = fopen("/tmp/rec2-trace", "rb");

        if (t != NULL) {
            fclose(t);
            remove("/tmp/rec2-trace");
            gRec2_trace_frame = gFrame_number + 1; /* log every draw call of the next frame to stderr */
        }
    }
    if (down && !was_down) {
        save_screenshot_png();
    }
    was_down = down;
}

static HRESULT surf_flip(d3dgl_object* surface, LPDIRECTDRAWSURFACE override_surface, DWORD flags) {
    int window_width;
    int window_height;
    float scale;
    int view_width;
    int view_height;


    (void)surface;
    (void)override_surface;
    (void)flags;
    if (!G.ready) {
        return DDERR_GENERIC;
    }
    if (G.overlay_active) {
        overlay_composite();
    }
    make_gpu_current();
    sync_single();
    dump_frame_if_requested();
    screenshot_key_check();
#ifdef __SWITCH__
    {
        /*
         * The loading screen drawn by main.c stays up while the game only has black frames (start-up, data loading):
         * those flips are not presented. Checking stops at the first frame with content.
         */
        static int hold_loading = 1;

        if (hold_loading) {
            static uint8_t probe[D3DGL_WIDTH * D3DGL_HEIGHT * 4];
            int i;
            int lit = 0;

            p_glBindFramebuffer(GL_FRAMEBUFFER, G.fbo);
            p_glReadPixels(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, probe);
            for (i = 0; i < D3DGL_WIDTH * D3DGL_HEIGHT; i += 7) {
                if (probe[i * 4] > 6 || probe[i * 4 + 1] > 6 || probe[i * 4 + 2] > 6) {
                    lit++;
                }
            }
            if (lit < 200 && SDL_GetTicks() < 40000) {
                return DD_OK;
            }
            hold_loading = 0;
        }
    }
#endif
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    SDL_GetWindowSizeInPixels(G.window, &window_width, &window_height);
    p_glDisable(GL_SCISSOR_TEST);
    p_glDisable(GL_DEPTH_TEST);
    p_glDisable(GL_BLEND);
    p_glDisable(GL_CULL_FACE);
    p_glViewport(0, 0, window_width, window_height);
    p_glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    p_glClear(GL_COLOR_BUFFER_BIT);

    /* keep the 4:3 picture and letterbox it */
    scale = (float)window_width / D3DGL_WIDTH;
    if ((float)window_height / D3DGL_HEIGHT < scale) {
        scale = (float)window_height / D3DGL_HEIGHT;
    }
#ifdef __SWITCH__
    /* stretch the whole frame to the 16:9 screen; the 3D cameras compensate with a wider aspect (see 02-init.c) */
    view_width = window_width;
    view_height = window_height;
    p_glViewport(0, 0, view_width, view_height);
#else
    view_width = (int)(D3DGL_WIDTH * scale);
    view_height = (int)(D3DGL_HEIGHT * scale);
    p_glViewport((window_width - view_width) / 2, (window_height - view_height) / 2, view_width, view_height);
#endif
    p_glUseProgram(G.present_prog);
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, G.color_tex);
    {
        /* bilinear scaling of the frame, switched by the Custom graphics menu (gRec2_filter, see rec2-gfx.h) */
        static int applied_filter = -1;

        if (gRec2_filter != applied_filter) {
            applied_filter = gRec2_filter;
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, applied_filter ? GL_LINEAR : GL_NEAREST);
            p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, applied_filter ? GL_LINEAR : GL_NEAREST);
        }
    }
    p_glBindVertexArray(G.vao);
    p_glDrawArrays(GL_TRIANGLES, 0, 3);
    {
        /* measurement aid (REC2_PERF_FINISH=1): wait for the GPU here so that the time of the swap shows the GPU's share */
        static int finish = -1;

        if (finish < 0) {
            finish = getenv("REC2_PERF_FINISH") != NULL;
        }
        if (finish) {
            p_glFinish();
        }
    }
    SDL_GL_SwapWindow(G.window);
    return DD_OK;
}

HRESULT d3dgl_surf_Flip(d3dgl_object* surface, LPDIRECTDRAWSURFACE override_surface, DWORD flags) {
    batch_flush();
    Uint64 t0 = PERF_T();
    HRESULT r = surf_flip(surface, override_surface, flags);

    PERF_ADD(9, t0);
    return r;
}

/* ---- IDirect3D ---- */

static void describe_device(D3DDEVICEDESC* desc, int hardware) {
    memset(desc, 0, sizeof(*desc));
    desc->dwSize = sizeof(*desc);
    if (hardware) {
        desc->dwFlags = D3DDD_COLORMODEL | D3DDD_DEVCAPS | D3DDD_TRICAPS | D3DDD_DEVICEZBUFFERBITDEPTH;
        desc->dcmColorModel = 2; /* D3DCOLOR_RGB */
    } else {
        desc->dwFlags = D3DDD_TRICAPS | D3DDD_DEVICEZBUFFERBITDEPTH;
        desc->dcmColorModel = 0;
    }
    desc->dpcTriCaps.dwSize = sizeof(desc->dpcTriCaps);
    desc->dpcTriCaps.dwTextureCaps = D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_TRANSPARENCY;
    desc->dwDeviceRenderBitDepth = 0x400;
    desc->dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    desc->dwMaxBufferSize = 0;
    desc->dwMaxVertexCount = 65535;
    desc->dwMinTextureWidth = 1;
    desc->dwMinTextureHeight = 1;
    desc->dwMaxTextureWidth = 2048;
    desc->dwMaxTextureHeight = 2048;
}

HRESULT d3dgl_d3d_EnumDevices(d3dgl_object* d3d, LPD3DENUMDEVICESCALLBACK callback, LPVOID context) {
    batch_flush();
    D3DDEVICEDESC hardware;
    D3DDEVICEDESC software;
    GUID guid = IID_IDirect3DHALDevice;
    char name[] = "OpenGL";
    char description[] = "OpenGL (SDL)";

    (void)d3d;
    describe_device(&hardware, 1);
    describe_device(&software, 0);
    callback(&guid, description, name, &hardware, &software, context);
    return D3D_OK;
}

HRESULT d3dgl_d3d_CreateDevice(d3dgl_object* d3d, REFCLSID guid, LPDIRECTDRAWSURFACE surface, LPDIRECT3DDEVICE2* out) {
    batch_flush();
    d3dgl_object* device;

    (void)d3d;
    (void)guid;
    (void)surface;
    if (!ensure_gl()) {
        return D3DERR_GENERIC;
    }
    device = new_object(KIND_DEVICE);
    if (device == NULL) {
        return D3DERR_GENERIC;
    }
    *out = device;
    return D3D_OK;
}

HRESULT d3dgl_d3d_CreateViewport(d3dgl_object* d3d, LPDIRECT3DVIEWPORT2* out, IUnknown* outer) {
    batch_flush();
    d3dgl_object* viewport;

    (void)d3d;
    (void)outer;
    viewport = new_object(KIND_VIEWPORT);
    if (viewport == NULL) {
        return D3DERR_GENERIC;
    }
    *out = viewport;
    return D3D_OK;
}

HRESULT d3dgl_d3d_CreateMaterial(d3dgl_object* d3d, LPDIRECT3DMATERIAL2* out, IUnknown* outer) {
    batch_flush();
    d3dgl_object* material;

    (void)d3d;
    (void)outer;
    material = new_object(KIND_MATERIAL);
    if (material == NULL) {
        return D3DERR_GENERIC;
    }
    *out = material;
    return D3D_OK;
}

/* ---- IDirect3DDevice2 ---- */

HRESULT d3dgl_dev_BeginScene(d3dgl_object* device) {
    batch_flush();
    (void)device;
    return D3D_OK;
}

HRESULT d3dgl_dev_EndScene(d3dgl_object* device) {
    batch_flush();
    (void)device;
    return D3D_OK;
}

HRESULT d3dgl_dev_SetCurrentViewport(d3dgl_object* device, LPDIRECT3DVIEWPORT2 viewport) {
    batch_flush();
    (void)device;
    (void)viewport;
    return D3D_OK;
}

HRESULT d3dgl_dev_AddViewport(d3dgl_object* device, LPDIRECT3DVIEWPORT2 viewport) {
    batch_flush();
    (void)device;
    (void)viewport;
    return D3D_OK;
}

HRESULT d3dgl_dev_EnumTextureFormats(d3dgl_object* device, LPD3DENUMTEXTUREFORMATSCALLBACK callback, LPVOID context) {
    batch_flush();
    DDSURFACEDESC desc;

    (void)device;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_PIXELFORMAT;
    desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
    desc.ddpfPixelFormat.dwRGBBitCount = 16;

    /* RGB555 */
    desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
    desc.ddpfPixelFormat.dwRBitMask = 0x7c00;
    desc.ddpfPixelFormat.dwGBitMask = 0x03e0;
    desc.ddpfPixelFormat.dwBBitMask = 0x001f;
    desc.ddpfPixelFormat.dwRGBAlphaBitMask = 0;
    callback(&desc, context);

    /* RGB565 */
    desc.ddpfPixelFormat.dwRBitMask = 0xf800;
    desc.ddpfPixelFormat.dwGBitMask = 0x07e0;
    desc.ddpfPixelFormat.dwBBitMask = 0x001f;
    callback(&desc, context);

    /* ARGB4444 */
    desc.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
    desc.ddpfPixelFormat.dwRBitMask = 0x0f00;
    desc.ddpfPixelFormat.dwGBitMask = 0x00f0;
    desc.ddpfPixelFormat.dwBBitMask = 0x000f;
    desc.ddpfPixelFormat.dwRGBAlphaBitMask = 0xf000;
    callback(&desc, context);
    return D3D_OK;
}

HRESULT d3dgl_dev_SetRenderState(d3dgl_object* device, D3DRENDERSTATETYPE type, DWORD value) {
    (void)device;
    if (type < 64) {
        G.state[type] = value;
    }
    return D3D_OK;
}


static GLenum blend_factor(DWORD d3d_value, GLenum fallback) {
    switch (d3d_value) {
    case 1:
        return GL_ZERO;
    case 2:
        return GL_ONE;
    case 3:
        return GL_SRC_COLOR;
    case 4:
        return GL_ONE_MINUS_SRC_COLOR;
    case 5:
        return GL_SRC_ALPHA;
    case 6:
        return GL_ONE_MINUS_SRC_ALPHA;
    case 7:
        return GL_DST_ALPHA;
    case 8:
        return GL_ONE_MINUS_DST_ALPHA;
    case 9:
        return GL_DST_COLOR;
    case 10:
        return GL_ONE_MINUS_DST_COLOR;
    case 11:
        return GL_SRC_ALPHA_SATURATE;
    default:
        return fallback;
    }
}

static GLenum compare_function(DWORD d3d_value) {
    /* The D3D driver assumes depth grows towards the viewer (near = large), but the
     * Brender pipeline feeding it produces the opposite (near = small). Swap the
     * directional comparisons so the original visual semantics are preserved. */
    switch (d3d_value) {
    case D3DCMP_NEVER:
        return GL_NEVER;
    case D3DCMP_LESS:
        return GL_GREATER;
    case D3DCMP_EQUAL:
        return GL_EQUAL;
    case D3DCMP_GREATER:
        return GL_LESS;
    case D3DCMP_NOTEQUAL:
        return GL_NOTEQUAL;
    case D3DCMP_GREATEREQUAL:
        return GL_LEQUAL;
    case D3DCMP_ALWAYS:
        return GL_ALWAYS;
    case D3DCMP_LESSEQUAL:
    default:
        return GL_GEQUAL;
    }
}


/* ---- GL texture cache keyed by texture contents ----
 * The game destroys and recreates its device textures whenever a texture flips between the opaque and the blended
 * pass, so the same pixels reach Texture::Load again and again. Re-converting and re-uploading them dominated the
 * frame time on the Switch. GL textures are therefore found by a hash of the contents and shared. */
typedef struct tTexCacheEntry_s {
    uint64_t hash;
    GLuint tex;
    DWORD width;
    DWORD height;
    unsigned last_use;
    int pool;  /* texture pool and layer holding the pixels */
    int layer;
    unsigned char warmed; /* TEST-AID: uploaded by the prewarm */
    unsigned char used;   /* TEST-AID: found by a draw after the prewarm */
} tTexCacheEntry;

#define TEXCACHE_MAX 2048
#define TEXCACHE_PIXEL_BUDGET (24u * 1024u * 1024u)
static tTexCacheEntry texcache[TEXCACHE_MAX];
static int texcache_count;
static unsigned long texcache_pixels;
static unsigned texcache_clock;
/* TEST-AID (PREWARMUSE): which prewarmed textures the race really used, and which in-race uploads the prewarm missed */
static int warm_ev_used;    /* prewarmed entries a draw found */
static int warm_miss_total; /* in-race uploads */
static int warm_miss_same_size; /* ... of which a prewarmed entry of that size existed (content changed or evicted) */

static uint64_t hash_mix(uint64_t h, uint64_t v) {
    h = (h ^ v) * 0x9E3779B97F4A7C15ULL;
    return h ^ (h >> 29);
}

static uint64_t texture_content_hash(const d3dgl_object* t) {
    uint64_t h = 0xcbf29ce484222325ULL;
    size_t bytes = (size_t)t->width * t->height * 2;
    size_t i;
    const uint8_t* p = (const uint8_t*)t->pixels;

    h = hash_mix(h, ((uint64_t)t->width << 32) | t->height);
    h = hash_mix(h, ((uint64_t)t->pf.dwRBitMask << 32) | t->pf.dwGBitMask);
    h = hash_mix(h, ((uint64_t)t->pf.dwBBitMask << 32) | t->pf.dwRGBAlphaBitMask);
    h = hash_mix(h, t->has_key ? (((uint64_t)t->key.dwColorSpaceLowValue << 32) | t->key.dwColorSpaceHighValue) | 0x8000000000000000ULL : 0);
    for (i = 0; i + 8 <= bytes; i += 8) {
        uint64_t v;

        memcpy(&v, p + i, 8);
        h = hash_mix(h, v);
    }
    for (; i < bytes; i++) {
        h = hash_mix(h, p[i]);
    }
    return h;
}

static void texcache_evict(int index) {
    batch_flush(); /* the open batch may still use this layer */
    texcache_pixels -= (unsigned long)texcache[index].width * texcache[index].height;
    texpool_free(texcache[index].pool, texcache[index].layer);
    texcache[index].tex = 0;
}

/* Returns the cache entry holding the GL texture for this texture's current contents, uploading it if needed. */
static tTexCacheEntry* texcache_get(d3dgl_object* t) {
    int i;
    int slot = -1;
    unsigned long pixels = (unsigned long)t->width * t->height;

    texcache_clock++;
    if (t->cache_hint >= 0 && t->cache_hint < texcache_count) {
        tTexCacheEntry* e = &texcache[t->cache_hint];

        if (e->tex != 0 && e->hash == t->content_hash && e->width == t->width && e->height == t->height) {
            e->last_use = texcache_clock;
            if (warm_done && !warm_active && e->warmed && !e->used) {
                e->used = 1;
                warm_ev_used++;
            }
            return e;
        }
    }
    for (i = 0; i < texcache_count; i++) {
        tTexCacheEntry* e = &texcache[i];

        if (e->tex != 0 && e->hash == t->content_hash && e->width == t->width && e->height == t->height) {
            e->last_use = texcache_clock;
            t->cache_hint = i;
            if (warm_done && !warm_active && e->warmed && !e->used) {
                e->used = 1;
                warm_ev_used++;
            }
            return e;
        }
    }
    /* miss: make room, then convert and upload */
    while (texcache_pixels + pixels > TEXCACHE_PIXEL_BUDGET && texcache_pixels != 0) {
        int oldest = -1;

        for (i = 0; i < texcache_count; i++) {
            if (texcache[i].tex != 0 && (oldest < 0 || (int)(texcache[i].last_use - texcache[oldest].last_use) < 0)) {
                oldest = i;
            }
        }
        if (oldest < 0) {
            break;
        }
        texcache_evict(oldest);
    }
    for (i = 0; i < texcache_count; i++) {
        if (texcache[i].tex == 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (texcache_count < TEXCACHE_MAX) {
            slot = texcache_count++;
        } else {
            int oldest = 0;

            for (i = 1; i < texcache_count; i++) {
                if ((int)(texcache[i].last_use - texcache[oldest].last_use) < 0) {
                    oldest = i;
                }
            }
            texcache_evict(oldest);
            slot = oldest;
        }
    }
    if (!texpool_alloc(t->width, t->height, &texcache[slot].pool, &texcache[slot].layer)) {
        return NULL;
    }
    {
        Uint64 t0 = PERF_T();

        upload_texture(t, texcache[slot].pool, texcache[slot].layer);
        gRec2_gl_cnt[5]++;
        texcache[slot].warmed = (unsigned char)(warm_active != 0);
        texcache[slot].used = 0;
        if (warm_done && !warm_active) {
            int k;
            int same = 0;

            warm_miss_total++;
            for (k = 0; k < texcache_count; k++) {
                if (k != slot && texcache[k].tex != 0 && texcache[k].warmed && texcache[k].width == t->width && texcache[k].height == t->height) {
                    same = 1;
                    break;
                }
            }
            warm_miss_same_size += same;
            warm_miss_dyn += t->dyn;
            if (warm_miss_total <= 400) {
                fprintf(stderr, "PREWARMUSE miss %dx%d same_size_warmed=%d hash=%08x handle_pixels=%p\n", (int)t->width, (int)t->height, same, (unsigned)(t->content_hash >> 32), (void*)t->pixels);
            }
        }
        PERF_ADD(8, t0);
    }
    texcache[slot].hash = t->content_hash;
    texcache[slot].tex = 1; /* in use */
    texcache[slot].width = t->width;
    texcache[slot].height = t->height;
    texcache[slot].last_use = texcache_clock;
    texcache_pixels += pixels;
    t->cache_hint = slot;
    return &texcache[slot];
}

/* The fog table of the original Glide driver (3dfx_win.bdd 0x10001100): the entries from 4*log2(fog_min) to
 * 4*log2(fog_max) ramp linearly from 0 to 255, the ones before are 0 and the ones after 255. The indices are
 * truncated and compared unsigned as in the original, so a fog_min below 1 gives a table of zeros (no fog). */
static void build_fog_table(DWORD start_bits, DWORD end_bits) {
    union {
        DWORD d;
        float f;
    } start, end;
    float k;
    uint32_t lo, hi, i;

    start.d = start_bits;
    end.d = end_bits;
    k = (float)(4.0 / log(2.0));
    lo = (uint32_t)(int32_t)(log((double)start.f) * (double)k);
    hi = (uint32_t)(int32_t)(log((double)end.f) * (double)k);
    for (i = 0; i < 64; i++) {
        uint8_t value;

        if (i < lo) {
            value = 0;
        } else if (i <= hi) {
            /* hi == lo would divide by zero in the original */
            value = (hi == lo) ? 0xff : (uint8_t)((255u * i - 255u * lo) / (hi - lo));
        } else {
            value = 0xff;
        }
        G.fog_table[i] = (GLfloat)value;
    }
}

static void apply_fog_state(void) {
    static int last_fog = -1;
    static DWORD last_colour, last_start, last_end;
    static GLuint last_prog = GLC_UNKNOWN;
    DWORD colour;

    if (last_prog != G.scene_prog) {
        last_prog = G.scene_prog;
        last_fog = -1;
    }
    if (!G.state[D3DRENDERSTATE_FOGENABLE]) {
        if (last_fog != 0) {
            last_fog = 0;
            p_glUniform1i(G.u_fog, 0);
        }
        return;
    }
    if (!G.fog_table_valid || G.fog_start != G.state[D3DRENDERSTATE_FOGTABLESTART] || G.fog_end != G.state[D3DRENDERSTATE_FOGTABLEEND]) {
        G.fog_start = G.state[D3DRENDERSTATE_FOGTABLESTART];
        G.fog_end = G.state[D3DRENDERSTATE_FOGTABLEEND];
        build_fog_table(G.fog_start, G.fog_end);
        G.fog_table_valid = 1;
    }
    colour = G.state[D3DRENDERSTATE_FOGCOLOR];
    if (last_fog == 1 && last_colour == colour && last_start == G.fog_start && last_end == G.fog_end) {
        return;
    }
    last_fog = 1;
    last_colour = colour;
    last_start = G.fog_start;
    last_end = G.fog_end;
    p_glUniform1i(G.u_fog, 1);
    p_glUniform3f(G.u_fog_colour, (GLfloat)((colour >> 16) & 0xff) / 255.f, (GLfloat)((colour >> 8) & 0xff) / 255.f, (GLfloat)(colour & 0xff) / 255.f);
    p_glUniform1fv(G.u_fog_table, 64, G.fog_table);
}

extern float gRec2_distance_fog[10];

/* Distance fog added by the game before the draw distance (see Rec2DistanceFogOn): not applied to 2D drawing */
static void apply_distance_fog(void) {
    static float last[9] = { -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f };
    static GLuint last_prog = GLC_UNKNOWN;
    int active = gRec2_distance_fog[5] != 0.0f && G.state[D3DRENDERSTATE_ZENABLE];
    int sky = gRec2_distance_fog[6] != 0.0f;
    float now[9];
    int i;

    for (i = 0; i < 5; i++) {
        now[i] = (active || sky) ? gRec2_distance_fog[i] : 0.0f;
    }
    if (!active) {
        now[0] = now[1] = 0.0f;
    }
    now[5] = sky ? 1.0f : 0.0f;
    now[6] = sky ? gRec2_distance_fog[7] : 0.0f;
    now[7] = sky ? gRec2_distance_fog[8] : 0.0f;
    now[8] = sky ? gRec2_distance_fog[9] : 0.0f;
    if (last_prog == G.scene_prog && memcmp(now, last, sizeof(now)) == 0) {
        return;
    }
    last_prog = G.scene_prog;
    memcpy(last, now, sizeof(now));
    p_glUniform4f(G.u_dfog, now[0], now[1], 0.0f, 0.0f);
    p_glUniform3f(G.u_dfog_colour, now[2], now[3], now[4]);
    p_glUniform4f(G.u_skyfog, now[5], now[6], now[7], now[8]);
}

static void apply_render_state(void) {
    int textured = 0;

    static int last_flat = -1, last_textured = -1, last_blendmode = -1, size_set = 0;
    static GLuint last_scene_prog = GLC_UNKNOWN;
    int flat;

    p_glUseProgram(G.scene_prog);
    if (last_scene_prog != G.scene_prog) {
        last_scene_prog = G.scene_prog;
        last_flat = last_textured = last_blendmode = -1;
        size_set = 0;
    }
    if (!size_set) {
        p_glUniform2f(G.u_size, (GLfloat)D3DGL_WIDTH, (GLfloat)D3DGL_HEIGHT);
        size_set = 1;
    }

    if (G.state[D3DRENDERSTATE_ZENABLE]) {
        p_glEnable(GL_DEPTH_TEST);
    } else {
        p_glDisable(GL_DEPTH_TEST);
    }
    p_glDepthMask(G.state[D3DRENDERSTATE_ZWRITEENABLE] ? GL_TRUE : GL_FALSE);
    p_glDepthFunc(compare_function(G.state[D3DRENDERSTATE_ZFUNC]));

    /* The picture is rendered with y pointing down the framebuffer, which mirrors the winding */
    switch (G.state[D3DRENDERSTATE_CULLMODE]) {
    case D3DCULL_CW:
        p_glEnable(GL_CULL_FACE);
        p_glCullFace(GL_FRONT);
        break;
    case D3DCULL_CCW:
        p_glEnable(GL_CULL_FACE);
        p_glCullFace(GL_BACK);
        break;
    default:
        p_glDisable(GL_CULL_FACE);
        break;
    }

    if (G.state[D3DRENDERSTATE_ALPHABLENDENABLE]) {
        p_glEnable(GL_BLEND);
        p_glBlendFunc(blend_factor(G.state[D3DRENDERSTATE_SRCBLEND], GL_ONE), blend_factor(G.state[D3DRENDERSTATE_DESTBLEND], GL_ZERO));
    } else {
        p_glDisable(GL_BLEND);
    }

    flat = G.state[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT;
    if (flat != last_flat) {
        last_flat = flat;
        p_glUniform1i(G.u_flat, flat);
    }

    /* the texture of the draw was resolved before its vertices were built (resolve_texture) */
    if (G.cur_entry != NULL) {
        tTexPool* pool = &texpool[G.cur_entry->pool];
        GLint filter;

        bind_array(pool->tex);
        filter = (G.state[D3DRENDERSTATE_TEXTUREMAG] == 2 || G.tex_linear) ? GL_LINEAR : GL_NEAREST;
        if (pool->mag != filter) {
            p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, filter);
            pool->mag = filter;
        }
        filter = (G.state[D3DRENDERSTATE_TEXTUREMIN] == 2 || G.tex_linear) ? GL_LINEAR : GL_NEAREST;
        if (G.mipmap) {
            /* blend between the two nearest mip levels in either case; the game's choice still decides within a level */
            filter = (filter == GL_LINEAR) ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
        }
        if (pool->min != filter) {
            p_glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, filter);
            pool->min = filter;
        }
        textured = 1;
    } else {
        bind_array(G.white_array);
    }
    if (textured != last_textured) {
        last_textured = textured;
        p_glUniform1i(G.u_textured, textured);
    }
    if ((int)G.state[D3DRENDERSTATE_TEXTUREMAPBLEND] != last_blendmode) {
        last_blendmode = (int)G.state[D3DRENDERSTATE_TEXTUREMAPBLEND];
        p_glUniform1i(G.u_blendmode, last_blendmode);
    }
    apply_fog_state();
    apply_distance_fog();
}

static void put_vertex(tGLVertex* out, const D3DTLVERTEX* in) {
    out->x = in->sx;
    out->y = in->sy;
    out->z = in->sz;
    out->rhw = in->rhw;
    out->r = (uint8_t)(in->color >> 16);
    out->g = (uint8_t)(in->color >> 8);
    out->b = (uint8_t)(in->color);
    out->a = (uint8_t)(in->color >> 24);
    out->u = in->tu;
    out->v = in->tv;
    out->layer = G.cur_layer;
    out->keyed = G.cur_keyed;
}

/* Debugging aid: REC2_TRACE_DRAWS=1 logs a window of draw calls */
static int trace_draws(void) {
    static int enabled = -1;

    if (enabled < 0) {
        enabled = (getenv("REC2_TRACE_DRAWS") != NULL);
    }
    return enabled || gRec2_trace_frame >= 0;
}

/* Finds (uploading if needed) the texture of the coming draw: G.cur_entry, G.cur_layer, G.cur_keyed */
/* The render state equals the open batch's, apart from the texture handle (the texture travels with the vertices) */
static int same_state_but_texture(void) {
    DWORD saved = G.batch_state[D3DRENDERSTATE_TEXTUREHANDLE];
    int same;

    G.batch_state[D3DRENDERSTATE_TEXTUREHANDLE] = G.state[D3DRENDERSTATE_TEXTUREHANDLE];
    same = memcmp(G.state, G.batch_state, sizeof(G.state)) == 0;
    G.batch_state[D3DRENDERSTATE_TEXTUREHANDLE] = saved;
    return same;
}

static void resolve_texture(void) {
    DWORD handle = G.state[D3DRENDERSTATE_TEXTUREHANDLE];
    d3dgl_object* texture = (handle != 0 && handle <= (DWORD)G.count_handles) ? G.handles[handle] : NULL;

    G.cur_entry = NULL;
    G.cur_layer = 0.0f;
    G.cur_keyed = 0.0f;
    if (texture == NULL || texture->kind != KIND_SURFACE || texture->pixels == NULL) {
        return;
    }
    if (texture->gl_dirty || !texture->hash_valid) {
        Uint64 t0 = PERF_T();

        texture->content_hash = texture_content_hash(texture);
        gRec2_gl_cnt[4]++;
        gRec2_gl_cnt[8] += texture->width * texture->height * 2 / 1024;
        PERF_ADD(7, t0);
        texture->hash_valid = 1;
        texture->gl_dirty = 0;
    }
    G.cur_entry = texcache_get(texture);
    if (G.cur_entry != NULL) {
        G.cur_layer = (float)G.cur_entry->layer;
        G.cur_keyed = texture->has_key ? 1.0f : 0.0f;
    }
}

void d3dgl_warm_note_update(void) {
    if (warm_done && !warm_active) {
        warm_upd_calls++;
    }
}

void d3dgl_warm_begin(void) {
    warm_up_total = 0;
    warm_upd_calls = 0;
    warm_load_changes = 0;
    warm_load_changes_upd = 0;
    warm_miss_dyn = 0;
    warm_active = 1;
    warm_done = 0;
    warm_ev_used = 0;
    warm_miss_total = 0;
    warm_miss_same_size = 0;
}

void d3dgl_warm_end(void) {
    double ms_per_tick = 1000.0 / (double)SDL_GetPerformanceFrequency();

    fprintf(stderr, "PREWARMUSE staging (CPU: conversion copies and mips) %.1f ms\n", (double)warm_up_total * ms_per_tick);
    texpool_stage_flush();
    warm_active = 0;
    warm_done = 1;
}

/* TEST-AID: called at RACE OVER */
void d3dgl_warm_report(void) {
    int i;
    int warmed = 0;
    int used = 0;
    unsigned long warmed_px = 0;
    unsigned long unused_px = 0;

    for (i = 0; i < texcache_count; i++) {
        if (texcache[i].tex != 0 && texcache[i].warmed) {
            warmed++;
            warmed_px += (unsigned long)texcache[i].width * texcache[i].height;
            if (texcache[i].used) {
                used++;
            } else {
                unused_px += (unsigned long)texcache[i].width * texcache[i].height;
            }
        }
    }
    fprintf(stderr, "PREWARMUSE update path: %d d3d_load update calls, %d tex_Load content changes (%d via update path), %d in-race uploads of update-path textures\n", warm_upd_calls, warm_load_changes, warm_load_changes_upd, warm_miss_dyn);
    fprintf(stderr, "PREWARMUSE warmed %d (still cached), used by a draw %d, never drawn %d (%lu of %lu kpixels); in-race uploads %d, of which %d with a prewarmed entry of the same size\n",
        warmed, used, warmed - used, unused_px / 1024, warmed_px / 1024, warm_miss_total, warm_miss_same_size);
}

/* Used by the texture prewarm at the start of a race (backend.c): makes sure the texture behind handle is in the
 * texture cache, uploading it now if needed. Returns 1 when it had to be uploaded. */
int d3dgl_warm_texture(DWORD handle) {
    d3dgl_object* texture = (handle != 0 && handle <= (DWORD)G.count_handles) ? G.handles[handle] : NULL;
    int before = gRec2_gl_cnt[5];

    if (texture == NULL || texture->kind != KIND_SURFACE || texture->pixels == NULL) {
        return 0;
    }
    if (texture->gl_dirty || !texture->hash_valid) {
        texture->content_hash = texture_content_hash(texture);
        texture->hash_valid = 1;
        texture->gl_dirty = 0;
    }
    texcache_get(texture);
    return gRec2_gl_cnt[5] != before;
}

/* Sends the open batch of draws (one state, consecutive draws) to the GPU as one draw. Every driver entry point except
 * SetRenderState and DrawIndexedPrimitive calls this first, so the GPU sees everything in the game's order. */
static void batch_flush(void) {
    Uint64 t0;
    GLsizeiptr bytes;

    if (G.batch_count == 0) {
        return;
    }
    t0 = PERF_T();
    /* uploading a texture for a later draw may have bound another pool since the batch started */
    bind_array(G.batch_array);
    p_glBindVertexArray(G.vao);
    p_glBindBuffer(GL_ARRAY_BUFFER, G.vbo);
    bytes = (GLsizeiptr)(sizeof(tGLVertex) * G.batch_count);
    if (G.vbo_pos + bytes > D3DGL_VBO_RING_SIZE) {
        /* ring full: orphan the storage (the GPU keeps the old one until it is done with it) and restart */
        p_glBufferData(GL_ARRAY_BUFFER, D3DGL_VBO_RING_SIZE, NULL, GL_STREAM_DRAW);
        G.vbo_pos = 0;
    }
    p_glBufferSubData(GL_ARRAY_BUFFER, G.vbo_pos, bytes, G.batch_buf);
    p_glDrawArrays(G.batch_mode, (GLint)(G.vbo_pos / (GLsizeiptr)sizeof(tGLVertex)), G.batch_count);
    G.vbo_pos += bytes;
    gRec2_gl_cnt[0]++;
    gRec2_gl_cnt[1] += G.batch_count;
    G.batch_count = 0;
    PERF_ADD(4, t0);
}

static HRESULT draw_indexed_primitive(d3dgl_object* device, D3DPRIMITIVETYPE type, D3DVERTEXTYPE vertex_type, LPVOID vertices, DWORD vertex_count, LPWORD indices, DWORD index_count, DWORD flags) {
    const D3DTLVERTEX* v = vertices;
    DWORD i;
    int out_count = 0;
    int needed;
    GLenum mode = GL_TRIANGLES;
    Uint64 t0;

    (void)device;
    (void)vertex_type;
    (void)vertex_count;
    (void)flags;
    if (!G.ready || index_count == 0) {
        return D3D_OK;
    }
    needed = (int)(index_count * 3);
    if (G.vertex_buffer_size < needed) {
        free(G.vertex_buffer);
        G.vertex_buffer = malloc(sizeof(tGLVertex) * needed);
        G.vertex_buffer_size = G.vertex_buffer != NULL ? needed : 0;
        if (G.vertex_buffer == NULL) {
            return D3DERR_GENERIC;
        }
    }

    resolve_texture();
    t0 = PERF_T();
    switch (type) {
    case D3DPT_TRIANGLELIST:
        for (i = 0; i + 2 < index_count; i += 3) {
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 1]]);
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 2]]);
        }
        break;
    case D3DPT_TRIANGLEFAN:
        for (i = 1; i + 1 < index_count; i++) {
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[0]]);
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 1]]);
        }
        break;
    case D3DPT_TRIANGLESTRIP:
        for (i = 0; i + 2 < index_count; i++) {
            if (i & 1) {
                put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 1]]);
                put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
            } else {
                put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
                put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 1]]);
            }
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i + 2]]);
        }
        break;
    case D3DPT_LINELIST:
        mode = GL_LINES;
        for (i = 0; i < index_count; i++) {
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
        }
        break;
    case D3DPT_LINESTRIP:
        mode = GL_LINE_STRIP;
        for (i = 0; i < index_count; i++) {
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
        }
        break;
    case D3DPT_POINTLIST:
        mode = GL_POINTS;
        for (i = 0; i < index_count; i++) {
            put_vertex(&G.vertex_buffer[out_count++], &v[indices[i]]);
        }
        break;
    default:
        return D3DERR_GENERIC;
    }
    if (out_count == 0) {
        return D3D_OK;
    }
    PERF_ADD(1, t0);
    gRec2_gl_cnt[9]++;

    if (trace_draws()) {
        static int draw_counter = 0;

        if (gRec2_trace_frame == -2) {
            const char* text = getenv("REC2_TRACE_FRAME");

            gRec2_trace_frame = (text != NULL) ? atoi(text) : -1;
        }
        draw_counter += 1;
        if (gRec2_trace_frame >= 0 && gFrame_number + 1 == gRec2_trace_frame) {
            float min_x = 1e30f, max_x = -1e30f, min_y = 1e30f, max_y = -1e30f, min_z = 1e30f, max_z = -1e30f;

            for (i = 0; i < index_count; i++) {
                const D3DTLVERTEX* tv = &v[indices[i]];

                min_x = tv->sx < min_x ? tv->sx : min_x;
                max_x = tv->sx > max_x ? tv->sx : max_x;
                min_y = tv->sy < min_y ? tv->sy : min_y;
                max_y = tv->sy > max_y ? tv->sy : max_y;
                min_z = tv->sz < min_z ? tv->sz : min_z;
                max_z = tv->sz > max_z ? tv->sz : max_z;
            }
            fprintf(stderr, "F%d draw type=%u n=%u tex=%u flat=%u blend=%u tmb=%u zen=%u zwr=%u zfn=%u mag=%u tsz=%ux%u x[%.0f..%.0f] y[%.0f..%.0f] z[%.3f..%.3f] first uv=%.2f,%.2f col=%08x\n",
                gRec2_trace_frame, (unsigned)type, (unsigned)index_count, (unsigned)G.state[D3DRENDERSTATE_TEXTUREHANDLE],
                (unsigned)(G.state[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT), (unsigned)G.state[D3DRENDERSTATE_ALPHABLENDENABLE],
                (unsigned)G.state[D3DRENDERSTATE_TEXTUREMAPBLEND], (unsigned)G.state[D3DRENDERSTATE_ZENABLE], (unsigned)G.state[D3DRENDERSTATE_ZWRITEENABLE],
                (unsigned)G.state[D3DRENDERSTATE_ZFUNC], (unsigned)G.state[D3DRENDERSTATE_TEXTUREMAG], (G.state[D3DRENDERSTATE_TEXTUREHANDLE] != 0 && G.state[D3DRENDERSTATE_TEXTUREHANDLE] <= (DWORD)G.count_handles && G.handles[G.state[D3DRENDERSTATE_TEXTUREHANDLE]] != NULL) ? (unsigned)G.handles[G.state[D3DRENDERSTATE_TEXTUREHANDLE]]->width : 0u, (G.state[D3DRENDERSTATE_TEXTUREHANDLE] != 0 && G.state[D3DRENDERSTATE_TEXTUREHANDLE] <= (DWORD)G.count_handles && G.handles[G.state[D3DRENDERSTATE_TEXTUREHANDLE]] != NULL) ? (unsigned)G.handles[G.state[D3DRENDERSTATE_TEXTUREHANDLE]]->height : 0u, min_x, max_x, min_y, max_y, min_z, max_z, v[indices[0]].tu, v[indices[0]].tv, (unsigned)v[indices[0]].color);
        }
        if (draw_counter > 3000000 && draw_counter < 3040) {
            fprintf(stderr, "draw %d: type=%u indices=%u tex=%u flat=%u blend=%u tmb=%u cull=%u z=%u/%u\n", draw_counter, (unsigned)type,
                (unsigned)index_count, (unsigned)G.state[D3DRENDERSTATE_TEXTUREHANDLE], (unsigned)(G.state[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT),
                (unsigned)G.state[D3DRENDERSTATE_ALPHABLENDENABLE], (unsigned)G.state[D3DRENDERSTATE_TEXTUREMAPBLEND],
                (unsigned)G.state[D3DRENDERSTATE_CULLMODE], (unsigned)G.state[D3DRENDERSTATE_ZENABLE], (unsigned)G.state[D3DRENDERSTATE_ZFUNC]);
            for (i = 0; i < index_count && i < 3; i++) {
                const D3DTLVERTEX* tv = &v[indices[i]];

                fprintf(stderr, "    v%u: sx=%.1f sy=%.1f sz=%.4f rhw=%.5f col=%08x uv=%.3f,%.3f\n", (unsigned)i, tv->sx, tv->sy, tv->sz, tv->rhw,
                    (unsigned)tv->color, tv->tu, tv->tv);
            }
        }
    }

    if (G.batch_count != 0 && mode == G.batch_mode && mode != GL_LINE_STRIP && G.batch_count + out_count <= G.batch_size
        && (G.cur_entry != NULL ? G.cur_entry->pool : -1) == G.batch_pool && same_state_but_texture()
        && memcmp(gRec2_distance_fog, G.batch_fog, sizeof(G.batch_fog)) == 0) {
        /* same state as the open batch: only append the vertices */
        memcpy(G.batch_buf + G.batch_count, G.vertex_buffer, sizeof(tGLVertex) * (size_t)out_count);
        G.batch_count += out_count;
        G.shadow_valid = 0;
        return D3D_OK;
    }
    batch_flush();
    t0 = PERF_T();
    make_gpu_current();
    bind_draw_target();
    p_glDisable(GL_SCISSOR_TEST);
    p_glViewport(0, 0, D3DGL_WIDTH, D3DGL_HEIGHT);
    PERF_ADD(2, t0);
    t0 = PERF_T();
    apply_render_state();
    PERF_ADD(3, t0);
    if (G.batch_size < out_count || G.batch_size < 4096) {
        int size = out_count > 4096 ? out_count : 4096;

        if (size < G.batch_size * 2) {
            size = G.batch_size * 2;
        }
        if (size > (int)(D3DGL_VBO_RING_SIZE / (GLsizeiptr)sizeof(tGLVertex))) {
            size = (int)(D3DGL_VBO_RING_SIZE / (GLsizeiptr)sizeof(tGLVertex));
        }
        free(G.batch_buf);
        G.batch_buf = malloc(sizeof(tGLVertex) * (size_t)size);
        G.batch_size = G.batch_buf != NULL ? size : 0;
        if (G.batch_buf == NULL || out_count > size) {
            return D3DERR_GENERIC;
        }
    }
    memcpy(G.batch_buf, G.vertex_buffer, sizeof(tGLVertex) * (size_t)out_count);
    G.batch_count = out_count;
    G.batch_mode = mode;
    memcpy(G.batch_state, G.state, sizeof(G.state));
    G.batch_pool = G.cur_entry != NULL ? G.cur_entry->pool : -1;
    G.batch_array = G.cur_entry != NULL ? texpool[G.cur_entry->pool].tex : G.white_array;
    memcpy(G.batch_fog, gRec2_distance_fog, sizeof(G.batch_fog));
    G.shadow_valid = 0;
    if (!G.batching) {
        batch_flush();
    }
    return D3D_OK;
}

HRESULT d3dgl_dev_DrawIndexedPrimitive(d3dgl_object* device, D3DPRIMITIVETYPE type, D3DVERTEXTYPE vertex_type, LPVOID vertices, DWORD vertex_count, LPWORD indices, DWORD index_count, DWORD flags) {
    Uint64 t0 = PERF_T();
    HRESULT r = draw_indexed_primitive(device, type, vertex_type, vertices, vertex_count, indices, index_count, flags);

    PERF_ADD(0, t0);
    return r;
}


/* ---- IDirect3DViewport2 ---- */

HRESULT d3dgl_vp_SetViewport(d3dgl_object* viewport, LPD3DVIEWPORT desc) {
    batch_flush();
    viewport->viewport = *desc;
    G.viewport = *desc;
    return D3D_OK;
}

HRESULT d3dgl_vp_SetBackground(d3dgl_object* viewport, D3DMATERIALHANDLE material) {
    batch_flush();
    (void)viewport;
    G.background_handle = material;
    return D3D_OK;
}

HRESULT d3dgl_vp_Clear(d3dgl_object* viewport, DWORD count, LPD3DRECT rects, DWORD flags) {
    batch_flush();
    d3dgl_object* material;
    DWORD i;
    GLbitfield mask = 0;

    (void)viewport;
    if (!G.ready) {
        return DDERR_GENERIC;
    }
    material = (G.background_handle != 0 && G.background_handle <= (DWORD)G.count_handles) ? G.handles[G.background_handle] : NULL;
    if (material != NULL && material->kind == KIND_MATERIAL) {
        G.clear_color[0] = material->diffuse.r;
        G.clear_color[1] = material->diffuse.g;
        G.clear_color[2] = material->diffuse.b;
    }
    if (flags & D3DCLEAR_TARGET) {
        mask |= GL_COLOR_BUFFER_BIT;
    }
    if (flags & D3DCLEAR_ZBUFFER) {
        mask |= GL_DEPTH_BUFFER_BIT;
    }
    if (mask == 0) {
        return D3D_OK;
    }
    if (count != 0 || (flags & D3DCLEAR_TARGET) == 0) {
        make_gpu_current();
    } else {
        G.gpu_stale = 0;
    }
    bind_draw_target();
    p_glDepthMask(GL_TRUE);
    p_glClearColor(G.clear_color[0], G.clear_color[1], G.clear_color[2], 1.0f);
    /* Brender's screen z grows with distance (near = small), so an empty depth buffer
     * holds the far value. compare_function inverts the D3D comparisons to match. */
    p_glClearDepth(1.0);
    if (count == 0) {
        p_glDisable(GL_SCISSOR_TEST);
        p_glClear(mask);
    } else {
        p_glEnable(GL_SCISSOR_TEST);
        for (i = 0; i < count; i++) {
            p_glScissor(rects[i].x1, rects[i].y1, rects[i].x2 - rects[i].x1, rects[i].y2 - rects[i].y1);
            p_glClear(mask);
        }
        p_glDisable(GL_SCISSOR_TEST);
    }
    if (mask & GL_COLOR_BUFFER_BIT) {
        G.shadow_valid = 0;
    }
    return D3D_OK;
}


/* ---- IDirect3DMaterial2 ---- */

HRESULT d3dgl_mat_SetMaterial(d3dgl_object* material, LPD3DMATERIAL desc) {
    batch_flush();
    material->diffuse = desc->diffuse;
    return D3D_OK;
}

HRESULT d3dgl_mat_GetHandle(d3dgl_object* material, LPDIRECT3DDEVICE2 device, LPD3DMATERIALHANDLE handle) {
    batch_flush();
    int index;

    (void)device;
    index = find_handle(material);
    if (index == 0) {
        return D3DERR_GENERIC;
    }
    *handle = (D3DMATERIALHANDLE)index;
    return D3D_OK;
}

/* ---- IDirect3DTexture2 ---- */

HRESULT d3dgl_tex_GetHandle(d3dgl_object* texture, LPDIRECT3DDEVICE2 device, LPD3DTEXTUREHANDLE handle) {
    if (!is_texture_object(texture)) {
        batch_flush();
    }
    int index;

    (void)device;
    index = find_handle(texture);
    if (index == 0) {
        return D3DERR_GENERIC;
    }
    *handle = (D3DTEXTUREHANDLE)index;
    texture->handle = (DWORD)index;
    return D3D_OK;
}

HRESULT d3dgl_tex_Load(d3dgl_object* texture, LPDIRECT3DTEXTURE2 source) {
    if (!is_texture_object(texture)) {
        batch_flush();
    }
    size_t size;

    if (texture == source) {
        return D3D_OK;
    }
    if (source == NULL || source->pixels == NULL || texture->pixels == NULL) {
        return DDERR_GENERIC;
    }
    if (source->width != texture->width || source->height != texture->height) {
        return DDERR_GENERIC;
    }
    size = (size_t)texture->width * texture->height * 2;
    /* The game reloads the same texture into a device texture for almost every draw; only re-upload to the GPU when
     * the contents or the colour key really changed. */
    if (texture->hash_valid && !texture->gl_dirty && memcmp(texture->pixels, source->pixels, size) == 0 && memcmp(&texture->pf, &source->pf, sizeof(texture->pf)) == 0
        && (!source->has_key || (texture->has_key && memcmp(&texture->key, &source->key, sizeof(texture->key)) == 0))) {
        return D3D_OK;
    }
    memcpy(texture->pixels, source->pixels, size);
    texture->dyn = (gRec2_load_kind == 1);
    if (warm_done && !warm_active) {
        warm_load_changes++;
        warm_load_changes_upd += (gRec2_load_kind == 1);
    }
    texture->pf = source->pf;
    if (source->has_key) {
        texture->has_key = 1;
        texture->key = source->key;
    }
    texture->gl_dirty = 1;
    return D3D_OK;
}

#endif /* !_WIN32 */
