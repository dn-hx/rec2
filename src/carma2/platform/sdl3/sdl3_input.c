#include "sdl3_input.h"

#include "sdl3.h"

#include "globvars.h"
#include "joystick.h"
#include "platform.h"
#include "brender/brender.h"

#include <SDL3/SDL.h>
#ifdef SDL_PLATFORM_SWITCH
#include <switch.h>
#endif

int gASCII_table[151];
int gASCII_shift_table[151];
int gScan_code[SDL_SCANCODE_COUNT];
int gJoystick_deadzone = 8000;
int gINT_00595f9c = 1;

/* ZL/ZR are analogue axes in SDL; expose them as two extra buttons so they can be bound like any other. */
#define SDL3_TRIGGER_BUTTON_ZL 30
#define SDL3_TRIGGER_BUTTON_ZR 31
#define SDL3_TRIGGER_THRESHOLD 8000

static int gLast_joystick_index = -1;
static bool gJoysticks_enabled = true;

static void C2_HOOK_FASTCALL SDL3OpenGamepadHaptic(tJoystick_info* pInfo) {
    SDL_Joystick* joystick;

    if (pInfo->haptic != NULL || (SDL_WasInit(SDL_INIT_HAPTIC) & SDL_INIT_HAPTIC) == 0) {
        return;
    }
    joystick = SDL_GetGamepadJoystick(pInfo->gamepad);
    if (SDL_IsJoystickHaptic(joystick)) {
        pInfo->haptic = SDL_OpenHapticFromJoystick(joystick);
        if (pInfo->haptic == NULL) {
            SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot open haptics for %s: %s", pInfo->preferences.productName, SDL_GetError());
        } else if ((SDL_GetHapticFeatures(pInfo->haptic) & SDL_HAPTIC_GAIN) != 0 && !SDL_SetHapticGain(pInfo->haptic, pInfo->ffb_gain)) {
            SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot restore force feedback gain: %s", SDL_GetError());
        }
    }
}

static tJoystick_info* C2_HOOK_FASTCALL SDL3GetGamepad(int pIndex) {
    if (!gJoysticks_enabled || pIndex < 0 || pIndex >= g_Count_Joystick_infos) {
        return NULL;
    }
    if (!SDL_GamepadConnected(g_Joystick_infos[pIndex].gamepad)) {
        return NULL;
    }
    return &g_Joystick_infos[pIndex];
}

void C2_HOOK_FASTCALL SDL3AddGamepad(SDL_JoystickID which) {
    tJoystick_info* info;
    SDL_Gamepad* gamepad;
    const char* name;
    int i;

    for (i = 0; i < g_Count_Joystick_infos; i++) {
        if (g_Joystick_infos[i].which == which) {
            return;
        }
    }
    if (g_Count_Joystick_infos >= (int)SDL_arraysize(g_Joystick_infos)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Gamepad limit reached; device %u ignored", which);
        return;
    }
    gamepad = SDL_OpenGamepad(which);
    if (gamepad == NULL) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot open gamepad %u: %s", which, SDL_GetError());
        return;
    }
    info = &g_Joystick_infos[g_Count_Joystick_infos];
    SDL_memset(info, 0, sizeof(*info));
    info->which = which;
    info->gamepad = gamepad;
    info->ffb_gain = 100;
    name = SDL_GetJoystickName(SDL_GetGamepadJoystick(gamepad));
    SDL_strlcpy(info->preferences.productName, name != NULL ? name : "SDL gamepad", sizeof(info->preferences.productName));
    for (i = 0; i < 32; i++) {
        bool has_button = i < SDL_GAMEPAD_BUTTON_COUNT && SDL_GamepadHasButton(gamepad, (SDL_GamepadButton)i);

        info->preferences.buttons[i] = has_button ? i : -1;
        if (has_button) {
            info->preferences.count_buttons = i + 1;
        }
    }
    info->preferences.field_0xd4 = 1;
    info->preferences.field_0xd8 = 1.f;
    info->preferences.field_0xdc = 1.f;
    info->preferences.field_0xe4 = 50;
    SDL3OpenGamepadHaptic(info);
    g_Count_Joystick_infos++;
    if (gJoysticks_enabled && gJoystick_index == -1) {
        gJoystick_index = 0;
    }
}

void C2_HOOK_FASTCALL SDL3RemoveGamepad(SDL_JoystickID which) {
    int index;

    for (index = 0; index < g_Count_Joystick_infos; index++) {
        if (g_Joystick_infos[index].which == which) {
            tJoystick_info* info = &g_Joystick_infos[index];

            if (info->haptic != NULL) {
                SDL_CloseHaptic(info->haptic);
            }
            SDL_CloseGamepad(info->gamepad);
            SDL_memmove(info, info + 1, sizeof(*info) * (g_Count_Joystick_infos - index - 1));
            g_Count_Joystick_infos--;
            SDL_memset(&g_Joystick_infos[g_Count_Joystick_infos], 0, sizeof(*info));
            if (gJoystick_index == index) {
                gJoystick_index = gJoysticks_enabled && g_Count_Joystick_infos != 0 ? 0 : -1;
            } else if (gJoystick_index > index) {
                gJoystick_index--;
            }
            if (gLast_joystick_index == index) {
                gLast_joystick_index = -1;
            } else if (gLast_joystick_index > index) {
                gLast_joystick_index--;
            }
            return;
        }
    }
}

