#include "23-piping.h"

#include "00-car.h"
#include "16-graphics1.h"
#include "51-smash.h"
#include "69-sound.h"
#include "globvars.h"
#include "platform.h"

#include <stddef.h>
#include <stdarg.h>
#include <stdlib.h>
#include "13-crush1.h"
#include "41-utility.h"
#include "30-opponent.h"
#include "22-replay.h"
#include "27-powerup.h"
#include "c2_string.h"
#include "09-funks.h"
#include "39-oil.h"
#include "18-graphics2.h"
#include "20-skidmark.h"
#include "32-spark.h"
#include "61-pedestrn.h"
#include "42-input.h"
#include "46-win95sys.h"
#include "49-physics.h"
#include "52-errors.h"
#include "57-drone.h"
#include "60-phil.h"
#include "64-movie.h"
#include "globvrpb.h"

#define SIZE_OFFSET_PIPING(T, M) ((int)sizeof(((T*)NULL)->M)), ((int)offsetof(T, M))
#define CRUSH_SPACE_SIZE 0x4000

// GLOBAL: CARMA2_HW 0x006768c0
// GLOBAL: CARMA2_SW 0x00671030
int gPlay_direction;

// GLOBAL: CARMA2_HW 0x00676900
float gReplay_rate;

// GLOBAL: CARMA2_HW 0x006768e8
const tReplay_callback* gPipe_callbacks;

// GLOBAL: CARMA2_HW 0x006768b8
// GLOBAL: CARMA2_SW 0x00671028
tU8* gPipe_play_ptr;

// GLOBAL: CARMA2_HW 0x00676908
tU8* gPipe_buffer_start = NULL;

// GLOBAL: CARMA2_HW 0x006768e4
int gReentrancy_count = 0;

// GLOBAL: CARMA2_HW 0x006768bc
tU8* gPipe_record_ptr = NULL;

// GLOBAL: CARMA2_HW 0x006768c4
tU8* gPipe_buffer_working_end = NULL;

// GLOBAL: CARMA2_HW 0x006768f0
tU8* gPipe_buffer_phys_end = NULL;

// GLOBAL: CARMA2_HW 0x006768ac
tU8* gPipe_buffer_oldest = NULL;

// GLOBAL: CARMA2_HW 0x006768fc
int gReplay_pause_state = 0;

// GLOBAL: CARMA2_HW 0x0067690c
int gPipe_undo_enabled = 0;

// GLOBAL: CARMA2_HW 0x0069410c
volatile undefined4 gUNK_0069410c;

// GLOBAL: CARMA2_HW 0x00676904
tU32 gPipe_sound_start_time = 0;

// GLOBAL: CARMA2_HW 0x006768a8
tU32 gPipe_sound_time_window = 0;

// GLOBAL: CARMA2_HW 0x00694108
tU32 gYoungest_time;

// GLOBAL: CARMA2_HW 0x006768c8
tU8* gPipe_buffer_end_marker = NULL;

// GLOBAL: CARMA2_HW 0x006768cc
int gUNK_006768cc = 0;

// GLOBAL: CARMA2_HW 0x006768d0
tPipe_chunk_type gReentrancy_array[5] = { 0, 0, 0, 0, 0 };

