#include "sdl3.h"

#include <SDL3/SDL.h>

#include "sdl3_input.h"
#include "sdl3_ssdx.h"

#include "25-grafdata.h"
#include "05-drmem.h"
#include "52-errors.h"
#include "globvars.h"
#include "18-graphics2.h"
#include "02-init.h"
#include "42-input.h"
#include "platform.h"
#include "41-utility.h"
#include "rec2-gfx.h"

#include <stdio.h>
#include <stdlib.h>

#ifdef SDL_PLATFORM_WINDOWS
#include <windows.h>
#include <direct.h>
#else
#include <libgen.h>
#include <sys/stat.h>
#endif

#if defined(C2_WIN32_DEBUG)
#define DR_DPRINTF(...) dr_dprintf(__VA_ARGS__)
#else
#define DR_DPRINTF(...)
#endif

#define DELTA_DOUBLE_CLICK_NS (300 * 1000 * 1000)

/* 1 selects the 640x480 entry of gGraf_specs, as in the Win32 platform */
int gDefault_spec_index = 1;
int gDefault_data_index = 1;
tGraf_spec gGraf_specs[2] = {
    { 8, 1, 0, 320, 200, 0, 0, "32X20X8", "320x200 init string", 320, 320, 200, 0 },
    { 8, 1, 0, 640, 480, 0, 0, "64X48X8", "640x480 init string", 640, 640, 480, 0 },
};
int gNbPixelBits;
char gPathNetworkIni[256];
bool gPerformanceCounterInitialized;
Uint64 g_PerformanceFrequency;
Uint64 gPerformanceCounterFrequency_ms;
Uint64 gPerformanceCounterFrequency_us;
Uint64 gPerformanceCounterStart;
SDL_Window *g_SDL_Window;
SDL_Palette *g_SDL_Palette;
void *gPDActionReplayBuffer;
int gPDActionReplayBufferSize;
int gKeyboardBufferLength;
unsigned char gKeyboardBuffer[20];
Uint64 last_left_button_down;
Uint64 last_right_button_down;
void *gHWnd;
bool gMouseLButtonDown;
bool gMouseRButtonDown;
float gPD_mouse_position_x;
float gCursorPos_LastClick_x;
float gPD_mouse_position_y;
float gCursorPos_LastClick_y;
bool gCursorPos_LastClick_Valid;
bool gWindowShown;
char gFatalErrorMessage[512];
bool gIsFatalError;
int gExit_code;
br_diaghandler gPD_error_handler;
int gGraf_spec_index;
/* The game data is written for Windows, where file names ignore case ("Reg" is looked up as "REG"). */
#ifdef SDL_PLATFORM_WINDOWS
#define PD_RESOLVE_CASE(PATH, BUFFER) (PATH)
#else
#include "brender/brender.h"
static const char* PDResolveCase(const char* pPath, char* pBuffer, size_t pSize) {
    if (BrResolvePathIgnoringCase(pPath, pBuffer, pSize)) {
        return pBuffer;
    }
    return pPath;
}
#define PD_RESOLVE_CASE(PATH, BUFFER) PDResolveCase((PATH), (BUFFER), sizeof(BUFFER))
#endif

/* The static D3D driver (brender_driver_d3d_native, drawing through OpenGL) names its device "3dfx_win". */
char* gRenderer = "3dfx_win";
int gUnknown_int_0074ca94;
int gUnknown_int_0074cf48;
tJoystick_info g_Joystick_infos[16];
int g_Count_Joystick_infos;