bool C2_HOOK_FASTCALL SDL3HandleGamepadEvent(const SDL_Event* pEvent) {
    SDL_JoystickID which;
    int index;

    switch (pEvent->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        SDL3AddGamepad(pEvent->gdevice.which);
        return true;
    case SDL_EVENT_GAMEPAD_REMOVED:
        SDL3RemoveGamepad(pEvent->gdevice.which);
        return true;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        which = pEvent->gbutton.which;
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        which = pEvent->gaxis.which;
        break;
    default:
        return false;
    }
    for (index = 0; index < g_Count_Joystick_infos; index++) {
        if (g_Joystick_infos[index].which == which) {
            if (pEvent->type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
                if (pEvent->gaxis.axis < SDL_GAMEPAD_AXIS_COUNT) {
                    g_Joystick_infos[index].axis_motions[pEvent->gaxis.axis] = pEvent->gaxis.value;
                }
                if (pEvent->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || pEvent->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
                    Uint64 trigger_mask = (Uint64)1 << (pEvent->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? SDL3_TRIGGER_BUTTON_ZL : SDL3_TRIGGER_BUTTON_ZR);

                    if (pEvent->gaxis.value > SDL3_TRIGGER_THRESHOLD) {
                        g_Joystick_infos[index].buttons |= trigger_mask;
                    } else {
                        g_Joystick_infos[index].buttons &= ~trigger_mask;
                    }
                }
            } else if (pEvent->gbutton.button < SDL_GAMEPAD_BUTTON_COUNT) {
                Uint64 mask = (Uint64)1 << pEvent->gbutton.button;

                if (pEvent->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                    g_Joystick_infos[index].buttons |= mask;
                } else {
                    g_Joystick_infos[index].buttons &= ~mask;
                }
            }
            break;
        }
    }
    return true;
}

void C2_HOOK_FASTCALL Win32InitInputDevice(void) {
    PDInitJoysticks();
}

