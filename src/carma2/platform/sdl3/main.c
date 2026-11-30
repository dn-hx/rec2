#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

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

/* The game's headup font (DATA/64x48x8/FONTS/HEADUP.FNT, BRender font file: big-endian, 1 bit per pixel glyph rows). */
#define SWITCH_HEADUP_FONT_PATH "DATA/64x48x8/FONTS/HEADUP.FNT"

static unsigned char* gSwitch_font_file;
static long gSwitch_font_size;
static bool gSwitch_font_tried;

static int SwitchFontBE16(const unsigned char* p) {
    return (p[0] << 8) | p[1];
}

/* White-on-transparent mask of the text in the game font at 1x, or NULL when the font file cannot be used. */
static SDL_Surface* SwitchGameFontMask(const char* text) {
    const unsigned char* d;
    const unsigned char* width;
    const unsigned char* enc;
    const unsigned char* glyphs;
    long glyph_bytes;
    int glyph_y;
    int spacing_x;
    int total = 0;
    int x = 1;
    int i;
    SDL_Surface* mask;

    if (!gSwitch_font_tried) {
        FILE* f = fopen(SWITCH_HEADUP_FONT_PATH, "rb");

        gSwitch_font_tried = true;
        if (f != NULL) {
            fseek(f, 0, SEEK_END);
            gSwitch_font_size = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (gSwitch_font_size > 800 && gSwitch_font_size < 100000) {
                gSwitch_font_file = (unsigned char*)SDL_malloc((size_t)gSwitch_font_size);
                if (gSwitch_font_file != NULL && fread(gSwitch_font_file, 1, (size_t)gSwitch_font_size, f) != (size_t)gSwitch_font_size) {
                    SDL_free(gSwitch_font_file);
                    gSwitch_font_file = NULL;
                }
            }
            fclose(f);
        }
    }
    d = gSwitch_font_file;
    if (d == NULL) {
        return NULL;
    }
    glyph_y = SwitchFontBE16(d + 6);
    spacing_x = (short)SwitchFontBE16(d + 8);
    width = d + 24;
    enc = d + 24 + 256;
    glyph_bytes = ((long)d[792] << 24) | ((long)d[793] << 16) | ((long)d[794] << 8) | d[795];
    glyphs = d + 796;
    if (glyph_y <= 0 || glyph_y > 64 || 796 + glyph_bytes > gSwitch_font_size) {
        return NULL;
    }
    for (i = 0; text[i] != '\0'; i++) {
        total += width[(unsigned char)text[i]] + spacing_x;
    }
    mask = SDL_CreateSurface(total + 2, glyph_y + 2, SDL_PIXELFORMAT_ABGR8888);
    if (mask == NULL) {
        return NULL;
    }
    SDL_FillSurfaceRect(mask, NULL, 0);
    for (i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        int w = (signed char)width[c];
        int o = SwitchFontBE16(enc + 2 * c);
        int row_bytes = (w + 7) / 8;
        int row;
        int bit;

        if (w > 0 && o + row_bytes * glyph_y <= glyph_bytes) {
            for (row = 0; row < glyph_y; row++) {
                for (bit = 0; bit < w; bit++) {
                    if ((glyphs[o + row * row_bytes + bit / 8] >> (7 - bit % 8)) & 1) {
                        ((Uint32*)((Uint8*)mask->pixels + (size_t)(row + 1) * mask->pitch))[x + bit] = 0xffffffffu;
                    }
                }
            }
        }
        x += w + spacing_x;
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
    for (y = 0; y < big->h; y++) { /* sharpen the soft edges again */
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
        SwitchDrawPanel(out, 28, 684, 1224, 30);
        SwitchDrawText(out, "Parental controls active: Pedestrians are deactivated.", 640, 699, 2, 255, 226, 130, 0);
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