// GLOBAL: CARMA2_HW 0x00694104
undefined4* gCrush_space;


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402300
int C2_HOOK_FASTCALL ARReplayForwards(void) {

    if (gPipe_play_ptr == gPipe_record_ptr) {
        return 0;
    }
    if (gPipe_play_ptr == gPipe_buffer_oldest) {
        return 1;
    }
    if (gReplay_rate != 0.f) {
        if (gReplay_rate > 0.f) {
            return 1;
        } else {
            return 0;
        }
    } else {
        return gPlay_direction > 0;
    }
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00402360
int C2_HOOK_FASTCALL ARReplayIsReallyPaused(void) {
    return gReplay_rate == 0.f;
}

// FUNCTION: CARMA2_HW 0x00402380
int C2_HOOK_FASTCALL ARReplayPauseState(void) {
    return gReplay_pause_state;
}


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402390
float C2_HOOK_FASTCALL ARGetReplayRate(void) {
    return gReplay_rate;
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004023a0
void C2_HOOK_FASTCALL ARSetReplayRate(float pRate) {
    gReplay_rate = pRate;
}

// FUNCTION: CARMA2_HW 0x004023b0
// FUNCTION: CARMA2_SW 0x004023b0
int C2_HOOK_FASTCALL ARGetReplayDirection(void) {
    return gPlay_direction;
}
// FUNCTION: CARMA2_HW 0x004023c0
// FUNCTION: CARMA2_SW 0x004023c0
void C2_HOOK_FASTCALL ARSetReplayDirection(float pDirection) {
    gPlay_direction = (int)pDirection;
}



// FUNCTION: CARMA2_HW 0x004023e0
void C2_HOOK_FASTCALL ARResetPiping(void) {

    gPipe_record_ptr = gPipe_buffer_start;
    gPipe_buffer_working_end = gPipe_buffer_phys_end;
    gPipe_buffer_oldest = NULL;
    gReentrancy_count = 0;
}

// GLOBAL: CARMA2_HW 0x006768b4
tU8* gLocal_buffer = NULL;

// GLOBAL: CARMA2_HW 0x006768ec
tU32 gPipe_buffer_size = 0;

// GLOBAL: CARMA2_HW 0x006768f4
tU32 gLocal_buffer_size = 0;

// GLOBAL: CARMA2_HW 0x006768a0
tU8* gMr_chunky = NULL;

// GLOBAL: CARMA2_HW 0x00676910
int gPipe_count_callbacks = 0;


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402410
void C2_HOOK_FASTCALL ARInitialise(int pEnable, int pCount_callbacks, const tReplay_callback* pCallbacks) {

    if (!pEnable) {
        gPipe_buffer_start = NULL;
        gLocal_buffer = NULL;
    } else {
        gPipe_callbacks = pCallbacks;
        gPipe_count_callbacks = pCount_callbacks;
        PDAllocateActionReplayBuffer(&gPipe_buffer_start, &gPipe_buffer_size);
        gPipe_buffer_phys_end = gPipe_buffer_start + gPipe_buffer_size;
        gLocal_buffer = BrMemAllocate(15000, kMem_pipe_model_geometry);
    }
    ARResetPiping();
}


// FUNCTION: CARMA2_HW 0x004024a0
void C2_HOOK_FASTCALL ARDispose(void) {

    if (gPipe_buffer_start != NULL) {
        PDDisposeActionReplayBuffer(gPipe_buffer_start);
    }
    gPipe_buffer_start = NULL;
    if (gLocal_buffer != NULL) {
        BrMemFree(gLocal_buffer);
        gLocal_buffer = NULL;
    }
}

// LengthOfSession


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004024e0
void C2_HOOK_FASTCALL ARAdvanceChunkPtr(tPipe_chunk** pChunk_ptr, tPipe_chunk_type pType) {
    tU8* cur;
    tU8* next;
    tU32 size;

    cur = (tU8*)*pChunk_ptr;
    if (gPipe_undo_enabled != 0) {
        return;
    }
    size = 4;
    if (gPipe_callbacks[pType].calc_length != NULL) {
        size += gPipe_callbacks[pType].calc_length((tPipe_chunk*)cur) + gPipe_callbacks[pType].length;
    } else {
        size += gPipe_callbacks[pType].length;
    }
    *pChunk_ptr = (tPipe_chunk*)((tU8*)*pChunk_ptr + size);
    next = (tU8*)*pChunk_ptr;
    if (gPipe_buffer_end_marker == next || (intptr_t)next > (intptr_t)gPipe_buffer_end_marker) {
        *pChunk_ptr = (tPipe_chunk*)cur;
    }
}

// PipingFrameReset

// ARPipeSearchForwards

// FUNCTION: CARMA2_HW 0x00402540
int C2_HOOK_FASTCALL PipeSearchForwards(void) {

    if (gPipe_play_ptr == gPipe_record_ptr) {
        return 0;
    }
    if (gPipe_play_ptr == gPipe_buffer_oldest) {
        return 1;
    }
    if (gReplay_rate != 0.f) {
        if (gReplay_rate > 0.f) {
            return 1;
        } else {
            return 0;
        }
    } else {
        return gPlay_direction > 0;
    }
}

// FUNCTION: CARMA2_HW 0x004025a0
int C2_HOOK_FASTCALL ARIsActionReplayAvailable(void) {

    return gPipe_buffer_start != NULL;
}
// FUNCTION: CARMA2_HW 0x004025b0
int C2_HOOK_FASTCALL ARSomeReplayLeft(void) {
    return (gPlay_direction > 0 && gPipe_play_ptr != gPipe_record_ptr)
        || (gPlay_direction < 0 && gPipe_play_ptr != gPipe_buffer_oldest);
}


// LengthOfSession

// ARAdvanceChunkPtr

// PipingFrameReset

// ARPipeSearchForwards

// ARIsActionReplayAvailable

// ARSomeReplayLeft

// DisablePipedSounds

// EnablePipedSounds

// StartPipingSession2 has no standalone address in CARMA2_HW: the original inlines it into
// ARStartPipingSession (0x004025e0) and into EndPipingSession2 (0x00402660, pMunge=0 path).
static void StartPipingSession2(tPipe_chunk_type pType, int pMunge_reentrancy) {

    if (gPipe_buffer_start == NULL || gAction_replay_mode || !gProgram_state.racing) {
        return;
    }
    /* Header of gLocal_buffer is { int chunk_type, int chunk_data_size } */
    if (pMunge_reentrancy) {
        if (gReentrancy_count != 0) {
            gReentrancy_array[gReentrancy_count - 1] = ((int*)gLocal_buffer)[0];
            EndPipingSession2(0);
        }
        gReentrancy_count += 1;
    }
    ((int*)gLocal_buffer)[0] = pType;
    ((int*)gLocal_buffer)[1] = 0;
    gLocal_buffer_size = 2 * sizeof(int);
    gMr_chunky = gLocal_buffer + 2 * sizeof(int);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004025e0
void C2_HOOK_FASTCALL ARStartPipingSession(tPipe_chunk_type pType) {

    StartPipingSession2(pType, 1);
}




// FUNCTION: CARMA2_HW 0x00402660
// FUNCTION: CARMA2_SW 0x00402660
void C2_HOOK_FASTCALL EndPipingSession2(int pMunge_reentrancy) {
    tU32 i;
    tU32 total;
    tU32 size;
    tU32 length;
    tU32* session;
    void* the_chunk;

    if (gPipe_buffer_start == NULL || gAction_replay_mode || !gProgram_state.racing) {
        return;
    }
    *(tU16*)(gLocal_buffer + gLocal_buffer_size) = (tU16)gLocal_buffer_size;
    gLocal_buffer_size += 2;
    if (((tU32*)gLocal_buffer)[1] != 0 && gLocal_buffer_size <= 15000) {
        if ((uintptr_t)gPipe_record_ptr + gLocal_buffer_size > (uintptr_t)gPipe_buffer_phys_end) {
            gPipe_buffer_working_end = gPipe_record_ptr;
            gPipe_buffer_oldest = gPipe_buffer_start;
            gPipe_record_ptr = gPipe_buffer_start;
        }
        while ((uintptr_t)gPipe_record_ptr <= (uintptr_t)gPipe_buffer_oldest
            && (uintptr_t)gPipe_record_ptr + gLocal_buffer_size > (uintptr_t)gPipe_buffer_oldest) {
            session = (tU32*)gPipe_buffer_oldest;
            total = 0;
            for (i = 0; i < session[1]; i++) {
                the_chunk = (tU8*)(session + 2) + total;
                if (gPipe_callbacks[session[0]].calc_length != NULL) {
                    length = gPipe_callbacks[session[0]].calc_length(the_chunk);
                    size = length + gPipe_callbacks[session[0]].length + 4;
                } else {
                    size = gPipe_callbacks[session[0]].length + 4;
                }
                total += size;
            }
            total += 10;
            if ((total & 1) != 0) {
                FatalError(0x62);
            }
            gPipe_buffer_oldest += total;
            if ((uintptr_t)gPipe_buffer_working_end <= (uintptr_t)gPipe_buffer_oldest) {
                gPipe_buffer_working_end = gPipe_buffer_phys_end;
                gPipe_buffer_oldest = gPipe_buffer_start;
            }
        }
        if (gPipe_buffer_oldest == NULL) {
            gPipe_buffer_oldest = gPipe_record_ptr;
        }
        memcpy(gPipe_record_ptr, gLocal_buffer, gLocal_buffer_size);
        gPipe_record_ptr += gLocal_buffer_size;
        if ((uintptr_t)gPipe_buffer_working_end < (uintptr_t)gPipe_record_ptr) {
            gPipe_buffer_working_end = gPipe_record_ptr;
        }
    }
    if (pMunge_reentrancy && gReentrancy_count != 0) {
        gReentrancy_count--;
        if (gReentrancy_count != 0) {
            StartPipingSession2(gReentrancy_array[gReentrancy_count - 1], 0);
        }
    }
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00402890
// FUNCTION: CARMA2_SW 0x00402890
void C2_HOOK_FASTCALL AREndPipingSession(void) {

    EndPipingSession2(1);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004028a0
void C2_HOOK_FASTCALL ARAddDataToSession(int pType, uintptr_t pOwner, void* pData, int pSize) {
    tU32 new_size;

    if (gPipe_buffer_start == NULL || gAction_replay_mode || !gProgram_state.racing) {
        return;
    }
    new_size = gLocal_buffer_size + pSize + 4;
    if (new_size >= 15000) {
        return;
    }
    ((int*)gLocal_buffer)[1] += 1;
    *((tU32*)gMr_chunky) = PipeHandle(pOwner);
    gMr_chunky += 4;
    if (pSize != 0) {
        memcpy(gMr_chunky, pData, pSize);
    }
    gMr_chunky += pSize;
    gLocal_buffer_size = new_size;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00402930
#if defined(__LP64__) || defined(_WIN64)
/* Handle table for pipe pointers (64-bit hosts). Pipe records have a fixed 32-bit slot per pointer (the record sizes are
 * part of the pipe format), so a pointer is stored as a handle: values below 2^31 are stored unchanged, larger ones (every
 * 64-bit pointer in practice) get a permanent entry in a table and the record keeps the tagged index. The same pointer always
 * gets the same handle (hash lookup), so records that are replayed long after they were written still resolve. The table only
 * grows by the number of distinct pointers ever piped; running out is a fatal error, not silent corruption. */
#define PIPE_HANDLE_TAG 0x80000000u
#define PIPE_HANDLE_MAX_ENTRIES 0x7ffffff0u
static uintptr_t* gPipe_handle_values;
static tU32 gPipe_handle_count;
static tU32 gPipe_handle_capacity;
static tU32* gPipe_handle_hash; /* open addressing, entry = index + 1, 0 = empty */
static tU32 gPipe_handle_hash_size;

static tU32 PipeHandleHash(uintptr_t pValue) {

    pValue ^= pValue >> 17;
    pValue *= (uintptr_t)0x9e3779b97f4a7c15ull;
    return (tU32)(pValue >> 32);
}

static void PipeHandleRehash(tU32 pNew_size) {
    tU32* hash;
    tU32 i;

    hash = calloc(pNew_size, sizeof(tU32));
    if (hash == NULL) {
        rec2_error("Out of memory for the pipe handle table", "PipeHandle", __FILE__, __LINE__);
    }
    for (i = 0; i < gPipe_handle_count; i++) {
        tU32 slot = PipeHandleHash(gPipe_handle_values[i]) & (pNew_size - 1);

        while (hash[slot] != 0) {
            slot = (slot + 1) & (pNew_size - 1);
        }
        hash[slot] = i + 1;
    }
    free(gPipe_handle_hash);
    gPipe_handle_hash = hash;
    gPipe_handle_hash_size = pNew_size;
}

/* A 64-bit value that is really a pipe handle in its low half with something else in its high half (a 4-byte slot
   read as 8 bytes somewhere): must never be stored or followed. */
static int PipeValueIsComposite(uintptr_t pValue) {
    return (pValue >> 32) != 0 && ((tU32)pValue & PIPE_HANDLE_TAG) != 0 && ((tU32)pValue & ~PIPE_HANDLE_TAG) < gPipe_handle_count + 64;
}

tU32 PipeHandle(uintptr_t pValue) {
    tU32 slot;
    static int composite_reports;

    if (composite_reports < 20 && PipeValueIsComposite(pValue)) {
        composite_reports++;
        fprintf(stderr, "PIPE: composite value 0x%llx given to PipeHandle (caller offset from PipeHandle: %lld)\n",
            (unsigned long long)pValue, (long long)((intptr_t)__builtin_return_address(0) - (intptr_t)&PipeHandle));
    }

    if (pValue < PIPE_HANDLE_TAG) {
        return (tU32)pValue;
    }
    if (gPipe_handle_hash == NULL) {
        PipeHandleRehash(1u << 12);
    }
    slot = PipeHandleHash(pValue) & (gPipe_handle_hash_size - 1);
    while (gPipe_handle_hash[slot] != 0) {
        if (gPipe_handle_values[gPipe_handle_hash[slot] - 1] == pValue) {
            return PIPE_HANDLE_TAG | (gPipe_handle_hash[slot] - 1);
        }
        slot = (slot + 1) & (gPipe_handle_hash_size - 1);
    }
    if (gPipe_handle_count >= PIPE_HANDLE_MAX_ENTRIES) {
        rec2_error("Pipe handle table full", "PipeHandle", __FILE__, __LINE__);
    }
    if (gPipe_handle_count == gPipe_handle_capacity) {
        gPipe_handle_capacity = gPipe_handle_capacity != 0 ? gPipe_handle_capacity * 2 : 1024;
        gPipe_handle_values = realloc(gPipe_handle_values, gPipe_handle_capacity * sizeof(uintptr_t));
        if (gPipe_handle_values == NULL) {
            rec2_error("Out of memory for the pipe handle table", "PipeHandle", __FILE__, __LINE__);
        }
    }
    gPipe_handle_values[gPipe_handle_count] = pValue;
    gPipe_handle_count += 1;
    if (gPipe_handle_count * 2 > gPipe_handle_hash_size) {
        PipeHandleRehash(gPipe_handle_hash_size * 2);
    } else {
        gPipe_handle_hash[slot] = gPipe_handle_count;
    }
    return PIPE_HANDLE_TAG | (gPipe_handle_count - 1);
}

uintptr_t PipeHandleValue(tU32 pHandle) {
    if ((pHandle & PIPE_HANDLE_TAG) != 0) {
        if ((pHandle & ~PIPE_HANDLE_TAG) >= gPipe_handle_count) {
            rec2_error("Invalid pipe handle", "PipeHandleValue", __FILE__, __LINE__);
        }
        return gPipe_handle_values[pHandle & ~PIPE_HANDLE_TAG];
    }
    return pHandle;
}

#define PIPE_OWNER_STORE(BUF, OWNER) (*(tU32*)(BUF) = PipeHandle(OWNER))
#else
#define PIPE_OWNER_STORE(BUF, OWNER) (*(uintptr_t*)(BUF) = (OWNER))
#endif

void C2_HOOK_CDECL ARAddVariedDataToSession(int pType, uintptr_t pOwner, int pCount, ...) {
    tU8 buffer[5000];
    va_list args;
    int i;
    int size;
    int offset;
    int length;
    int data_size;
    tU32 new_size;
    uintptr_t value;

    if (gPipe_buffer_start != NULL && !gAction_replay_mode && gProgram_state.racing) {
        va_start(args, pCount);
        for (i = 0; i < pCount; i++) {
            size = va_arg(args, int);
            offset = va_arg(args, int);
            if (size < 0) {
#ifdef REC2_MATCHING
                *(float*)(buffer + offset) = va_arg(args, float);
#else
                *(float*)(buffer + offset) = (float)va_arg(args, double);
#endif
            } else {
                value = va_arg(args, uintptr_t);
                switch (size) {
                case 1:
                    buffer[4 + offset] = (tU8)value;
                    break;
                case 2:
                    *(tU16*)(buffer + 4 + offset) = (tU16)value;
                    break;
                case 4:
                    /* the value comes through '...': ints may carry garbage in the upper half (aarch64), so only the low 32 bits
                       count; pointers are converted by the callers (PipeHandle) */
                    *(tU32*)(buffer + 4 + offset) = (tU32)value;
                    break;
                default:
                    if (value != 0) {
                        memcpy(buffer + 4 + offset, (void*)value, size);
                    }
                    break;
                }
            }
        }
        va_end(args);
        PIPE_OWNER_STORE(buffer, pOwner);
        if (gPipe_callbacks[pType].calc_length != NULL) {
            length = gPipe_callbacks[pType].calc_length((tPipe_chunk*)buffer) + gPipe_callbacks[pType].length + 4;
        } else {
            length = gPipe_callbacks[pType].length + 4;
        }
        data_size = length - 4;
        if (gPipe_buffer_start != NULL && !gAction_replay_mode && gProgram_state.racing) {
            new_size = gLocal_buffer_size + data_size + 4;
            if (new_size < 15000) {
                ((int*)gLocal_buffer)[1] += 1;
                *((tU32*)gMr_chunky) = PipeHandle(pOwner);
                gMr_chunky += 4;
                if (data_size != 0) {
                    memcpy(gMr_chunky, buffer + 4, data_size);
                }
                gMr_chunky += data_size;
                gLocal_buffer_size = new_size;
            }
        }
    }
}


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402ab0
void C2_HOOK_FASTCALL ARDoSingleSession(int pType, uintptr_t pOwner, void* pData, tU32 pSize) {
    tU32 new_size;

    if (gPipe_buffer_start == NULL || gAction_replay_mode || !gProgram_state.racing) {
        return;
    }
    /* ARStartPipingSession (StartPipingSession2) inlined */
    if (gReentrancy_count != 0) {
        gReentrancy_array[gReentrancy_count - 1] = ((int*)gLocal_buffer)[0];
        EndPipingSession2(0);
    }
    gReentrancy_count += 1;
    ((int*)gLocal_buffer)[0] = pType;
    ((int*)gLocal_buffer)[1] = 0;
    gLocal_buffer_size = 2 * sizeof(int);
    gMr_chunky = gLocal_buffer + 2 * sizeof(int);
    /* ARAddDataToSession inlined */
    if (gPipe_buffer_start != NULL && !gAction_replay_mode && gProgram_state.racing) {
        new_size = gLocal_buffer_size + pSize + 4;
        if (new_size < 15000) {
            ((int*)gLocal_buffer)[1] += 1;
            *((tU32*)gMr_chunky) = PipeHandle(pOwner);
            gMr_chunky += 4;
            if (pSize != 0) {
                memcpy(gMr_chunky, pData, pSize);
            }
            gMr_chunky += pSize;
            gLocal_buffer_size = new_size;
        }
    }
    EndPipingSession2(1);
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00402bd0
void C2_HOOK_CDECL ARDoSingleVariedSession(int pType, uintptr_t pOwner, int pCount, ...) {
    tU8 buffer[5000];
    va_list args;
    int i;
    int size;
    int offset;
    int length;
    int data_size;
    tU32 new_size;
    uintptr_t value;

    StartPipingSession2((tPipe_chunk_type)pType, 1);
    if (gPipe_buffer_start != NULL && !gAction_replay_mode && gProgram_state.racing) {
        va_start(args, pCount);
        for (i = 0; i < pCount; i++) {
            size = va_arg(args, int);
            offset = va_arg(args, int);
            if (size < 0) {
#ifdef REC2_MATCHING
                *(float*)(buffer + offset) = va_arg(args, float);
#else
                *(float*)(buffer + offset) = (float)va_arg(args, double);
#endif
            } else {
                value = va_arg(args, uintptr_t);
                switch (size) {
                case 1:
                    buffer[4 + offset] = (tU8)value;
                    break;
                case 2:
                    *(tU16*)(buffer + 4 + offset) = (tU16)value;
                    break;
                case 4:
                    /* the value comes through '...': ints may carry garbage in the upper half (aarch64), so only the low 32 bits
                       count; pointers are converted by the callers (PipeHandle) */
                    *(tU32*)(buffer + 4 + offset) = (tU32)value;
                    break;
                default:
                    if (value != 0) {
                        memcpy(buffer + 4 + offset, (void*)value, size);
                    }
                    break;
                }
            }
        }
        va_end(args);
        PIPE_OWNER_STORE(buffer, pOwner);
        if (gPipe_callbacks[pType].calc_length != NULL) {
            length = gPipe_callbacks[pType].calc_length((tPipe_chunk*)buffer) + gPipe_callbacks[pType].length + 4;
        } else {
            length = gPipe_callbacks[pType].length + 4;
        }
        data_size = length - 4;
        if (gPipe_buffer_start != NULL && !gAction_replay_mode && gProgram_state.racing) {
            new_size = gLocal_buffer_size + data_size + 4;
            if (new_size < 15000) {
                ((int*)gLocal_buffer)[1] += 1;
                *((tU32*)gMr_chunky) = PipeHandle(pOwner);
                gMr_chunky += 4;
                if (data_size != 0) {
                    memcpy(gMr_chunky, buffer + 4, data_size);
                }
                gLocal_buffer_size = new_size;
                gMr_chunky += data_size;
            }
        }
    }
    EndPipingSession2(1);
}

// FUNCTION: CARMA2_HW 0x00402dd0
void C2_HOOK_FASTCALL FUN_00402dd0(void) {

    gPipe_play_ptr = gPipe_record_ptr;
}

// ARResetPipePlayToEnd

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402df0
// FUNCTION: CARMA2_SW 0x00402df0
tU8* C2_HOOK_FASTCALL ARGetPipePlayPtr(void) {
    return gPipe_play_ptr;
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00402e00
// FUNCTION: CARMA2_SW 0x00402e00
void C2_HOOK_FASTCALL ARSetPipePlayPtr(tU8* pPtr) {
    gPipe_play_ptr = pPtr;
}

// GLOBAL: CARMA2_HW 0x006940d0
tU32 gOldest_time;

// GLOBAL: CARMA2_HW 0x006940d8
br_scalar gMax_distance;

// GLOBAL: CARMA2_HW 0x006940e0
br_vector3 gReference_pos;

// GLOBAL: CARMA2_HW 0x006940f0
br_vector3 gCar_pos;

// GLOBAL: CARMA2_HW 0x00694100
tCar_spec* gCar_ptr;

// GLOBAL: CARMA2_HW 0x00694110
tU32 gTrigger_time;

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00402e10
int C2_HOOK_FASTCALL ARScanBuffer(tU8** pPtr, tPipe_chunk_type pType, tU32 pDefault_time, void* pCallback, void* pTime_check) {
    tU32* session;
    tU32 type;
    tU32 total;
    tU32 length;
    tU32 i;
    tU32 time;
    tU8* the_chunk;
    tU8* footer;
    tU16 previous_length;
    const tReplay_callback* callbacks;
    int forwards;
    int result;

    time = pDefault_time;
    do {
        callbacks = gPipe_callbacks;
        if (gPipe_play_ptr == gPipe_record_ptr) {
            forwards = 0;
        } else if (gPipe_play_ptr == gPipe_buffer_oldest) {
            forwards = 1;
        } else if (gReplay_rate != 0.f) {
            if (gReplay_rate > 0.f) {
                forwards = 1;
            } else {
                forwards = 0;
            }
        } else {
            forwards = gPlay_direction > 0;
        }
        if (forwards) {
            session = (tU32*)*pPtr;
            total = 0;
            i = 0;
            if (i < session[1]) {
                do {
                    type = session[0];
                    the_chunk = (tU8*)(session + 2) + total;
                    if (callbacks[type].calc_length != NULL) {
                        length = callbacks[type].calc_length((tPipe_chunk*)the_chunk);
                        callbacks = gPipe_callbacks;
                        length += callbacks[type].length + 4;
                    } else {
                        length = callbacks[type].length + 4;
                    }
                    total += length;
                    i++;
                } while (i < session[1]);
            }
            total += 10;
            if ((total & 1) != 0) {
                FatalError(0x62);
            }
            *pPtr += total;
            if (*pPtr >= gPipe_buffer_working_end && *pPtr != gPipe_record_ptr) {
                *pPtr = gPipe_buffer_start;
            }
            if (*pPtr == gPipe_record_ptr) {
                return 0;
            }
        } else {
            if (*pPtr == gPipe_buffer_oldest && *pPtr != gPipe_record_ptr) {
                return 0;
            }
            if (*pPtr == gPipe_buffer_start) {
                *pPtr = gPipe_buffer_working_end;
            }
            *pPtr -= sizeof(tU16);
            footer = *pPtr;
            memcpy(&previous_length, footer, sizeof(previous_length));
            *pPtr = footer - previous_length;
        }
        session = (tU32*)*pPtr;
        total = 0;
        i = 0;
        callbacks = gPipe_callbacks;
        if (i < session[1]) {
            do {
                type = session[0];
                the_chunk = (tU8*)(session + 2) + total;
                if (callbacks[type].calc_length != NULL) {
                    length = callbacks[type].calc_length((tPipe_chunk*)the_chunk);
                    callbacks = gPipe_callbacks;
                    length += callbacks[type].length + 4;
                } else {
                    length = callbacks[type].length + 4;
                }
                total += length;
                i++;
            } while (i < session[1]);
        }
        total += 10;
        if ((total & 1) != 0) {
            FatalError(0x62);
        }
        gPipe_buffer_end_marker = *pPtr + total - 2;
        if (*(tU32*)*pPtr == 0) {
            time = ((tU32*)*pPtr)[3];
        } else if (*(tU32*)*pPtr == (tU32)pType) {
            result = ((tARScanBuffer_callback*)pCallback)((tPipe_chunk*)(*pPtr + sizeof(tPipe_session)), (int)((tU32*)*pPtr)[1], time);
            if (result != 0) {
                return result;
            }
        }
    } while (pTime_check == NULL || ((tARScanBuffer_time_check*)pTime_check)(time) != 0);
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ARDispose


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004030d0
void C2_HOOK_FASTCALL ARDisableAdvance(void) {
    gPipe_undo_enabled = 1;
}

// FUNCTION: CARMA2_HW 0x004030e0
void C2_HOOK_FASTCALL AREnableAdvance(void) {
    gPipe_undo_enabled = 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ARGetStartTime

// ARDisableAdvance

// AREnableAdvance

// FindNextChunk

// MoveReplayBuffer

// ARMoveToEndOfReplay

// ARMoveToStartOfReplay


// FUNCTION: CARMA2_HW 0x00403260
void C2_HOOK_FASTCALL MoveReplayBuffer(int pFrames, tReplay_between_sessions_callback pBetween_sessions, tPreprocess_AR_callback* pBefore_frame, tPostProcess_AR_callback* pAfter_frame) {
    tU8* volatile session;
    tU8* first_session;
    tU8* look;
    tU8* chunk;
    tU8* frame_start;
    tU8* previous_session;
    tU8* end_marker;
    tPipe_chunk* previous_chunk;
    tU32 time;
    tU32 total;
    tU32 i;
    int j;
    int count;
    int frame;
    int type;
    int done;
    int forwards;

    session = gPipe_play_ptr;
    first_session = session;
    time = GetTotalTime();
    count = abs(pFrames);
    frame = 0;
    previous_session = NULL;
    frame_start = NULL;
    while (frame < count && previous_session != session && !KeyIsDown(0)) {
        look = session;
        if (pFrames > 0) {
            if (gPipe_play_ptr != gPipe_record_ptr) {
                for (;;) {
                    if (((tU32*)look)[0] == 0) {
                        gLast_replay_frame_time = ((tU32*)look)[3];
                        break;
                    }
                    look = look + LengthOfSession((tPipe_chunk*)look);
                    if (look >= gPipe_buffer_working_end) {
                        if (look == gPipe_record_ptr) {
                            break;
                        }
                        look = gPipe_buffer_start;
                    }
                    if (look == gPipe_record_ptr) {
                        break;
                    }
                }
            }
        } else if (!MoveSessionPointerBackOne(&look)) {
            while (!MoveSessionPointerBackOne(&look)) {
                if (((tU32*)look)[0] == 0) {
                    gLast_replay_frame_time = ((tU32*)look)[3];
                    break;
                }
            }
        }
        if (ARSomeReplayLeft()) {
            for (j = 0; j < gPipe_count_callbacks; j++) {
                if (gPipe_callbacks[j].reset != NULL) {
                    gPipe_callbacks[j].reset();
                }
            }
        }
        pBefore_frame(gFrame_period);
        frame_start = session;
        if (pFrames > 0) {
            for (;;) {
                if (session == gPipe_record_ptr) {
                    done = 1;
                } else {
                    total = 0;
                    for (i = 0; i < ((tU32*)session)[1]; i++) {
                        total += LengthOfChunk((tPipe_chunk*)(session + 8 + total), ((tU32*)session)[0]);
                    }
                    total += 0xa;
                    if ((total & 1) != 0) {
                        FatalError(0x62);
                    }
                    gPipe_buffer_end_marker = session + total - 2;
                    chunk = session + 8;
                    type = ((tU32*)session)[0];
                    for (i = 0; i < ((tU32*)session)[1]; i++) {
                        if (gPipe_callbacks[type].apply != NULL) {
                            gPipe_callbacks[type].apply((tPipe_chunk**)&chunk);
                        }
                        ARAdvanceChunkPtr((tPipe_chunk**)&chunk, type);
                    }
                    session = session + LengthOfSession((tPipe_chunk*)session);
                    if (session >= gPipe_buffer_working_end && session != gPipe_record_ptr) {
                        session = gPipe_buffer_start;
                    }
                    done = (type == 0);
                }
                if (done) {
                    break;
                }
                pBetween_sessions(pFrames);
            }
            gPipe_play_ptr = session;
        } else if (pFrames < 0) {
            for (;;) {
                if (MoveSessionPointerBackOne((tU8**)&session)) {
                    done = 1;
                    break;
                }
                total = LengthOfSession((tPipe_chunk*)session);
                gPipe_buffer_end_marker = session + total - 2;
                chunk = session + 8;
                type = ((tU32*)session)[0];
                for (i = 0; i < ((tU32*)session)[1]; i++) {
                    end_marker = gPipe_buffer_end_marker;
                    if (gPipe_callbacks[type].flags >= 2 && gPipe_callbacks[type].flags != 5) {
                        previous_chunk = FUN_00403800((tPipe_chunk*)session, (tPipe_chunk_type)type, ((tU32*)chunk)[0]);
                    } else {
                        previous_chunk = NULL;
                    }
                    gPipe_buffer_end_marker = end_marker;
                    switch (gPipe_callbacks[type].flags) {
                    case 1:
                        if (gPipe_callbacks[type].apply != NULL) {
                            gPipe_callbacks[type].apply((tPipe_chunk**)&chunk);
                            ARAdvanceChunkPtr((tPipe_chunk**)&chunk, type);
                        }
                        break;
                    case 2:
                        if (gPipe_callbacks[type].apply != NULL) {
                            if (previous_chunk != NULL) {
                                gPipe_undo_enabled = 1;
                                gPipe_callbacks[type].apply((tPipe_chunk**)&previous_chunk);
                                gPipe_undo_enabled = 0;
                            }
                            ARAdvanceChunkPtr((tPipe_chunk**)&chunk, type);
                        }
                        break;
                    case 3:
                        if (gPipe_callbacks[type].apply != NULL) {
                            if (previous_chunk != NULL) {
                                gPipe_undo_enabled = 1;
                                gPipe_callbacks[type].apply((tPipe_chunk**)&previous_chunk);
                                gPipe_undo_enabled = 0;
                                ARAdvanceChunkPtr((tPipe_chunk**)&chunk, type);
                            } else {
                                gPipe_callbacks[type].apply((tPipe_chunk**)&chunk);
                            }
                        }
                        break;
                    default:
                        if (gPipe_callbacks[type].undo != NULL) {
                            gPipe_callbacks[type].undo((tPipe_chunk**)&chunk, previous_chunk);
                        }
                        ARAdvanceChunkPtr((tPipe_chunk**)&chunk, type);
                        break;
                    }
                }
                look = session;
                done = MoveSessionPointerBackOne(&look) || ((tU32*)look)[0] == 0;
                if (done) {
                    break;
                }
                pBetween_sessions(pFrames);
            }
            gPipe_play_ptr = session;
        }
        pAfter_frame(gFrame_period);
        previous_session = frame_start;
        frame++;
    }
    if (gPipe_play_ptr == gPipe_record_ptr) {
        forwards = 0;
    } else if (gPipe_play_ptr == gPipe_buffer_oldest) {
        forwards = 1;
    } else if (gReplay_rate != 0.f) {
        if (gReplay_rate > 0.f) {
            forwards = 1;
        } else {
            forwards = 0;
        }
    } else {
        forwards = gPlay_direction > 0;
    }
    if (!forwards) {
        ScanAndPlaySoundsToBe(first_session, time, GetTotalTime());
    }
    if (previous_session == session) {
        gReplay_rate = 0.f;
        gReplay_pause_state = 1;
    }
    if (KeyIsDown(0)) {
        WaitForNoKeys();
    }
}

// ARResetPiping

// ARDispose


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00403720
int C2_HOOK_FASTCALL LengthOfChunk(tPipe_chunk* pChunk, int pType) {

    if (gPipe_callbacks[pType].calc_length != NULL) {
        return gPipe_callbacks[pType].calc_length(pChunk) + gPipe_callbacks[pType].length + offsetof(tPipe_chunk, data);
    } else {
        return gPipe_callbacks[pType].length + offsetof(tPipe_chunk, data);
    }
}

// FUNCTION: CARMA2_HW 0x00403750
tU32 C2_HOOK_FASTCALL LengthOfSession(tPipe_chunk* pSession) {
    tU32 size;
    tU32 i;
    tU32 length;
    tU32 type;
    tU32* session;
    tU8* the_chunk;
    const tReplay_callback* callbacks;

    session = (tU32*)pSession;
    size = 0;
    i = 0;
    if (i < session[1]) {
        callbacks = gPipe_callbacks;
        do {
            type = session[0];
            the_chunk = (tU8*)(session + 2) + size;
            if (callbacks[type].calc_length != NULL) {
                length = callbacks[type].calc_length((tPipe_chunk*)the_chunk);
                callbacks = gPipe_callbacks;
                length += callbacks[type].length + 4;
            } else {
                length = callbacks[type].length + 4;
            }
            size += length;
            i++;
        } while (i < session[1]);
    }
    size += 10;
    if ((size & 1) != 0) {
        FatalError(0x62);
    }
    return size;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ApplyPipedSession

// FUNCTION: CARMA2_HW 0x004037c0
int C2_HOOK_FASTCALL MoveSessionPointerBackOne(tU8** pSession) {
    tU8* footer;
    tU16 length;

    if (*pSession == gPipe_buffer_oldest && *pSession != gPipe_record_ptr) {
        return 1;
    }
    if (*pSession == gPipe_buffer_start) {
        *pSession = gPipe_buffer_working_end;
    }
    *pSession -= sizeof(tU16);
    footer = *pSession;
    memcpy(&length, footer, sizeof(length));
    *pSession = footer - length;
    return 0;
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
extern int gPipe_session_search_limit;
extern int gDisable_piped_sounds;
extern tU32 gReplay_saved_frame_period;
extern tU32 gReplay_saved_average_frame_period;
extern tU32 gPipe_UNK_006768b0;
extern int gPipe_session_search_limit;
// FUNCTION: CARMA2_HW 0x00403800
tPipe_chunk* C2_HOOK_FASTCALL FUN_00403800(tPipe_chunk* pSession, tPipe_chunk_type pType, tU32 pOwner) {
    tU8* session;
    tU8* chunk;
    tU8* old_chunk;
    tU32 owner;
    int count;
    tU32 type;
    tU32 total;
    tU32 length;
    tU32 i;
    int done;
    const tReplay_callback* callbacks;

    session = (tU8*)pSession;
    count = 0;
    callbacks = gPipe_callbacks;
    owner = pOwner & 0xfff;
    for (;;) {
        if (session == gPipe_buffer_oldest && session != gPipe_record_ptr) {
            done = 1;
        } else {
            if (session == gPipe_buffer_start) {
                session = gPipe_buffer_working_end;
            }
            session -= sizeof(tU16);
            session -= *(tU16*)session;
            if (count++ >= gPipe_session_search_limit) {
                done = 1;
            } else {
                total = 0;
                i = 0;
                done = 0;
                if (i < ((tU32*)session)[1]) {
                    do {
                        type = ((tU32*)session)[0];
                        chunk = (tU8*)((tU32*)session + 2) + total;
                        if (callbacks[type].calc_length != NULL) {
                            length = callbacks[type].calc_length((tPipe_chunk*)chunk);
                            callbacks = gPipe_callbacks;
                            length += callbacks[type].length + 4;
                        } else {
                            length = callbacks[type].length + 4;
                        }
                        total += length;
                        i++;
                    } while (i < ((tU32*)session)[1]);
                }
                total += 10;
                if ((total & 1) != 0) {
                    FatalError(0x62);
                    callbacks = gPipe_callbacks;
                }
                gPipe_buffer_end_marker = session + total - 2;
                chunk = session + sizeof(tPipe_session);
                for (pOwner = 0; pOwner < ((tU32*)session)[1]; pOwner++) {
                    if (((tU32*)session)[0] != (tU32)pType) {
                        break;
                    }
                    if ((*(tU32*)chunk & 0xfff) == owner) {
                        return (tPipe_chunk*)chunk;
                    }
                    old_chunk = chunk;
                    if (gPipe_undo_enabled == 0) {
                        if (callbacks[pType].calc_length != NULL) {
                            length = callbacks[pType].calc_length((tPipe_chunk*)chunk);
                            callbacks = gPipe_callbacks;
                            length += callbacks[pType].length + 4;
                        } else {
                            length = callbacks[pType].length + 4;
                        }
                        chunk += length;
                        if (chunk == gPipe_buffer_end_marker || chunk > gPipe_buffer_end_marker) {
                            chunk = old_chunk;
                        }
                    }
                }
            }
        }
        if (done) {
            return NULL;
        }
    }
}

// PARTIAL 87.38%: entry store order/edi mov, record_ptr ecx caching, a few reg choices
// FUNCTION: CARMA2_HW 0x00403990
void C2_HOOK_FASTCALL ScanAndPlaySoundsToBe(tU8* pFirst_session, tU32 pStart_time, tU32 pEnd_time) {
    tU32 time;
    int forwards;
    int total;
    tU32 i;
    int length;
    tU8* the_chunk;
    tU8* old_chunk;
    int count;
    int duration;
    const tReplay_callback* callbacks;
    tU32 type;
    int more;
    extern double gDouble_00589338;
    extern double gDouble_00589340;

#ifdef REC2_MATCHING
#define chunk (*(tU8**)&pEnd_time)
#else
    /* the original reuses the 4-byte pEnd_time argument slot as the chunk pointer; on 64-bit that overwrote the
       stack next to it */
    tU8* chunk;
#endif
    if (gDisable_piped_sounds != 0) {
        return;
    }
    gPipe_sound_start_time = pEnd_time;
    gPipe_UNK_006768b0 = pStart_time;
    gPipe_sound_time_window = (tU32)(fabs(gReplay_rate) * gDouble_00589338);
    time = pStart_time;
    do {
        if (gPipe_play_ptr == gPipe_record_ptr) {
            forwards = 0;
        } else if (gPipe_play_ptr == gPipe_buffer_oldest) {
            forwards = 1;
        } else if (gReplay_rate != 0.f) {
            if (gReplay_rate > 0.f) {
                forwards = 1;
            } else {
                forwards = 0;
            }
        } else {
            forwards = gPlay_direction > 0;
        }
        if (forwards) {
            total = 0;
            i = 0;
            if (i < ((tU32*)pFirst_session)[1]) {
                do {
                    total += LengthOfChunk((tPipe_chunk*)(pFirst_session + 8 + total), ((tU32*)pFirst_session)[0]);
                    i++;
                } while (i < ((tU32*)pFirst_session)[1]);
            }
            total += 10;
            if ((total & 1) != 0) {
                FatalError(0x62);
            }
            pFirst_session += total;
            if (pFirst_session >= gPipe_buffer_working_end) {
                if (pFirst_session == gPipe_record_ptr) {
                    return;
                }
                pFirst_session = gPipe_buffer_start;
            }
            if (pFirst_session == gPipe_record_ptr) {
                return;
            }
        } else {
            if (pFirst_session == gPipe_buffer_oldest && pFirst_session != gPipe_record_ptr) {
                return;
            }
            if (pFirst_session == gPipe_buffer_start) {
                pFirst_session = gPipe_buffer_working_end;
            }
            pFirst_session -= 2;
            pFirst_session -= *(tU16*)pFirst_session;
        }
        total = 0;
        i = 0;
        callbacks = gPipe_callbacks;
        if (i < ((tU32*)pFirst_session)[1]) {
            do {
                type = ((tU32*)pFirst_session)[0];
                the_chunk = pFirst_session + 8 + total;
                if (callbacks[type].calc_length != NULL) {
                    length = callbacks[type].calc_length((tPipe_chunk*)the_chunk);
                    callbacks = gPipe_callbacks;
                    length += callbacks[type].length + 4;
                } else {
                    length = callbacks[type].length + 4;
                }
                total += length;
                i++;
            } while (i < ((tU32*)pFirst_session)[1]);
        }
        total += 10;
        if ((total & 1) != 0) {
            FatalError(0x62);
        }
        gPipe_buffer_end_marker = pFirst_session + total - 2;
        if (((tU32*)pFirst_session)[0] == 0) {
            time = ((tU32*)pFirst_session)[3];
        } else if (((tU32*)pFirst_session)[0] == 2) {
            chunk = pFirst_session + 8;
            if (((int*)pFirst_session)[1] > 0) {
                count = ((int*)pFirst_session)[1];
                do {
                    duration = FUN_00564e5e(*(int*)chunk);
                    if (((int*)chunk)[1] > 1) {
                        duration = (int)((double)duration / ((double)((int*)chunk)[1] * gDouble_00589340));
                    }
                    duration += time;
                    if ((tU32)duration < gPipe_sound_start_time || (tU32)duration >= gPipe_UNK_006768b0) {
                        old_chunk = chunk;
                        if (gPipe_undo_enabled == 0) {
                            if (gPipe_callbacks[2].calc_length != NULL) {
                                length = gPipe_callbacks[2].calc_length((tPipe_chunk*)chunk) + 4 + gPipe_callbacks[2].length;
                            } else {
                                length = gPipe_callbacks[2].length + 4;
                            }
                            chunk += length;
                            if (chunk == gPipe_buffer_end_marker || chunk > gPipe_buffer_end_marker) {
                                chunk = old_chunk;
                            }
                        }
                    } else if (gPipe_callbacks[2].apply != NULL) {
                        gPipe_callbacks[2].apply((tPipe_chunk**)&chunk);
                    }
                    count--;
                } while (count != 0);
            }
        }
#ifdef REC2_MATCHING
        if (SoundTimeout == NULL) {
            more = 1;
        } else
#endif
        if (gPipe_sound_start_time < time || gPipe_sound_start_time - time < gPipe_sound_time_window) {
            more = 1;
        } else {
            more = 0;
        }
    } while (more);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
#undef chunk
// MoveSessionPointerForwardOne


// FindPreviousChunk: alternate body for 0x00403800, unmeasured (duplicate address).
// The scored entity for this address is FUN_00403800 below.
tU8* C2_HOOK_FASTCALL FindPreviousChunk(tU8* pSession, int pType, tU32 pChunk_id) {
    tU8* session;
    tU8* chunk;
    tU8* next;
    tU8* footer;
    tU8* end_marker;
    int steps;
    int total;
    int size;
    int type;
    tU32 count;
    tU32 k;
    tU32 id;

    id = pChunk_id & 0xfff;
    steps = 0;
    session = pSession;
    for (;;) {
        if (session == gPipe_buffer_oldest && session != gPipe_record_ptr) {
            return NULL;
        }
        if (session == gPipe_buffer_start) {
            session = gPipe_buffer_working_end;
        }
        footer = session - sizeof(tU16);
        session = footer - *(tU16*)footer;
        if (steps >= gPipe_session_search_limit) {
            return NULL;
        }
        steps++;
        total = 0;
        for (count = 0; count < *(tU32*)(session + 4); count++) {
            chunk = session + total + 8;
            type = *(int*)session;
            if (gPipe_callbacks[type].calc_length != NULL) {
                total += gPipe_callbacks[type].calc_length((tPipe_chunk*)chunk) + gPipe_callbacks[type].length + 4;
            } else {
                total += gPipe_callbacks[type].length + 4;
            }
        }
        if (((tU32)(total + 10) & 1) != 0) {
            FatalError(0x62);
        }
        end_marker = session + total + 8;
        gPipe_buffer_end_marker = end_marker;
        chunk = session + 8;
        for (k = 0; k < *(tU32*)(session + 4); k++) {
            if (*(int*)session != pType) {
                break;
            }
            if ((*(tU32*)chunk & 0xfff) == id) {
                return chunk;
            }
            next = chunk;
            if (gPipe_undo_enabled == 0) {
                if (gPipe_callbacks[pType].calc_length != NULL) {
                    size = gPipe_callbacks[pType].calc_length((tPipe_chunk*)chunk) + gPipe_callbacks[pType].length + 4;
                } else {
                    size = gPipe_callbacks[pType].length + 4;
                }
                next = chunk + size;
                if (next == end_marker || (intptr_t)next > (intptr_t)end_marker) {
                    next = chunk;
                }
            }
            chunk = next;
        }
    }
}

// UndoPipedSession

// ARScanBuffer

// CheckSound

// FUNCTION: CARMA2_HW 0x00403c50
int C2_HOOK_FASTCALL SoundTimeout(tU32 pTime) {
    return gPipe_sound_start_time < pTime
        || gPipe_sound_start_time - pTime < gPipe_sound_time_window;
}

// FUNCTION: CARMA2_HW 0x00403d00
int C2_HOOK_FASTCALL ARGoBackwards(void) {
    return S3SetEffects(ReverseSound, ReverseSound);
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
#ifdef _MSC_VER
#pragma optimize("", on)
#endif


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00403d10
void C2_HOOK_FASTCALL ReverseSound(tS3_effect_tag pEffect, tS3_sound_tag pTag) {
    S3ReverseSample(pEffect, pTag);
}

// FUNCTION: CARMA2_HW 0x00403d20
int C2_HOOK_FASTCALL ARGoForwards(void) {
    return S3SetEffects(NULL, NULL);
}

// FUNCTION: CARMA2_HW 0x00403d30
void C2_HOOK_FASTCALL ARService(void) {
}

// FUNCTION: CARMA2_HW 0x00403d40
void C2_HOOK_FASTCALL ARMainLoopStart(void) {
    gAction_replay_mode = 0;
    gLast_replay_frame_time = PDGetTotalTime();
}

extern br_pixelmap* gReplay_pixelmaps[11];
extern int gUNK_006a23b4;

// FUNCTION: CARMA2_HW 0x00403d60
int C2_HOOK_FASTCALL ARToggleReplay(tTurn_on_AR_callback* pTurn_on_AR_cb, tTurn_off_AR_callback* pTurn_off_AR_cb, tAfter_AR_callback* pAfter_AR_cb, tZappy_AR_callback* pZappy_AR_cb, tPreprocess_AR_callback* pPreprocess_cb, tPostProcess_AR_callback* pPostProcess_cb, int* pArg7, int* pArg8) {
    float old_rate;

    if (gPipe_buffer_start != NULL) {
        if (gAction_replay_mode == 0) {
            dr_dprintf("Action replay getting turned on");
            InitializeActionReplay();
            if (pArg7 != NULL) {
                gReplay_saved_frame_period = *pArg7;
            } else {
                gReplay_saved_frame_period = gFrame_period;
            }
            if (pArg8 != NULL) {
                gReplay_saved_average_frame_period = *pArg8;
            } else {
                gReplay_saved_average_frame_period = gFrame_period;
            }
            gReplay_rate = 1.f;
            gReplay_pause_state = 1;
            gPlay_direction = 1;
            gLast_replay_frame_time = GetTotalTime();
            gPipe_play_ptr = gPipe_record_ptr;
            pTurn_on_AR_cb();
        } else {
            gDisable_piped_sounds = 1;
            old_rate = gReplay_rate;
            gReplay_rate = 100.f;
            MoveReplayBuffer(0x7fffffff, (tReplay_between_sessions_callback)pZappy_AR_cb, pPreprocess_cb, pPostProcess_cb);
            gDisable_piped_sounds = 0;
            gReplay_rate = old_rate;
            S3SetEffects(NULL, NULL);
            pTurn_off_AR_cb();
            if (pArg7 != NULL) {
                *pArg7 = gReplay_saved_frame_period;
            }
            if (pArg8 != NULL) {
                *pArg8 = gReplay_saved_average_frame_period;
            }
            MovieStopRecordingIfNecessary();
            dr_dprintf("Action replay getting turned off");
            FreeActionReplayPix();
        }
        gAction_replay_mode = (gAction_replay_mode == 0);
        pAfter_AR_cb();
        return 1;
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004c65f0
void C2_HOOK_CDECL ResetCars(void) {
    int category;
    int car_count;
    int car_index;

    for (category = eVehicle_self; category <= eVehicle_drone; category++) {
        if (category == eVehicle_self) {
            car_count = 1;
        } else {
            car_count = GetCarCount(category);
        }
        for (car_index = 0; car_index < car_count; car_index++) {
            tCar_spec* car;

            car = category == eVehicle_self ? &gProgram_state.current_car : GetCarSpec(category, car_index);
            car->active = 0;
        }
    }
}


// (reference only)
// FUNCTION: CARMA2_HW 0x004c6640
void C2_HOOK_FASTCALL PipeCarPositions(void) {
    int category;
    int car_count;
    int car_index;
    int session_started;

    ARStartPipingSession(ePipe_chunk_car);
    for (category = eVehicle_self; category < eVehicle_not_really; category++) {
        car_count = category == eVehicle_self ? 1 : GetCarCount(category);
        for (car_index = 0; car_index < car_count; car_index++) {
            tCar_spec* car;
            int car_flags;

            car = category == eVehicle_self ? &gProgram_state.current_car : GetCarSpec(category, car_index);
            /* AddCarToPipingSession inlined; tPipe_car_chunk is { mat 0/48, v 48/12, speedo_speed 60/2, flags 62/2, field_0x40 64/4 } */
            car_flags = (int)car->revs / 10 & 0x7ff;
            car_flags += (*(tS32*)(void*)&car->gear + 1) << 12;
            car_flags += car->frame_collision_flag ? 0x800 : 0;
            ARAddVariedDataToSession(ePipe_chunk_car, (uintptr_t)((category << 8) | car_index), 5,
                48, 0, &car->car_master_actor->t.t.mat,
                12, 48, &car->collision_info->v,
                2, 60, (int)(car->speedo_speed * 468100.0),
                2, 62, car_flags,
                4, 64, car->field_0x18cc);
        }
    }
    AREndPipingSession();

    session_started = 0;
    for (category = eVehicle_self; category < eVehicle_net_player; category++) {
        car_count = category == eVehicle_self ? 1 : GetCarCount(category);
        for (car_index = 0; car_index < car_count; car_index++) {
            tCar_spec* car;

            car = category == eVehicle_self ? &gProgram_state.current_car : GetCarSpec(category, car_index);
            if (car->active) {
                tU8 damage_deltas[12];
                int any_damage;
                int i;

                any_damage = 0;
                for (i = 0; i < 12; i++) {
                    int damage;
                    int damage_delta;

                    damage = car->damage_units[i].damage_level;
                    damage_delta = damage - car->frame_start_damage[i];
                    car->frame_start_damage[i] = damage;
                    damage_deltas[i] = damage_delta;
                    any_damage |= damage_delta;
                }
                if (any_damage) {
                    if (!session_started) {
                        ARStartPipingSession(ePipe_chunk_damage);
                        session_started = 1;
                    }
                    /* AddDamageToPipingSession inlined */
                    {
                        tU8 damage_copy[12];

                        memcpy(damage_copy, damage_deltas, sizeof(damage_copy));
                        ARAddDataToSession(ePipe_chunk_damage, (uintptr_t)((category << 8) | car_index), damage_copy, sizeof(damage_copy));
                    }
                }
            }
        }
    }
    if (session_started) {
        AREndPipingSession();
    }

    ARStartPipingSession(ePipe_chunk_non_car);
    for (category = eVehicle_self; category < eVehicle_not_really; category++) {
        car_count = category == eVehicle_self ? 1 : GetCarCount(category);
        for (car_index = 0; car_index < car_count; car_index++) {
            tCar_spec* car;

            car = category == eVehicle_self ? &gProgram_state.current_car : GetCarSpec(category, car_index);
            PhysicsObjectRecurseChildren(car->collision_info, PipeObjectPosition, NULL);
        }
    }
    AREndPipingSession();
}

// GetReducedPos

// SaveReducedPos

// InitLastDamageArrayEtc

// FUNCTION: CARMA2_HW 0x004c68a0
int C2_HOOK_FASTCALL PipeObjectPosition(tPhysics_object* pObject, void* pContext) {

    if (pObject != NULL && pObject->owner != NULL && pObject->flags_0x238 == 1) {
        ARAddVariedDataToSession(ePipe_chunk_non_car, (tU16)((tNon_car_spec*)pObject->actor->type_data)->car_ID, 2,
            4, 0, PipeHandle((uintptr_t)pObject->actor),
            48, 4, &pObject->actor->t.t.mat);
    } else if (pObject != NULL && pObject->owner != NULL && pObject->flags_0x238 == 0x20) {
        ARAddVariedDataToSession(ePipe_chunk_non_car, (uintptr_t)pObject, 2,
            4, 0, PipeHandle((uintptr_t)pObject->actor),
            48, 4, &pObject->actor->t.t.mat);
    }
    return 0;
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
#ifdef REC2_MATCHING
#pragma inline_depth()
#endif

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004c6920
void C2_HOOK_FASTCALL ScanCarsPositions(tCar_spec* pCar, br_vector3* pSource_pos, br_scalar pMax_distance_sqr, tU32 pOffset_time, tU32 pTime_period, br_vector3* pCar_pos, tU32* pTime_returned) {
    tU8* temp_ptr;

    temp_ptr = ARGetPipePlayPtr();
    gTrigger_time = 0;
    gMax_distance = pMax_distance_sqr;
    BrVector3Copy(&gReference_pos, pSource_pos);
    gCar_ptr = pCar;

    if (ARReplayForwards()) {
        gOldest_time = GetTotalTime() + pOffset_time;
        gYoungest_time = gOldest_time + pTime_period;
    } else {
        gOldest_time = GetTotalTime() - pOffset_time;
        gYoungest_time = gOldest_time - pTime_period;
    }

    ARScanBuffer(&temp_ptr, ePipe_chunk_car, GetTotalTime(), CheckCar, CarTimeout);
    *pCar_pos = gCar_pos;
    if (pCar_pos->v[0] > 500.f) {
        BrVector3Sub(pCar_pos, pCar_pos, &gInitial_position);
    }
    *pTime_returned = gTrigger_time;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
#ifdef REC2_MATCHING
#pragma inline_depth(0)
#endif
// FUNCTION: CARMA2_HW 0x004c6a30
int C2_HOOK_FASTCALL CheckCar(tPipe_chunk* pChunk_ptr, int pChunk_count, tU32 pTime) {
    int i;
    tCar_spec* car;
    br_vector3 com_offset_c;
    br_vector3 com_offset_w;
    br_vector3 difference;
    tPipe_chunk* temp_ptr;

    temp_ptr = pChunk_ptr;
    if (ARReplayForwards()) {
        if (pTime <= gOldest_time) {
            return 0;
        }
    } else {
        if (pTime >= gOldest_time) {
            return 0;
        }
    }
    for (i = 0; i < pChunk_count; i++) {
        if ((temp_ptr->subject_index & 0xffffff00) == 0) {
            car = &gProgram_state.current_car;
        } else {
            car = GetCarSpec(temp_ptr->subject_index >> 8, temp_ptr->subject_index & 0xff);
        }
        if (car == gCar_ptr) {
            gCar_pos.v[0] = ((tPipe_car_chunk*)&temp_ptr->data)->mat.m[3][0];
            gCar_pos.v[1] = ((tPipe_car_chunk*)&temp_ptr->data)->mat.m[3][1];
            gCar_pos.v[2] = ((tPipe_car_chunk*)&temp_ptr->data)->mat.m[3][2];
            com_offset_c.v[0] = car->centre_of_mass_world_scale.v[0] * 0.1449275f;
            com_offset_c.v[1] = car->centre_of_mass_world_scale.v[1] * 0.1449275f;
            com_offset_c.v[2] = car->centre_of_mass_world_scale.v[2] * 0.1449275f;
            BrMatrix34ApplyV(&com_offset_w, &com_offset_c, &((tPipe_car_chunk*)&temp_ptr->data)->mat);
            BrVector3Accumulate(&gCar_pos, &com_offset_w);
            BrVector3Sub(&difference, &gCar_pos, &gReference_pos);
            if (BrVector3LengthSquared(&difference) <= gMax_distance) {
                gTrigger_time = pTime;
                return 0;
            } else {
                gTrigger_time = pTime;
                return 1;
            }
        }
        ARAdvanceChunkPtr(&temp_ptr, ePipe_chunk_car);
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma inline_depth()
#endif
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// DoSmudge

// DoOilSpillAR

// FUNCTION: CARMA2_HW 0x004c6bc0
int C2_HOOK_FASTCALL CarTimeout(tU32 pTime) {

    if (ARReplayForwards()) {
        if (pTime > gYoungest_time) {
            return 0;
        }
    } else {
        if (pTime < gYoungest_time) {
            return 0;
        }
    }
    return 1;
}

// FUNCTION: CARMA2_HW 0x004c6bf0
void C2_HOOK_FASTCALL InitialiseActionReplay(void) {
    extern const tReplay_callback gReplay_callbacks[70];
    extern tPipe_smudge_data* gSmudge_space;

    ARInitialise(!gAusterity_mode && gNet_mode == eNet_mode_none, 70, gReplay_callbacks);
    if (!gAusterity_mode && gNet_mode == eNet_mode_none) {
        gCrush_space = BrMemAllocate(0x4000, kMem_pipe_model_geometry);
        gSmudge_space = (tPipe_smudge_data*)gCrush_space;
    } else {
        gCrush_space = NULL;
        gSmudge_space = NULL;
    }
}

// FUNCTION: CARMA2_HW 0x004c6c60
void C2_HOOK_FASTCALL DisposeActionReplay(void) {
    ARDispose();
    if (gCrush_space != NULL) {
        BrMemFree(gCrush_space);
        gCrush_space = NULL;
    }

}

// CheckIncident

// GetNextIncident

// AddCrushToPipingSession

// GLOBAL: CARMA2_HW 0x006940d4
tPipe_smudge_data* gSmudge_space;

// FUNCTION: CARMA2_HW 0x004c6ea0
void C2_HOOK_FASTCALL AddSmudgeToPipingSession(tU16 pCar_ID, int pModel_index, int pVertex_count, tSmudged_vertex* pCoordinates) {
    tU32 data_size;

    if (gSmudge_space != NULL) {
        if (pVertex_count > 600) {
            pVertex_count = 600;
        }
        data_size = pVertex_count * sizeof(tSmudged_vertex);
        gSmudge_space->vertex_count = pVertex_count;
        gSmudge_space->model_index = pModel_index;
        memcpy(gSmudge_space->vertex_changes, pCoordinates, data_size);
        data_size += offsetof(tPipe_smudge_data, vertex_changes);
        ARAddDataToSession(ePipe_chunk_smudge, pCar_ID, gSmudge_space, data_size);
    }
}

// FUNCTION: CARMA2_HW 0x004c6f20
void C2_HOOK_FASTCALL AddSparkToPipingSession(int pSpark_index, const br_vector3* pPos, const br_vector3* pV) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_spark, p, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_spark, v, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_spark, v, 0xc);

    ARAddVariedDataToSession(ePipe_chunk_spark, pSpark_index, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_spark, p), pPos,
        SIZE_OFFSET_PIPING(tPipe_chunk_spark, v), pV);
}

// FUNCTION: CARMA2_HW 0x004c6f40
void C2_HOOK_FASTCALL AddShrapnelToPipingSession(int pShrapnel_index, const br_vector3* pPos, tU16 pAge, br_material* pMaterial) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_shrapnel, pos, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_shrapnel, pos, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_shrapnel, age, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_shrapnel, age, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_shrapnel, material, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_shrapnel, material, 0x4);

    if (pShrapnel_index & 0x8000) {
        ARAddVariedDataToSession(ePipe_chunk_shrapnel, pShrapnel_index, 3,
            SIZE_OFFSET_PIPING(tPipe_chunk_shrapnel, pos), pPos,
            SIZE_OFFSET_PIPING(tPipe_chunk_shrapnel, age), pAge,
            SIZE_OFFSET_PIPING(tPipe_chunk_shrapnel, material), PipeHandle((uintptr_t)pMaterial));
    } else {
        ARAddVariedDataToSession(ePipe_chunk_shrapnel, pShrapnel_index, 1,
            SIZE_OFFSET_PIPING(tPipe_chunk_shrapnel, pos), pPos);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004c6ff0
void C2_HOOK_FASTCALL AddCarActorTransformationToSession(uintptr_t pId, br_actor* pActor) {

    ARAddVariedDataToSession(ePipe_chunk_non_car, pId, 2, 4, 0, PipeHandle((uintptr_t)pActor), 0x30, 4, &pActor->t.t.mat);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// AddNonCarToPipingSession

static void SaveReducedPos(tReduced_pos* p, br_vector3* v) {
    br_vector3 tv;

    BrVector3Sub(&tv, v, &gProgram_state.current_car.car_master_actor->t.t.translate.t);
    p->v[0] = (tS16)(tv.v[0] * 800.f);
    p->v[1] = (tS16)(tv.v[1] * 800.f);
    p->v[2] = (tS16)(tv.v[2] * 800.f);
}

// FUNCTION: CARMA2_HW 0x004c7010
void C2_HOOK_FASTCALL AddSmokeToPipingSession(int pIndex, tU8 pType, br_vector3* pPos, br_scalar pRadius, br_scalar pStrength) {
    tReduced_pos reduced_pos;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, pos, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke, pos, 0x6);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, radius, 0x6);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke, radius, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, strength, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke, strength, 0x1);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, type, 0x9);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke, type, 0x1);

    SaveReducedPos(&reduced_pos, pPos);
    ARAddVariedDataToSession(ePipe_chunk_smoke, pIndex, 4,
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke, pos), &reduced_pos,
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke, radius), (int)(1024.f * pRadius),
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke, strength), (int)(pStrength * 255.f),
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke, type), (tU8)pType);
}

// FUNCTION: CARMA2_HW 0x004c70c0
void C2_HOOK_FASTCALL AddSmokeColumnToPipingSession(int pIndex, const tSmoke_column_core* pCore, int pVertex, int pColour) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke_column, core, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke_column, vertex, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smoke_column, vertex, 0x2);

    tPipe_smoke_column_core core;

    core.field_0x0 = pCore->field_0x0;
    core.car = PipeHandle((uintptr_t)pCore->car);
    core.collision_info = PipeHandle((uintptr_t)pCore->collision_info);
    core.car_actor = PipeHandle((uintptr_t)pCore->car_actor);
    pIndex += pColour << 14;
    ARAddVariedDataToSession(ePipe_chunk_smoke_column, pIndex, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke_column, core), &core,
        SIZE_OFFSET_PIPING(tPipe_chunk_smoke_column, vertex), pVertex);
}

// FUNCTION: CARMA2_HW 0x004c70f0
void C2_HOOK_FASTCALL AddFlameToPipingSession(int pIndex, int pFrame, br_scalar pScale_x, br_scalar pScale_y, br_scalar pOffset_x, br_scalar pOffset_z) {
    tU32 bits;

    (void)pScale_y;
    (void)pOffset_x;
    (void)pOffset_z;
    memcpy(&bits, &pScale_x, sizeof(bits));
    gUNK_0069410c = bits;
    ARAddVariedDataToSession((tPipe_chunk_type)18, pIndex, 5,
        2, 0, pFrame, 4, 4, bits, 4, 8, bits, 4, 12, bits, 4, 16, bits);
}

// FUNCTION: CARMA2_HW 0x004c7130
void C2_HOOK_FASTCALL AddSplashToPipingSession(tPhysics_object* pCollision) {
    br_scalar water_d;

    water_d = pCollision->water_d;
    *(volatile br_scalar*)&gUNK_0069410c = water_d;
    ARAddVariedDataToSession((tPipe_chunk_type)0x14, (uintptr_t)pCollision, 2,
        4, 0, *(tU32*)&gUNK_0069410c,
        0xc, 4, &pCollision->water_normal);
}


// FUNCTION: CARMA2_HW 0x004c7160
void C2_HOOK_FASTCALL AddExtendedSplashToPipingSession(tPhysics_object* pCollision, void* pArg2) {
    tU8 flag;
    br_scalar water_d;

    if (PHILGetObjectProperty(pCollision, 6) != 0.0f) {
        flag = 0xff;
    } else {
        flag = pCollision->flags_0x238;
    }
    water_d = pCollision->water_d;
    *(volatile br_scalar*)&gUNK_0069410c = water_d;
    ARAddVariedDataToSession((tPipe_chunk_type)0x3b, (uintptr_t)pArg2, 4,
#ifdef REC2_MATCHING
        1, 0, (*(int*)&flag) & 0xff,
#else
        1, 0, (int)flag,
#endif
        4, 4, *(tU32*)&gUNK_0069410c,
        0xc, 8, &pCollision->water_normal,
        0x18, 0x14, &pCollision->bb2);
}

// AddCarToPipingSession

// AddDamageToPipingSession

// FUNCTION: CARMA2_HW 0x004c72f0
void C2_HOOK_FASTCALL AddGraphicalWheelStuffToPipingSession(tCar_spec* pCar) {

    ARAddVariedDataToSession(ePipe_chunk_single_graphical_wheel_stuff, (uintptr_t)(tU16)pCar->car_ID, 5,
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, steering_angle), (int)(pCar->steering_angle * (32767.0 / 60.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, lf_sus_position), (int)(pCar->lf_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, rf_sus_position), (int)(pCar->rf_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, lr_sus_position), (int)(pCar->lr_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, rr_sus_position), (int)(pCar->rr_sus_position * 127.f * (20.0 / 3.0)));
}

// FUNCTION: CARMA2_HW 0x004c73a0
void C2_HOOK_FASTCALL AddSoundToPipingSession(tS3_outlet* pOutlet, int pSound, tS3_volume pL_volume, tS3_volume pR_volume, int pPitch, const br_vector3* pPosition) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, pitch, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, position, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, position, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, outlet, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, outlet, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, volume, 0x12);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, volume, 0x2);

    if (!gAction_replay_mode && gProgram_state.racing) {
        if (pPosition == NULL) {
            pPosition = &gZero_vector__smash;
        }
        ARAddVariedDataToSession(ePipe_chunk_single_sound, pSound, 4,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, pitch), pPitch,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, position), pPosition,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, outlet), GetIndexFromOutlet(pOutlet),
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, volume), (pR_volume << 8) + pL_volume);
    }
}

