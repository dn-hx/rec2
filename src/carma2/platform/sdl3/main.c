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

/* Build the 1280x720 loading image: the game's picture (when readable) plus the LOADING text and the optional note. */
static SDL_Surface* SwitchBuildLoadingImage(bool restricted) {
    SDL_Surface* out = SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_ABGR8888);
    SDL_Renderer* r;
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
    r = SDL_CreateSoftwareRenderer(out);
    if (r != NULL) {
        static const int dx[4] = { -1, 1, 0, 0 };
        static const int dy[4] = { 0, 0, -1, 1 };
        int k;

        /* "LOADING" in the empty area at the right of the logo (glyphs are 8 px, scaled 5x) */
        SDL_SetRenderScale(r, 5.0f, 5.0f);
        for (k = 0; k < 4; k++) {
            SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
            SDL_RenderDebugText(r, 1120.0f / 5 - 28 + dx[k] * 0.5f, 450.0f / 5 + dy[k] * 0.5f, "LOADING");
        }
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_RenderDebugText(r, 1120.0f / 5 - 28, 450.0f / 5, "LOADING");
        if (restricted) {
            static const char note[] = "Parental controls: this game runs without pedestrians.";
            float x = (1280.0f / 2 - (float)(sizeof(note) - 1) * 8) / 2;

            SDL_SetRenderScale(r, 2.0f, 2.0f);
            for (k = 0; k < 4; k++) {
                SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
                SDL_RenderDebugText(r, x + dx[k] * 0.5f, 690.0f / 2 + dy[k] * 0.5f, note);
            }
            SDL_SetRenderDrawColor(r, 255, 230, 120, 255);
            SDL_RenderDebugText(r, x, 690.0f / 2, note);
        }
        SDL_RenderPresent(r);
        SDL_DestroyRenderer(r);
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