char gExtendedAsciiToNormalAscii[128] = {
    ' ', ' ',  ' ',  ' ', ' ',  ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', '\'', '\'', ' ', ' ',  ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', '~',  'c',  '$', '*',  'Y', '|', ' ', '"', 'c', 'a', '<', '-', '-', 'R', '-',
    'o', ' ',  '2',  '3', '\'', 'u', ' ', '.', ',', '1', 'o', '>', ' ', ' ', ' ', '{',
    'A', 'A',  'A',  'A', 'A',  'A', 'A', 'C', 'E', 'E', 'E', 'E', 'I', 'I', 'I', 'I',
    'D', '}',  'O',  'O', 'O',  'O', 'O', 'x', '0', 'U', 'U', 'U', 'U', 'Y', 'b', 'B',
    'a', 'a',  'a',  'a', 'a',  'a', 'a', 'C', 'e', 'e', 'e', 'e', 'i', 'i', 'i', 'i',
    'd', '}',  'o',  'o', 'o',  'o', 'o', '/', '0', 'u', 'u', 'u', 'u', 'y', 'b', 'y',
};

/*
 * Test aid: REC2_INPUT_SCRIPT=<file> injects input. Each line is "<milliseconds since start> <verb> <a> <b>":
 *   move <x> <y>       move the mouse
 *   click <x> <y>      move, press the left button, release it 150 ms later
 *   keydown <scancode> 0   hold a key (SDL scancode, Return is 40)
 *   keyup <scancode> 0     release it
 * Blank lines and lines starting with # are ignored.
 */
#define REC2_SCRIPT_MAX 512
enum { kScript_move, kScript_mouse_down, kScript_mouse_up, kScript_key_down, kScript_key_up };
typedef struct {
    Uint64 time_ms;
    int verb;
    float a;
    float b;
    int done;
} tScript_step;
static tScript_step gScript_steps[REC2_SCRIPT_MAX];
static int gScript_count = -1;

static void AddScriptStep(Uint64 pTime, int pVerb, float pA, float pB) {
    if (gScript_count < REC2_SCRIPT_MAX) {
        gScript_steps[gScript_count].time_ms = pTime;
        gScript_steps[gScript_count].verb = pVerb;
        gScript_steps[gScript_count].a = pA;
        gScript_steps[gScript_count].b = pB;
        gScript_steps[gScript_count].done = 0;
        gScript_count += 1;
    }
}

static void LoadInputScript(void) {
    const char* path;
    FILE* f;
    char line[128];

    gScript_count = 0;
    path = getenv("REC2_INPUT_SCRIPT");
    if (path == NULL) {
        return;
    }
    f = fopen(path, "r");
    if (f == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        unsigned long long t;
        char verb[16];
        float a;
        float b;

        if (line[0] == '#' || sscanf(line, "%llu %15s %f %f", &t, verb, &a, &b) != 4) {
            continue;
        }
        if (strcmp(verb, "click") == 0) {
            AddScriptStep(t, kScript_move, a, b);
            AddScriptStep(t + 20, kScript_mouse_down, a, b);
            AddScriptStep(t + 170, kScript_mouse_up, a, b);
        } else if (strcmp(verb, "move") == 0) {
            AddScriptStep(t, kScript_move, a, b);
        } else if (strcmp(verb, "keydown") == 0) {
            AddScriptStep(t, kScript_key_down, a, b);
        } else if (strcmp(verb, "keyup") == 0) {
            AddScriptStep(t, kScript_key_up, a, b);
        }
    }
    fclose(f);
}

static void RunInputScript(void) {
    int i;
    Uint64 now;

    if (gScript_count < 0) {
        LoadInputScript();
    }
    now = SDL_GetTicks();
    for (i = 0; i < gScript_count; i++) {
        SDL_Event e;
        tScript_step* step = &gScript_steps[i];

        if (step->done || now < step->time_ms) {
            continue;
        }
        step->done = 1;
        SDL_zero(e);
        switch (step->verb) {
        case kScript_move:
            e.type = SDL_EVENT_MOUSE_MOTION;
            e.motion.timestamp = SDL_GetTicksNS();
            e.motion.x = step->a;
            e.motion.y = step->b;
            SDL_PushEvent(&e);
            break;
        case kScript_mouse_down:
        case kScript_mouse_up:
            e.type = (step->verb == kScript_mouse_down) ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.timestamp = SDL_GetTicksNS();
            e.button.button = 1;
            e.button.down = (step->verb == kScript_mouse_down);
            e.button.x = step->a;
            e.button.y = step->b;
            SDL_PushEvent(&e);
            break;
        case kScript_key_down:
        case kScript_key_up: {
            int count = 0;
            bool* state = (bool*)SDL_GetKeyboardState(&count);

            /* SDL derives this array from real key events only, so set it directly */
            if (state != NULL && (int)step->a >= 0 && (int)step->a < count) {
                state[(int)step->a] = (step->verb == kScript_key_down);
            }
            break;
        }
        }
        break; /* one step per service call, so the game sees every change */
    }
}