// FUNCTION: CARMA2_HW 0x004c74c0
void C2_HOOK_FASTCALL AddProxRayToPipingSession(int pRay_index, tCar_spec* pCar, tU16 pPed_index, tU32 pTime) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, ped_index, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, ped_index, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, car_ID, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, car_ID, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, time, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, time, 0x4);

    ARAddVariedDataToSession(ePipe_chunk_prox_ray, pRay_index, 3,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, ped_index), (tU16)pPed_index,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, car_ID), (tU16)pCar->car_ID,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, time), pTime);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004c7500
void C2_HOOK_FASTCALL PipeSingleSkidAdjustment__2(uintptr_t pOwner, void* pData, tU32 pArg3) {

    ARAddVariedDataToSession(0x16, pOwner, 2,
        0x30, 0, (uintptr_t)pData,
        4, 0x30, pArg3);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004c7520
void C2_HOOK_FASTCALL AddFlapToPipingSession(uintptr_t pOwner, tU16 pDelta) {

    ARAddVariedDataToSession(ePipe_chunk_flap, pOwner, 2,
        4, 0, PipeHandle(pOwner),
        2, 4, pDelta);
}

// FUNCTION: CARMA2_HW 0x004c7550
void C2_HOOK_FASTCALL AddModelMashToPipingSession(br_model* pModel, br_vector3* pMash) {
    size_t size;
    tPipe_model_mash* pipe_model_mash;

    pipe_model_mash = (tPipe_model_mash*)gCrush_space;
    if (pipe_model_mash == NULL) {
        return;
    }
    size = pModel->nvertices * sizeof(tCompressed_vector3) + sizeof(tU32);
    if (size > CRUSH_SPACE_SIZE) {
        FatalError(kFatalError_ChunkIsTooLargeToPipe);
    }
    *(tU32*)pipe_model_mash = PipeHandle((uintptr_t)pModel);
    ARCompressModelMash((tCompressed_vector3*)((tU8*)pipe_model_mash + sizeof(tU32)), pModel, pMash);
    ARAddDataToSession(ePipe_model_mash, (uintptr_t)-1, pipe_model_mash, (tU32)size);
}

// FUNCTION: CARMA2_HW 0x004c7940
void C2_HOOK_FASTCALL AddRepulseRayToPipingSession(int pIndex, br_vector3* pOrigin, br_vector3* pVictim, tU32 pTime) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, origin, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, origin, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, victim, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, victim, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, time, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, time, 0x4);

    ARAddVariedDataToSession(ePipe_chunk_repulse_ray, (uintptr_t)pIndex, 3,
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, origin), PipeHandle((uintptr_t)pOrigin),
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, victim), PipeHandle((uintptr_t)pVictim),
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, time), pTime);
}

