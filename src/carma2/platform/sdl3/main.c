#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* fopencookie (TEST-AID: network log) */
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>

#ifdef SDL_PLATFORM_SWITCH
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <switch.h>
#include <SDL3/SDL_opengl.h>
#define REC2_SWITCH_DIR "sdmc:/switch/rec2"
/*
 * Logging to the SD card is off by default (it costs time and wears the card). Create an empty file
 * sdmc:/switch/rec2/debug_log to get rec2_log.txt and DIAGNOST.TXT.
 */
bool gSwitch_debug_log;
/* set when parental controls restrict the console below 18: the game then runs without pedestrians */
int gSwitch_no_peds;
#define SW_MARK(msg) do { if (gSwitch_debug_log) fprintf(stderr, "rec2: %s\n", msg); } while (0)

static void SwitchLogOutput(void *userdata, int category, SDL_LogPriority priority, const char *message) {
    (void)userdata;
    fprintf(stderr, "sdl[%d/%d]: %s\n", category, (int)priority, message);
}

#define REC2_SWITCH_MIN_AGE 18

/*
 * Homebrew is not covered by the console's own parental-control rating check, so enforce it here: the game is
 * rated 18+; when parental controls are on with a lower age limit (and not temporarily unlocked) it runs without
 * pedestrians. If the service cannot be queried the game runs normally.
 */
static bool SwitchParentalControlsRestricted(void) {
    bool enabled = false;
    bool unlocked = false;
    PctlRestrictionSettings settings;
    bool restricted = false;

    if (R_FAILED(pctlInitialize())) {
        return false;
    }
    if (R_SUCCEEDED(pctlIsRestrictionEnabled(&enabled)) && enabled) {
        if (R_FAILED(pctlIsRestrictionTemporaryUnlocked(&unlocked))) {
            unlocked = false;
        }
        if (!unlocked && R_SUCCEEDED(pctlGetCurrentSettings(&settings)) && settings.rating_age < REC2_SWITCH_MIN_AGE) {
            restricted = true;
        }
    }
    pctlExit();
    return restricted;
}

/* The game's own loading picture (DATA/.../PIX16/LOADSCRN.PIX: big-endian RGB565, 640x480). */
#define SWITCH_LOADSCRN_PATH "DATA/64x48x8/PIXELMAP/PIX16/LOADSCRN.PIX"