void SDL3ServiceMessages(void) {
    SDL_Event event;

    RunInputScript();
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            gPD_mouse_position_x = event.motion.x;
            gPD_mouse_position_y = event.motion.y;
        } else if (event.type == SDL_EVENT_QUIT) {
            SDL_DestroyWindow(g_SDL_Window);
            g_SDL_Window = NULL;
            gHWnd = NULL;
            PDShutDownSystem();
            abort();
        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            bool doubleclicked = false;
            switch (event.button.button) {
            case 1:
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    gMouseLButtonDown = true;
                    if (last_left_button_down - event.button.timestamp < DELTA_DOUBLE_CLICK_NS) {
                        doubleclicked = true;
                    }
                    last_left_button_down = event.button.timestamp;
                } else {
                    gMouseLButtonDown = false;
                }
                break;
            case 3:
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    gMouseRButtonDown = true;
                    if (last_right_button_down - event.button.timestamp < DELTA_DOUBLE_CLICK_NS) {
                        doubleclicked = true;
                    }
                    last_right_button_down = event.button.timestamp;
                } else {
                    gMouseRButtonDown = false;
                }
                break;
            }
            if (doubleclicked) {
                gPD_mouse_position_x = gCursorPos_LastClick_x = event.button.x;
                gPD_mouse_position_y = gCursorPos_LastClick_y = event.button.y;
                gCursorPos_LastClick_Valid = true;
            }
        } else if (event.type == SDL_EVENT_KEY_DOWN) {
            if (0x1f < event.key.key  && event.key.key != 0x7f) {
                char buffer[256];
                if (gKeyboardBufferLength >= SDL_arraysize(gKeyboardBuffer)) {
                    memmove(gKeyboardBuffer, &gKeyboardBuffer[1], SDL_arraysize(gKeyboardBuffer) - 1);
                    gKeyboardBufferLength = SDL_arraysize(gKeyboardBuffer) - 1;
                }
                gKeyboardBuffer[gKeyboardBufferLength] = event.key.key;
                gKeyboardBufferLength++;
                strncpy(buffer, (char*)gKeyboardBuffer, gKeyboardBufferLength);
                buffer[gKeyboardBufferLength] = '\0';
                DR_DPRINTF("KEY PRESSED, BUFFER NOW IS: '%s'", buffer);
            }
        } else if (event.type == SDL_EVENT_WINDOW_HIDDEN || event.type == SDL_EVENT_WINDOW_SHOWN) {
            gWindowShown = event.type == SDL_EVENT_WINDOW_SHOWN;
        } else {
            SDL3HandleGamepadEvent(&event);
        }
    }
#ifdef SDL_PLATFORM_SWITCH
    SDL3SwitchControllerAsKeyboardMouse();
#endif
}

void PDReallyAllocateActionReplayBuffer(void) {
    gPDActionReplayBufferSize = 8000000;
    gPDActionReplayBuffer = SDL_malloc(gPDActionReplayBufferSize);
    if (gPDActionReplayBuffer == NULL) {
        gPDActionReplayBufferSize = 0;
    }
}

void C2_HOOK_FASTCALL PDInitialiseSystem(void) {
    gBack_screen = NULL;
    gScreen = NULL;
    SDL_HideCursor();
    KeyBegin();
    Win32InitInputDevice();
}

void PDSetFileVariables(void) {
#ifdef SDL_PLATFORM_WINDOWS
    gDir_separator = "\\";
#else
    gDir_separator = "/";
#endif
}