// AddNapalmBoltToPipingSession

// PipeSingleCrush

// FUNCTION: CARMA2_HW 0x004c7e70
void C2_HOOK_FASTCALL AddNapalmBoltToPipingSession(int pIndex, tPedestrian* pPed, br_vector3* pPositions) {

    ARAddVariedDataToSession(ePipe_chunk_burning_ped, pIndex, 2,
        SIZE_OFFSET_PIPING(tPipe_burning_ped, ped), PipeHandle((uintptr_t)pPed),
        SIZE_OFFSET_PIPING(tPipe_burning_ped, positions), pPositions);
}

// FUNCTION: CARMA2_HW 0x004c8090
void C2_HOOK_FASTCALL PipeSingleScreenWobble(int pWobble_x, int pWobble_y) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_screen_wobble, wobble_x, 0x1);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_screen_wobble, wobble_y, 0x1);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_screen_wobble, wobble_y, 0x1);

    ARDoSingleVariedSession(ePipe_chunk_screen_wobble, 0, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_screen_wobble, wobble_x), pWobble_x,
        SIZE_OFFSET_PIPING(tPipe_chunk_screen_wobble, wobble_y), pWobble_y);
}

// FUNCTION: CARMA2_HW 0x004c80b0
void C2_HOOK_FASTCALL PipeSingleGrooveStop(int pGroove_index, br_matrix34* pMatrix, int pPath_interrupt, int pObject_interrupt, float pPath_resumption, float pObject_resumption) {

    gUNK_0069410c = *(tU32*)&pPath_resumption;
    ARDoSingleVariedSession(0xd, pGroove_index, 5,
        4, 0, pObject_interrupt,
        4, 4, pObject_interrupt,
        4, 8, *(tU32*)&pPath_resumption,
        4, 0xc, *(tU32*)&pPath_resumption,
        0x30, 0x10, pMatrix);
}

// FUNCTION: CARMA2_HW 0x004c80f0
void C2_HOOK_FASTCALL PipeSingleNonCar(uintptr_t pId, br_actor* pActor) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_non_car, actor, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_non_car, matrix, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_non_car, matrix, 0x30);

    ARDoSingleVariedSession(ePipe_chunk_non_car, pId, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_non_car, actor), PipeHandle((uintptr_t)pActor),
        SIZE_OFFSET_PIPING(tPipe_chunk_non_car, matrix), &pActor->t.t.mat);
}

// FUNCTION: CARMA2_HW 0x004c82e0
void C2_HOOK_FASTCALL PipeSingleOilSpill(int pIndex, br_matrix34* pMat, br_scalar pFull_size, br_scalar pGrow_rate, tU32 pSpill_time, tU32 pStop_time, tCar_spec* pCar, br_vector3* pOriginal_pos, br_pixelmap* pPixelmap) {
    (void)pGrow_rate;
    *(volatile float*)&gUNK_0069410c = pFull_size;
    ARDoSingleVariedSession(0x10, pIndex, 8,
        0x30, 0, pMat,
        4, 0x30, *(tU32*)&gUNK_0069410c,
        4, 0x34, *(tU32*)&gUNK_0069410c,
        4, 0x38, pSpill_time,
        4, 0x3c, pStop_time,
        4, 0x40, (uintptr_t)PipeHandle((uintptr_t)pCar),
        0xc, 0x44, pOriginal_pos,
        4, 0x50, (uintptr_t)PipeHandle((uintptr_t)pPixelmap));
}

// PipeSingleOilSpill

// FUNCTION: CARMA2_HW 0x004c8340
void C2_HOOK_FASTCALL PipeSingleFrameFinish(void) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_frame_finish, time, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_frame_finish, time, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_frame_finish, 0, 1,
        SIZE_OFFSET_PIPING(tPipe_chunk_frame_finish, time), GetTotalTime());
}

// FUNCTION: CARMA2_HW 0x004c83f0
void C2_HOOK_FASTCALL PipeSingleGraphicalWheelStuff(tCar_spec* pCar) {

    ARDoSingleVariedSession(ePipe_chunk_single_graphical_wheel_stuff, (tU16)pCar->car_ID, 5,
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, steering_angle), (int)(pCar->steering_angle * (32767.0 / 60.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, lf_sus_position), (int)(pCar->lf_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, rf_sus_position), (int)(pCar->rf_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, lr_sus_position), (int)(pCar->lr_sus_position * 127.f * (20.0 / 3.0)),
        SIZE_OFFSET_PIPING(tPipe_single_graphical_wheel_stuff, rr_sus_position), (int)(pCar->rr_sus_position * 127.f * (20.0 / 3.0)));
}

// FUNCTION: CARMA2_HW 0x004c84a0
void C2_HOOK_FASTCALL PipeSingleSound(tS3_outlet* pOutlet, int pSound, tS3_volume pL_volume, tS3_volume pR_volume, int pPitch, const br_vector3* pPosition) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, pitch, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, position, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, position, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, outlet, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, outlet, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_shunk_single_sound, volume, 0x12);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_shunk_single_sound, volume, 0x2);

    if (!gAction_replay_mode && gProgram_state.racing) {
        if (pPosition == NULL) {
            pPosition = &gZero_vector__smash;
        }
        ARDoSingleVariedSession(ePipe_chunk_single_sound, pSound, 4,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, pitch), pPitch,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, position), pPosition,
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, outlet), GetIndexFromOutlet(pOutlet),
            SIZE_OFFSET_PIPING(tPipe_shunk_single_sound, volume), (pR_volume << 8) + pL_volume);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004c8500
void C2_HOOK_FASTCALL FUN_004c8500(uintptr_t pOwner, const br_vector3* pVector) {
    br_vector3 vector;

    vector = *pVector;
    ARDoSingleSession(7, pOwner, &vector, sizeof(vector));
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004c8530
void C2_HOOK_FASTCALL PipeSingleSpecial(tSpecial_type pType) {
    ARDoSingleVariedSession(ePipe_chunk_special, pType, 0);
}

// FUNCTION: CARMA2_HW 0x004c8540
void C2_HOOK_FASTCALL PipeSingleCarIncident(tCar_spec* pCar, br_vector3* pPosition, float pForce) {

    gUNK_0069410c = *(tU32*)&pForce;
    ARDoSingleVariedSession(ePipe_chunk_ped_incident, 1, 3,
        4, 0, *(tU32*)&pForce,
        2, 4, (tU16)pCar->car_ID,
        0xc, 8, pPosition);
}

// FUNCTION: CARMA2_HW 0x004c8580
void C2_HOOK_FASTCALL PipeSinglePedIncident(tPedestrian* pPed, br_actor* pActor) {

    gUNK_0069410c = 0;
    ARDoSingleVariedSession(ePipe_chunk_ped_incident, 0, 3,
        4, 0, gUNK_0069410c,
        4, 4, PipeHandle((uintptr_t)pPed),
        4, 8, PipeHandle((uintptr_t)pActor));
}

// PipeSingleWallIncident

// FUNCTION: CARMA2_HW 0x004c85b0
void C2_HOOK_FASTCALL PipeSingleWallIncident(br_vector3* pPosition, float pForce) {
}

// FUNCTION: CARMA2_HW 0x004c85c0
void C2_HOOK_FASTCALL PipeSingleProxRay(int pRay_index, tCar_spec* pCar, tU16 pPed_index, tU32 pTime) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, ped_index, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, ped_index, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, car_ID, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, car_ID, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_prox_ray, time, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_prox_ray, time, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_prox_ray, pRay_index, 3,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, ped_index), (tU16)pPed_index,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, car_ID), (tU16)pCar->car_ID,
        SIZE_OFFSET_PIPING(tPipe_chunk_prox_ray, time), pTime);
}

// FUNCTION: CARMA2_HW 0x004c8600
void C2_HOOK_FASTCALL PipeSingleSkidAdjustment(int pSkid_num, br_matrix34* pMatrix, br_material* pMaterial) {

    ARDoSingleVariedSession(0x16, pSkid_num, 2,
        0x30, 0, pMatrix,
        4, 0x30, PipeHandle((uintptr_t)pMaterial));
}

// FUNCTION: CARMA2_HW 0x004c8620
void C2_HOOK_FASTCALL PipeSingleFlap(br_actor* pActor, br_angle pAngle) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_flap, actor, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_flap, angle, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_flap, angle, 0x2);

    ARDoSingleVariedSession(ePipe_chunk_flap, (uintptr_t)pActor, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_flap, actor), PipeHandle((uintptr_t)pActor),
        SIZE_OFFSET_PIPING(tPipe_chunk_flap, angle), pAngle);
}

// PipeSingleRelink

// FUNCTION: CARMA2_HW 0x004c86d0
void C2_HOOK_FASTCALL PipeSingleIdentity(br_actor* pActor) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_identity, actor, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_identity, (uintptr_t)pActor, 1,
        SIZE_OFFSET_PIPING(tPipe_chunk_identity, actor), PipeHandle((uintptr_t)pActor));
}

// PipeSingleSplitWeld

// PipeSingleShrapnelShower

// FUNCTION: CARMA2_HW 0x004c8920
void C2_HOOK_FASTCALL PipeSingleExplosion(int pIndex, const tExplosion* pData) {
#ifdef REC2_MATCHING
    C2_HOOK_BUG_ON(sizeof(tExplosion) != 120);

    ARDoSingleVariedSession(ePipe_chunk_explosion, (uintptr_t)pIndex, 1, sizeof(tExplosion), 0, pData);
#else
    /* tExplosion holds pointers: store the 32-bit pipe layout (0x78 bytes) with handles instead of the raw struct */
    tPipe_explosion packed;
    int i;

    packed.start = pData->start;
    packed.period = pData->period;
    packed.field_0x8 = (tU8)pData->field_0x8;
    packed.count_frames = (tU8)pData->count_frames;
    packed.finished = pData->finished;
    packed.field_0xb = 0;
    packed.collision_actor = PipeHandle((uintptr_t)pData->collision_actor);
    packed.actor = PipeHandle((uintptr_t)pData->actor);
    packed.field_0x14 = pData->field_0x14;
    packed.angle = pData->angle;
    packed.padding[0] = 0;
    packed.padding[1] = 0;
    packed.field_0x1c = pData->field_0x1c;
    for (i = 0; i < 10; i++) {
        packed.frames[i].opacity = pData->frames[i].opacity;
        packed.frames[i].map = PipeHandle((uintptr_t)pData->frames[i].map);
    }
    ARDoSingleVariedSession(ePipe_chunk_explosion, (uintptr_t)pIndex, 1, sizeof(packed), 0, &packed);
#endif
}

// AddCarActorTransformationToSession

// FUNCTION: CARMA2_HW 0x004c8960
void C2_HOOK_FASTCALL PipeSingleSmashModelChange(br_actor* pActor, br_model* pOld_model, br_model* pNew_model) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smash_model_change, old_model, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smash_model_change, new_model, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_smash_model_change, new_model, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_smash_model_change, (uintptr_t)pActor, 2,
        SIZE_OFFSET_PIPING(tPipe_chunk_smash_model_change, old_model), PipeHandle((uintptr_t)pOld_model),
        SIZE_OFFSET_PIPING(tPipe_chunk_smash_model_change, new_model), PipeHandle((uintptr_t)pNew_model));
}