void KeyBegin(void) {
    memset(gASCII_table, 0, sizeof(gASCII_table));
    memset(gASCII_shift_table, 0, sizeof(gASCII_shift_table));

    gASCII_table[11] = '0';
    gASCII_table[12] = '1';
    gASCII_table[13] = '2';
    gASCII_table[14] = '3';
    gASCII_table[15] = '4';
    gASCII_table[16] = '5';
    gASCII_table[17] = '6';
    gASCII_table[18] = '7';
    gASCII_table[19] = '8';
    gASCII_table[20] = '9';
    gASCII_table[21] = 'a';
    gASCII_table[22] = 'b';
    gASCII_table[23] = 'c';
    gASCII_table[24] = 'd';
    gASCII_table[25] = 'e';
    gASCII_table[26] = 'f';
    gASCII_table[27] = 'g';
    gASCII_table[28] = 'h';
    gASCII_table[29] = 'i';
    gASCII_table[30] = 'j';
    gASCII_table[31] = 'k';
    gASCII_table[32] = 'l';
    gASCII_table[33] = 'm';
    gASCII_table[34] = 'n';
    gASCII_table[35] = 'o';
    gASCII_table[36] = 'p';
    gASCII_table[37] = 'q';
    gASCII_table[38] = 'r';
    gASCII_table[39] = 's';
    gASCII_table[40] = 't';
    gASCII_table[41] = 'u';
    gASCII_table[42] = 'v';
    gASCII_table[43] = 'w';
    gASCII_table[44] = 'x';
    gASCII_table[45] = 'y';
    gASCII_table[46] = 'z';
    gASCII_table[48] = '-';
    gASCII_table[49] = '=';
    gASCII_table[50] = 0x7f;
    gASCII_table[51] = '\r';
    gASCII_table[52] = '\r';
    gASCII_table[53] = '\t';
    gASCII_table[58] = '.';
    gASCII_table[59] = ',';
    gASCII_table[63] = 0x1b;
    gASCII_table[106] = ' ';

    memcpy(gASCII_shift_table, gASCII_table, sizeof(gASCII_table));

    gASCII_shift_table[21] = 'A';
    gASCII_shift_table[22] = 'B';
    gASCII_shift_table[23] = 'C';
    gASCII_shift_table[24] = 'D';
    gASCII_shift_table[25] = 'E';
    gASCII_shift_table[26] = 'F';
    gASCII_shift_table[27] = 'G';
    gASCII_shift_table[28] = 'H';
    gASCII_shift_table[29] = 'I';
#if defined(REC2_FIX_BUGS)
    gASCII_shift_table[30] = 'J';
#endif
    gASCII_shift_table[31] = 'K';
    gASCII_shift_table[32] = 'L';
    gASCII_shift_table[33] = 'M';
    gASCII_shift_table[34] = 'N';
    gASCII_shift_table[35] = 'O';
    gASCII_shift_table[36] = 'P';
    gASCII_shift_table[37] = 'Q';
    gASCII_shift_table[38] = 'R';
    gASCII_shift_table[39] = 'S';
    gASCII_shift_table[40] = 'T';
    gASCII_shift_table[41] = 'U';
    gASCII_shift_table[42] = 'V';
    gASCII_shift_table[43] = 'W';
    gASCII_shift_table[44] = 'X';
    gASCII_shift_table[45] = 'Y';
    gASCII_shift_table[46] = 'Z';

    memset(gScan_code, 0, sizeof(gScan_code));

    gScan_code[12] = 0xff;
    gScan_code[13] = 0xff;
    gScan_code[14] = 0xff;
    gScan_code[15] = 0xff;
    gScan_code[16] = SDL_SCANCODE_CAPSLOCK;
    gScan_code[17] = SDL_SCANCODE_RSHIFT;
    gScan_code[18] = SDL_SCANCODE_RALT;
    gScan_code[19] = SDL_SCANCODE_RCTRL;
    gScan_code[20] = SDL_SCANCODE_LSHIFT;
    gScan_code[21] = SDL_SCANCODE_LALT;
    gScan_code[22] = SDL_SCANCODE_LCTRL;
    gScan_code[23] = SDL_SCANCODE_0;
    gScan_code[24] = SDL_SCANCODE_1;
    gScan_code[25] = SDL_SCANCODE_2;
    gScan_code[26] = SDL_SCANCODE_3;
    gScan_code[27] = SDL_SCANCODE_4;
    gScan_code[28] = SDL_SCANCODE_5;
    gScan_code[29] = SDL_SCANCODE_6;
    gScan_code[30] = SDL_SCANCODE_7;
    gScan_code[31] = SDL_SCANCODE_8;
    gScan_code[32] = SDL_SCANCODE_9;
    gScan_code[33] = SDL_SCANCODE_A;
    gScan_code[34] = SDL_SCANCODE_B;
    gScan_code[35] = SDL_SCANCODE_C;
    gScan_code[36] = SDL_SCANCODE_D;
    gScan_code[37] = SDL_SCANCODE_E;
    gScan_code[38] = SDL_SCANCODE_F;
    gScan_code[39] = SDL_SCANCODE_G;
    gScan_code[40] = SDL_SCANCODE_H;
    gScan_code[41] = SDL_SCANCODE_I;
    gScan_code[42] = SDL_SCANCODE_J;
    gScan_code[43] = SDL_SCANCODE_K;
    gScan_code[44] = SDL_SCANCODE_L;
    gScan_code[45] = SDL_SCANCODE_M;
    gScan_code[46] = SDL_SCANCODE_N;
    gScan_code[47] = SDL_SCANCODE_O;
    gScan_code[48] = SDL_SCANCODE_P;
    gScan_code[49] = SDL_SCANCODE_Q;
    gScan_code[50] = SDL_SCANCODE_R;
    gScan_code[51] = SDL_SCANCODE_S;
    gScan_code[52] = SDL_SCANCODE_T;
    gScan_code[53] = SDL_SCANCODE_U;
    gScan_code[54] = SDL_SCANCODE_V;
    gScan_code[55] = SDL_SCANCODE_W;
    gScan_code[56] = SDL_SCANCODE_X;
    gScan_code[57] = SDL_SCANCODE_Y;
    gScan_code[58] = SDL_SCANCODE_Z;
    gScan_code[59] = SDL_SCANCODE_GRAVE;
    gScan_code[60] = SDL_SCANCODE_MINUS;
    gScan_code[61] = SDL_SCANCODE_EQUALS;
    gScan_code[62] = SDL_SCANCODE_BACKSPACE;
    gScan_code[63] = SDL_SCANCODE_RETURN;
    gScan_code[64] = SDL_SCANCODE_KP_ENTER;
    gScan_code[65] = SDL_SCANCODE_TAB;
    gScan_code[66] = SDL_SCANCODE_SLASH;
    gScan_code[67] = SDL_SCANCODE_BACKSLASH;
    gScan_code[68] = SDL_SCANCODE_SEMICOLON;
    gScan_code[69] = SDL_SCANCODE_APOSTROPHE;
    gScan_code[70] = SDL_SCANCODE_PERIOD;
    gScan_code[71] = SDL_SCANCODE_COMMA;
    gScan_code[72] = SDL_SCANCODE_LEFTBRACKET;
    gScan_code[73] = SDL_SCANCODE_RIGHTBRACKET;
    gScan_code[74] = 0;
    gScan_code[75] = SDL_SCANCODE_ESCAPE;
    gScan_code[76] = SDL_SCANCODE_INSERT;
    gScan_code[77] = SDL_SCANCODE_DELETE;
    gScan_code[78] = SDL_SCANCODE_HOME;
    gScan_code[79] = SDL_SCANCODE_END;
    gScan_code[80] = SDL_SCANCODE_PAGEUP;
    gScan_code[81] = SDL_SCANCODE_PAGEDOWN;
    gScan_code[82] = SDL_SCANCODE_LEFT;
    gScan_code[83] = SDL_SCANCODE_RIGHT;
    gScan_code[84] = SDL_SCANCODE_UP;
    gScan_code[85] = SDL_SCANCODE_DOWN;
    gScan_code[86] = SDL_SCANCODE_NUMLOCKCLEAR;
    gScan_code[87] = SDL_SCANCODE_KP_DIVIDE;
    gScan_code[88] = SDL_SCANCODE_KP_MULTIPLY;
    gScan_code[89] = SDL_SCANCODE_KP_MINUS;
    gScan_code[90] = SDL_SCANCODE_KP_PLUS;
    gScan_code[91] = SDL_SCANCODE_KP_DECIMAL;
    gScan_code[92] = 0;
    gScan_code[93] = SDL_SCANCODE_KP_0;
    gScan_code[94] = SDL_SCANCODE_KP_1;
    gScan_code[95] = SDL_SCANCODE_KP_2;
    gScan_code[96] = SDL_SCANCODE_KP_3;
    gScan_code[97] = SDL_SCANCODE_KP_4;
    gScan_code[98] = SDL_SCANCODE_KP_5;
    gScan_code[99] = SDL_SCANCODE_KP_6;
    gScan_code[100] = SDL_SCANCODE_KP_7;
    gScan_code[101] = SDL_SCANCODE_KP_8;
    gScan_code[102] = SDL_SCANCODE_KP_9;
    gScan_code[103] = SDL_SCANCODE_F1;
    gScan_code[104] = SDL_SCANCODE_F2;
    gScan_code[105] = SDL_SCANCODE_F3;
    gScan_code[106] = SDL_SCANCODE_F4;
    gScan_code[107] = SDL_SCANCODE_F5;
    gScan_code[108] = SDL_SCANCODE_F6;
    gScan_code[109] = SDL_SCANCODE_F7;
    gScan_code[110] = SDL_SCANCODE_F8;
    gScan_code[111] = SDL_SCANCODE_F9;
    gScan_code[112] = SDL_SCANCODE_F10;
    gScan_code[113] = SDL_SCANCODE_F11;
    gScan_code[114] = SDL_SCANCODE_F12;
    gScan_code[115] = SDL_SCANCODE_SYSREQ;
    gScan_code[116] = SDL_SCANCODE_SCROLLLOCK;
    gScan_code[117] = 0xff;
    gScan_code[118] = SDL_SCANCODE_SPACE;
}

void C2_HOOK_FASTCALL CloseDirectInput(void) {
    while (g_Count_Joystick_infos != 0) {
        SDL3RemoveGamepad(g_Joystick_infos[0].which);
    }
    gJoystick_index = -1;
    gLast_joystick_index = -1;
}