void PDBuildAppPath(char* pThe_path) {
    char *curdir = SDL_GetCurrentDirectory();
    SDL_snprintf(pThe_path, 256, "%s/", curdir);
    SDL_free(curdir);
    dr_dprintf("Application path '%s'", pThe_path);
}

void PDFatalError(const char *pThe_str) {
    dr_dprintf("FATAL ERROR: %s", pThe_str);
    if (pThe_str == NULL) {
        pThe_str = "NULL str1";
    }
    gIsFatalError = 1;
    SDL_snprintf(gFatalErrorMessage, SDL_arraysize(gFatalErrorMessage), "%s\n%s", pThe_str, "");

    gExit_code = 700;
    if (gBack_screen != NULL) {
        if (gBack_screen->pixels != NULL) {
            gExit_code = 700;
            PDUnlockRealBackScreen();
        }
    }
    if (gBr_initialized) {
        DRBrEnd();
    }
    PDShutDownSystem();
}

void PDNonFatalError(const char *pThe_str) {
    dr_dprintf("*** ERROR...");
    dr_dprintf(pThe_str);
}

int PDIsWindowInactive(void) {
    return !gWindowShown;
}

char C2_HOOK_FASTCALL PDConvertToASCIILessThan128(char pChar) {
    if ((unsigned char)pChar > 0x7f) {
        char c = gExtendedAsciiToNormalAscii[(unsigned char)pChar - 128];
        dr_dprintf("PDConvertToASCIILessThan128() Returning %d", c);
        return c;
    }
    dr_dprintf("PDConvertToASCIILessThan128() Returning %d", pChar);
    return pChar;
}

int PDGetKeyboardCharacter(void) {
    int key;
    SDL3ServiceMessages();
    if (gKeyboardBufferLength == 0) {
        return 0;
    }
    key = gKeyboardBuffer[0];
    if (gKeyboardBufferLength > 1) {
        SDL_memmove(&gKeyboardBuffer[1], &gKeyboardBuffer[0], gKeyboardBufferLength - 1);
    }
    gKeyboardBufferLength -= 1;
    dr_dprintf("KEY RETURNED %d", key);
    return key;
}

void PDClearKeyboardBuffer(void) {
    dr_dprintf("KEYBOARD BUFFER CLEARED");
    gKeyboardBufferLength = 0;
}

C2_NORETURN void PDShutDownSystem(void) {
    static bool been_here = false;

    gBack_screen = NULL;
    if (been_here) {
        PDCloseReplayFile();
        exit(127);
    } else {
        been_here = 1;
        dr_dprintf("PDShutdownSystem()");
        SSDXStop();
        SSDXRelease();
        CloseDirectInput();
        SDL_ShowCursor();
        if (g_SDL_Window != NULL) {
            dr_dprintf("Resizing main window...");
            SDL_SetWindowFullscreen(g_SDL_Window, false);
        }
        dr_dprintf("Servicing messages...");
        SDL3ServiceMessages();
        dr_dprintf("Sending WM_SHOWWINDOW broadcast message...");
        SDL_ShowWindow(g_SDL_Window);
        if (gIsFatalError) {
            dr_dprintf("Displaying fatal error...");
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Carmageddon Fatal error", gFatalErrorMessage, g_SDL_Window);
        }
        if (g_SDL_Window != NULL) {
            dr_dprintf("Destroying window...");
            SDL_DestroyWindow(g_SDL_Window);
            g_SDL_Window = NULL;
            gHWnd = NULL;
        }
        dr_dprintf("End of PDShutdownSystem()");
        CloseDiagnostics();
        PDCloseReplayFile();
        SDL_Quit();
        exit(gExit_code);
    }
}

void PDLockRealBackScreen(void) {
}

void PDUnlockRealBackScreen(void) {
}

int PDGetASCIIFromKey(int pKey) {
    if (PDKeyDown(0)) {
        return gASCII_shift_table[pKey];
    } else {
        return gASCII_table[pKey];
    }
}