/* Dark translucent panel with a red frame (the colour of the logo's glow). */
static void SwitchDrawPanel(SDL_Surface* dst, int x, int y, int w, int h) {
    SDL_Renderer* r = SDL_CreateSoftwareRenderer(dst);
    SDL_FRect rc;
    int i;

    if (r == NULL) {
        return;
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    rc.x = (float)x;
    rc.y = (float)y;
    rc.w = (float)w;
    rc.h = (float)h;
    SDL_SetRenderDrawColor(r, 6, 14, 12, 215);
    SDL_RenderFillRect(r, &rc);
    for (i = 0; i < 3; i++) { /* frame: bright red inside, dark red outside */
        rc.x = (float)(x + i);
        rc.y = (float)(y + i);
        rc.w = (float)(w - 2 * i);
        rc.h = (float)(h - 2 * i);
        SDL_SetRenderDrawColor(r, (Uint8)(235 - i * 60), (Uint8)(30 - i * 8), (Uint8)(30 - i * 8), 255);
        SDL_RenderRect(r, &rc);
    }
    SDL_RenderPresent(r);
    SDL_DestroyRenderer(r);
}

/*
 * The game's menu font (the one the track names in the main menu use): DATA/64x48x8/FONTS/hand15.TWT, a packed file whose
 * PIXIES.P16 holds one 16x16 ARGB4444 pixelmap per character, named by its decimal character code (BRender .PIX
 * chunks, big-endian). A glyph is as wide as its rightmost non-zero pixel column; letters are upper case only.
 */
#define SWITCH_MENU_FONT_PATH "DATA/64x48x8/FONTS/hand15.TWT"
#define SWITCH_FONT_BLANK_WIDTH 10

typedef struct {
    const unsigned char* pixels; /* 16 rows of 16 big-endian ARGB4444 */
    int width;
} tSwitch_glyph;

static unsigned char* gSwitch_font_file;
static tSwitch_glyph gSwitch_glyphs[256];
static bool gSwitch_font_tried;

static unsigned SwitchBE32(const unsigned char* p) {
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | p[3];
}

static unsigned SwitchLE32(const unsigned char* p) {
    return ((unsigned)p[3] << 24) | ((unsigned)p[2] << 16) | ((unsigned)p[1] << 8) | p[0];
}

static void SwitchLoadMenuFont(void) {
    FILE* f;
    long size;
    unsigned count;
    unsigned i;
    size_t off;
    const unsigned char* d;
    const unsigned char* pix = NULL;
    size_t pix_size = 0;

    gSwitch_font_tried = true;
    f = fopen(SWITCH_MENU_FONT_PATH, "rb");
    if (f == NULL) {
        return;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size > 64 && size < 4000000) {
        gSwitch_font_file = (unsigned char*)SDL_malloc((size_t)size);
        if (gSwitch_font_file != NULL && fread(gSwitch_font_file, 1, (size_t)size, f) != (size_t)size) {
            SDL_free(gSwitch_font_file);
            gSwitch_font_file = NULL;
        }
    }
    fclose(f);
    d = gSwitch_font_file;
    if (d == NULL) {
        return;
    }
    /* packed file: size, file count, then 56-byte headers (size, name) and the 4-byte aligned contents */
    count = SwitchLE32(d + 4);
    if (count == 0 || count > 16 || 8 + 56 * (size_t)count > (size_t)size) {
        goto fail;
    }
    off = 8 + 56 * (size_t)count;
    for (i = 0; i < count; i++) {
        unsigned file_size = SwitchLE32(d + 8 + 56 * i);

        if (off + file_size > (size_t)size) {
            goto fail;
        }
        if (SDL_strcmp((const char*)d + 12 + 56 * i, "PIXIES.P16") == 0) {
            pix = d + off;
            pix_size = file_size;
        }
        off += (file_size + 3u) & ~3u;
    }
    if (pix == NULL) {
        goto fail;
    }
    off = 0;
    {
        int code = -1;

        while (off + 8 <= pix_size) {
            unsigned type = SwitchBE32(pix + off);
            unsigned len = SwitchBE32(pix + off + 4);
            const unsigned char* body = pix + off + 8;

            if (off + 8 + len > pix_size) {
                break;
            }
            if (type == 0x3d && len > 13) {
                code = SDL_atoi((const char*)body + 13);
            } else if (type == 0x21 && code >= 0 && code < 256 && len == 8 + 16 * 16 * 2 && SwitchBE32(body + 4) == 2) {
                const unsigned char* px = body + 8;
                int x;
                int y;
                int width = 1;

                for (x = 15; x >= 0 && width == 1; x--) {
                    for (y = 0; y < 16; y++) {
                        if (px[y * 32 + x * 2] != 0 || px[y * 32 + x * 2 + 1] != 0) {
                            width = x + 1;
                            break;
                        }
                    }
                }
                gSwitch_glyphs[code].pixels = px;
                gSwitch_glyphs[code].width = width;
            }
            off += 8 + len;
        }
    }
    return;
fail:
    SDL_free(gSwitch_font_file);
    gSwitch_font_file = NULL;
}

static int SwitchGlyphIndex(char pChar) {
    unsigned char c = (unsigned char)pChar;

    if (c >= 'a' && c <= 'z') {
        c = (unsigned char)(c - 'a' + 'A');
    }
    return c;
}

/* White-on-transparent mask of the text in the menu font at 1x (alpha from the glyphs), or NULL when it cannot be used. */
static SDL_Surface* SwitchGameFontMask(const char* text) {
    int total = 0;
    int x = 0;
    int i;
    SDL_Surface* mask;

    if (!gSwitch_font_tried) {
        SwitchLoadMenuFont();
    }
    if (gSwitch_font_file == NULL) {
        return NULL;
    }
    for (i = 0; text[i] != '\0'; i++) {
        const tSwitch_glyph* g = &gSwitch_glyphs[SwitchGlyphIndex(text[i])];

        total += g->pixels != NULL ? g->width : SWITCH_FONT_BLANK_WIDTH;
    }
    mask = SDL_CreateSurface(total + 2, 18, SDL_PIXELFORMAT_ABGR8888);
    if (mask == NULL) {
        return NULL;
    }
    SDL_FillSurfaceRect(mask, NULL, 0);
    for (i = 0; text[i] != '\0'; i++) {
        const tSwitch_glyph* g = &gSwitch_glyphs[SwitchGlyphIndex(text[i])];
        int row;
        int col;

        if (g->pixels == NULL) {
            x += SWITCH_FONT_BLANK_WIDTH;
            continue;
        }
        for (row = 0; row < 16; row++) {
            for (col = 0; col < g->width; col++) {
                unsigned v = ((unsigned)g->pixels[row * 32 + col * 2] << 8) | g->pixels[row * 32 + col * 2 + 1];
                unsigned a = (v >> 12) * 17u;

                ((Uint32*)((Uint8*)mask->pixels + (size_t)(row + 1) * mask->pitch))[x + col + 1] = (a << 24) | 0x00ffffffu;
            }
        }
        x += g->width;
    }
    return mask;
}

/*
 * Smooth text: the built-in 8x8 debug font is drawn at 1x, enlarged with filtering and re-thresholded, which rounds
 * the glyph corners. Centred on (cx, cy). outlined: red glow + dark outline around the letters.
 */
static void SwitchDrawText(SDL_Surface* dst, const char* text, int cx, int cy, int scale, Uint8 red, Uint8 green, Uint8 blue, int outlined) {
    int len = (int)SDL_strlen(text);
    SDL_Surface* mask = SwitchGameFontMask(text);
    bool game_font = mask != NULL;
    SDL_Surface* big;
    SDL_Renderer* r;
    int x;
    int y;
    int k;

    if (mask == NULL) {
        mask = SDL_CreateSurface(len * 8 + 2, 10, SDL_PIXELFORMAT_ABGR8888);
        if (mask == NULL) {
            return;
        }
        SDL_FillSurfaceRect(mask, NULL, 0);
        r = SDL_CreateSoftwareRenderer(mask);
        if (r == NULL) {
            SDL_DestroySurface(mask);
            return;
        }
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_RenderDebugText(r, 1.0f, 1.0f, text);
        SDL_RenderPresent(r);
        SDL_DestroyRenderer(r);
    }
    /* the game picture is 640x480 stretched to 1280x720: the game font is 2x wide and 1.5x high there */
    big = SDL_ScaleSurface(mask, mask->w * scale, game_font ? mask->h * scale * 3 / 4 : mask->h * scale, SDL_SCALEMODE_LINEAR);
    SDL_DestroySurface(mask);
    if (big == NULL) {
        return;
    }
    for (y = 0; !game_font && y < big->h; y++) { /* sharpen the soft edges again */
        Uint32* row = (Uint32*)((Uint8*)big->pixels + (size_t)y * big->pitch);

        for (x = 0; x < big->w; x++) {
            int a = (int)(row[x] >> 24);

            a = (a - 90) * 255 / 70;
            row[x] = 0xff000000u | 0x00ffffffu;
            ((Uint8*)&row[x])[3] = (Uint8)(a < 0 ? 0 : (a > 255 ? 255 : a));
        }
    }
    {
        SDL_Rect at;
        int ox = cx - big->w / 2;
        int oy = cy - big->h / 2;

        if (outlined) {
            static const int ring[16][2] = { {6,0},{5,2},{4,4},{2,5},{0,6},{-2,5},{-4,4},{-5,2},{-6,0},{-5,-2},{-4,-4},{-2,-5},{0,-6},{2,-5},{4,-4},{5,-2} };

            SDL_SetSurfaceColorMod(big, 215, 25, 25);
            for (k = 0; k < 16; k++) {
                at.x = ox + ring[k][0];
                at.y = oy + ring[k][1];
                at.w = big->w;
                at.h = big->h;
                SDL_BlitSurface(big, NULL, dst, &at);
            }
            SDL_SetSurfaceColorMod(big, 20, 0, 0);
            for (k = 0; k < 16; k++) {
                at.x = ox + ring[k][0] / 2;
                at.y = oy + ring[k][1] / 2;
                at.w = big->w;
                at.h = big->h;
                SDL_BlitSurface(big, NULL, dst, &at);
            }
        } else {
            SDL_SetSurfaceColorMod(big, 0, 0, 0);
            for (k = 0; k < 4; k++) {
                at.x = ox + (k < 2 ? (k ? 2 : -2) : 0);
                at.y = oy + (k >= 2 ? (k == 3 ? 2 : -2) : 0);
                at.w = big->w;
                at.h = big->h;
                SDL_BlitSurface(big, NULL, dst, &at);
            }
        }
        SDL_SetSurfaceColorMod(big, red, green, blue);
        at.x = ox;
        at.y = oy;
        at.w = big->w;
        at.h = big->h;
        SDL_BlitSurface(big, NULL, dst, &at);
    }
    SDL_DestroySurface(big);
}

/* Build the 1280x720 loading image: the game's picture (when readable) plus the LOADING text and the optional note. */
static SDL_Surface* SwitchBuildLoadingImage(bool restricted) {
    SDL_Surface* out = SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_ABGR8888);
    FILE* f;
    unsigned char* buf;
    long size;
    long i;

    if (out == NULL) {
        return NULL;
    }
    SDL_FillSurfaceRect(out, NULL, SDL_MapSurfaceRGB(out, 10, 20, 16));
    f = fopen(SWITCH_LOADSCRN_PATH, "rb");
    if (f != NULL) {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fseek(f, 0, SEEK_SET);
        buf = size > 640 * 480 * 2 && size < 4000000 ? (unsigned char*)SDL_malloc((size_t)size) : NULL;
        if (buf != NULL && fread(buf, 1, (size_t)size, f) == (size_t)size) {
            /* chunk 0x21 (pixels): type, length, pixel count, bytes per pixel, then the pixels */
            for (i = 0; i + 16 + 640 * 480 * 2 <= size; i++) {
                if (buf[i] == 0 && buf[i + 1] == 0 && buf[i + 2] == 0 && buf[i + 3] == 0x21 && buf[i + 11] == 0 && buf[i + 15] == 2) {
                    unsigned char* px = buf + i + 16;
                    SDL_Surface* src;
                    long k;

                    for (k = 0; k < 640 * 480; k++) { /* big-endian -> native */
                        unsigned char t = px[2 * k];
                        px[2 * k] = px[2 * k + 1];
                        px[2 * k + 1] = t;
                    }
                    src = SDL_CreateSurfaceFrom(640, 480, SDL_PIXELFORMAT_RGB565, px, 640 * 2);
                    if (src != NULL) {
                        SDL_BlitSurfaceScaled(src, NULL, out, NULL, SDL_SCALEMODE_LINEAR);
                        SDL_DestroySurface(src);
                    }
                    break;
                }
            }
        }
        SDL_free(buf);
        fclose(f);
    }
    /* a note in a framed bar at the bottom when parental controls remove the pedestrians */
    if (restricted) {
        /* the picture's dark panel spans x 19..623 (not centred) of the 640 wide image: match it, scaled 2x */
        SwitchDrawPanel(out, 38, 684, 1210, 30);
        SwitchDrawText(out, "Parental controls active: Pedestrians are deactivated.", 643, 699, 2, 90, 255, 90, 0);
    }
    return out;
}