void C2_HOOK_FASTCALL PDSetKeyArray(int *pKeys, int pMark) {
    const bool *keyboard_state;
    int num_keys;
    int i;

    gKeys_pressed = 0;
    SDL3ServiceMessages();
    keyboard_state = SDL_GetKeyboardState(&num_keys);
    for (i = 0; i < 151; i++) {
        int scan_code;

        scan_code = gScan_code[12 + i];
        if (scan_code == 0) {
            continue;
        }
        if (scan_code == 0xff) {
            switch (i) {
            case 0:
                if (keyboard_state[gScan_code[20]] || keyboard_state[gScan_code[17]]) {
                    pKeys[0] = pMark;
                } else if (pKeys[0] == pMark) {
                    pKeys[0] = 0;
                }
                break;
            case 1:
                if (keyboard_state[gScan_code[21]] || keyboard_state[gScan_code[18]]) {
                    pKeys[1] = pMark;
                } else if (pKeys[1] == pMark) {
                    pKeys[1] = 0;
                }
                break;
            case 2:
            case 3:
                if (keyboard_state[gScan_code[22]] || keyboard_state[gScan_code[19]]) {
                    pKeys[2] = pMark;
                    pKeys[3] = pMark;
                } else if (pKeys[2] == pMark || pKeys[3] == pMark) {
                    pKeys[2] = 0;
                    pKeys[3] = 0;
                }
                break;
            }
        } else {
            if (keyboard_state[scan_code] ) {
                pKeys[i] = pMark;
                gKeys_pressed = gKeys_pressed << 8 | (i + 1);
            } else if (pKeys[i] == pMark) {
                pKeys[i] = 0;
            }
        }
    }
}

void C2_HOOK_FASTCALL PDReadJoySticks(void) {
    int i;

    SDL_UpdateGamepads();
    for (i = 0; i < g_Count_Joystick_infos; i++) {
        tJoystick_info* info = &g_Joystick_infos[i];
        int j;

        info->buttons = 0;
        for (j = 0; j < SDL_GAMEPAD_BUTTON_COUNT; j++) {
            if (SDL_GetGamepadButton(info->gamepad, (SDL_GamepadButton)j)) {
                info->buttons |= (Uint64)1 << j;
            }
        }
        for (j = 0; j < SDL_GAMEPAD_AXIS_COUNT; j++) {
            info->axis_motions[j] = SDL_GetGamepadAxis(info->gamepad, (SDL_GamepadAxis)j);
        }
        if (info->axis_motions[SDL_GAMEPAD_AXIS_LEFT_TRIGGER] > SDL3_TRIGGER_THRESHOLD) {
            info->buttons |= (Uint64)1 << SDL3_TRIGGER_BUTTON_ZL;
        }
        if (info->axis_motions[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER] > SDL3_TRIGGER_THRESHOLD) {
            info->buttons |= (Uint64)1 << SDL3_TRIGGER_BUTTON_ZR;
        }
    }
}

static int C2_HOOK_FASTCALL SDL3ReadAxis(int pIndex, SDL_GamepadAxis pAxis, float pScale) {
    tJoystick_info* info = SDL3GetGamepad(pIndex);
    int value;

    if (info == NULL || !SDL_GamepadHasAxis(info->gamepad, pAxis)) {
        return -1;
    }
    value = info->axis_motions[pAxis];
    if (pAxis != SDL_GAMEPAD_AXIS_LEFT_TRIGGER && pAxis != SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
        /* Dead zone: stick drift must not count as throttle/brake (it also blocks reversing). */
        if (value > -gJoystick_deadzone && value < gJoystick_deadzone) {
            value = 0;
        } else if (value > 0) {
            value = (int)((float)(value - gJoystick_deadzone) * 32767.f / (32767.f - gJoystick_deadzone));
        } else {
            value = (int)((float)(value + gJoystick_deadzone) * 32768.f / (32768.f - gJoystick_deadzone));
        }
    }
    value += 0x8000;
    value = (int)((float)(value - 0x7fff) * pScale + 0x7fff);
    if (value < 0) {
        value = 0;
    } else if (value > 0xffff) {
        value = 0xffff;
    }
    return value;
}

static tU32 C2_HOOK_FASTCALL SDL3ReadButton(int pIndex, int pButton) {
    tJoystick_info* info = SDL3GetGamepad(pIndex);

    return info != NULL && (info->buttons & ((Uint64)1 << pButton)) != 0;
}

int C2_HOOK_FASTCALL GetDirectInputJoy1X(void) {
    int value = SDL3ReadAxis(gJoystick_index, SDL_GAMEPAD_AXIS_LEFTX, gJoystick_x_steering);

#ifdef SDL_PLATFORM_SWITCH
    if (value >= 0) {
        /* Gentler steering: the first half of the stick travel gives only a quarter of the output. */
        float n = (float)(value - 0x7fff) / 32767.f;
        float a = n < 0.f ? -n : n;

        a = a <= 0.5f ? a * 0.5f : 0.25f + (a - 0.5f) * 1.5f;
        n = n < 0.f ? -a : a;
        {
            /* Smoothing: the steering may only move so fast, like the keyboard ramp (slower out, faster back to centre). */
            static float steer;
            static Uint64 steer_ticks;
            Uint64 now = SDL_GetTicks();
            float dt = steer_ticks == 0 ? 0.f : (float)(now - steer_ticks) / 1000.f;
            float rate = ((n < 0.f ? -n : n) < (steer < 0.f ? -steer : steer) || n * steer < 0.f) ? 6.f : 2.5f;
            float step = rate * (dt > 0.1f ? 0.1f : dt);

            steer_ticks = now;
            if (n > steer + step) {
                n = steer + step;
            } else if (n < steer - step) {
                n = steer - step;
            }
            steer = n;
        }
        value = (int)(n * 32767.f) + 0x7fff;
        if (value < 0) {
            value = 0;
        } else if (value > 0xffff) {
            value = 0xffff;
        }
    }
#endif
    return value;
}