int PDCheckDriveExists2(const char* pThe_path, const char* pFile_name, tU32 pMin_size) {
    char the_path[256];
    SDL_PathInfo info;

    if (pFile_name != NULL) {
        PathCat(the_path, pThe_path, pFile_name);
    } else {
        strcpy(the_path, pThe_path);
    }
    if (the_path[0] && the_path[1] == ':' && the_path[2] == '\0') {
        strcat(the_path, gDir_separator);
    }
    {
        char resolved[512];

        if (!SDL_GetPathInfo(PD_RESOLVE_CASE(the_path, resolved), &info)) {
            return 0;
        }
    }
    return info.type == SDL_PATHTYPE_FILE && info.size >= pMin_size;
}

int PDReadSourceLocation(tPath_name pPath) {
    /* No support for CD */
    return 0;
}

int PDDoWeLeadAnAustereExistance(void) {
    return 0;
}

void PDSetPaletteEntries(br_pixelmap *pPalette, int pFirst_colour, int pCount) {
    int i;
    SDL_Color colours[256];
    tU32* pixels = pPalette->pixels;

    for (i = 0; i < pCount; i++) {
        tU32 c;

        c = pixels[pFirst_colour + i];
        colours[i].a = 0;
        colours[i].r = c >> 16;
        colours[i].g = c >> 8;
        colours[i].b = c >> 0;
    }
    SDL_SetPaletteColors(g_SDL_Palette, colours, pFirst_colour, pCount);
    Rec2PerfBegin(kRec2Perf_swap);
    BrPixelmapDoubleBuffer(gScreen, gBack_screen);
    Rec2PerfEnd(kRec2Perf_swap);
}

void PDSetPalette(br_pixelmap *pixelmap) {
    BrPixelmapPaletteSet(gScreen, pixelmap);
}

int PDServiceSystem(tU32 pTime_since_last_call) {
    SDL3ServiceMessages();
    return 0;
}

void PDScreenBufferSwap(int pRendering_area_only) {
    BrPixelmapDoubleBuffer(gScreen, gBack_screen);
}

void PDInitTimer(void) {
    gPerformanceCounterInitialized = false;
    g_PerformanceFrequency = SDL_GetPerformanceFrequency();
    gPerformanceCounterFrequency_ms = g_PerformanceFrequency / 1000;
    gPerformanceCounterFrequency_us = g_PerformanceFrequency / 1000000;
    gPerformanceCounterStart = SDL_GetPerformanceCounter();
    gPerformanceCounterInitialized = true;
}

tU32 PDGetTotalTime(void) {
    if (gPerformanceCounterInitialized) {
        /* milliseconds since the counter was initialised, like the Win32 platform */
        return (tU32) ((SDL_GetPerformanceCounter() - gPerformanceCounterStart) / gPerformanceCounterFrequency_ms);
    } return 0;
}

int PDGetMicroseconds(void) {
    if (gPerformanceCounterInitialized) {
        return (tU32)((SDL_GetPerformanceCounter() - gPerformanceCounterStart) / gPerformanceCounterFrequency_us);
    }
    return 0;
}

void PDEnterDebugger(const char *pStr) {
    dr_dprintf("PDEnterDebugger(): %s", pStr);
    SDL_ShowCursor();
    SDL_TriggerBreakpoint();
    SDL_HideCursor();
}

int PDFileUnlock(const char *pThe_path) {
#ifdef SDL_PLATFORM_WINDOWS
    DWORD dwAttributes;

    dwAttributes = GetFileAttributesA(pThe_path);
    if (dwAttributes != INVALID_FILE_ATTRIBUTES) {
        return SetFileAttributesA(pThe_path, dwAttributes & ~FILE_ATTRIBUTE_READONLY);
    }
    return 0;
#else
    struct stat s;
    if (stat(pThe_path, &s) != 0) {
        return 1;
    }
    if (chmod(pThe_path, s.st_mode | S_IWUSR | S_IRGRP) != 0) {
        return 1;
    }
    return 0;
#endif
}