/*
 * Show the loading screen (with a note about the missing pedestrians when parental controls restrict the game) by
 * drawing it once into the freshly created GL window. The frame stays on screen until the game presents its first
 * frame. Uses a throw-away context, the renderer creates its own later.
 */
static void SwitchShowLoadingScreen(SDL_Window* window, bool restricted) {
    typedef void (*pfn_genobj)(GLsizei, GLuint*);
    typedef void (*pfn_bind)(GLenum, GLuint);
    typedef void (*pfn_teximage)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
    typedef void (*pfn_texparam)(GLenum, GLenum, GLint);
    typedef void (*pfn_fbtex)(GLenum, GLenum, GLenum, GLuint, GLint);
    typedef void (*pfn_blit)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
    typedef void (*pfn_clear)(GLbitfield);
    SDL_Surface* rgba;
    SDL_GLContext ctx;
    pfn_genobj gen_textures;
    pfn_bind bind_texture;
    pfn_teximage tex_image;
    pfn_texparam tex_param;
    pfn_genobj gen_fbos;
    pfn_bind bind_fbo;
    pfn_fbtex fb_tex;
    pfn_blit blit;
    pfn_clear clear;
    GLuint tex = 0;
    GLuint fbo = 0;
    int w;
    int h;
    int i;

    rgba = SwitchBuildLoadingImage(restricted);
    if (rgba == NULL) {
        return;
    }
    ctx = SDL_GL_CreateContext(window);
    gen_textures = (pfn_genobj)SDL_GL_GetProcAddress("glGenTextures");
    bind_texture = (pfn_bind)SDL_GL_GetProcAddress("glBindTexture");
    tex_image = (pfn_teximage)SDL_GL_GetProcAddress("glTexImage2D");
    tex_param = (pfn_texparam)SDL_GL_GetProcAddress("glTexParameteri");
    gen_fbos = (pfn_genobj)SDL_GL_GetProcAddress("glGenFramebuffers");
    bind_fbo = (pfn_bind)SDL_GL_GetProcAddress("glBindFramebuffer");
    fb_tex = (pfn_fbtex)SDL_GL_GetProcAddress("glFramebufferTexture2D");
    blit = (pfn_blit)SDL_GL_GetProcAddress("glBlitFramebuffer");
    clear = (pfn_clear)SDL_GL_GetProcAddress("glClear");
    if (rgba == NULL || ctx == NULL || gen_textures == NULL || blit == NULL || gen_fbos == NULL) {
        SDL_DestroySurface(rgba);
        if (ctx != NULL) {
            SDL_GL_DestroyContext(ctx);
        }
        return;
    }
    SDL_GetWindowSizeInPixels(window, &w, &h);
    gen_textures(1, &tex);
    bind_texture(GL_TEXTURE_2D, tex);
    tex_param(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    tex_param(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    tex_image(GL_TEXTURE_2D, 0, GL_RGBA, rgba->w, rgba->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
    gen_fbos(1, &fbo);
    bind_fbo(GL_READ_FRAMEBUFFER, fbo);
    fb_tex(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    bind_fbo(GL_DRAW_FRAMEBUFFER, 0);
    for (i = 0; i < 3; i++) {
        clear(GL_COLOR_BUFFER_BIT);
        blit(0, 0, rgba->w, rgba->h, 0, h, w, 0, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        SDL_GL_SwapWindow(window);
    }
    SDL_DestroySurface(rgba);
    SDL_GL_DestroyContext(ctx);
}
#else
#define SW_MARK(msg) ((void)0)
#endif

#include "sdl3.h"
#include "sdl3_platform.h"

#include "52-errors.h"
#include "globvars.h"
#include "40-main.h"
#include "61-pedestrn.h"
#include "rec2-gfx.h"

/*
 * Optional graphics enhancements: custom-graphics.txt in the game folder, lines "KEY value", '#' starts a comment.
 *   MSAA 4          multisampling of the 3D view (2, 4, 8)
 *   YON_SCALE 2     multiplies the draw distance (default 1)
 *   FOG 1           the game's fog on every track (also when "depth cueing" is off in the options)
 *   FILTER 1        bilinear scaling of the 640x480 frame to the screen (0 = nearest)
 *   MIPMAP 1        mipmaps for the game textures: less shimmer on distant textures (0 = off)
 *   ANISO 8         anisotropic filtering (2..16, needs MIPMAP): sharper textures at flat angles, e.g. the road ahead
 *   TEX_LINEAR 1    bilinear filtering also for the textures the game draws point-sampled (0 = as the game asks)
 *   BATCH 0         turns off the batching of draw calls (on by default; for comparisons)
 * Each key becomes the environment variable REC2_<KEY> unless that is already set.
 */
/* Reads "KEY value" lines into REC2_<KEY> environment variables; variables that are already set win. */
static int LoadEnvFile(const char* pFile) {
    FILE *f = fopen(pFile, "r");
    char line[256];

    if (f == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        char key[64];
        char value[64];
        char name[96];

        if (line[0] == '#' || sscanf(line, "%63s %63s", key, value) != 2 || key[0] == '#') {
            continue;
        }
        SDL_snprintf(name, sizeof(name), "REC2_%s", key);
        SDL_setenv_unsafe(name, value, 0);
    }
    fclose(f);
    return 1;
}

/*
 * TEST-AID: LOG_HOST <address>:<port> in test-config.txt (environment variable REC2_LOG_HOST) sends everything the game
 * writes to stderr -- its diagnostics, the autopilot and the performance log -- as UDP packets, one line each, to a PC
 * (receiver: netlog.py). Nothing is written to the SD card for it. Without LOG_HOST nothing is sent.
 */
int gRec2_net_log;
#if !defined(_WIN32)
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

static int gNet_log_socket = -1;

static ssize_t NetLogWrite(void* pCookie, const char* pBuffer, size_t pSize) {
    size_t done = 0;

    (void)pCookie;
    while (done < pSize) {
        /* one line per packet; the stream is line buffered, longer chunks are split */
        size_t n = pSize - done;
        const char* nl = memchr(pBuffer + done, '\n', n);

        if (nl != NULL) {
            n = (size_t)(nl - (pBuffer + done)) + 1;
        }
        if (n > 1200) {
            n = 1200;
        }
        send(gNet_log_socket, pBuffer + done, n, 0);
        done += n;
    }
    return (ssize_t)pSize;
}

static void StartNetLog(void) {
    const char* host = getenv("REC2_LOG_HOST");
    char address[64];
    const char* colon;
    struct sockaddr_in to;
    cookie_io_functions_t functions;
    FILE* f;

    if (host == NULL || (colon = strchr(host, ':')) == NULL || (size_t)(colon - host) >= sizeof(address)) {
        return;
    }
    memcpy(address, host, (size_t)(colon - host));
    address[colon - host] = '\0';
    memset(&to, 0, sizeof(to));
    to.sin_family = AF_INET;
    to.sin_port = htons((unsigned short)atoi(colon + 1));
    if (inet_pton(AF_INET, address, &to.sin_addr) != 1) {
        return;
    }
#ifdef SDL_PLATFORM_SWITCH
    if (R_FAILED(socketInitializeDefault())) {
        return;
    }
#endif
    gNet_log_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (gNet_log_socket < 0 || connect(gNet_log_socket, (struct sockaddr*)&to, sizeof(to)) != 0) {
        return;
    }
    memset(&functions, 0, sizeof(functions));
    functions.write = NetLogWrite;
    f = fopencookie(NULL, "w", functions);
    if (f == NULL) {
        return;
    }
    setvbuf(f, NULL, _IOLBF, 2048);
    stderr = f;
    stdout = f;
    gRec2_net_log = 1;
#ifdef SDL_PLATFORM_SWITCH
    SDL_SetLogOutputFunction(SwitchLogOutput, NULL);
    SDL_SetLogPriorities(SDL_LOG_PRIORITY_INFO);
#endif
    fprintf(stderr, "rec2: network log started\n");
}
#else
static void StartNetLog(void) {
}
#endif

static void LoadCustomGraphics(void) {

    /* measurement and test settings (REC2_PERF, REC2_AUTOPILOT, REC2_SPARK_TEST, ...), only read when the file exists */
    LoadEnvFile("test-config.txt");
    StartNetLog();
    if (!LoadEnvFile("custom-graphics.txt")) {
        /* first start: create the file with everything off */
        Rec2GfxInit();
        Rec2GfxSave();
    }
}

int main(int argc, char *argv[]) {
    int i;
    char *path;

#ifdef SDL_PLATFORM_SWITCH
    if (SwitchParentalControlsRestricted()) {
        gSwitch_no_peds = 1;
    }
    /* Game data (DATA/, music/, ...) lives in sdmc:/switch/rec2; keep a log next to it. */
    if (chdir(REC2_SWITCH_DIR) != 0) {
        return 1;
    }
    gSwitch_debug_log = access(REC2_SWITCH_DIR "/debug_log", F_OK) == 0;
    if (gSwitch_debug_log) {
        freopen(REC2_SWITCH_DIR "/rec2_log.txt", "w", stderr);
        setvbuf(stderr, NULL, _IONBF, 0);
        stdout = stderr;
        SDL_SetLogOutputFunction(SwitchLogOutput, NULL);
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_DEBUG);
    }
    SW_MARK("main: started, log open");
#endif
    LoadCustomGraphics();
    Rec2GfxInit();
    gAFE = 0;
    SetDefaultPedFolderNames();
    for (i = 1; i < argc; i++) {
        if (SDL_strcmp(argv[i], "-NOCUTSCENE") == 0 || SDL_strcmp(argv[i], "-NOCUTSCENES") == 0) {
            gNoCutscenes = 1;
        } else if (SDL_strcmp(argv[i], "-ZOMBIE") == 0) {
            SetZombiePedFolderNames();
        } else if (SDL_strcmp(argv[i], "-BLOOD") == 0) {
            SetBloodPedFolderNames();
        } else if (SDL_strcmp(argv[i], "-ALIEN") == 0) {
            SetAlienPedFolderNames();
        } else if (SDL_strcmp(argv[i], "-AFE") == 0) {
            gAFE = 1;
//        } else if (SDL_strcmp(argv[i], "-SCALEMOUSE") == 0) {
//            gScaleMouse = 1;
        } else {
            dr_dprintf("Unknown argument: \"%s\"", argv[i]);
            return 1;
        }
    }
    SW_MARK("main: arguments parsed");
    path = SDL_GetCurrentDirectory();
    if (path == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_GetCurrentDirectory() failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_GetCurrentDirectory failed", SDL_GetError(), NULL);
        SDL_Quit();
        return 1;
    }
    SDL_strlcpy(gPathNetworkIni, path, SDL_arraysize(gPathNetworkIni));

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_Init failed", SDL_GetError(), NULL);
        return 1;
    }

    SW_MARK("main: SDL_Init ok");
    g_PerformanceFrequency = SDL_GetPerformanceFrequency();

    /* The D3D driver renders through OpenGL 3.2 core, which is also what macOS offers. */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#ifdef SDL_PLATFORM_SWITCH
    /*
     * The console stretches whatever size the window has to the whole screen. Ask for a 16:9 window so the renderer
     * can keep the 4:3 picture undistorted (black bars at the sides) instead of getting a stretched 640x480 one.
     */
    g_SDL_Window = SDL_CreateWindow("rec2", 1280, 720, SDL_WINDOW_OPENGL);
#else
    g_SDL_Window = SDL_CreateWindow("rec2", 640, 480, SDL_WINDOW_OPENGL);
#endif
    if (g_SDL_Window == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateWindow failed", SDL_GetError(), NULL);
        SDL_Quit();
        return 1;
    }
    gHWnd = g_SDL_Window;
#ifdef SDL_PLATFORM_SWITCH
    SwitchShowLoadingScreen(g_SDL_Window, gSwitch_no_peds != 0);
#endif
    SW_MARK("main: window created, entering GameMain");

    const char* args[] = { "rec2", NULL };

    GameMain(1, args);
    SW_MARK("main: GameMain returned");

    SDL_Quit();
    return 0;
}