// PARTIAL 59.74%: PipeSingleSmashRemoveFaces - code identical except ebx/ebp ownership: original keeps crush_space in ebp and size in ebx, MSVC 11 picks the opposite (declaration and statement order do not change it)
// FUNCTION: CARMA2_HW 0x004c8980
void C2_HOOK_FASTCALL PipeSingleSmashRemoveFaces(br_model* pModel, int pCount, const void* pFaces, br_material* pMaterial) {
    tU32 size;
    undefined4* crush_space;

    crush_space = gCrush_space;
    if (crush_space == NULL) {
        return;
    }
    size = (tU32)pCount * 8u;
    crush_space[1] = pCount;
    crush_space[0] = PipeHandle((uintptr_t)pMaterial);
    memcpy(crush_space + 2, pFaces, size);
    size += 8;
    if (size > CRUSH_SPACE_SIZE) {
        FatalError(kFatalError_ChunkIsTooLargeToPipe);
    }
    ARDoSingleSession(34, (uintptr_t)pModel, crush_space, size);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004c89f0
void C2_HOOK_FASTCALL PipeSingleSmashDecal(uintptr_t pOwner) {

    ARDoSingleSession(0x23, pOwner, &gZero_vector__smash, sizeof(gZero_vector__smash.v[0]));
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// PipeSingleSmashDecal

// FUNCTION: CARMA2_HW 0x004c8a10
void C2_HOOK_FASTCALL PipeSingleSmashTextureChange(tCar_spec* pCar_spec, br_material* pMaterial, br_pixelmap* pTexture) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_smash_texture_change, car_spec, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture1, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_smash_texture_change, texture1, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture2, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_smash_texture_change, texture2, 0x4);

    ARDoSingleVariedSession(ePipe_smash_texture_change, (uintptr_t)pMaterial, 3,
        SIZE_OFFSET_PIPING(tPipe_smash_texture_change, car_spec), PipeHandle((uintptr_t)pCar_spec),
        SIZE_OFFSET_PIPING(tPipe_smash_texture_change, texture1), PipeHandle((uintptr_t)pMaterial->colour_map),
        SIZE_OFFSET_PIPING(tPipe_smash_texture_change, texture2), PipeHandle((uintptr_t)pTexture));
}

// FUNCTION: CARMA2_HW 0x004c8a40
void C2_HOOK_FASTCALL PipeSingleRepulseRay(int pIndex, br_vector3* pOrigin, br_vector3* pVictim, tU32 pTime) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, origin, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, origin, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, victim, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, victim, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_repulse_ray, time, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_repulse_ray, time, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_repulse_ray, (uintptr_t)pIndex, 3,
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, origin), PipeHandle((uintptr_t)pOrigin),
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, victim), PipeHandle((uintptr_t)pVictim),
        SIZE_OFFSET_PIPING(tPipe_chunk_repulse_ray, time), pTime);
}

// FUNCTION: CARMA2_HW 0x004c8a90
void C2_HOOK_FASTCALL PipeSinglePedStatus(const tPedestrian* pPed, tS8 pArg2, tS8 pArg3, tS8 pArg4, tS8 pArg5, tS8 pArg6, tS8 pArg7, tS8 pArg8, tS8 pArg9, const br_vector3* pArg10, const br_vector3* pArg11, const br_matrix34* pArg12) {

    ARDoSingleVariedSession(ePipe_chunk_single_ped_status, (uintptr_t)pPed, 11,
        1, 0, pArg2,
        1, 1, pArg3,
        1, 2, pArg4,
        1, 3, pArg5,
        1, 4, pArg6,
        1, 5, pArg7,
        1, 6, pArg8,
        1, 7, pArg9,
        12, 8, pArg10,
        12, 20, pArg11,
        48, 32, pArg12);
}

// FUNCTION: CARMA2_HW 0x004c8b10
void C2_HOOK_FASTCALL PipeSinglePedDir(int pId, const br_vector3* pDir) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_ped_dir_data, direction, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_ped_dir_data, direction, 0xc);

    ARDoSingleVariedSession(ePipe_chunk_ped_dir, (uintptr_t)pId, 1,
        SIZE_OFFSET_PIPING(tPipe_ped_dir_data, direction),       pDir);
}

// PipeSinglePedMove

// FUNCTION: CARMA2_HW 0x004c8bd0
void C2_HOOK_FASTCALL PipeSinglePedPhysics(int pId, br_matrix34* pMat) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_ped_physics_data, matrix, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_ped_physics_data, matrix, 0x30);

    ARDoSingleVariedSession(ePipe_chunk_ped_physics, (uintptr_t)pId, 1,
        SIZE_OFFSET_PIPING(tPipe_ped_physics_data, matrix),       pMat);
}

// PipeSinglePedDismember

// FUNCTION: CARMA2_HW 0x004c8c30
void C2_HOOK_FASTCALL PipeSinglePedFPChange(tPedestrian* pPed, float pValue, float pUnused) {

    gUNK_0069410c = *(tU32*)&pValue;
    /* chunk type 45 (0x2d): no tPipe_chunk_type constant yet (adding enum constants to rec2_types.h shifts codegen elsewhere) */
    ARDoSingleVariedSession(45, (uintptr_t)pPed, 2,
        4, 0, *(tU32*)&pValue,
        4, 4, *(tU32*)&pValue);
}

// FUNCTION: CARMA2_HW 0x004c8c60
void C2_HOOK_FASTCALL PipeSinglePedPos(const tPedestrian* pPed, const br_vector3* pPos, const br_vector3 *pVelocity) {

    ARDoSingleVariedSession(ePipe_chunk_single_ped_pos, (uintptr_t)pPed, 2,
        SIZE_OFFSET_PIPING(tPipe_single_ped_pos, p), pPos,
        SIZE_OFFSET_PIPING(tPipe_single_ped_pos, v), pVelocity);
}

// FUNCTION: CARMA2_HW 0x004c8c80
void C2_HOOK_FASTCALL PipeSinglePedModelChange(tPedestrian* pPed, undefined4 pArg2, br_model* pModel, undefined4 pArg4, undefined4 pArg5, undefined4 pArg6) {

    ARDoSingleVariedSession(ePipe_chunk_single_ped_model_change, (uintptr_t)pPed, 5,
        SIZE_OFFSET_PIPING(tPipe_single_ped_model_change, field_0x0), pArg2,
        SIZE_OFFSET_PIPING(tPipe_single_ped_model_change, model), PipeHandle((uintptr_t)pModel),
        SIZE_OFFSET_PIPING(tPipe_single_ped_model_change, field_0x2), pArg4,
        SIZE_OFFSET_PIPING(tPipe_single_ped_model_change, field_0x6), pArg5,
        SIZE_OFFSET_PIPING(tPipe_single_ped_model_change, field_0x4), pArg6);
}

// FUNCTION: CARMA2_HW 0x004c8cc0
// FUNCTION: CARMA2_SW 0x004c53f0
void C2_HOOK_FASTCALL PipeSinglePHILObject(tPhysics_object* pObject) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_phil_object, matrix, 0x30);

    ARDoSingleVariedSession(ePipe_chunk_phil_object, (uintptr_t)pObject, 1,
        SIZE_OFFSET_PIPING(tPipe_phil_object, matrix), &pObject->actor->t.t.mat);
}

// FUNCTION: CARMA2_HW 0x004c8ce0
void C2_HOOK_FASTCALL PipeSingleGibShower(uintptr_t pId, undefined4 pArg2, undefined4 pArg3, undefined4 pArg4, undefined4 pArg5, br_vector3* pArg6, br_vector3* pArg7, br_vector3* pArg8) {

    gUNK_0069410c = pArg4;
    ARDoSingleVariedSession(0x31, pId, 7,
        4, 8, pArg2,
        4, 4, pArg3,
        4, 0xc, gUNK_0069410c,
        4, 0, pArg5,
        0xc, 0x10, pArg6,
        0xc, 0x1c, pArg7,
        0xc, 0x28, pArg8);
}

// PipeSingleBloodSpurt

// FUNCTION: CARMA2_HW 0x004c8d80
void C2_HOOK_FASTCALL PipeSingleGrooveOnOff(int pOn, br_actor* pActor, int pBlock_flags) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_single_groove_on_of, enable, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_single_groove_on_of, block_flags, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_single_groove_on_of, block_flags, 0x4);

    ARDoSingleVariedSession(ePipe_single_groove_on_off, (uintptr_t)pActor, 2,
        SIZE_OFFSET_PIPING(tPipe_single_groove_on_of, enable), pOn,
        SIZE_OFFSET_PIPING(tPipe_single_groove_on_of, block_flags), pBlock_flags);
}

// PipeSinglePowerupGot

// PipeSinglePowerupLose

// FUNCTION: CARMA2_HW 0x004c8de0
void C2_HOOK_FASTCALL PipeSingleFunkEnable(int pIndex, tU16 pFlags) {

    ARDoSingleVariedSession(ePipe_funk_enable, (uintptr_t)pIndex, 1,
        SIZE_OFFSET_PIPING(tPipe_funk_enable, flags), pFlags);
}

// FUNCTION: CARMA2_HW 0x004c8e10
void C2_HOOK_FASTCALL PipeSingleVanishedDismembered(const tPedestrian* pPed, undefined4 pArg2, undefined4 pArg3) {

    ARDoSingleVariedSession(ePipe_chunk_single_vanished_dismembered, (uintptr_t)pPed, 2,
        4, 0, pArg2,
        4, 4, pArg3);
}

// FUNCTION: CARMA2_HW 0x004c8e30
void C2_HOOK_FASTCALL PipeSingleDSModel(int pKind, void* pThing) {

    /* pKind 0: pThing is a tCar_spec*, 1: a br_model* */
    ARDoSingleVariedSession(ePipe_single_ds_model, (uintptr_t)pThing, 1,
        2, 0, pKind);
}

// FUNCTION: CARMA2_HW 0x004c8e50
void C2_HOOK_FASTCALL PipeSinglePedDiagnostic(tPedestrian* pPed) {

    ARDoSingleVariedSession(0x39, (uintptr_t)pPed, 3,
        sizeof(tPedestrian), 0, pPed,
        sizeof(tPed_character_instance), sizeof(tPedestrian), pPed->character,
        sizeof(tPed_cache_006944c0), sizeof(tPedestrian) + sizeof(tPed_character_instance), pPed->field_0x0c);
}

// FUNCTION: CARMA2_HW 0x004c8e80
void C2_HOOK_FASTCALL PipeSingleVector3(br_vector3* pDest, br_vector3* pValue) {
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_single_vector, vector, 0xc);

    ARDoSingleVariedSession(ePipe_single_vector3, (uintptr_t)pDest, 1,
        SIZE_OFFSET_PIPING(tPipe_single_vector, vector), pValue);
}

// FUNCTION: CARMA2_HW 0x004c8ea0
void C2_HOOK_FASTCALL PipeSingleDroneRender(tDrone_spec* pDrone_spec, int pRender) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_drone_render, render, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_drone_render, render, 0x2);

    ARDoSingleVariedSession(ePipe_chunk_drone_render, pDrone_spec->id, 1,
        SIZE_OFFSET_PIPING(tPipe_drone_render, render),         pRender);
}

// FUNCTION: CARMA2_HW 0x004c8ec0
void C2_HOOK_FASTCALL PipeSingleDroneCornerPos(tDrone_spec* pDrone, tU16 pField_0x48, tU16 pField_0x74, tU16 pField_0x70, tCompressed_matrix34* pMatrix) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_drone_corner_pos, field_0x48, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_drone_corner_pos, field_0x48, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_drone_corner_pos, field_0x74, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_drone_corner_pos, field_0x74, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_drone_corner_pos, field_0x70, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_drone_corner_pos, field_0x70, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_drone_corner_pos, matrix, 0x6);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_drone_corner_pos, matrix, 0x18);

    ARDoSingleVariedSession(ePipe_chunk_drone_corner_pos, pDrone->id, 7,
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, field_0x48),         pField_0x48,
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, field_0x74),         pField_0x74,
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, field_0x70),         pField_0x70,
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, matrix.m[0]),        &pMatrix->m[0],
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, matrix.m[1]),        &pMatrix->m[1],
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, matrix.m[2]),        &pMatrix->m[2],
        SIZE_OFFSET_PIPING(tPipe_drone_corner_pos, matrix.m[3]),        &pMatrix->m[3]);
}

// FUNCTION: CARMA2_HW 0x004c8f30
void C2_HOOK_FASTCALL PipeSingleDroneStraightPos(tDrone_spec* pDrone, undefined4 pParam1, tU16 pParam2, tU16 pParam3) {

    // FIXME: is this a bug, or is pParam2 intentionally ignored?
    ARDoSingleVariedSession(ePipe_chunk_single_drone_straight_pos, pDrone->id, 3,
        SIZE_OFFSET_PIPING(tPipe_single_drone_straight_pos, field_0x0), pParam1,
        SIZE_OFFSET_PIPING(tPipe_single_drone_straight_pos, field_0x4), pParam3,
        SIZE_OFFSET_PIPING(tPipe_single_drone_straight_pos, field_0x6), pParam3);
}

// FUNCTION: CARMA2_HW 0x004c8f90
void C2_HOOK_FASTCALL PipeSinglePowerupRespawn(br_actor* pActor, int pPowerup_id) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_powerup_respawn, index, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_powerup_respawn, index, 0x4);

    ARDoSingleVariedSession(ePipe_chunk_powerup_respawn, (uintptr_t)pActor, 1,
        SIZE_OFFSET_PIPING(tPipe_chunk_powerup_respawn, index), pPowerup_id);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// , verified against the original disassembly
// FUNCTION: CARMA2_HW 0x004c8fb0
void C2_HOOK_FASTCALL PipeSingleShitMine(br_actor* pActor) {

    ARDoSingleVariedSession(0x42, (uintptr_t)pActor, 1,
        0x30, 0, (uintptr_t)&pActor->t.t.mat);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// PipeSingleShitMine

// FUNCTION: CARMA2_HW 0x004c8fd0
void C2_HOOK_FASTCALL PipeSingleEndShitMine(br_actor* pActor) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_end_shit_mine, m, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_chunk_end_shit_mine, m, 0x30);

    ARDoSingleVariedSession(ePipe_chunk_end_shit_mine, (uintptr_t)pActor, 1,
        SIZE_OFFSET_PIPING(tPipe_chunk_end_shit_mine, m), &pActor->t.t.mat);
}

// FUNCTION: CARMA2_HW 0x004c8ff0
void C2_HOOK_FASTCALL PipeSingleTransformType(br_actor* pActor, tS16 pTransform_type) {
    tU16 type_from = pActor->t.type;

    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_single_transform_type, type_from, 0x1);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_single_transform_type, type_to, 0x1);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tPipe_single_transform_type, type_to, 0x1);

    ARDoSingleVariedSession(ePipe_single_transform_type, (uintptr_t)pActor, 2,
        SIZE_OFFSET_PIPING(tPipe_single_transform_type, type_from), type_from,
        SIZE_OFFSET_PIPING(tPipe_single_transform_type, type_to), (tU16)pTransform_type);
}

// FUNCTION: CARMA2_HW 0x004c9020
void C2_HOOK_FASTCALL PipeSingleOppoRenderage(tOpponent_spec *pOpponent_spec, int pEnable) {

    ARDoSingleVariedSession(ePipe_chunk_single_oppo_renderage, (uintptr_t)pOpponent_spec, 1,
        SIZE_OFFSET_PIPING(tPipe_single_oppo_renderage, enable), pEnable);
}
// FUNCTION: CARMA2_HW 0x004c9040
void C2_HOOK_FASTCALL ApplyCrush(tPipe_chunk** pChunk) {
    tPipe_chunk_crush* chunk = (tPipe_chunk_crush*)*pChunk;

    return ARApplyCrush((br_model*)PipeHandleValue(chunk->field_0x4), &chunk->field_0x8[0], &chunk->field_0x8[6]);
}

// FUNCTION: CARMA2_HW 0x004c9060
void C2_HOOK_FASTCALL ApplySmudge(tPipe_chunk** pChunk) {

    return DoSmudge(pChunk, 1);
}

// FUNCTION: CARMA2_HW 0x004c9070
void C2_HOOK_FASTCALL DoSmudge(tPipe_chunk** pChunk, int pScale) {
    tCar_spec* car;
    tU8* a;
    tU32 code;
    int i;
    tU8* esi;

    code = *(tU32*)*pChunk;
    if ((code & 0xffffff00) == 0) {
        car = &gProgram_state.current_car;
    } else {
        car = GetCarSpec(code >> 8, code & 0xff);
    }
    a = (tU8*)car->car_actor;
    i = 0;
    if (*(tU16*)((tU8*)*pChunk + 4) <= 0) {
        return;
    }
    esi = *(tU8**)(a + 0x18);
    do {
        tU32* colors = *(tU32**)(*(tU8**)(*(tU8**)(esi + 0x4c) + 0x18) + 0x14);
        tU16 idx = *(tU16*)((tU8*)*pChunk + i * 4 + 0xc);
        tS8 bright = (tS8)((tS8)*(tU8*)((tU8*)*pChunk + i * 4 + 0xe) * (tS8)pScale);
        tU32 alpha24 = ((tU32)(tU8)bright) << 24;
        tU32 c = colors[idx];

        colors[idx] = ((c & 0xff000000) + alpha24) & 0xff000000;
        if (*(tU8*)(esi + 0x20) & 0x80) {
            tU8* q = *(tU8**)(esi + 0x4c);
            tU8* w = *(tU8**)(q + 0x18);
            tU32* colors2 = (tU32*)(*(tU8**)(w + 0x14));
            tU16* idx2 = (tU16*)(*(tU8**)(w + 0x18));
            tU8 dl = (tU8)(colors2[idx] >> 24) + (tU8)bright;
            tU8* arr = *(tU8**)(esi + 8);
            tU16 ix = idx2[idx];

            arr[(tU32)ix * 40 + 0x14] = dl;
        }
        i++;
    } while (i < *(tU16*)((tU8*)*pChunk + 4));
}

// FUNCTION: CARMA2_HW 0x004c9140
void C2_HOOK_FASTCALL ApplySpark(tPipe_chunk** pChunk) {
    tPipe_chunk_spark_replay* chunk = (tPipe_chunk_spark_replay*)*pChunk;

    return AdjustSpark(chunk->field_0x0, &chunk->field_0x4[0], &chunk->field_0x4[0xc]);
}

// FUNCTION: CARMA2_HW 0x004c9160
void C2_HOOK_FASTCALL ApplyShrapnel(tPipe_chunk** pChunk) {
    tPipe_chunk_shrapnel_replay* chunk = (tPipe_chunk_shrapnel_replay*)*pChunk;

    return AdjustShrapnel(chunk->field_0x0, &chunk->field_0x4[0], chunk->field_0x10, chunk->field_0x14);
}

// FUNCTION: CARMA2_HW 0x004c9180
// FUNCTION: CARMA2_SW 0x004c58b0
void C2_HOOK_FASTCALL ApplyScreenWobble(tPipe_chunk** pChunk) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_screen_wobble, wobble_y, 0x1);

    SetScreenWobble(((tPipe_chunk_screen_wobble*)(*pChunk)->data.raw_data)->wobble_x,
        ((tPipe_chunk_screen_wobble*)(*pChunk)->data.raw_data)->wobble_y);
}

// FUNCTION: CARMA2_HW 0x004c9190
void C2_HOOK_FASTCALL ApplyGrooveStop(tPipe_chunk** pChunk) {
    tPipe_chunk_groove_stop* chunk = (tPipe_chunk_groove_stop*)*pChunk;

#ifdef REC2_MATCHING
    /* the original passes the raw ints as arguments */
    ((void (C2_HOOK_FASTCALL*)(int, br_vector3*, int, int, int, int))(void*)SetGrooveInterrupt)(chunk->field_0x0, &chunk->field_0x14, chunk->field_0x4, chunk->field_0x8, chunk->field_0xc, chunk->field_0x10);
#else
    SetGrooveInterrupt(chunk->field_0x0, (const br_matrix34*)&chunk->field_0x14, (tInterrupt_status)chunk->field_0x4, (tInterrupt_status)chunk->field_0x8, *(float*)&chunk->field_0xc, *(float*)&chunk->field_0x10);
#endif
}

// FUNCTION: CARMA2_HW 0x004c91b0
// FUNCTION: CARMA2_SW 0x004c58e0
void C2_HOOK_FASTCALL ApplyNonCar(tPipe_chunk** pChunk) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_non_car, matrix, 0x4);

    AdjustNonCar((br_actor*)PipeHandleValue((*pChunk)->data.non_car.actor), &(*pChunk)->data.non_car.matrix);
}


// FUNCTION: CARMA2_HW 0x004c91c0
void C2_HOOK_FASTCALL ApplySmoke(tPipe_chunk** pChunk) {
    tPipe_chunk_smoke* chunk = (tPipe_chunk_smoke*)(*pChunk)->data.raw_data;
    br_vector3 pos;
    br_scalar radius;
    br_scalar strength;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, pos, 0x0);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, radius, 0x6);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, strength, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke, type, 0x9);

    pos.v[0] = chunk->pos.v[0] * 0.00125;
    pos.v[1] = chunk->pos.v[1] * 0.00125;
    pos.v[2] = chunk->pos.v[2] * 0.00125;
    pos.v[0] += gProgram_state.current_car.car_master_actor->t.t.translate.t.v[0];
    pos.v[1] += gProgram_state.current_car.car_master_actor->t.t.translate.t.v[1];
    pos.v[2] += gProgram_state.current_car.car_master_actor->t.t.translate.t.v[2];

    radius = chunk->radius * 0.0009765625f;
    strength = chunk->strength * 0.00390625f;
    AdjustSmoke((*pChunk)->subject_index, chunk->type, &pos, radius, strength);
}

// FUNCTION: CARMA2_HW 0x004c9280
void C2_HOOK_FASTCALL ApplySmokeColumn(tPipe_chunk** pChunk) {
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk, data, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smoke_column, vertex, 0x10);

    tSmoke_column_core core;
    const tPipe_chunk_smoke_column* data = (const tPipe_chunk_smoke_column*)(*pChunk)->data.raw_data;

    core.field_0x0 = data->core.field_0x0;
    core.car = (tCar_spec*)PipeHandleValue(data->core.car);
    core.collision_info = (tPhysics_object*)PipeHandleValue(data->core.collision_info);
    core.car_actor = (br_actor*)PipeHandleValue(data->core.car_actor);
    AdjustSmokeColumn((*pChunk)->subject_index & 0x3fff,
        &core,
        data->vertex,
        (*pChunk)->subject_index >> 14);
}