int C2_HOOK_FASTCALL PDEnumPath(const char* path, tEnumPathCallback pCallback, void* data) {
    int callback_res;
    int count;
    int i;
    char **files;

    char resolved[512];

    path = PD_RESOLVE_CASE(path, resolved);
    callback_res = 0;
    files = SDL_GlobDirectory(path, "*.*", 0, &count);
    for (i = 0; i < count; i++) {
        tPath_name found_path;
        SDL_PathInfo info;
        size_t l = SDL_strlen(files[i]);
        if (l >= 4 && SDL_strcasecmp(files[i] + l - 4, ".lnk") == 0) {
            continue;
        }
        PathCat(found_path, path, files[i]);
        if (!SDL_GetPathInfo(found_path, &info)) {
            continue;
        }
        if (info.type != SDL_PATHTYPE_FILE) {
            continue;
        }
        callback_res = pCallback(found_path, data);
        if (callback_res != 0) {
            break;
        }
    }
    SDL_free(files);
    return callback_res;
}

int PDmkdir(const char *path) {
#ifdef SDL_PLATFORM_WINDOWS
    return _mkdir(path);
#else
    return mkdir(path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
#endif
}

void MAMSUnlock(void **pPtr) {
    void *mem = *pPtr;
    if (mem == NULL) {
        FatalError(kFatalError_OOM_S, "NULL POINTER BEING FREED");
    }
    SDL_free(mem);
    *pPtr = NULL;
}

void MAMSLock(void **pPtr) {
}

void C2_HOOK_FASTCALL PDForEveryFileRecurse(const char *pThe_path, tPDForEveryFileRecurse_cbfn pAction_routine) {
    char **files;
    int count;
    int i;

    char resolved[512];

    pThe_path = PD_RESOLVE_CASE(pThe_path, resolved);
    dr_dprintf("*PDForEveryFileRecurse() - NEW DIRECTORY '%s'", pThe_path);
    files = SDL_GlobDirectory(pThe_path, "*", 0, &count);
    for (i = 0; i < count; i++) {
        SDL_PathInfo info;
        tPath_name found_path;

        PathCat(found_path, pThe_path, files[i]);
        if (!SDL_GetPathInfo(found_path, &info)) {
            continue;
        }
        if (info.type == SDL_PATHTYPE_DIRECTORY) {
            PDForEveryFileRecurse(found_path, pAction_routine);
        } else {
            dr_dprintf("PDForEveryFileRecurse() - Calling action proc with file '%s' in dir '%s'", found_path, pThe_path);
            pAction_routine(found_path);
        }
    }
    SDL_free(files);
}

void C2_HOOK_FASTCALL PDForEveryFile(const char *pThe_path, tPDForEveryFile_cbfn pAction_routine) {
    char **files;
    int count;
    int i;

    char resolved[512];

    pThe_path = PD_RESOLVE_CASE(pThe_path, resolved);
    files = SDL_GlobDirectory(pThe_path, "*.???", 0, &count);
    for (i = 0; i < count; i++) {
        tPath_name found_path;

        PathCat(found_path, pThe_path, files[i]);
        pAction_routine(found_path);
    }
    SDL_free(files);
}

void C2_HOOK_FASTCALL PDGetCurrentDate(char *pTimeStr) {
    SDL_Time time_now = 0;
    SDL_DateTime date_time;

    SDL_GetCurrentTime(&time_now);
    SDL_TimeToDateTime(time_now, &date_time, true);

    /* FIXME: use DL_GetDateTimeLocalePreferences to get the format preference? */

    SDL_snprintf(pTimeStr, 30, "%d-%d-%d", date_time.day, date_time.month, date_time.year);
}

void PDGetCurrentTime(char *pTimeStr) {
    SDL_Time time_now = 0;
    SDL_DateTime date_time;

    SDL_GetCurrentTime(&time_now);
    SDL_TimeToDateTime(time_now, &date_time, true);

    /* FIXME: use DL_GetDateTimeLocalePreferences to get the format preference? */

    SDL_snprintf(pTimeStr, 30, "%d:%d", date_time.hour, date_time.minute);
}

int C2_HOOK_FASTCALL PDGetMouseClickPosition(int *pX_coord, int *pY_coord) {
    gCursorPos_LastClick_Valid = 0;
    if (!gCursorPos_LastClick_Valid) {
        return 0;
    }
    *pX_coord = (int)gCursorPos_LastClick_x;
    *pY_coord = (int)gCursorPos_LastClick_y;
    return 1;
}

static void OnWarnCallback(char* text) {

    dr_dprintf("*******************************************************************************");
    dr_dprintf("BRender WARNING: '%s'", text);
    dr_dprintf("*******************************************************************************");
}

static void OnErrorCallback(char* text) {
    const char *msg;

    dr_dprintf("*******************************************************************************");
    dr_dprintf("BRender FAILURE: '%s'", text);
    dr_dprintf("*******************************************************************************");
    msg = "BRender error detected:";
    if (msg == NULL) {
        msg = "NULL str1";
    }
    if (text == NULL) {
        msg = "NULL str2";
    }
    gIsFatalError = 1;
    sprintf(gFatalErrorMessage, "%s\n%s", msg, text);
    gExit_code = 700;
    if (gBack_screen != NULL && gBack_screen->pixels != NULL) {
        PossibleUnlock(1);
    }
    if (gBr_initialized) {
        DRBrEnd();
    }
    PDShutDownSystem();
}

void PDInstallErrorHandlers(void) {

    gPD_error_handler.identifier = "LlantisilioBlahBlahBlahOgOgOch";
    gPD_error_handler.warning = OnWarnCallback;
    gPD_error_handler.failure = OnErrorCallback;
    BrDiagHandlerSet(&gPD_error_handler);
}

int PDInitScreenVars(int pArgc, const char **pArgv) {
    gGraf_spec_index = gDefault_spec_index;
    gGraf_data_index = gDefault_data_index;
    return 1;
}

void PDSaveOriginalPalette(void) {
}

void PDInitScreen(void) {
}

extern br_device* C2_HOOK_CDECL BrDrv1D3DBegin(const char* arguments);
extern br_error C2_HOOK_CDECL BrDevAddStatic(br_device** pdev, br_device_begin_fn* dev_begin, const char* args);

void PDAllocateScreenAndBack(void) {
    dr_dprintf("PDAllocateScreenAndBack() - START...");

    dr_dprintf("Setting up DirectSound stuff...");

    SSDXStart(gHWnd, 0, 1, SSDX_InitDirectSound);

    gNbPixelBits = 16;
    BrDevAddStatic(NULL, BrDrv1D3DBegin, NULL);
    BrDevBeginVar(&gScreen, gRenderer,
        BRT_WINDOW_FULLSCREEN_B, 1,
        BRT_WINDOW_HANDLE_H, gHWnd,
        BRT_WIDTH_I32, 640,
        BRT_HEIGHT_I32, 480,
        BRT_PIXEL_BITS_I32, 16,
        BRT_PIXEL_TYPE_U8, BR_PMT_RGB_565,
        BR_NULL_TOKEN
    );
    if (gScreen == NULL) {
        BrFailure("Unable to allocate Main Front Screen");
    }

    if (SDL_strcmp(gScreen->identifier, "Voodoo Graphics") == 0) {
        dr_dprintf("%s: lock seldom", gScreen->identifier);
    } else {
        dr_dprintf("%s: lock often", gScreen->identifier);
        gLock_often = 1;
    }
    gShadow_workaround = 1; /* Not 100% sure this is shadow related */
    gEnable_texture_interpolation = 1;
    gEnable_texture_antialiasing = 1;
    gTexture_power_of_2 = 1;
    gUnknown_int_0074ca94 = 8;
    gUnknown_int_0074cf48 = 256;
    gAdapt_sky_model_for_cockpit = 1;
    gNo_fog = 1; /* Enables lut for horizon material */
    gRenderer_fixup_basename = "VOODOO";
    gRenderer_fixup_extension = ".TXT";
    gNo_render_indent = 1;
    gNo_2d_effects = 1; /* maybe? */
    gEnable_perspective_maps = 1;
    gNoTransients = 1;
    gDevious_2d = 1;

    gScreen->origin_x = 0;
    gScreen->origin_y = 0;
    gBack_screen = BrPixelmapMatch(gScreen, BR_PMMATCH_OFFSCREEN);
    if (gBack_screen == NULL) {
        BrFailure("Unable to allocate Back Screen");
    }

    gPixelFlags = kPixelFlags_unknown_0x4 | (gNbPixelBits == 16 ? kPixelFlags_16bbp : 0);

    gDouble_back_screen = BrPixelmapMatch(gBack_screen, BR_PMMATCH_OFFSCREEN);
    gHas_double_back_screen = 1;

    if (gBack_screen->pixels != NULL) {
        SDL_memset(gBack_screen->pixels, 0, gBack_screen->height * gBack_screen->row_bytes);
    }

    BrPixelmapDoubleBuffer(gScreen, gBack_screen);

    dr_dprintf("PDAllocateScreenAndBack() - END.");
}

int PDGetRegisterSourceLocation(char *buffer, int *buffer_size) {
    return 0;
}

void C2_HOOK_FASTCALL PDGetMousePosition(int *pX, int *pY) {
    /* OG win32 calls GetCursorPos + ScreenToClient: does it get an updated position from the message pump? */
    *pX = (int)gPD_mouse_position_x;
    *pY = (int)gPD_mouse_position_y;
}

void PDRevertPalette(void) {
}

void PDMouseButtons(int *pLeftButtonDown, int *pRightButtonDown) {
    *pLeftButtonDown = gMouseLButtonDown;
    if (pRightButtonDown != NULL) {
        *pRightButtonDown = gMouseRButtonDown;
    }
}

void PDExtractFilename(char *pDest, const char *pPath) {
#ifdef SDL_PLATFORM_WINDOWS
    char filename[256];
    char extension[256];

    _splitpath(pPath, NULL, NULL, filename, extension);
    sprintf(pDest, "%s%s", filename, extension);
#else
    const char* last_separator;

    /* basename() returns a pointer into its argument and may not modify it, so use the result */
    last_separator = strrchr(pPath, '/');
    SDL_strlcpy(pDest, last_separator != NULL ? last_separator + 1 : pPath, 256);
#endif
}

void C2_HOOK_FASTCALL PDExtractDirectory(char *pDest, const char *pPath) {
#ifdef SDL_PLATFORM_WINDOWS
    char dirname [256];
    char drive[4];

    _splitpath(pPath, drive, dirname, NULL, NULL);
    sprintf(pDest, "%s%s", drive, dirname);
#else
    const char* last_separator;
    size_t length;

    /* like _splitpath(): the directory part keeps its trailing separator */
    last_separator = strrchr(pPath, '/');
    length = last_separator != NULL ? (size_t)(last_separator - pPath) + 1 : 0;
    if (length > 255) {
        length = 255;
    }
    memcpy(pDest, pPath, length);
    pDest[length] = '\0';
#endif
}

void PDPageInProcessMemory(void) {
}

void PDFileDelete(const char *pPath, int pIgnore_read_only) {

    if (pIgnore_read_only) {
#ifdef SDL_PLATFORM_WINDOWS
        DWORD flags = GetFileAttributesA(pPath);
        if (flags != INVALID_FILE_ATTRIBUTES) {
            SetFileAttributesA(pPath, flags & ~FILE_ATTRIBUTE_READONLY);
        }
#else
        struct stat s;
        if (stat(pPath, &s) != 0) {
            if (!(s.st_mode & S_IWUSR)) {
                chmod(pPath, s.st_mode | S_IWUSR);
            }
        }
#endif
    }
    SDL_RemovePath(pPath);
}

void PDCloseReplayFile(void) {
}

int DRstrcmpi(const char* str1, const char* str2) {

    return SDL_strcasecmp(str1, str2);
}

int PDmemicmp(const char* str1, const char* str2, size_t count) {

    return memcmp(str1, str2, count);
}