int C2_HOOK_FASTCALL GetDirectInputJoy1Y(void) {
    if (!gINT_00595f9c) {
        return -1;
    }
    return SDL3ReadAxis(gJoystick_index, SDL_GAMEPAD_AXIS_LEFTY, gJoystick_y_throttle);
}

tU32 C2_HOOK_FASTCALL PDGetJoy1Button1(void) {
    return SDL3ReadButton(gJoystick_index, 0);
}

tU32 C2_HOOK_FASTCALL PDGetJoy1Button2(void) {
    return SDL3ReadButton(gJoystick_index, 1);
}

tU32 C2_HOOK_FASTCALL PDGetJoy1Button3(void) {
    return SDL3ReadButton(gJoystick_index, 2);
}

tU32 C2_HOOK_FASTCALL PDGetJoy1Button4(void) {
    return SDL3ReadButton(gJoystick_index, 3);
}

int C2_HOOK_FASTCALL PDGetJoy1X(void) {
    return GetDirectInputJoy1X();
}

int C2_HOOK_FASTCALL PDGetJoy1Y(void) {
    return GetDirectInputJoy1Y();
}

tU32 C2_HOOK_FASTCALL PDGetJoy2Button1(void) {
    return SDL3ReadButton(1, 0);
}

tU32 C2_HOOK_FASTCALL PDGetJoy2Button2(void) {
    return SDL3ReadButton(1, 1);
}

tU32 C2_HOOK_FASTCALL PDGetJoy2Button3(void) {
    return SDL3ReadButton(1, 2);
}

tU32 C2_HOOK_FASTCALL PDGetJoy2Button4(void) {
    return SDL3ReadButton(1, 3);
}

int C2_HOOK_FASTCALL PDGetJoy2X(void) {
    return SDL3ReadAxis(1, SDL_GAMEPAD_AXIS_LEFTX, 1.f);
}

int C2_HOOK_FASTCALL PDGetJoy2Y(void) {
    return SDL3ReadAxis(1, SDL_GAMEPAD_AXIS_LEFTY, 1.f);
}

void C2_HOOK_FASTCALL PDInitJoysticks(void) {
    SDL_JoystickID* ids;
    int count;
    int i;

    if ((SDL_WasInit(SDL_INIT_GAMEPAD) & SDL_INIT_GAMEPAD) == 0 && !SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        SDL_LogError(SDL_LOG_CATEGORY_INPUT, "Cannot initialize gamepads: %s", SDL_GetError());
        return;
    }
    if ((SDL_WasInit(SDL_INIT_HAPTIC) & SDL_INIT_HAPTIC) == 0 && !SDL_InitSubSystem(SDL_INIT_HAPTIC)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Haptic subsystem unavailable: %s", SDL_GetError());
    }
    ids = SDL_GetGamepads(&count);
    if (ids == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_INPUT, "Cannot enumerate gamepads: %s", SDL_GetError());
        return;
    }
    for (i = 0; i < count; i++) {
        SDL3AddGamepad(ids[i]);
    }
    SDL_free(ids);
    for (i = 0; i < g_Count_Joystick_infos; i++) {
        SDL3OpenGamepadHaptic(&g_Joystick_infos[i]);
    }
    PDReadJoySticks();
}

void C2_HOOK_FASTCALL PDPlayFFBEffect(const char* effectName) {
}

int C2_HOOK_FASTCALL PDIsJoystickDPadEnabled(void) {
    tButtonJoystickInfo* info = PDGetCurrentJoystickData();

    return info != NULL && info->field_0xe0 != 0;
}

tButtonJoystickInfo* C2_HOOK_FASTCALL PDGetCurrentJoystickData(void) {
    if (!PDIsJoystickAvailable(gJoystick_index)) {
        return NULL;
    }
    return &g_Joystick_infos[gJoystick_index].preferences;
}

const char* C2_HOOK_FASTCALL GetCurrentJoystickName(void) {
    if (!PDIsJoystickAvailable(gJoystick_index)) {
        return NULL;
    }
    return SDL_GetJoystickName(SDL_GetGamepadJoystick(g_Joystick_infos[gJoystick_index].gamepad));
}

int C2_HOOK_FASTCALL PDIsJoystickAvailable(int pIndex) {
    return pIndex >= 0 && pIndex < g_Count_Joystick_infos
        && SDL_GamepadConnected(g_Joystick_infos[pIndex].gamepad);
}

int C2_HOOK_FASTCALL PDEnableJoysticks(void) {
    gJoysticks_enabled = true;
    if (g_Count_Joystick_infos != 0) {
        gJoystick_index = gLast_joystick_index >= 0 && gLast_joystick_index < g_Count_Joystick_infos ? gLast_joystick_index : 0;
    }
    return g_Count_Joystick_infos;
}

int C2_HOOK_FASTCALL PDDisableJoysticks(void) {
    int i;

    gLast_joystick_index = gJoystick_index;
    gJoystick_index = -1;
    gJoysticks_enabled = false;
    for (i = 0; i < g_Count_Joystick_infos; i++) {
        if (g_Joystick_infos[i].haptic != NULL && !SDL_StopHapticEffects(g_Joystick_infos[i].haptic)) {
            SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot stop haptics: %s", SDL_GetError());
        }
    }
    return g_Count_Joystick_infos;
}

void C2_HOOK_FASTCALL PDSetJoystickFFBGain(int pGain) {
    tJoystick_info* info = SDL3GetGamepad(gJoystick_index);

    if (info == NULL) {
        return;
    }
    if (pGain < 0) {
        pGain = 0;
    } else if (pGain > 100) {
        pGain = 100;
    }
    info->ffb_gain = pGain;
    if (info->haptic == NULL || (SDL_GetHapticFeatures(info->haptic) & SDL_HAPTIC_GAIN) == 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Gamepad %s does not support global force feedback gain", info->preferences.productName);
        return;
    }
    if (!SDL_SetHapticGain(info->haptic, pGain)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT, "Cannot set force feedback gain: %s", SDL_GetError());
    }
}

