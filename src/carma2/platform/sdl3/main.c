#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#ifdef SDL_PLATFORM_SWITCH
#include <stdio.h>
#include <unistd.h>
#include <switch.h>
#define REC2_SWITCH_DIR "sdmc:/switch/rec2"
#define SW_MARK(msg) fprintf(stderr, "rec2: %s\n", msg)

static void SwitchLogOutput(void *userdata, int category, SDL_LogPriority priority, const char *message) {
    (void)userdata;
    fprintf(stderr, "sdl[%d/%d]: %s\n", category, (int)priority, message);
}

#define REC2_SWITCH_MIN_AGE 18

/*
 * Homebrew is not covered by the console's own parental-control rating check, so enforce it here: the game is
 * rated 18+ and refuses to start when parental controls are on with a lower age limit (unless a parent has
 * temporarily unlocked the restrictions). If the service cannot be queried the game starts.
 */
static bool SwitchParentalControlsAllow(void) {
    bool enabled = false;
    bool unlocked = false;
    PctlRestrictionSettings settings;
    bool allowed = true;

    if (R_FAILED(pctlInitialize())) {
        return true;
    }
    if (R_SUCCEEDED(pctlIsRestrictionEnabled(&enabled)) && enabled) {
        if (R_FAILED(pctlIsRestrictionTemporaryUnlocked(&unlocked))) {
            unlocked = false;
        }
        if (!unlocked && R_SUCCEEDED(pctlGetCurrentSettings(&settings)) && settings.rating_age < REC2_SWITCH_MIN_AGE) {
            allowed = false;
        }
    }
    pctlExit();
    return allowed;
}

/*
 * Homebrew starts at the console's default clocks (CPU 1020 MHz); the game's physics and software 2D drawing are
 * CPU bound. Raise the CPU to 1785 MHz and the GPU to 768 MHz. The sessions stay open until the process exits.
 */
static ClkrstSession gSwitch_cpu_clk;
static ClkrstSession gSwitch_gpu_clk;

static void SwitchRaiseClocks(void) {
    u32 hz = 0;

    if (hosversionAtLeast(8, 0, 0)) {
        if (R_SUCCEEDED(clkrstInitialize())) {
            if (R_SUCCEEDED(clkrstOpenSession(&gSwitch_cpu_clk, PcvModuleId_CpuBus, 3))) {
                clkrstSetClockRate(&gSwitch_cpu_clk, 1785000000);
                clkrstGetClockRate(&gSwitch_cpu_clk, &hz);
                fprintf(stderr, "rec2: CPU clock %u Hz\n", hz);
            }
            if (R_SUCCEEDED(clkrstOpenSession(&gSwitch_gpu_clk, PcvModuleId_GPU, 3))) {
                clkrstSetClockRate(&gSwitch_gpu_clk, 768000000);
                clkrstGetClockRate(&gSwitch_gpu_clk, &hz);
                fprintf(stderr, "rec2: GPU clock %u Hz\n", hz);
            }
        }
    } else if (R_SUCCEEDED(pcvInitialize())) {
        pcvSetClockRate(PcvModule_CpuBus, 1785000000);
        pcvSetClockRate(PcvModule_GPU, 768000000);
    }
}

static void SwitchShowParentalBlock(void) {
    PadState pad;
    u64 start;

    consoleInit(NULL);
    printf("\n\n  Carmageddon 2 is rated 18+.\n\n");
    printf("  It cannot be started because parental controls are set to a lower age.\n\n");
    printf("  Press A to exit.\n");
    consoleUpdate(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    start = armGetSystemTick();
    while (appletMainLoop()) {
        padUpdate(&pad);
        if ((padGetButtonsDown(&pad) & HidNpadButton_A) != 0 || armTicksToNs(armGetSystemTick() - start) > 15000000000ULL) {
            break;
        }
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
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
    if (!SwitchParentalControlsAllow()) {
        SwitchShowParentalBlock();
        return 1;
    }
    /* Game data (DATA/, music/, ...) lives in sdmc:/switch/rec2; keep a log next to it. */
    if (chdir(REC2_SWITCH_DIR) != 0) {
        return 1;
    }
    freopen(REC2_SWITCH_DIR "/rec2_log.txt", "w", stderr);
    setvbuf(stderr, NULL, _IONBF, 0);
    stdout = stderr;
    SDL_SetLogOutputFunction(SwitchLogOutput, NULL);
    SDL_SetLogPriorities(SDL_LOG_PRIORITY_DEBUG);
    SW_MARK("main: started, log open");
    SwitchRaiseClocks();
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
    g_SDL_Window = SDL_CreateWindow("rec2", 640, 480, SDL_WINDOW_OPENGL);
    if (g_SDL_Window == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateWindow failed", SDL_GetError(), NULL);
        SDL_Quit();
        return 1;
    }
    gHWnd = g_SDL_Window;
    SW_MARK("main: window created, entering GameMain");

    const char* args[] = { "rec2", NULL };

    GameMain(1, args);
    SW_MARK("main: GameMain returned");

    SDL_Quit();
    return 0;
}