// FUNCTION: CARMA2_HW 0x004c92a0
void C2_HOOK_FASTCALL ApplyFlame(tPipe_chunk** pChunk) {
    tU8* chunk = (tU8*)*pChunk;

    return AdjustFlame(*(int*)(chunk + 0), (int)(tS16)*(tU16*)(chunk + 4), *(float*)(chunk + 8), *(float*)(chunk + 0xc), *(float*)(chunk + 0x10), *(float*)(chunk + 0x10));
}

// FUNCTION: CARMA2_HW 0x004c92d0
void C2_HOOK_FASTCALL ApplySplash(tPipe_chunk** pChunk) {
    ((tReplay_splash_effect*)PipeHandleValue(((tPipe_chunk_splash*)*pChunk)->pOwner))->size = ((tPipe_chunk_splash*)*pChunk)->v[0];
    ((tReplay_splash_effect*)PipeHandleValue(((tPipe_chunk_splash*)*pChunk)->pOwner))->x = ((tPipe_chunk_splash*)*pChunk)->v[1];
    ((tReplay_splash_effect*)PipeHandleValue(((tPipe_chunk_splash*)*pChunk)->pOwner))->y = ((tPipe_chunk_splash*)*pChunk)->v[2];
    ((tReplay_splash_effect*)PipeHandleValue(((tPipe_chunk_splash*)*pChunk)->pOwner))->z = ((tPipe_chunk_splash*)*pChunk)->v[3];
}

// FUNCTION: CARMA2_HW 0x004c9310
void C2_HOOK_FASTCALL ApplyExtendedSplash(tPipe_chunk** pChunk) {
    tPipe_chunk_extended_splash* chunk = (tPipe_chunk_extended_splash*)*pChunk;

    return AdjustSplashReplay((void*)PipeHandleValue((tU32)chunk->field_0x0), (tU8)chunk->field_0x4, chunk->field_0x8, &chunk->field_0xc, &chunk->field_0x18);
}

// FUNCTION: CARMA2_HW 0x004c9330
void C2_HOOK_FASTCALL ApplyOilSpill(tPipe_chunk** pChunk) {
    tPipe_chunk_oil_spill* chunk = (tPipe_chunk_oil_spill*)*pChunk;

#ifdef REC2_MATCHING
    /* the original passes the raw ints as arguments */
    ((void (C2_HOOK_FASTCALL*)(int, br_matrix34*, int, int, int, int, int, br_vector3*, int))(void*)AdjustOilSpill)(chunk->field_0x0, (br_matrix34*)&chunk->field_0x4, chunk->field_0x34, chunk->field_0x38, chunk->field_0x3c, 0, chunk->field_0x44, &chunk->field_0x48, chunk->field_0x54);
#else
    AdjustOilSpill(chunk->field_0x0, (br_matrix34*)&chunk->field_0x4, *(float*)&chunk->field_0x34, *(float*)&chunk->field_0x38, chunk->field_0x3c, 0, (tCar_spec*)PipeHandleValue(chunk->field_0x44), &chunk->field_0x48, (br_pixelmap*)PipeHandleValue(chunk->field_0x54));
#endif
}

// FUNCTION: CARMA2_HW 0x004c9360
void C2_HOOK_FASTCALL ApplyFrameBoundary(tPipe_chunk** pChunk) {

    return ApplyTime(((tPipe_chunk_frame_bound*)*pChunk)->field_0x4);
}

// GLOBAL: CARMA2_HW 0x00676918
int gDisable_piped_sounds = 0;

// FUNCTION: CARMA2_HW 0x004c9370
void C2_HOOK_FASTCALL ApplySound(tPipe_chunk** pChunk) {

    if (gDisable_piped_sounds != 0) return;

    if (((tPipe_chunk_sound*)*pChunk)->field_0x16 == 0) {
        DRS3StartSound2(
            GetOutletFromIndex(((tPipe_chunk_sound*)*pChunk)->field_0x14),
            ((tPipe_chunk_sound*)*pChunk)->field_0x0,
            1, -1, -1,
            (int)(fabs(ARGetReplayRate()) * 65536.0),
            0x10000);
        return;
    }

    if (BrVector3LengthSquared((br_vector3*)&((tPipe_chunk_sound*)*pChunk)->field_0x8) == 0.0f) {
        DRS3StartSound2(
            GetOutletFromIndex(((tPipe_chunk_sound*)*pChunk)->field_0x14),
            ((tPipe_chunk_sound*)*pChunk)->field_0x0,
            1,
            ((tPipe_chunk_sound*)*pChunk)->field_0x16 & 0xff,
            (((tPipe_chunk_sound*)*pChunk)->field_0x16 >> 8) & 0xff,
            (int)(fabs(ARGetReplayRate()) * (double)((tPipe_chunk_sound*)*pChunk)->field_0x4),
            0x10000);
    } else {
        DRS3StartSound3D(
            GetOutletFromIndex(((tPipe_chunk_sound*)*pChunk)->field_0x14),
            ((tPipe_chunk_sound*)*pChunk)->field_0x0,
            (br_vector3*)((tU8*)&((tPipe_chunk_sound*)*pChunk)->field_0x8),
            &gZero_vector__smash,
            1,
            ((tPipe_chunk_sound*)*pChunk)->field_0x16,
            (int)(fabs(ARGetReplayRate()) * (double)((tPipe_chunk_sound*)*pChunk)->field_0x4),
            0x10000);
    }
}

// PARTIAL 95.63%: ApplyCar 0x004c9490. Logic, operands and constants match (mat+v copy, TApplyV,
// direction from -m[2] or the normalised v, pos = translate.t + ApplyV(com*0.14492753), speedo = code/468100,
// revs = (flags&0x7ff)*10, gear, frame_collision_flag, field_0x18cc). The 94.65% baseline reloaded
// car->collision_info in the normalise branch; holding it in `collision_info` makes MSVC reuse ecx for the
// length test exactly like the original, but that local also changes the inlined BrVector3Normalise x87
// pattern, so the three multiplies are expanded with a scalar temp: components 0 and 1 then match the
// original (fld mem / fmul st(1) / fstp), component 2 is still folded (fmul mem, no trailing fstp st(0),
// 4 bytes short, which shifts both branch displacements). Remaining post-merge diff: the com_offset
// `fmul [0x58a914]` and the two `lea` address computations are hoisted earlier than the original
// (x87/regalloc scheduling tie-break).
// FUNCTION: CARMA2_HW 0x004c9490
void C2_HOOK_FASTCALL ApplyCar(tPipe_chunk** pChunk) {
    tCar_spec* car;
    br_vector3 com_offset_c;
    br_vector3 com_offset_w;
    tPhysics_object* collision_info;

    if (((*pChunk)->subject_index & 0xffffff00) == 0) {
        car = &gProgram_state.current_car;
    } else {
        car = GetCarSpec((*pChunk)->subject_index >> 8, (*pChunk)->subject_index & 0xff);
    }

    car->car_master_actor->t.t.mat = ((tPipe_car_chunk*)&(*pChunk)->data)->mat;
    car->collision_info->v = ((tPipe_car_chunk*)&(*pChunk)->data)->v;
    BrMatrix34TApplyV(&car->collision_info->velocity_car_space, &car->collision_info->v, &car->car_master_actor->t.t.mat);

    collision_info = car->collision_info;

    if (BrVector3LengthSquared(&collision_info->velocity_car_space) < 0.01) {
        car->direction.v[0] = -car->car_master_actor->t.t.mat.m[2][0];
        car->direction.v[1] = -car->car_master_actor->t.t.mat.m[2][1];
        car->direction.v[2] = -car->car_master_actor->t.t.mat.m[2][2];
    } else {
        br_scalar _scale;
        br_scalar component;
        _scale = BR_LENGTH3(collision_info->v.v[0], collision_info->v.v[1], collision_info->v.v[2]);
        if (_scale > BR_SCALAR_EPSILON * 2) {
            _scale = (br_scalar)(1.0 / _scale);
            component = collision_info->v.v[0];
            component *= _scale;
            car->direction.v[0] = component;
            component = collision_info->v.v[1];
            component *= _scale;
            car->direction.v[1] = component;
            component = collision_info->v.v[2];
            component *= _scale;
            car->direction.v[2] = component;
        } else {
            car->direction.v[0] = 1.0f;
            car->direction.v[1] = 0.0f;
            car->direction.v[2] = 0.0f;
        }
    }

    car->pos = car->car_master_actor->t.t.translate.t;
    com_offset_c.v[0] = car->centre_of_mass_world_scale.v[0] * 0.14492753f;
    com_offset_c.v[1] = car->centre_of_mass_world_scale.v[1] * 0.14492753f;
    com_offset_c.v[2] = car->centre_of_mass_world_scale.v[2] * 0.14492753f;
    BrMatrix34ApplyV(&com_offset_w, &com_offset_c, &car->car_master_actor->t.t.mat);
    BrVector3Accumulate(&car->pos, &com_offset_w);

    car->speedo_speed = (float)((double)(int)((tPipe_car_chunk*)&(*pChunk)->data)->speedo_speed * (1.0 / 468100.0));
    car->revs = (float)((((tPipe_car_chunk*)&(*pChunk)->data)->flags & 0x7ff) * 10);
    *(tS32*)(void*)&car->gear = (((tPipe_car_chunk*)&(*pChunk)->data)->flags >> 12) - 1;
    car->frame_collision_flag = (((tPipe_car_chunk*)&(*pChunk)->data)->flags >> 11) & 1;
    car->field_0x18cc = ((tPipe_car_chunk*)&(*pChunk)->data)->field_0x40;
}