// No-op on SDL3: the constant/haptics forces are driven through PDSetJoystickFFBGain.
int C2_HOOK_FASTCALL SetJoystickFFBForce(int pMagnitude) {
    return 0;
}

int C2_HOOK_FASTCALL SetJoystickFFBSteeringForce(int pMagnitude) {
    return 0;
}

tU32 C2_HOOK_FASTCALL PDGetJoystickButtonStates(void) {
    tJoystick_info* info = SDL3GetGamepad(gJoystick_index);

    return info != NULL ? (tU32)info->buttons : 0;
}

/* Set by the key-mapping screen while it waits for a key: L / R then arrive as joystick buttons and not as mouse clicks. */
int gPD_capture_buttons;

#ifdef SDL_PLATFORM_SWITCH
/* A and B are Enter in the menus only (also the menu opened from a race); in a race, the action replay and the
   key-mapping screen they stay ordinary joystick buttons. */
static int SwitchMenuConfirmButtonsActive(void) {
    return (!gProgram_state.racing || gInterface_within_race_mode) && !gAction_replay_mode && !gPD_capture_buttons;
}
#endif

void C2_HOOK_FASTCALL PDSetKeysFromJoystick(int* keys) {
    tU32 buttons = PDGetJoystickButtonStates();
    int i;

#ifdef SDL_PLATFORM_SWITCH
    /*
     * + / - are Enter / Escape and L / R are the mouse buttons (outside a race). The game treats every pressed
     * joystick key as "a key was pressed" and drops mouse mode, so these must not show up as joystick keys.
     */
    buttons &= ~(((tU32)1 << SDL_GAMEPAD_BUTTON_START) | ((tU32)1 << SDL_GAMEPAD_BUTTON_BACK));
    if (SwitchMenuConfirmButtonsActive()) {
        buttons &= ~(((tU32)1 << SDL_GAMEPAD_BUTTON_SOUTH) | ((tU32)1 << SDL_GAMEPAD_BUTTON_EAST));
    }
    /* the menu opened from a race (gInterface_within_race_mode) still has gProgram_state.racing set; in the action
       replay L / R click the replay buttons with the right-stick cursor */
    if ((!gProgram_state.racing || gInterface_within_race_mode || gAction_replay_mode) && !gPD_capture_buttons) {
        buttons &= ~(((tU32)1 << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) | ((tU32)1 << SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
    } else if (gProgram_state.racing && (buttons & ((tU32)1 << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) != 0) {
        /* in a race L + D-pad is the arrow keys (camera), not the buttons L and D-pad */
        tU32 dpad = ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_UP) | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_DOWN)
            | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_LEFT) | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_RIGHT);

        if ((buttons & dpad) != 0) {
            buttons &= ~(dpad | ((tU32)1 << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
        }
    }
#endif

    for (i = 0; i < 32; i++) {
        keys[107 + i] = (buttons & ((tU32)1 << i)) != 0;
    }
}

/* No force feedback backend yet: the DirectInput effect table stays empty. */
int gForceFeedbackAvailable;
int gCount_joystick_effects;
/* Same layout as tJoystickForceEffect in joystick.c (name at 0x68). */
typedef struct {
    tDIEFFECT di_effect;
    tU8 type_specific_params[24];
    tU8 field_0x4c[20];
    tS32 field_0x60;
    tU32 field_0x64;
    char name[128];
} tSDL3_joystick_force_effect;

tSDL3_joystick_force_effect gJoystick_effects[30];
void* gDirectInputEffects[30];
void* gDirectInputJoystickDevices[16];

void C2_HOOK_FASTCALL StartDinputEffect(int pIndex) {
    (void) pIndex;
}

void C2_HOOK_FASTCALL StopDinputEffect(int pIndex) {
    (void) pIndex;
}

void C2_HOOK_FASTCALL UnloadDInputFFBEffectAtIndex(int index) {
    (void) index;
}

int C2_HOOK_FASTCALL SetJoystickFFBCollisionForce(int pMagnitude, int pDirection) {
    (void) pMagnitude;
    (void) pDirection;
    return 0;
}

int C2_HOOK_FASTCALL PDFindJoystickEffect(const char* effectName) {
    int i;

    for (i = 0; i < gCount_joystick_effects; i++) {
        if (strcmp(gJoystick_effects[i].name, effectName) == 0) {
            return i;
        }
    }
    return -1;
}

int* C2_HOOK_FASTCALL GetJoystickEffect(int index) {

    if (index < 0 || index > gCount_joystick_effects) {
        return NULL;
    }
    return (int*)&gJoystick_effects[index];
}

void C2_HOOK_FASTCALL FUN_00459a70(void) {
}

#ifdef SDL_PLATFORM_SWITCH
/*
 * The game's menus are driven by mouse and keyboard; a Switch has neither. Translate the controller
 * (Nintendo layout: A is the right face button, B the bottom one):
 *   right stick         mouse cursor (640x480 game coordinates)
 *   L / R               left / right mouse button
 *   D-pad               arrow keys (in a race: L + D-pad; the D-pad alone is a bindable button)
 *   + / -               Enter / Escape (A and B are also Enter, in the menus only; the rest stay free for the game's controls)
 * The left stick and the triggers are left alone: they steer and drive through the game's joystick support.
 */
typedef struct {
    SDL_GamepadButton button;
    SDL_Scancode scancode;
} tSwitch_key_map;

static const tSwitch_key_map kSwitch_key_map[] = {
    { SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_SCANCODE_UP },
    { SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_SCANCODE_DOWN },
    { SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_SCANCODE_LEFT },
    { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_SCANCODE_RIGHT },
    { SDL_GAMEPAD_BUTTON_START, SDL_SCANCODE_RETURN }, /* Switch + */
    { SDL_GAMEPAD_BUTTON_BACK, SDL_SCANCODE_ESCAPE },  /* Switch - */
};

#define SWITCH_DOUBLE_CLICK_MS 400

extern float gPD_mouse_position_x;
extern float gPD_mouse_position_y;
extern bool gMouseLButtonDown;
extern bool gMouseRButtonDown;
extern float gCursorPos_LastClick_x;
extern float gCursorPos_LastClick_y;
extern bool gCursorPos_LastClick_Valid;

static bool gSwitch_key_held[SDL_SCANCODE_COUNT];
static Uint64 gSwitch_last_ticks;
static bool gSwitch_touch_prev;
static Uint64 gSwitch_touch_hold_until;
static Uint64 gSwitch_last_click_ms;
static bool gSwitch_left_prev;
static bool gSwitch_right_prev;

static void SwitchSetKey(SDL_Scancode pScancode, bool pDown) {
    int count = 0;
    bool* state = (bool*)SDL_GetKeyboardState(&count);

    if (state == NULL || (int)pScancode >= count) {
        return;
    }
    /* Assert the state on every call, not only on changes: SDL's own event handling can clear the array behind our
       back, which turned a held button into a single press. */
    gSwitch_key_held[pScancode] = pDown;
    state[pScancode] = pDown;
}

extern char* gKey_names[153];

/* Joycon names for the "JOY 1 Bn" entries (key 107 + n, name index key + 2). */
static const char* const kSwitch_button_names[32] = {
    "Joycon B", "Joycon A", "Joycon Y", "Joycon X", "Joycon -", "Joycon Home", "Joycon +", "Joycon L Stick",
    "Joycon R Stick", "Joycon L", "Joycon R", "Joycon Up", "Joycon Down", "Joycon Left", "Joycon Right", "Joycon Misc",
    "Joycon Paddle 1", "Joycon Paddle 2", "Joycon Paddle 3", "Joycon Paddle 4", "Joycon Touchpad", "Joycon Misc 2",
    "Joycon Misc 3", "Joycon Misc 4", "Joycon Misc 5", "Joycon Misc 6", "Joycon 26", "Joycon 27", "Joycon 28", "Joycon 29",
    "Joycon ZL", "Joycon ZR",
};


#endif /* SDL_PLATFORM_SWITCH */

/*
 * Controller chords: a key-map value of 256 + (R ? 128 : 0) + n means "L (or R) and button n at the same time"
 * (n is the SDL gamepad button, the same numbering as joystick key 107 + n; the D-pad is allowed here).
 */
int C2_HOOK_FASTCALL PDGamepadComboDown(int pValue) {
    tU32 buttons = PDGetJoystickButtonStates();
    int mod = (pValue & 128) ? SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER : SDL_GAMEPAD_BUTTON_LEFT_SHOULDER;
    int base = pValue & 31;

    return ((buttons >> mod) & 1) != 0 && ((buttons >> base) & 1) != 0;
}

/* While the controls screen waits for a key: returns a joystick key (107 + n) or chord value, -1 for nothing (yet). */
int C2_HOOK_FASTCALL PDCaptureChord(void) {
    static int pending_mod = -1;
    tU32 b = PDGetJoystickButtonStates();
    const tU32 mods = ((tU32)1 << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) | ((tU32)1 << SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    const tU32 dpad = ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_UP) | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_DOWN)
        | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_LEFT) | ((tU32)1 << SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    const tU32 reserved = ((tU32)1 << SDL_GAMEPAD_BUTTON_START) | ((tU32)1 << SDL_GAMEPAD_BUTTON_BACK);
    tU32 others = b & ~mods & ~reserved;
    int i;

    if ((b & mods) != 0) {
        int mod = (b & ((tU32)1 << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) != 0 ? SDL_GAMEPAD_BUTTON_LEFT_SHOULDER : SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;

        if (mod == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) {
            others |= b & ((tU32)1 << SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        }
        for (i = 0; i < 32; i++) {
            if ((others >> i) & 1) {
                pending_mod = -1;
                return 256 + (mod == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ? 128 : 0) + i;
            }
        }
        pending_mod = mod;
        return -1;
    }
    if (pending_mod >= 0) {
        /* L or R was pressed and released alone: bind that button itself. */
        i = pending_mod;
        pending_mod = -1;
        return 107 + i;
    }
    others &= ~dpad;
    for (i = 0; i < 32; i++) {
        if ((others >> i) & 1) {
            return 107 + i;
        }
    }
    return -1;
}

const char* C2_HOOK_FASTCALL PDComboKeyName(int pValue) {
    static char names[4][48];
    static int next;
    char* out = names[next++ & 3];
    const char* base = "?";

#ifdef SDL_PLATFORM_SWITCH
    base = kSwitch_button_names[pValue & 31];
    if (SDL_strncmp(base, "Joycon ", 7) == 0) {
        base += 7;
    }
#endif
    SDL_snprintf(out, 48, "%s+%s", (pValue & 128) ? "R" : "L", base);
    return out;
}

#ifdef SDL_PLATFORM_SWITCH
void SDL3SwitchRenameKeyNames(void) {
    int i;
    int base = -1;

    if (gKey_names[0] == NULL) {
        return;
    }
    /* First "joy..." entry (any case, leading junk skipped) is joystick 1 button 1. */
    for (i = 0; i < 153 && base < 0; i++) {
        const char* n = gKey_names[i];

        while (n != NULL && *n != '\0' && !SDL_isalnum((unsigned char)*n)) {
            n++;
        }
        if (n != NULL && SDL_strncasecmp(n, "joy", 3) == 0) {
            base = i;
        }
    }
    if (base < 0 || base + 32 > 153 || SDL_strncmp(gKey_names[base], "Joycon", 6) == 0) {
        return;
    }
    for (i = 0; i < 32; i++) {
        char* name = BrMemAllocate((br_size_t)SDL_strlen(kSwitch_button_names[i]) + 1, kMem_misc);

        BrMemFree(gKey_names[base + i]);
        SDL_strlcpy(name, kSwitch_button_names[i], SDL_strlen(kSwitch_button_names[i]) + 1);
        gKey_names[base + i] = name;
    }
}

extern int gKey_mapping[77];

/* In a race, a D-pad direction that is bound as the second half of an L / R chord, while that L / R is held, must not
   also move the camera through the arrow key. */
static bool SwitchDpadIsChordBase(SDL_Gamepad* pPad, SDL_GamepadButton pButton) {
    int mod;
    int i;

    if (!gProgram_state.racing || gInterface_within_race_mode || pButton < SDL_GAMEPAD_BUTTON_DPAD_UP || pButton > SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
        return false;
    }
    for (mod = 0; mod < 2; mod++) {
        SDL_GamepadButton mod_button = mod == 0 ? SDL_GAMEPAD_BUTTON_LEFT_SHOULDER : SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;

        if (!SDL_GetGamepadButton(pPad, mod_button)) {
            continue;
        }
        for (i = 28; i <= 76; i++) {
            if (gKey_mapping[i] == 256 + (mod == 1 ? 128 : 0) + (int)pButton) {
                return true;
            }
        }
    }
    return false;
}

void SDL3SwitchControllerAsKeyboardMouse(void) {
    int i;
    int k;
    bool want_key[SDL_SCANCODE_COUNT];
    bool left = false;
    bool right = false;
    float dx = 0.f;
    float dy = 0.f;
    Uint64 now;
    float dt;

    SDL3SwitchRenameKeyNames();
    SDL_memset(want_key, 0, sizeof(want_key));
    for (i = 0; i < g_Count_Joystick_infos; i++) {
        SDL_Gamepad* pad = g_Joystick_infos[i].gamepad;
        float rx;
        float ry;

        if (pad == NULL) {
            continue;
        }
        for (k = 0; k < (int)SDL_arraysize(kSwitch_key_map); k++) {
            if (SDL_GetGamepadButton(pad, kSwitch_key_map[k].button)) {
                /* In a race the D-pad alone is a plain button; the arrow keys (camera) are L + D-pad, unless that
                   L / R + D-pad chord is bound to an action. */
                if (kSwitch_key_map[k].button >= SDL_GAMEPAD_BUTTON_DPAD_UP && kSwitch_key_map[k].button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT
                        && gProgram_state.racing && !gInterface_within_race_mode
                        && (!SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
                            || SwitchDpadIsChordBase(pad, kSwitch_key_map[k].button))) {
                    continue;
                }
                want_key[kSwitch_key_map[k].scancode] = true;
            }
        }
        if (SwitchMenuConfirmButtonsActive()
                && (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH) || SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))) {
            want_key[SDL_SCANCODE_RETURN] = true;
        }
        rx = (float)SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX) / 32768.f;
        ry = (float)SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY) / 32768.f;
        if (rx > -0.2f && rx < 0.2f) {
            rx = 0.f;
        }
        if (ry > -0.2f && ry < 0.2f) {
            ry = 0.f;
        }
        dx += rx * (rx < 0.f ? -rx : rx);
        dy += ry * (ry < 0.f ? -ry : ry);
        left |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        right |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    }

    if (gPD_capture_buttons) {
        left = false;
        right = false;
    }
    now = SDL_GetTicks();
    dt = gSwitch_last_ticks == 0 ? 0.f : (float)(now - gSwitch_last_ticks) / 1000.f;
    gSwitch_last_ticks = now;
    if (dt > 0.1f) {
        dt = 0.1f;
    }
    if (dx != 0.f || dy != 0.f) {
        gPD_mouse_position_x += dx * 500.f * dt;
        gPD_mouse_position_y += dy * 500.f * dt;
        if (gPD_mouse_position_x < 0.f) {
            gPD_mouse_position_x = 0.f;
        } else if (gPD_mouse_position_x > 639.f) {
            gPD_mouse_position_x = 639.f;
        }
        if (gPD_mouse_position_y < 0.f) {
            gPD_mouse_position_y = 0.f;
        } else if (gPD_mouse_position_y > 479.f) {
            gPD_mouse_position_y = 479.f;
        }
    }
    {
        /*
         * Touch screen: the first finger is the mouse (the frame is stretched over the whole 1280x720 screen).
         * Read through libnx directly: SDL's Switch touch driver reports every finger as released again on its next
         * poll. A tap is held down for at least 80 ms so that it is not lost between two game frames. Not in a race.
         */
        HidTouchScreenState touch;
        bool touching = false;

        if (!(gProgram_state.racing && !gInterface_within_race_mode) && hidGetTouchScreenStates(&touch, 1) && touch.count > 0) {
            gPD_mouse_position_x = (float)touch.touches[0].x * (640.f / 1280.f);
            gPD_mouse_position_y = (float)touch.touches[0].y * (480.f / 720.f);
            if (gPD_mouse_position_x > 639.f) {
                gPD_mouse_position_x = 639.f;
            }
            if (gPD_mouse_position_y > 479.f) {
                gPD_mouse_position_y = 479.f;
            }
            touching = true;
            if (!gSwitch_touch_prev) {
                gSwitch_touch_hold_until = now + 80;
            }
        }
        gSwitch_touch_prev = touching;
        if (touching || now < gSwitch_touch_hold_until) {
            left = true;
        }
    }
    /* Set the game's mouse state directly; no SDL mouse events are involved. */
    if (left != gSwitch_left_prev) {
        if (left) {
            if (now - gSwitch_last_click_ms < SWITCH_DOUBLE_CLICK_MS) {
                gCursorPos_LastClick_x = gPD_mouse_position_x;
                gCursorPos_LastClick_y = gPD_mouse_position_y;
                gCursorPos_LastClick_Valid = true;
            }
            gSwitch_last_click_ms = now;
        }
        gMouseLButtonDown = left;
        gSwitch_left_prev = left;
    }
    if (right != gSwitch_right_prev) {
        gMouseRButtonDown = right;
        gSwitch_right_prev = right;
    }
    for (k = 0; k < SDL_SCANCODE_COUNT; k++) {
        if (want_key[k] || gSwitch_key_held[k]) {
            SwitchSetKey((SDL_Scancode)k, want_key[k]);
        }
    }
}
#endif