// FUNCTION: CARMA2_HW 0x004c96c0
void C2_HOOK_FASTCALL ApplyGWS(tPipe_chunk** pChunk) {
    tCar_spec* car;
    tU32 code = ((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x0;

    if ((code & 0xffffff00u) == 0) {
        car = &gProgram_state.current_car;
    } else {
        car = GetCarSpec(code >> 8, code & 0xffu);
    }

    car->lf_sus_position = (float)((double)(int)((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x6 * 0.001181102362);
    car->rf_sus_position = (float)((double)(int)((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x7 * 0.001181102362);
    car->lr_sus_position = (float)((double)(int)((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x8 * 0.001181102362);
    car->rr_sus_position = (float)((double)(int)((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x9 * 0.001181102362);
    car->steering_angle = (float)((double)(int)((tPipe_chunk_graphical_wheel_stuff*)*pChunk)->field_0x4 * 0.001831110569);
}

// FUNCTION: CARMA2_HW 0x004c9770
void C2_HOOK_FASTCALL ApplyDamage(tPipe_chunk** pChunk) {
    tCar_spec* car;
    tU32 code = ((tPipe_chunk_damage*)*pChunk)->field_0x0;
    int* p;
    int i;

    if ((code & 0xffffff00u) == 0) {
        car = &gProgram_state.current_car;
    } else {
        car = GetCarSpec(code >> 8, code & 0xffu);
    }

    p = &car->damage_units[0].damage_level;

    for (i = 0; i < 12; i++) {
        *p += ((tPipe_chunk_damage*)*pChunk)->field_0x4[i];
        p = (int*)((tU8*)p + sizeof(tDamage_unit));
    }
}

// FUNCTION: CARMA2_HW 0x004c97c0
void C2_HOOK_FASTCALL ApplySpecial(tPipe_chunk** pChunk) {
    tU32 type = *(tU32*)*pChunk;

    switch (type) {
        case 0:
            if (fabs(ARGetReplayRate()) <= 1.0) {
                return FadePaletteDown();
            }
            return;
        case 1:
            return DoInitialTail();
    }
}

// FUNCTION: CARMA2_HW 0x004c97f0
void C2_HOOK_FASTCALL ApplyProxRay(tPipe_chunk** pChunk) {
    tPipe_chunk_prox_ray_replay* chunk = (tPipe_chunk_prox_ray_replay*)*pChunk;

    return AdjustProxRay(chunk->field_0x0, chunk->field_0x6, chunk->field_0x4, chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9810
void C2_HOOK_FASTCALL ApplySkidAdjustment(tPipe_chunk** pChunk) {
    tPipe_chunk_skid_adjust* chunk = (tPipe_chunk_skid_adjust*)*pChunk;
    AdjustSkid(chunk->skid_num, &chunk->matrix, (br_material*)PipeHandleValue(chunk->material));
}

// FUNCTION: CARMA2_HW 0x004c9830
void C2_HOOK_FASTCALL ApplyFlap(tPipe_chunk** pChunk) {

    return ARApplyFlap((br_actor*)PipeHandleValue(*(tU32*)((tU8*)*pChunk + 4)), *(tU16*)((tU8*)*pChunk + 8));
}

// FUNCTION: CARMA2_HW 0x004c9840
void C2_HOOK_FASTCALL ApplyModelMash(tPipe_chunk** pChunk) {
    tPipe_chunk_model_mash* chunk = (tPipe_chunk_model_mash*)*pChunk;

    return ARApplyModelMash((br_model*)PipeHandleValue(chunk->field_0x4), (tCompressed_vector3*)chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9850
void C2_HOOK_FASTCALL ApplyRelink(tPipe_chunk** pChunk) {
    tPipe_chunk_relink* chunk = (tPipe_chunk_relink*)*pChunk;
    br_actor* actor = (br_actor*)PipeHandleValue(chunk->actor);
    br_actor* parent = (br_actor*)PipeHandleValue(chunk->field_0xc);
    if (actor->parent != NULL) {
        if (parent != NULL) {
            ActorRelink(parent, actor);
        } else {
            BrActorRemove(actor);
        }
    } else {
        if (parent != NULL) {
            BrActorAdd(parent, actor);
        }
    }
}

// FUNCTION: CARMA2_HW 0x004c9890
// FUNCTION: CARMA2_SW 0x004c5fc0
void C2_HOOK_FASTCALL ApplyIdentity(tPipe_chunk** pChunk) {
    tPipe_chunk* chunk;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk, data, 0x4);

    chunk = *pChunk;
    BrMatrix34Identity(&((br_actor*)PipeHandleValue(chunk->data.identity.actor))->t.t.mat);
}

// FUNCTION: CARMA2_HW 0x004c98b0
void C2_HOOK_FASTCALL ApplySplitWeld(tPipe_chunk** pChunk) {
    tU32 fn = *(tU32*)*pChunk;

    if (*(int*)((tU8*)*pChunk + 0x14)) {
        if ((fn & 0xffffff00u) == 0) {
            return ARApplySplitWeld(&gProgram_state.current_car, (br_vector3*)((tU8*)*pChunk + 4));
        }

        return ARApplySplitWeld(GetCarSpec(fn >> 8, fn & 0xffu), (br_vector3*)((tU8*)*pChunk + 4));
    }

    if ((fn & 0xffffff00u) == 0) {
        return ARUndoSplitWeld(&gProgram_state.current_car);
    }

    return ARUndoSplitWeld(GetCarSpec(fn >> 8, fn & 0xffu));
}

// FUNCTION: CARMA2_HW 0x004c9930
void C2_HOOK_FASTCALL ApplyBend(tPipe_chunk** pChunk) {
}

// FUNCTION: CARMA2_HW 0x004c9940
// FUNCTION: CARMA2_SW 0x004c6070
void C2_HOOK_FASTCALL ApplyUnBend(tPipe_chunk** pChunk) {
}

// FUNCTION: CARMA2_HW 0x004c9950
void C2_HOOK_FASTCALL ApplyEndMyBend(tPipe_chunk** pChunk) {
}

// GLOBAL: CARMA2_HW 0x006b78a0
br_matrix34 gShrapnel_shower_matrix;

// FUNCTION: CARMA2_HW 0x004c9960
void C2_HOOK_FASTCALL ApplyShrapnelShower(tPipe_chunk** pChunk) {
    tPipe_chunk_shrapnel_shower* chunk = (tPipe_chunk_shrapnel_shower*)*pChunk;

    if (chunk->shrapnel == 0) {
        return;
    }
#if !defined(REC2_MATCHING) && (defined(__LP64__) || defined(_WIN64))
    {
        static int bad_reports;
        uintptr_t v_owner = PipeHandleValue(chunk->owner);
        uintptr_t v_spec = PipeHandleValue(chunk->shrapnel);
        uintptr_t v_actor = PipeHandleValue(chunk->actor);

        if (PipeValueIsComposite(v_owner) || PipeValueIsComposite(v_spec) || PipeValueIsComposite(v_actor)) {
            if (bad_reports < 20) {
                bad_reports++;
                fprintf(stderr, "PIPE: ApplyShrapnelShower skipped, bad values: handles owner=%08x shrapnel=%08x actor=%08x -> owner=0x%llx spec=0x%llx actor=0x%llx (handle count %u)\n",
                    (unsigned)chunk->owner, (unsigned)chunk->shrapnel, (unsigned)chunk->actor,
                    (unsigned long long)v_owner, (unsigned long long)v_spec, (unsigned long long)v_actor, (unsigned)gPipe_handle_count);
            }
            return;
        }
    }
#endif

    memcpy(&gShrapnel_shower_matrix, &chunk->shower_matrix, sizeof(chunk->shower_matrix));

    DoShrapnel((tCar_crush_smashable_part*)PipeHandleValue(chunk->owner),
        (tShrapnel_spec*)PipeHandleValue(chunk->shrapnel), chunk->seed,
        &chunk->arg4, &chunk->arg5, &chunk->arg6,
        (br_actor*)PipeHandleValue(chunk->actor), chunk->time, 0,
        &chunk->transform, (br_vector3*)chunk->fragment_owner,
        &chunk->position, chunk->distance, &chunk->arg14, 0);
}

// FUNCTION: CARMA2_HW 0x004c99d0
void C2_HOOK_FASTCALL ApplyExplosion(tPipe_chunk** pChunk) {
    tPipe_chunk_explosion* chunk = (tPipe_chunk_explosion*)*pChunk;

#ifdef REC2_MATCHING
    return CopyExplosionData(chunk->field_0x0, (tExplosion*)&chunk->field_0x4);
#else
    const tPipe_explosion* packed = (const tPipe_explosion*)&chunk->field_0x4;
    tExplosion explosion;
    int i;

    explosion.start = packed->start;
    explosion.period = packed->period;
    explosion.field_0x8 = packed->field_0x8;
    explosion.count_frames = packed->count_frames;
    explosion.finished = packed->finished;
    explosion.field_0xb = 0;
    explosion.collision_actor = (br_actor*)PipeHandleValue(packed->collision_actor);
    explosion.actor = (br_actor*)PipeHandleValue(packed->actor);
    explosion.field_0x14 = packed->field_0x14;
    explosion.angle = packed->angle;
    explosion.padding[0] = 0;
    explosion.padding[1] = 0;
    explosion.field_0x1c = packed->field_0x1c;
    for (i = 0; i < 10; i++) {
        explosion.frames[i].opacity = packed->frames[i].opacity;
        explosion.frames[i].map = (br_pixelmap*)PipeHandleValue(packed->frames[i].map);
    }
    return CopyExplosionData(chunk->field_0x0, &explosion);
#endif
}

// FUNCTION: CARMA2_HW 0x004c99e0
void C2_HOOK_FASTCALL ApplyNonCarCreation(tPipe_chunk** pChunk) {
    tPipe_chunk_non_car_creation* chunk = (tPipe_chunk_non_car_creation*)*pChunk;

    return TurnOnNonCar(chunk->field_0x0);
}

// FUNCTION: CARMA2_HW 0x004c99f0
void C2_HOOK_FASTCALL ApplySmashModelChange(tPipe_chunk** pChunk) {
    tPipe_chunk* chunk;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smash_model_change, new_model, 0x4);

    chunk = *pChunk;
    if (chunk->data.smash_model_change.new_model != 0) {
        ChangeSmashModel((br_actor*)PipeHandleValue(chunk->subject_index), (br_model*)PipeHandleValue(chunk->data.smash_model_change.old_model), (br_model*)PipeHandleValue(chunk->data.smash_model_change.new_model));
    } else {
        TurnOffSmashModel((br_actor*)PipeHandleValue(chunk->subject_index));
    }
}

// FUNCTION: CARMA2_HW 0x004c9a10
void C2_HOOK_FASTCALL ApplySmashRemoveFaces(tPipe_chunk** pChunk) {
    tPipe_chunk_remove_faces* chunk = (tPipe_chunk_remove_faces*)*pChunk;

    return SmashRemoveSomeFaces((br_model*)PipeHandleValue(chunk->field_0x0), (int)chunk->count);
}

// FUNCTION: CARMA2_HW 0x004c9a20
// FUNCTION: CARMA2_SW 0x004c6150
void C2_HOOK_FASTCALL ApplySmashDecal(tPipe_chunk** pChunk) {
    tPipe_chunk* chunk;

    chunk = *pChunk;
    TurnOnSmashDecal(chunk->subject_index);
}

// FUNCTION: CARMA2_HW 0x004c9a30
void C2_HOOK_FASTCALL ApplySmashTextureChange(tPipe_chunk** pChunk) {
    tPipe_chunk* chunk;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture1, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture2, 0xc);

    chunk = *pChunk;
    ChangeSmashTexture((br_material*)PipeHandleValue(chunk->subject_index),
        (tCar_spec*)PipeHandleValue(chunk->data.smash_texture_change.car_spec),
        (br_pixelmap*)PipeHandleValue(chunk->data.smash_texture_change.texture1),
        (br_pixelmap*)PipeHandleValue(chunk->data.smash_texture_change.texture2));
}

// FUNCTION: CARMA2_HW 0x004c9a50
void C2_HOOK_FASTCALL ApplyRepulseRay(tPipe_chunk** pChunk) {

    return AdjustRepulseRay(*(int*)*pChunk, *(int*)((tU8*)*pChunk + 4), *(int*)((tU8*)*pChunk + 8), *(int*)((tU8*)*pChunk + 0xc));
}

// FUNCTION: CARMA2_HW 0x004c9a70
void C2_HOOK_FASTCALL ApplyActorTrans(tPipe_chunk** pChunk) {
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->x += ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[0];
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->y += ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[1];
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->z += ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[2];
}

// FUNCTION: CARMA2_HW 0x004c9aa0
void C2_HOOK_FASTCALL ApplyPedStatus(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_status* chunk = (tPipe_chunk_ped_status*)*pChunk;

    return PedApplyStatus(chunk->field_0x0, chunk->field_0x4[0], chunk->field_0x4[1], chunk->field_0x4[2], chunk->field_0x4[3], chunk->field_0x4[5], chunk->field_0x4[7], &chunk->field_0xc, &chunk->field_0x18, &chunk->field_0x24);
}

// FUNCTION: CARMA2_HW 0x004c9ad0
void C2_HOOK_FASTCALL ApplyPedDir(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_dir* chunk = (tPipe_chunk_ped_dir*)*pChunk;

    return PedApplyPedDir(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9ae0
void C2_HOOK_FASTCALL ApplyPedMove(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_move* chunk = (tPipe_chunk_ped_move*)*pChunk;

    return PedApplyPedMove((tPedestrian*)PipeHandleValue(chunk->field_0x0), chunk->field_0x4, chunk->field_0xc, chunk->field_0x8 & 1, chunk->field_0x14, 0, &chunk->field_0x24, chunk->field_0x34, &chunk->field_0x38);
}

// FUNCTION: CARMA2_HW 0x004c9b10
void C2_HOOK_FASTCALL ApplyPedPhysics(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_physics* chunk = (tPipe_chunk_ped_physics*)*pChunk;

    return PedApplyPedPhysics(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9b20
void C2_HOOK_FASTCALL ApplyPedDismember(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_dismember* chunk = (tPipe_chunk_ped_dismember*)*pChunk;

    return PedApplyDismember(chunk->field_0x0, (int)chunk->field_0x4, (int)chunk->field_0x7);
}

// FUNCTION: CARMA2_HW 0x004c9b40
void C2_HOOK_FASTCALL ApplyPedFPChange(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_fp_change* chunk = (tPipe_chunk_ped_fp_change*)*pChunk;

    return PedApplyPedFPChange(chunk->field_0x0, *(tPipe_stack_word*)&chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9b50
void C2_HOOK_FASTCALL ApplyPedPos(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_pos* chunk = (tPipe_chunk_ped_pos*)*pChunk;

    return PedApplyPedPos(chunk->field_0x0, &chunk->field_0x10);
}

// FUNCTION: CARMA2_HW 0x004c9b60
void C2_HOOK_FASTCALL ApplyPedModelChange(tPipe_chunk** pChunk) {
    tPipe_chunk_ped_model_change* chunk = (tPipe_chunk_ped_model_change*)*pChunk;

    return PedApplyPedModelChange(chunk->field_0x0, (int)chunk->field_0x4, (int)chunk->field_0x6, (int)chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9b80
void C2_HOOK_FASTCALL ApplyPHILObject(tPipe_chunk** pChunk) {
    tPipe_chunk_phil_object* chunk = (tPipe_chunk_phil_object*)*pChunk;

    return PHILApplyPHILObject(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9b90
void C2_HOOK_FASTCALL ApplyGibShower(tPipe_chunk** pChunk) {
    tPipe_chunk_gib_shower* chunk = (tPipe_chunk_gib_shower*)*pChunk;

    return PedApplyGibShower(chunk->field_0x0, chunk->field_0xc, chunk->field_0x8, chunk->field_0x10, chunk->field_0x4, &chunk->field_0x14, &chunk->field_0x20, &chunk->field_0x2c);
}

// FUNCTION: CARMA2_HW 0x004c9bc0
void C2_HOOK_FASTCALL ApplyBloodSpurt(tPipe_chunk** pChunk) {
    tPipe_chunk_blood_spurt* chunk = (tPipe_chunk_blood_spurt*)*pChunk;

    return PedApplyBloodSpurt(PipeHandleValue(chunk->pOwner), chunk->field_0x8, chunk->field_0x4, &chunk->field_0xc, &chunk->field_0x18, &chunk->field_0x24);
}

// FUNCTION: CARMA2_HW 0x004c9be0
void C2_HOOK_FASTCALL ApplyGrooveOnOff(tPipe_chunk** pChunk) {
    tPipe_chunk_groove_on_off* chunk = (tPipe_chunk_groove_on_off*)*pChunk;

    if (chunk->field_0x4 != 0) {
        return EnableGroovidelic((br_actor*)PipeHandleValue(chunk->field_0x0), chunk->field_0x8);
    }
    return DisableGroovidelic((br_actor*)PipeHandleValue(chunk->field_0x0), chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9c00
void C2_HOOK_FASTCALL ApplyPowerupGot(tPipe_chunk** pChunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARPowerupGot(PipeHandleValue(chunk->field_0x0), PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004c9c10
void C2_HOOK_FASTCALL ApplyPowerupLose(tPipe_chunk** pChunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARPowerupLose(PipeHandleValue(chunk->field_0x0), PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004c9c20
void C2_HOOK_FASTCALL ApplyFunkEnable(tPipe_chunk** pChunk) {
    tPipe_chunk_funk_enable* chunk = (tPipe_chunk_funk_enable*)*pChunk;

    return AdjustFunkEnable(chunk->field_0x0, chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9c30
void C2_HOOK_FASTCALL ApplyVanishDismembered(tPipe_chunk** pChunk) {
    tPipe_chunk_vanish* chunk = (tPipe_chunk_vanish*)*pChunk;

    PedApplyVanishDismembered(chunk->field_0x0, chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9c40
void C2_HOOK_FASTCALL ApplyDSModel(tPipe_chunk** pChunk) {
    tPipe_chunk* chunk = *pChunk;

    if (*(tS16*)((tU8*)chunk + 4) != 0) {
        MakeModelMaterialsDoubleSided((br_model*)PipeHandleValue(*(tU32*)chunk));
    } else {
        DRActorEnumRecurse(((tCar_spec*)PipeHandleValue(*(tU32*)chunk))->car_model_actor, (br_actor_enum_cbfn*)MakeCarModelsMaterialsSingleSided, (void*)PipeHandleValue(*(tU32*)chunk));
    }
}

// FUNCTION: CARMA2_HW 0x004c9c70
void C2_HOOK_FASTCALL ApplyPedDiagnostics(tPipe_chunk** pChunk) {
    tU8* chunk = (tU8*)*pChunk;

    return AdjustPedDiagnostics((void*)PipeHandleValue(*(tU32*)chunk), chunk + 4, chunk + 0x58, chunk + 0x144);
}

// FUNCTION: CARMA2_HW 0x004c9c90
void C2_HOOK_FASTCALL ApplyVector3(tPipe_chunk** pChunk) {
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[0] += ((tPipe_chunk_vector3*)*pChunk)->delta.v[0];
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[1] += ((tPipe_chunk_vector3*)*pChunk)->delta.v[1];
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[2] += ((tPipe_chunk_vector3*)*pChunk)->delta.v[2];
}

// FUNCTION: CARMA2_HW 0x004c9cc0
void C2_HOOK_FASTCALL ApplyDroneRender(tPipe_chunk** pChunk) {

    return ApplyDroneRender2(*(tU32*)*pChunk, *(tU16*)((tU8*)*pChunk + 4));
}

// FUNCTION: CARMA2_HW 0x004c9cd0
void C2_HOOK_FASTCALL ApplyDroneCornerPos(tPipe_chunk** pChunk) {
    tPipe_chunk_drone_corner_pos* chunk = (tPipe_chunk_drone_corner_pos*)*pChunk;

    return ApplyDroneCornerPos2(chunk->field_0x0, chunk->field_0x4, chunk->field_0x6, chunk->field_0x8, &chunk->field_0xa);
}

// FUNCTION: CARMA2_HW 0x004c9cf0
void C2_HOOK_FASTCALL ApplyDroneStraightPos(tPipe_chunk** pChunk) {
    tPipe_chunk_drone_straight_pos* chunk = (tPipe_chunk_drone_straight_pos*)*pChunk;

    return ApplyDroneStraightPos2(chunk->field_0x0, chunk->field_0x4, chunk->field_0x8, chunk->field_0xa);
}

// FUNCTION: CARMA2_HW 0x004c9d10
void C2_HOOK_FASTCALL ApplyDroneUnused(tPipe_chunk** pChunk) {
}

// FUNCTION: CARMA2_HW 0x004c9d20
void C2_HOOK_FASTCALL ApplyNapalmBolt(tPipe_chunk** pChunk) {
    tPipe_chunk_napalm_bolt* chunk = (tPipe_chunk_napalm_bolt*)*pChunk;

    return AdjustNapalmBolt(chunk->field_0x0, (tPedestrian*)PipeHandleValue(chunk->field_0x4), &chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9d40
void C2_HOOK_FASTCALL ApplyPowerupRespawn(tPipe_chunk** pChunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARDoPowerupRespawn(PipeHandleValue(chunk->field_0x0), PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004c9d50
void C2_HOOK_FASTCALL ApplyShitMine(tPipe_chunk** pChunk) {
    tPipe_chunk_shit_mine* chunk = (tPipe_chunk_shit_mine*)*pChunk;

    return ARDoShitMine(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9d60
void C2_HOOK_FASTCALL ApplyEndShitMine(tPipe_chunk** pChunk) {
    tPipe_chunk_shit_mine* chunk = (tPipe_chunk_shit_mine*)*pChunk;

    return ARUndoShitMine(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9d70
void C2_HOOK_FASTCALL ApplyTransformType(tPipe_chunk** pChunk) {
    ((br_actor*)PipeHandleValue(((tPipe_chunk_transform_type*)*pChunk)->pOwner))->t.type = ((tPipe_chunk_transform_type*)*pChunk)->type_to;
}

// FUNCTION: CARMA2_HW 0x004c9d80
void C2_HOOK_FASTCALL ApplyOppoRenderage(tPipe_chunk** pChunk) {
    ApplyOppoRenderage2((tOpponent_spec*)PipeHandleValue(*(tU32*)*pChunk), *(tU16*)((tU8*)*pChunk + 4));
}

// FUNCTION: CARMA2_HW 0x004c9d90
void C2_HOOK_FASTCALL UndoCrush(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_crush* chunk = (tPipe_chunk_crush*)*pChunk;

    return ARUndoCrush((br_model*)PipeHandleValue(chunk->field_0x4), &chunk->field_0x8[0], &chunk->field_0x8[6]);
}

// FUNCTION: CARMA2_HW 0x004c9db0
void C2_HOOK_FASTCALL UndoSmudge(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {

    return DoSmudge(pChunk, -1);
}

// FUNCTION: CARMA2_HW 0x004c9dc0
void C2_HOOK_FASTCALL ApplyReplayFrameTime(tPipe_chunk** pChunk) {

    return ApplyTime(((tPipe_chunk_frame_bound*)*pChunk)->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004c9dd0
void C2_HOOK_FASTCALL UndoDamage(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tCar_spec* car;
    tU32 code = ((tPipe_chunk_damage*)*pChunk)->field_0x0;
    int* p;
    int i;

    if ((code & 0xffffff00u) == 0) {
        car = &gProgram_state.current_car;
    } else {
        car = GetCarSpec(code >> 8, code & 0xffu);
    }

    p = &car->damage_units[0].damage_level;

    for (i = 0; i < 12; i++) {
        *p -= ((tPipe_chunk_damage*)*pChunk)->field_0x4[i];
        p = (int*)((tU8*)p + sizeof(tDamage_unit));
    }
}

// PARTIAL 81.25%: original dispatches with test/jne into an inline case-0 body then dec/jne into case 1 (a switch layout MSVC puts case 0 out of line for); residual is the 0x4c9e3a je displacement and dec-vs-cmp at 0x4c9e41.
// FUNCTION: CARMA2_HW 0x004c9e20
void C2_HOOK_FASTCALL UndoSpecial(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tU32 type = *(tU32*)*pChunk;

    if (type == 0) {
        if (fabs(ARGetReplayRate()) <= 1.0) {
            return FadePaletteDown();
        }
    } else if (type == 1) {
        return UndoInitialTail();
    }
}

// FUNCTION: CARMA2_HW 0x004c9e50
void C2_HOOK_FASTCALL UndoScreenWobble(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {

    ARDisableAdvance();
    if (pPrev_chunk != NULL) {
        tPipe_chunk_screen_wobble* wobble = (tPipe_chunk_screen_wobble*)((tU8*)pPrev_chunk + 4);
        SetScreenWobble(wobble->wobble_x, wobble->wobble_y);
    } else {
        SetScreenWobble(0, 0);
    }
    AREnableAdvance();
}

// FUNCTION: CARMA2_HW 0x004c9e80
void C2_HOOK_FASTCALL UndoSplash(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    ARDisableAdvance();
    if (pPrev_chunk != NULL) {
        tPipe_chunk_splash* chunk = (tPipe_chunk_splash*)pPrev_chunk;
        ((tReplay_splash_effect*)PipeHandleValue(chunk->pOwner))->size = ((tPipe_chunk_splash*)pPrev_chunk)->v[0];
        ((tReplay_splash_effect*)PipeHandleValue(chunk->pOwner))->x = ((tPipe_chunk_splash*)pPrev_chunk)->v[1];
        ((tReplay_splash_effect*)PipeHandleValue(chunk->pOwner))->y = ((tPipe_chunk_splash*)pPrev_chunk)->v[2];
        ((tReplay_splash_effect*)PipeHandleValue(chunk->pOwner))->z = ((tPipe_chunk_splash*)pPrev_chunk)->v[3];
    } else {
        ((tReplay_splash_effect*)PipeHandleValue(((tPipe_chunk_splash*)*pChunk)->pOwner))->size = 10000.0f;
    }
    AREnableAdvance();
}

// FUNCTION: CARMA2_HW 0x004c9ee0
void C2_HOOK_FASTCALL UndoExtendedSplash(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {

    ARDisableAdvance();
    if (pPrev_chunk != NULL) {
        tPipe_chunk_extended_splash* chunk = (tPipe_chunk_extended_splash*)pPrev_chunk;

        AdjustSplashReplay((void*)PipeHandleValue((tU32)chunk->field_0x0), (tU8)chunk->field_0x4, chunk->field_0x8, &chunk->field_0xc, &chunk->field_0x18);
    } else {
        ClearSplashReplay(PipeHandleValue(*(tU32*)*pChunk));
    }
    AREnableAdvance();
}

// FUNCTION: CARMA2_HW 0x004c9f20
void C2_HOOK_FASTCALL UndoSkidAdjustment(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    ARDisableAdvance();
    if (pPrev_chunk != NULL) {
        tPipe_chunk_skid_adjust* chunk = (tPipe_chunk_skid_adjust*)pPrev_chunk;
        AdjustSkid(chunk->skid_num, &chunk->matrix, (br_material*)PipeHandleValue(chunk->material));
    } else {
        HideSkid(((tPipe_chunk_skid_adjust*)*pChunk)->skid_num);
    }
    AREnableAdvance();
}

// FUNCTION: CARMA2_HW 0x004c9f60
void C2_HOOK_FASTCALL UndoFlap(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tU8* chunk = (tU8*)*pChunk;

    return ARApplyFlap((br_actor*)PipeHandleValue(*(tU32*)(chunk + 4)), -*(tU16*)(chunk + 8));
}

// FUNCTION: CARMA2_HW 0x004c9f80
void C2_HOOK_FASTCALL UndoModelMash(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_model_mash* chunk = (tPipe_chunk_model_mash*)*pChunk;

    return ARUndoModelMash((br_model*)PipeHandleValue(chunk->field_0x4), chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004c9f90
void C2_HOOK_FASTCALL UndoRelink(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_relink* chunk = (tPipe_chunk_relink*)*pChunk;
    br_actor* actor = (br_actor*)PipeHandleValue(chunk->actor);
    br_actor* parent = (br_actor*)PipeHandleValue(chunk->field_0x8);
    if (actor->parent != NULL) {
        if (parent != NULL) {
            ActorRelink(parent, actor);
        } else {
            BrActorRemove(actor);
        }
    } else {
        if (parent != NULL) {
            BrActorAdd(parent, actor);
        }
    }
}

// FUNCTION: CARMA2_HW 0x004c9fd0
void C2_HOOK_FASTCALL UndoSplitWeld(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tU32 fn;
    tCar_spec* car;

    if (*(int*)((tU8*)*pChunk + 0x14)) {
        fn = *(tU32*)*pChunk;
        if ((fn & 0xffffff00u) == 0) {
            car = &gProgram_state.current_car;
        } else {
            car = GetCarSpec(fn >> 8, fn & 0xffu);
        }
        ARUndoSplitWeld(car);
    } else {
        fn = *(tU32*)*pChunk;
        if ((fn & 0xffffff00u) == 0) {
            car = &gProgram_state.current_car;
        } else {
            car = GetCarSpec(fn >> 8, fn & 0xffu);
        }
        ARApplySplitWeld(car, (br_vector3*)((tU8*)*pChunk + 4));
    }
}

// FUNCTION: CARMA2_HW 0x004ca050
void C2_HOOK_FASTCALL UndoBend(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
}

// FUNCTION: CARMA2_HW 0x004ca060
void C2_HOOK_FASTCALL UndoUnBend(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
}

// FUNCTION: CARMA2_HW 0x004ca070
void C2_HOOK_FASTCALL UndoShrapnelShower(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_shrapnel_shower* chunk = (tPipe_chunk_shrapnel_shower*)*pChunk;
    tPipe_chunk_shrapnel_shower* prev = (tPipe_chunk_shrapnel_shower*)pPrev_chunk;

    if (chunk->shrapnel != 0 || prev == NULL || prev->owner == 0 || prev->shrapnel == 0) {
        return;
    }

    memcpy(&gShrapnel_shower_matrix, &prev->shower_matrix, sizeof(prev->shower_matrix));

    return DoBackwardShrapnel(chunk->time, prev);
}

// FUNCTION: CARMA2_HW 0x004ca100
void C2_HOOK_FASTCALL UndoNonCarCreation(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_non_car_creation* chunk = (tPipe_chunk_non_car_creation*)*pChunk;

    return TurnOffNonCar(chunk->field_0x0);
}

// FUNCTION: CARMA2_HW 0x004ca110
void C2_HOOK_FASTCALL UndoSmashModelChange(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk* chunk;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_smash_model_change, new_model, 0x4);

    (void)pPrev_chunk;
    chunk = *pChunk;
    if (chunk->data.smash_model_change.new_model != 0) {
        ChangeSmashModel((br_actor*)PipeHandleValue(chunk->subject_index), (br_model*)PipeHandleValue(chunk->data.smash_model_change.new_model), (br_model*)PipeHandleValue(chunk->data.smash_model_change.old_model));
    } else {
        TurnOnSmashModel((br_actor*)PipeHandleValue(chunk->subject_index));
    }
}

// FUNCTION: CARMA2_HW 0x004ca130
void C2_HOOK_FASTCALL UndoSmashRemoveFaces(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_remove_faces_replay* chunk = (tPipe_chunk_remove_faces_replay*)*pChunk;

    return SmashRestoreSomeFaces((br_model*)PipeHandleValue(chunk->field_0x0), chunk->field_0x8, &chunk->field_0xc, (br_material*)PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004ca150
// FUNCTION: CARMA2_SW 0x004c6880
void C2_HOOK_FASTCALL UndoSmashDecal(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk* chunk;

    (void)pPrev_chunk;
    chunk = *pChunk;
    TurnOffSmashDecal(chunk->subject_index);
}

// FUNCTION: CARMA2_HW 0x004ca160
// FUNCTION: CARMA2_SW 0x004c6890
void C2_HOOK_FASTCALL UndoSmashTextureChange(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk* chunk;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture1, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_smash_texture_change, texture2, 0xc);

    (void)pPrev_chunk;
    chunk = *pChunk;
    ChangeSmashTexture((br_material*)PipeHandleValue(chunk->subject_index),
        (tCar_spec*)PipeHandleValue(chunk->data.smash_texture_change.car_spec),
        (br_pixelmap*)PipeHandleValue(chunk->data.smash_texture_change.texture2),
        (br_pixelmap*)PipeHandleValue(chunk->data.smash_texture_change.texture1));
}

// FUNCTION: CARMA2_HW 0x004ca180
void C2_HOOK_FASTCALL UndoActorTrans(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->x -= ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[0];
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->y -= ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[1];
    ((tReplay_actor_trans_effect*)PipeHandleValue(((tPipe_chunk_actor_trans*)*pChunk)->field_0x4))->z -= ((tPipe_chunk_actor_trans*)*pChunk)->delta.v[2];
}

// FUNCTION: CARMA2_HW 0x004ca1b0
void C2_HOOK_FASTCALL UndoPedStatus(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_status* chunk = (tPipe_chunk_ped_status*)*pChunk;

    return PedUndoStatus(chunk->field_0x0, chunk->field_0x4[0], chunk->field_0x4[1], chunk->field_0x4[2], chunk->field_0x4[3], chunk->field_0x4[4], chunk->field_0x4[6], &chunk->field_0xc, &chunk->field_0x18, &chunk->field_0x24);
}

// FUNCTION: CARMA2_HW 0x004ca1e0
void C2_HOOK_FASTCALL UndoPedMove(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_move* chunk = (tPipe_chunk_ped_move*)*pChunk;

    if (!chunk->field_0x14) {
        return PedUndoPedMove((tPedestrian*)PipeHandleValue(chunk->field_0x0), chunk->field_0x6, chunk->field_0x10, 0, 0, chunk->field_0xa, &chunk->field_0x18, chunk->field_0x30, &chunk->field_0x38);
    }
    return;
}

// FUNCTION: CARMA2_HW 0x004ca210
void C2_HOOK_FASTCALL UndoPedDismember(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_dismember* chunk = (tPipe_chunk_ped_dismember*)*pChunk;

    return PedUndoDismember(chunk->field_0x0, (int)chunk->field_0x4, (int)(*(tS8*)((tU8*)chunk + 6)));
}

// FUNCTION: CARMA2_HW 0x004ca230
void C2_HOOK_FASTCALL UndoPedFPChange(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_fp_change* chunk = (tPipe_chunk_ped_fp_change*)*pChunk;

    return PedApplyPedFPChange(chunk->field_0x0, *(tPipe_stack_word*)&chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca240
void C2_HOOK_FASTCALL UndoPedPos(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_pos* chunk = (tPipe_chunk_ped_pos*)*pChunk;

    return PedApplyPedPos(chunk->field_0x0, (br_vector3*)&chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca250
void C2_HOOK_FASTCALL UndoPedModelChange(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_ped_model_change* chunk = (tPipe_chunk_ped_model_change*)*pChunk;

    return PedApplyPedModelChangeP(chunk->field_0x0, (int)chunk->field_0x4, chunk->field_0xc, (int)chunk->field_0xa);
}

// FUNCTION: CARMA2_HW 0x004ca270
void C2_HOOK_FASTCALL UndoGibShower(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_gib_shower* prev = (tPipe_chunk_gib_shower*)pPrev_chunk;

    if (prev == NULL) {
        return;
    }

    return PedUndoGibShower(((tPipe_chunk_gib_shower*)*pChunk)->field_0xc, prev->field_0x0, prev->field_0xc, prev->field_0x8, prev->field_0x10, prev->field_0x4, &prev->field_0x14, &prev->field_0x20, &prev->field_0x2c);
}

// FUNCTION: CARMA2_HW 0x004ca2a0
void C2_HOOK_FASTCALL UndoBloodSpurt(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {

    if (pPrev_chunk != NULL) {
        tPipe_chunk_blood_spurt* chunk = (tPipe_chunk_blood_spurt*)*pChunk;
        tPipe_chunk_blood_spurt* prev = (tPipe_chunk_blood_spurt*)pPrev_chunk;

        PedUndoBloodSpurt(chunk->field_0x8, PipeHandleValue(prev->pOwner), prev->field_0x8, prev->field_0x4, &prev->field_0xc, &prev->field_0x18, &prev->field_0x24);
    }
}

// FUNCTION: CARMA2_HW 0x004ca2d0
void C2_HOOK_FASTCALL UndoGrooveOnOff(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_groove_on_off* chunk = (tPipe_chunk_groove_on_off*)*pChunk;

    if (chunk->field_0x4 != 0) {
        return DisableGroovidelic((br_actor*)PipeHandleValue(chunk->field_0x0), chunk->field_0x8);
    }
    return EnableGroovidelic((br_actor*)PipeHandleValue(chunk->field_0x0), chunk->field_0x8);
}

// FUNCTION: CARMA2_HW 0x004ca2f0
void C2_HOOK_FASTCALL UndoPowerupGot(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARPowerupLose(PipeHandleValue(chunk->field_0x0), PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004ca300
void C2_HOOK_FASTCALL UndoPowerupLose(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARPowerupGot(PipeHandleValue(chunk->field_0x0), PipeHandleValue(chunk->field_0x4));
}

// FUNCTION: CARMA2_HW 0x004ca310
void C2_HOOK_FASTCALL UndoFunkEnable(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_funk_enable* chunk = (tPipe_chunk_funk_enable*)*pChunk;

    return AdjustFunkEnable(chunk->field_0x0, chunk->field_0x4 == 0);
}

// FUNCTION: CARMA2_HW 0x004ca330
void C2_HOOK_FASTCALL UndoVanishDismembered(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_vanish* chunk = (tPipe_chunk_vanish*)*pChunk;

    PedApplyVanishDismembered(chunk->field_0x0, chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca360
void C2_HOOK_FASTCALL UndoVector3(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[0] -= ((tPipe_chunk_vector3*)*pChunk)->delta.v[0];
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[1] -= ((tPipe_chunk_vector3*)*pChunk)->delta.v[1];
    ((br_vector3*)PipeHandleValue(((tPipe_chunk_vector3*)*pChunk)->p_vector))->v[2] -= ((tPipe_chunk_vector3*)*pChunk)->delta.v[2];
}

// FUNCTION: CARMA2_HW 0x004ca390
void C2_HOOK_FASTCALL UndoNapalmBolt(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {

    if (pPrev_chunk != NULL) {
        tPipe_chunk_napalm_bolt* chunk = (tPipe_chunk_napalm_bolt*)*pChunk;
        tPipe_chunk_napalm_bolt* prev = (tPipe_chunk_napalm_bolt*)pPrev_chunk;

        if (prev->field_0x4 == chunk->field_0x4) {
            return AdjustNapalmBolt(prev->field_0x0, (tPedestrian*)PipeHandleValue(prev->field_0x4), &prev->field_0x8);
        }
    }
}

// FUNCTION: CARMA2_HW 0x004ca3b0
void C2_HOOK_FASTCALL UndoPowerupRespawn(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_powerup* chunk = (tPipe_chunk_powerup*)*pChunk;

    return ARUndoPowerupRespawn(chunk->field_0x0, chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca3c0
void C2_HOOK_FASTCALL UndoShitMine(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_shit_mine* chunk = (tPipe_chunk_shit_mine*)*pChunk;

    return ARUndoShitMine(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca3d0
void C2_HOOK_FASTCALL UndoEndShitMine(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    tPipe_chunk_shit_mine* chunk = (tPipe_chunk_shit_mine*)*pChunk;

    return ARDoShitMine(chunk->field_0x0, &chunk->field_0x4);
}

// FUNCTION: CARMA2_HW 0x004ca3e0
void C2_HOOK_FASTCALL UndoTransformType(tPipe_chunk** pChunk, tPipe_chunk* pPrev_chunk) {
    ((br_actor*)PipeHandleValue(((tPipe_chunk_transform_type*)*pChunk)->pOwner))->t.type = ((tPipe_chunk_transform_type*)*pChunk)->type_from;
}

// FUNCTION: CARMA2_HW 0x004ca3f0
int C2_HOOK_FASTCALL CalcCrushLength(tPipe_chunk* pChunk) {
    br_model* model = (br_model*)PipeHandleValue(*(tU32*)((tU8*)pChunk + 4));
    return 0xa + 2 * model->nvertices;
}

// FUNCTION: CARMA2_HW 0x004ca400
int C2_HOOK_FASTCALL CalcShrapnelLength(tPipe_chunk* pChunk) {
    C2_HOOK_BUG_ON(sizeof(tPipe_chunk_shrapnel) != 0x14);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPipe_chunk_shrapnel, age, 0xc);

    /* AddShrapnelToPipingSession only stores age and material for new shrapnel (0x8000 in the index) */
    if (pChunk->subject_index & 0x8000) {
        return sizeof(tPipe_chunk_shrapnel);
    } else {
        return offsetof(tPipe_chunk_shrapnel, age);
    }
}

// FUNCTION: CARMA2_HW 0x004ca420
int C2_HOOK_FASTCALL CalcSmudgeLength(tPipe_chunk* pChunk) {
    return 8 + *(tU16*)((tU8*)pChunk + 4) * 4;
}

// FUNCTION: CARMA2_HW 0x004ca430
int C2_HOOK_FASTCALL CalcModelMashLength(tPipe_chunk* pChunk) {
    br_model* model = (br_model*)PipeHandleValue(*(tU32*)((tU8*)pChunk + 4));
    return 4 + 6 * model->nvertices;
}

// FUNCTION: CARMA2_HW 0x004ca450
int C2_HOOK_FASTCALL CalcEndMyBendLength(tPipe_chunk* pChunk) {
    return *(int*)((tU8*)pChunk + 4);
}

// FUNCTION: CARMA2_HW 0x004ca460
int C2_HOOK_FASTCALL CalcRemoveFacesLength(tPipe_chunk* pChunk) {
    return 8 + 8 * *(int*)((tU8*)pChunk + 8);
}

// GLOBAL: CARMA2_HW 0x0065d0c8
const tReplay_callback gReplay_callbacks[70] = {
    /* 0 */ { NULL, 4, NULL, ApplyFrameBoundary, 0, NULL },
    /* 1 */ { NULL, 20, NULL, NULL, 0, NULL },
    /* 2 */ { NULL, 20, NULL, ApplySound, 0, NULL },
    /* 3 */ { NULL, 0, CalcCrushLength, ApplyCrush, 5, UndoCrush },
    /* 4 */ { NULL, 0, NULL, NULL, 1, NULL },
    /* 5 */ { NULL, 68, NULL, ApplyCar, 3, NULL },
    /* 6 */ { NULL, 6, NULL, ApplyGWS, 3, NULL },
    /* 7 */ { NULL, 12, NULL, ApplyDamage, 4, UndoDamage },
    /* 8 */ { NULL, 2, NULL, ApplySpecial, 4, UndoSpecial },
    /* 9 */ { NULL, 0, NULL, NULL, 2, NULL },
    /* 10 */ { ResetSparks, 24, NULL, ApplySpark, 2, NULL },
    /* 11 */ { ResetShrapnel, 0, CalcShrapnelLength, ApplyShrapnel, 2, NULL },
    /* 12 */ { ResetScreenWobble, 2, NULL, ApplyScreenWobble, 4, UndoScreenWobble },
    /* 13 */ { NULL, 64, NULL, ApplyGrooveStop, 2, NULL },
    /* 14 */ { NULL, 52, NULL, ApplyNonCar, 3, NULL },
    /* 15 */ { ResetSmoke, 10, NULL, ApplySmoke, 2, NULL },
    /* 16 */ { NULL, 84, NULL, ApplyOilSpill, 2, NULL },
    /* 17 */ { NULL, 20, NULL, ApplySmokeColumn, 1, NULL },
    /* 18 */ { NULL, 20, NULL, ApplyFlame, 1, NULL },
    /* 19 */ { NULL, 0, CalcSmudgeLength, ApplySmudge, 4, UndoSmudge },
    /* 20 */ { NULL, 16, NULL, ApplySplash, 4, UndoSplash },
    /* 21 */ { ResetProxRay, 8, NULL, ApplyProxRay, 1, NULL },
    /* 22 */ { NULL, 52, NULL, ApplySkidAdjustment, 4, UndoSkidAdjustment },
    /* 23 */ { NULL, 8, NULL, ApplyFlap, 5, UndoFlap },
    /* 24 */ { NULL, 0, CalcModelMashLength, ApplyModelMash, 5, UndoModelMash },
    /* 25 */ { NULL, 12, NULL, ApplyRelink, 5, UndoRelink },
    /* 26 */ { NULL, 4, NULL, ApplyIdentity, 1, NULL },
    /* 27 */ { NULL, 20, NULL, ApplySplitWeld, 4, UndoSplitWeld },
    /* 28 */ { NULL, 24, NULL, ApplyBend, 5, UndoBend },
    /* 29 */ { NULL, 6, NULL, ApplyUnBend, 5, UndoUnBend },
    /* 30 */ { NULL, 208, NULL, ApplyShrapnelShower, 4, UndoShrapnelShower },
    /* 31 */ { NULL, 120, NULL, ApplyExplosion, 2, NULL },
    /* 32 */ { NULL, 4, NULL, ApplyNonCarCreation, 5, UndoNonCarCreation },
    /* 33 */ { NULL, 8, NULL, ApplySmashModelChange, 5, UndoSmashModelChange },
    /* 34 */ { NULL, 0, CalcRemoveFacesLength, ApplySmashRemoveFaces, 5, UndoSmashRemoveFaces },
    /* 35 */ { NULL, 4, NULL, ApplySmashDecal, 5, UndoSmashDecal },
    /* 36 */ { NULL, 16, NULL, ApplySmashTextureChange, 5, UndoSmashTextureChange },
    /* 37 */ { ResetRepulseRay, 12, NULL, ApplyRepulseRay, 2, NULL },
    /* 38 */ { NULL, 0, CalcEndMyBendLength, ApplyEndMyBend, 1, NULL },
    /* 39 */ { NULL, 16, NULL, ApplyActorTrans, 5, UndoActorTrans },
    /* 40 */ { NULL, 80, NULL, ApplyPedStatus, 5, UndoPedStatus },
    /* 41 */ { NULL, 12, NULL, ApplyPedDir, 2, NULL },
    /* 42 */ { NULL, 100, NULL, ApplyPedMove, 5, UndoPedMove },
    /* 43 */ { NULL, 48, NULL, ApplyPedPhysics, 2, NULL },
    /* 44 */ { NULL, 4, NULL, ApplyPedDismember, 5, UndoPedDismember },
    /* 45 */ { NULL, 8, NULL, ApplyPedFPChange, 5, UndoPedFPChange },
    /* 46 */ { NULL, 24, NULL, ApplyPedPos, 5, UndoPedPos },
    /* 47 */ { NULL, 24, NULL, ApplyPedModelChange, 5, UndoPedModelChange },
    /* 48 */ { NULL, 48, NULL, ApplyPHILObject, 2, NULL },
    /* 49 */ { NULL, 52, NULL, ApplyGibShower, 4, UndoGibShower },
    /* 50 */ { NULL, 44, NULL, ApplyBloodSpurt, 4, UndoBloodSpurt },
    /* 51 */ { NULL, 8, NULL, ApplyGrooveOnOff, 5, UndoGrooveOnOff },
    /* 52 */ { NULL, 0, NULL, ApplyPowerupGot, 5, UndoPowerupGot },
    /* 53 */ { NULL, 0, NULL, ApplyPowerupLose, 5, UndoPowerupLose },
    /* 54 */ { NULL, 2, NULL, ApplyFunkEnable, 5, UndoFunkEnable },
    /* 55 */ { NULL, 8, NULL, ApplyVanishDismembered, 5, UndoVanishDismembered },
    /* 56 */ { NULL, 2, NULL, ApplyDSModel, 1, NULL },
    /* 57 */ { NULL, 620, NULL, ApplyPedDiagnostics, 2, NULL },
    /* 58 */ { NULL, 12, NULL, ApplyVector3, 5, UndoVector3 },
    /* 59 */ { NULL, 44, NULL, ApplyExtendedSplash, 4, UndoExtendedSplash },
    /* 60 */ { NULL, 2, NULL, ApplyDroneRender, 1, NULL },
    /* 61 */ { NULL, 30, NULL, ApplyDroneCornerPos, 1, NULL },
    /* 62 */ { NULL, 8, NULL, ApplyDroneStraightPos, 1, NULL },
    /* 63 */ { NULL, 4, NULL, ApplyDroneUnused, 1, NULL },
    /* 64 */ { ARResetNapalmBolts, 88, NULL, ApplyNapalmBolt, 4, UndoNapalmBolt },
    /* 65 */ { NULL, 4, NULL, ApplyPowerupRespawn, 5, UndoPowerupRespawn },
    /* 66 */ { NULL, 48, NULL, ApplyShitMine, 5, UndoShitMine },
    /* 67 */ { NULL, 48, NULL, ApplyEndShitMine, 5, UndoEndShitMine },
    /* 68 */ { NULL, 2, NULL, ApplyTransformType, 5, UndoTransformType },
    /* 69 */ { NULL, 2, NULL, ApplyOppoRenderage, 1, NULL },
};

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
extern br_model* gPed_spurt_model;
extern int gPed_spurty_lumps_count;
extern int gPed_spurt_min_max_time[2];
extern tSmashable_initial_speed_spec gPed_spurt_initial_speed;
extern tSmashable_initial_position_spec gPed_spurt_initial_position;

// FUNCTION: CARMA2_HW 0x004ccd70
void C2_HOOK_FASTCALL PedUndoBloodSpurt(int pCurrent_time, uintptr_t pOwner, int pSpurt_time, tU32 pSeed, br_vector3* pPosition, br_vector3* pDirection, br_vector3* pRandom_direction) {
    int saved_random_seed;
    int i;
    tSmash_vertex* fragment;
    float scale;
    float time_since_spurt;

    saved_random_seed = rand();
    srand(pSeed);
    for (i = 0; i < gPed_spurty_lumps_count; i++) {
        fragment = FindShrapnelFragment(gPed_spurt_model, pOwner, 1);
        if (fragment == NULL) {
            break;
        }
        scale = SetInitPosition(fragment->actor, &gPed_spurt_initial_position, 0, pPosition, pPosition, NULL, NULL, NULL);
        SetShrapnelFragment(fragment, &gPed_spurt_initial_speed, pDirection, scale, gPed_spurt_min_max_time, pSpurt_time, pRandom_direction, 0, 0);
    }
    srand(saved_random_seed);

    time_since_spurt = (float)(pCurrent_time - pSpurt_time);
    fragment = gSmash_glass_fragments;
    i = 200;
    do {
        if (fragment->end_time != 0 && fragment->field_0x18 == pOwner) {
            fragment->field_0x34 = 0;
            DoFragMovement(fragment, GetTotalTime(), time_since_spurt);
            fragment->field_0x34 = 1;
        }
        fragment++;
        i--;
    } while (i != 0);
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif

// FUNCTION: CARMA2_HW 0x004e70d0
void C2_HOOK_FASTCALL FreeActionReplayPix(void) {
    br_pixelmap** pp;

    pp = gReplay_pixelmaps;
    do {
        if (*pp != NULL) {
            BrMapRemove(*pp);
            BrPixelmapFree(*pp);
            *pp = NULL;
        }
        pp++;
    } while (pp < gReplay_pixelmaps + 11);
}

/* The original S3 audio library is compiled without optimizations (/Od): it spills the
   register parameters and keeps every local in a stack slot. These pragmas reproduce that
   code shape inside the /O2 newcommon translation unit. The volatile locals struct mirrors
   the S3 library's own idiom; only .channel is live, the other members reserve the original
   frame's slots (channel at [ebp-0x14]). */
#ifdef _MSC_VER
#pragma optimize("", off)
#endif
// FUNCTION: CARMA2_HW 0x00564d4a
void C2_HOOK_FASTCALL S3ReverseSample(tS3_effect_tag pEffect, tS3_sound_tag pTag) {
    extern tS3_channel* C2_HOOK_FASTCALL S3GetChannelForTag(int pTag);
    struct {
        int reserved_0;
        tS3_channel* channel;
        int reserved_1;
        int reserved_2;
        int reserved_3;
        int reserved_4;
    } volatile locals;

    (void)pEffect;
    locals.channel = S3GetChannelForTag(pTag);
    if (locals.channel == NULL) {
        return;
    }
    PDReverseAudio(locals.channel);
}

// FUNCTION: CARMA2_HW 0x00564d75
int C2_HOOK_FASTCALL S3SetEffects(tS3_sample_filter pFunc1, tS3_sample_filter pFunc2) {
    extern tS3_sample_filter gS3_sample_filter_func;
    extern tS3_sample_filter gS3_sample_filter_disable_func;
    extern int gS3_effects_enabled;

    if (pFunc1 != NULL) {
        gS3_sample_filter_func = pFunc1;
    }
    if (pFunc2 != NULL) {
        gS3_sample_filter_disable_func = pFunc2;
    } else if (pFunc2 == NULL) {
        gS3_sample_filter_disable_func = gS3_sample_filter_func;
    }
    /* The original evaluates the enable term twice before the disable term; kept as-is
       because it is what the original instruction stream contains. Equivalent to
       gS3_effects_enabled = (pFunc1 != NULL). */
    if (pFunc1 == NULL || (pFunc1 == NULL && pFunc2 == NULL)) {
        gS3_effects_enabled = 0;
    } else {
        gS3_effects_enabled = 1;
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x006768a4
tU32 gReplay_saved_frame_period = 0;

// GLOBAL: CARMA2_HW 0x006768f8
tU32 gReplay_saved_average_frame_period = 0;

// GLOBAL: CARMA2_HW 0x006768b0
tU32 gPipe_UNK_006768b0 = 0;

// GLOBAL: CARMA2_HW 0x00589338
double gDouble_00589338 = 1500.0;

// GLOBAL: CARMA2_HW 0x00589340
double gDouble_00589340 = 1.52587890625e-05;

// GLOBAL: CARMA2_HW 0x0058f1e8
int gPipe_session_search_limit = 1000;

/* gUNK_006a23b4 is defined in 22-replay.c, right after gReplay_pixelmaps */

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
/* The original S3 library is /Od code: locals live in a volatile stack struct. */
#ifdef _MSC_VER
#pragma optimize("", off)
#endif
// FUNCTION: CARMA2_HW 0x00564e5e
int C2_HOOK_FASTCALL FUN_00564e5e(int pSound) {
    extern tS3_descriptor* C2_HOOK_FASTCALL S3GetDescriptorByID(int pSample_id);
    struct {
        tS3_descriptor* descriptor;
        tS3_buffer_desc* buffer_description;
    } volatile locals;

    locals.descriptor = S3GetDescriptorByID(pSound);
    if (locals.descriptor == NULL) {
        return 0;
    }
    locals.buffer_description = locals.descriptor->buffer_description;
    return locals.buffer_description->sample_size * 1000 / locals.buffer_description->sample_rate;
}
