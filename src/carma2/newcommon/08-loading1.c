#include "08-loading1.h"

#include "09-funks.h"
#include "13-crush1.h"
#include "16-graphics1.h"
#include "19-font.h"
#include "23-piping.h"
#include "27-powerup.h"
#include "28-world3.h"
#include "30-opponent.h"
#include "38-flicplay.h"
#include "43-pratcam.h"
#include "49-physics.h"
#include "51-smash.h"
#include "52-errors.h"
#include "56-aiworld.h"
#include "60-phil.h"
#include "61-pedestrn.h"
#include "67-lighting.h"
#include "69-sound.h"
#include "70-packfile.h"
#include "41-utility.h"
#include "platform.h"
#include "globvars.h"
#include "globvrpb.h"
#include "rec2_macros.h"

#include <ctype.h>
#include <stdarg.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "c2_string.h"
#include "10-loading2.h"
#include "01-network.h"
#include "17-world2.h"
#include "32-spark.h"
#include "37-brucetrk.h"

#ifdef REC2_MATCHING

extern tU16 C2_HOOK_FASTCALL ReadU16(FILE* pF);
extern tU8 C2_HOOK_FASTCALL ReadU8(FILE* pF);
extern tS16 C2_HOOK_FASTCALL ReadS16(FILE* pF);
extern tS8 C2_HOOK_FASTCALL ReadS8(FILE* pF);
extern void C2_HOOK_FASTCALL WriteS32L(FILE* pF, tS32 pNumber);
extern void C2_HOOK_FASTCALL WriteS16L(FILE* pF, tS16 pNumber);
extern void C2_HOOK_FASTCALL WriteS8L(FILE* pF, tS8 pNumber);
extern void C2_HOOK_FASTCALL SkipBytes(FILE* pF, int pBytes_to_skip);
extern tS32 C2_HOOK_FASTCALL MemReadS32(char** pPtr);
#endif

// GLOBAL: CARMA2_HW 0x00655e30
int gDecode_thing = '@';

// GLOBAL: CARMA2_HW 0x0079efb8
tU32 gTime_stamp_for_this_munging;

// GLOBAL: CARMA2_HW 0x00658610
int gAllow_open_to_fail = 1;

// GLOBAL: CARMA2_HW 0x00658614
int g_source_exists = 1;

// GLOBAL: CARMA2_HW 0x006585f0
const tU8 gLong_key[16] = {
    0x6c, 0x1b, 0x99, 0x5f, 0xb9, 0xcd, 0x5f, 0x13,
    0xcb, 0x04, 0x20, 0x0e, 0x5e, 0x1c, 0xa1, 0x0e,
};

// GLOBAL: CARMA2_HW 0x00658600
const tU8 gOther_long_key[16] = {
    0x67, 0xa8, 0xd6, 0x26, 0xb6, 0xdd, 0x45, 0x1b,
    0x32, 0x7e, 0x22, 0x13, 0x15, 0xc2, 0x94, 0x37,
};

// GLOBAL: CARMA2_HW 0x00763540
int gFunk_groove_flags[30];


// FUNCTION: CARMA2_HW 0x0044bb80
void C2_HOOK_FASTCALL UnlockInterfaceStuff(void) {

}

// FUNCTION: CARMA2_HW 0x0044bb90
void C2_HOOK_FASTCALL DisposePhysicsObject(tPhysics_object* pObject) {

    if (pObject != NULL) {
        PHILRemoveObject(pObject);
        if (pObject->shape != (tPhysics_shape *)0x0) {
            FreeShapeList(pObject->shape);
        }
        if (pObject->physics_joint1 != (tPhysics_joint *)0x0) {
            FreePhysicsJoint(pObject->physics_joint1);
        }
        if (pObject->physics_joint2 != (tPhysics_joint *)0x0) {
            FreePhysicsJoint(pObject->physics_joint2);
        }
    }
    BrMemFree(pObject);
}

// FUNCTION: CARMA2_HW 0x0044bbe0
void C2_HOOK_FASTCALL DisposeCar(tCar_spec* pCar_spec, int pOwner) {
    int i;
    tCar_crush_spec* car_crush_spec;

    if (pCar_spec != NULL && pCar_spec->driver_name[0] != '\0') {
        gFunk_groove_flags[pCar_spec->fg_index] = 0;
        pCar_spec->driver_name[0] = '\0';
        if (pCar_spec->driver == eDriver_local_human) {
            for (i = 0; i < (int)REC2_ASIZE(pCar_spec->cockpit_images); i++) {
                if (pCar_spec->cockpit_images[i] != NULL) {
                    BrMemFree(pCar_spec->cockpit_images[i]);
                }
            }
            if (pCar_spec->speedo_image[0] != NULL) {
                BrPixelmapFree(pCar_spec->speedo_image[0]);
            }
            if (pCar_spec->speedo_image[1] != NULL) {
                BrPixelmapFree(pCar_spec->speedo_image[1]);
            }
            if (pCar_spec->tacho_image[0] != NULL) {
                BrPixelmapFree(pCar_spec->tacho_image[0]);
            }
            if (pCar_spec->tacho_image[1] != NULL) {
                BrPixelmapFree(pCar_spec->tacho_image[1]);
            }
            if (pCar_spec->gears_image != NULL) {
                BrPixelmapFree(pCar_spec->gears_image);
            }
            for (i = 0; i < pCar_spec->number_of_hands_images; i++) {
            if (pCar_spec->lhands_images[i] != NULL) {
                BrPixelmapFree(pCar_spec->lhands_images[i]);
            }
            if (pCar_spec->rhands_images[i] != NULL) {
                BrPixelmapFree(pCar_spec->rhands_images[i]);
            }
            }
            if (pCar_spec->prat_cam_left != NULL) {
                BrPixelmapFree(pCar_spec->prat_cam_left);
            }
            if (pCar_spec->prat_cam_top != NULL) {
                BrPixelmapFree(pCar_spec->prat_cam_top);
            }
            if (pCar_spec->prat_cam_right != NULL) {
                BrPixelmapFree(pCar_spec->prat_cam_right);
            }
            if (pCar_spec->prat_cam_bottom != NULL) {
                BrPixelmapFree(pCar_spec->prat_cam_bottom);
            }
            for (i = 0; i < (int)REC2_ASIZE(pCar_spec->damage_units); i++) {
                if (pCar_spec->damage_units[i].images != NULL) {
                    BrPixelmapFree(pCar_spec->damage_units[i].images);
                }
            }
            if (pCar_spec->damage_background != NULL) {
                BrPixelmapFree(pCar_spec->damage_background);
            }
            gProgram_state.car_name[0] = '\0';
        }
        for (i = 0; i < (int)REC2_ASIZE(pCar_spec->damage_programs); i++) {
            BrMemFree(pCar_spec->damage_programs[i].clauses);
        }
        car_crush_spec = pCar_spec->car_crush_spec;
        if (car_crush_spec != NULL) {
            TotallyRepairACar(pCar_spec);
            DisposeMasterCrushData(car_crush_spec, pCar_spec);
            pCar_spec->car_crush_spec = NULL;
        }
        DRActorEnumRecurse(pCar_spec->car_model_actor, DisposeCarActModDataCB, &pCar_spec->index);
        BrActorFree(pCar_spec->car_actor);
        pCar_spec->car_actor = NULL;
        if (pCar_spec->car_master_actor->parent != NULL) {
            BrActorRemove(pCar_spec->car_master_actor);
        }
        BrActorFree(pCar_spec->car_master_actor);
        pCar_spec->car_master_actor = NULL;
        pCar_spec->car_model_actor = NULL;
        DisposeFunkotronics(pOwner);
        DisposeGroovidelics(pOwner);
        DisposePhysicsObject(pCar_spec->collision_info);
        if (gNet_mode != eNet_mode_none) {
            ClearMatertrialSetFromStorageSpace(&gNet_cars_storage_space,
                pCar_spec->old_material_count, pCar_spec->new_material_count);
        }
        if (gProgram_state.racing && gNet_mode == eNet_mode_none) {
            ForceRebuildActiveCarList();
        }
    }
}

// FUNCTION: CARMA2_HW 0x0044be80
intptr_t C2_HOOK_CDECL DisposeCarActModDataCB(br_actor* pActor, void* pContext) {
    tUser_crush_data* crush_data = pActor->user;
    tCar_spec* car = pContext;
    int i;

    if (crush_data == NULL) {
        return 0;
    }
    for (i = 0; i < car->count_detail_levels; i++) {
        br_model* model = crush_data->models[i];

        if (model != NULL && model->user != NULL) {
            tUser_detail_level_model* model_data = model->user;

            if (model_data->field_0x4 != NULL) {
                FreeGroovidelic(model_data->field_0x4);
                model_data->field_0x4 = NULL;
            }
            BrMemFree(model_data);
            model->user = NULL;
        }
    }
    if (crush_data->crush_data != NULL) {
        FreeCrushData(crush_data->crush_data);
        crush_data->crush_data = NULL;
    }
    BrMemFree(crush_data);
    pActor->user = NULL;
    return 0;
}

// FUNCTION: CARMA2_HW 0x0044bf20
void C2_HOOK_FASTCALL FUN_0044bf20(tFUN_0044bf20_this* pThis) {

    BrActorRemove(pThis->actor);
    BrActorFree(pThis->actor);
}

// FUNCTION: CARMA2_HW 0x0044bf70
void C2_HOOK_FASTCALL DisposeRaceInfo(tRace_info* pRace_info) {

    // empty
}

// FUNCTION: CARMA2_HW 0x0044bf80
void C2_HOOK_FASTCALL LoadingNoOp(void) {
}
// FUNCTION: CARMA2_HW 0x0044bf90
// FUNCTION: CARMA2_SW 0x0044bd40
void C2_HOOK_FASTCALL FUN_0044bf90(br_pixelmap* pMap) {
    /* Unused */
    BrPixelmapFree(pMap);
}

// FUNCTION: CARMA2_HW 0x0044bfa0
void C2_HOOK_FASTCALL DisposeOpponentsCars(tRace_info* pRace_info) {
    int i;

    gCurrent_APO_potential_levels[0] = gProgram_state.current_car.power_up_slots[0];
    gCurrent_APO_potential_levels[1] = gProgram_state.current_car.power_up_slots[1];
    gCurrent_APO_potential_levels[2] = gProgram_state.current_car.power_up_slots[2];
    gCurrent_APO_levels[0] = gProgram_state.current_car.power_up_levels[0];
    gCurrent_APO_levels[1] = gProgram_state.current_car.power_up_levels[1];
    gCurrent_APO_levels[2] = gProgram_state.current_car.power_up_levels[2];
    DisposeCar(&gProgram_state.current_car, gProgram_state.current_car.index);
    for (i = 0; i < pRace_info->number_of_racers; i++) {
        PossibleService();
        if (pRace_info->opponent_list[i].index >= 0) {
            if (pRace_info->opponent_list[i].car_spec != NULL) {
                DisposeCar(pRace_info->opponent_list[i].car_spec, pRace_info->opponent_list[i].index);
                BrMemFree(pRace_info->opponent_list[i].car_spec);
            }
        }
    }
    ClearOutStorageSpace(&gOur_car_storage_space);
    ClearOutStorageSpace(&gTheir_cars_storage_space);
    gCurrent_race.number_of_racers = 0;
    gProgram_state.AI_vehicles.number_of_opponents = 0;
}

// FUNCTION: CARMA2_HW 0x0044c070
void C2_HOOK_FASTCALL DisposeRace(void) {

    RemoveTail();
    PossibleService();
    CleanUpSmashStuff();
    DisposeActionReplay();
    PossibleService();
    CloseDownPowerUps();
    PossibleService();
    if (!TranslationMode()) {
        DisposeFont(1);
        DisposeFont(2);
    }
    PossibleService();
    DisposeFont(6);
    DisposeFont(7);
    DisposeFont(8);
    DisposeFont(3);
    DisposeFont(4);
    DisposeFont(5);
    PossibleService();
    DisposeSavedShadeTables();
    PossibleService();
    DisposeSoundSources();
    PossibleService();
    KillLightingEffects();
    DisposeAIWorldRaceStuff();
    PossibleService();
    DisposePedStuff();
    PossibleService();
    DisposePratcam();
    PossibleService();
}

// FUNCTION: CARMA2_HW 0x0044c130
void C2_HOOK_FASTCALL DisposeGameIfNecessary(void) {
    int i;

    dr_dprintf("DisposeGameIfNecessary() - START");
    if (gNet_mode != eNet_mode_none) {
        NetLeaveGame(gCurrent_net_game);
    }
    dr_dprintf("DisposeGameIfNecessary() - Point 1");
    if (gGame_initialized) {
        gGame_initialized = 0;
        dr_dprintf("DisposeGameIfNecessary() - Point 2");
        if (gNet_mode_of_last_game != eNet_mode_none) {
            for (i = 0; i < gNumber_of_net_players; i++) {
                DisposeCar(gNet_players[i].car, gNet_players[i].car_index);
            }
            dr_dprintf("DisposeGameIfNecessary() - Point 3");
            PossibleService();
            LoadRaces(gRace_list, &gNumber_of_races, -1);
            DisposeStorageSpace(&gNet_cars_storage_space);
            gNo_current_game = 1;
            dr_dprintf("DisposeGameIfNecessary() - Point 4");
        }
        dr_dprintf("DisposeGameIfNecessary() - Point 5");
    }
    ShutdownNetIfRequired();
    dr_dprintf("DisposeGameIfNecessary() - END");
}

// FUNCTION: CARMA2_HW 0x0044c220
void C2_HOOK_FASTCALL DisposeTrack(void) {

    FreeTrack(&gProgram_state.track_spec);
}

// FUNCTION: CARMA2_HW 0x0048f830
tU32 C2_HOOK_FASTCALL ReadU32(FILE* pF) {
    tU32 raw_long;

    PFfread(&raw_long, sizeof(raw_long), 1, pF);
    // FIXME: byteswap for BE (introduce LittleEndianToNative macro)
    return raw_long;
}

// FUNCTION: CARMA2_HW 0x0048f850
// FUNCTION: CARMA2_SW 0x0048cac0
tU16 C2_HOOK_FASTCALL ReadU16(FILE* pF) {
    tU16 raw_short;

    PFfread(&raw_short, sizeof(raw_short), 1, pF);
    // FIXME: byteswap for BE
    return raw_short;
}

// FUNCTION: CARMA2_HW 0x0048f870
tU8 C2_HOOK_FASTCALL ReadU8(FILE* pF) {
    tU8 raw_byte;

    PFfread(&raw_byte, sizeof(raw_byte), 1, pF);
    return raw_byte;
}

// FUNCTION: CARMA2_HW 0x0048f890
float C2_HOOK_FASTCALL ReadF32(FILE* pF) {
    float f;
    tU32 raw_long;

    PFfread(&f, sizeof(f), 1, pF);
    raw_long = *(tU32*)&f;
    // FIXME: byteswap for BE
    f = *(float*)&raw_long;
    return f;
}

// FUNCTION: CARMA2_HW 0x0048f8b0
tS32 C2_HOOK_FASTCALL ReadS32(FILE* pF) {
    tS32 raw_long;

    PFfread(&raw_long, sizeof(raw_long), 1, pF);
    // FIXME: byteswap for BE
    return raw_long;
}

// FUNCTION: CARMA2_HW 0x0048f8d0
tS16 C2_HOOK_FASTCALL ReadS16(FILE* pF) {
    tS16 raw_short;

    PFfread(&raw_short, sizeof(raw_short), 1, pF);
    return raw_short;
}

// FUNCTION: CARMA2_HW 0x0048f8f0
tS8 C2_HOOK_FASTCALL ReadS8(FILE* pF) {
    tS8 raw_byte;

    PFfread(&raw_byte, sizeof(raw_byte), 1, pF);
    return raw_byte;
}

// FUNCTION: CARMA2_HW 0x0048f910
void C2_HOOK_FASTCALL WriteU32L(FILE* pF, tU32 pNumber) {
    tU32 raw_long;

    raw_long = pNumber;
    PFfwrite(&raw_long, sizeof(raw_long), 1, pF);
    // FIXME: byteswap for BE
}

// FUNCTION: CARMA2_HW 0x0048f930
void C2_HOOK_FASTCALL WriteU16L(FILE* pF, tU16 pNumber) {
    tU16 raw_short;

    raw_short = pNumber;
    PFfwrite(&raw_short, sizeof(raw_short), 1, pF);
    // FIXME: byteswap for BE
}

// FUNCTION: CARMA2_HW 0x0048f960
void C2_HOOK_FASTCALL WriteU8L(FILE* pF, tU8 pNumber) {
    tU8 raw_byte;

    raw_byte = pNumber;
    PFfwrite(&raw_byte, sizeof(raw_byte), 1, pF);
}

// FUNCTION: CARMA2_HW 0x0048f980
void C2_HOOK_FASTCALL WriteS32L(FILE* pF, tS32 pNumber) {
    tS32 raw_long;

    raw_long = pNumber;
    PFfwrite(&raw_long, sizeof(raw_long), 1, pF);
}

// FUNCTION: CARMA2_HW 0x0048f9a0
void C2_HOOK_FASTCALL WriteS16L(FILE* pF, tS16 pNumber) {
    tS16 raw_short;

    raw_short = pNumber;
    PFfwrite(&raw_short, sizeof(raw_short), 1, pF);
}

// FUNCTION: CARMA2_HW 0x0048f9d0
void C2_HOOK_FASTCALL WriteS8L(FILE* pF, tS8 pNumber) {
    tS8 raw_byte;

    raw_byte = pNumber;
    PFfwrite(&raw_byte, sizeof(raw_byte), 1, pF);
}

// FUNCTION: CARMA2_HW 0x0048f9f0
void C2_HOOK_FASTCALL SkipBytes(FILE* pF, int pBytes_to_skip) {

    PFfseek(pF, pBytes_to_skip, SEEK_CUR);
}

// FUNCTION: CARMA2_HW 0x0048fa00
tU32 C2_HOOK_FASTCALL MemReadU32(char** pPtr) {
    tU32 raw_long;

    memcpy(&raw_long, *pPtr, sizeof(raw_long));
    *pPtr += sizeof(raw_long);
    // FIXME: byteswap for BE
    return raw_long;
}

// FUNCTION: CARMA2_HW 0x0048fa10
tU16 C2_HOOK_FASTCALL MemReadU16(char** pPtr) {
    tU16 raw_short;

    memcpy(&raw_short, *pPtr, sizeof(raw_short));
    *pPtr += sizeof(raw_short);
    // FIXME: byteswap for BE
    return raw_short;
}

// FUNCTION: CARMA2_HW 0x0048fa20
tU8 C2_HOOK_FASTCALL MemReadU8(char** pPtr) {
    tU8 raw_byte;

    memcpy(&raw_byte, *pPtr, sizeof(raw_byte));
    *pPtr += sizeof(raw_byte);
    return raw_byte;
}

// FUNCTION: CARMA2_HW 0x0048fa30
tS32 C2_HOOK_FASTCALL MemReadS32(char** pPtr) {
    tS32 raw_long;

    memcpy(&raw_long, *pPtr, sizeof(raw_long));
    *pPtr += sizeof(raw_long);
    return raw_long;
}

// FUNCTION: CARMA2_HW 0x0048fa40
tS16 C2_HOOK_FASTCALL MemReadS16(char** pPtr) {
    tS16 raw_short;

    memcpy(&raw_short, *pPtr, sizeof(raw_short));
    *pPtr += sizeof(raw_short);
    // FIXME: byteswap for BE
    return raw_short;
}

// FUNCTION: CARMA2_HW 0x0048fa50
tS8 C2_HOOK_FASTCALL MemReadS8(char** pPtr) {
    tS8 raw_byte;

    memcpy(&raw_byte, *pPtr, sizeof(raw_byte));
    *pPtr += sizeof(raw_byte);
    return raw_byte;
}

// FUNCTION: CARMA2_HW 0x0048fa60
void C2_HOOK_FASTCALL MemSkipBytes(char** pPtr, int pBytes_to_skip) {

    *pPtr += pBytes_to_skip;
}

// FUNCTION: CARMA2_HW 0x0048fa70
int C2_HOOK_FASTCALL GetALineAndInterpretCommand(FILE* pF, const char** pString_list, int pCount) {
    int i;
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    for (i = 0; i < pCount; i++) {
        if (DRStricmp(str, pString_list[i]) == 0) {
            return i;
        }
    }
    return -1;
}

// FUNCTION: CARMA2_HW 0x0048fb00
int C2_HOOK_FASTCALL GetAnInt(FILE* pF) {
    char s[256];
    int value;
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%d", &value);
    return value;
}

// FUNCTION: CARMA2_HW 0x0048fb50
tU32 C2_HOOK_FASTCALL BinIntegerToInteger(tU32 pValue) {
    tU32 result;
    tU32 v;

    result = 0;
    for (v = pValue; v != 0; v /= 10) {
        result = (v % 10) | (result + result);
    }
    return result;
}

// FUNCTION: CARMA2_HW 0x0048fb80
br_scalar C2_HOOK_FASTCALL GetAScalar(FILE* pF) {

    return GetAFloat(pF);
}

// FUNCTION: CARMA2_HW 0x0048fc20
void C2_HOOK_FASTCALL GetPairOfFloats(FILE* pF, float* pF1, float* pF2) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF2);
}

// FUNCTION: CARMA2_HW 0x0048fc90
void C2_HOOK_FASTCALL GetThreeFloats(FILE * pF, float* pF1, float* pF2, float* pF3) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF2);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF3);
}

// FUNCTION: CARMA2_HW 0x0048fd30
void C2_HOOK_FASTCALL GetAVector3(FILE* pF, br_vector3* pV) {

    GetThreeFloats(pF, &pV->v[0], &pV->v[1], &pV->v[2]);
}

// FUNCTION: CARMA2_HW 0x0048fdc0
void C2_HOOK_FASTCALL GetPairOfInts(FILE* pF, int* pF1, int* pF2) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%d", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF2);
}

// FUNCTION: CARMA2_HW 0x0048fe30
void C2_HOOK_FASTCALL GetThreeInts(FILE* pF, int* pF1, int* pF2, int* pF3) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%d", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF2);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF3);
}

// FUNCTION: CARMA2_HW 0x00490020
void C2_HOOK_FASTCALL GetFourInts(FILE* pF, int* pF1, int* pF2, int* pF3, int* pF4) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%d", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF2);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF3);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%d", pF4);
}

// FUNCTION: CARMA2_HW 0x004900e0
float C2_HOOK_FASTCALL GetAFloat(FILE* pF) {
    char s[256];
    char *str;
    float f;

    PossibleService();
    GetALineWithNoPossibleService(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", &f);
    return f;
}

// FUNCTION: CARMA2_HW 0x00490130
void C2_HOOK_FASTCALL GetPairOfScalars(FILE* pF, br_scalar* pS1, br_scalar* pS2) {
    float f1;
    float f2;

    GetPairOfFloats(pF, &f1, &f2);
    *pS1 = f1;
    *pS2 = f2;
}

// FUNCTION: CARMA2_HW 0x004901c0
void C2_HOOK_FASTCALL GetThreeScalars(FILE* pF, br_scalar* pS1, br_scalar* pS2, br_scalar* pS3) {
    float f1;
    float f2;
    float f3;

    GetThreeFloats(pF, &f1, &f2, &f3);
    *pS1 = f1;
    *pS2 = f2;
    *pS3 = f3;
}

// FUNCTION: CARMA2_HW 0x00490270
void C2_HOOK_FASTCALL GetFourScalars(FILE* pF, br_scalar* pS1, br_scalar* pS2, br_scalar* pS3, br_scalar* pS4) {
    char s[256];
    char* str;
    float f1;
    float f2;
    float f3;
    float f4;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", &f1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", &f2);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", &f3);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", &f4);
    *pS1 = f1;
    *pS2 = f2;
    *pS3 = f3;
    *pS4 = f4;
}

// FUNCTION: CARMA2_HW 0x00490460
void C2_HOOK_FASTCALL GetNScalars(FILE* pF, int n, br_scalar* pS) {
    char s[256];
    char* str;
    float f;
    int i;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    for (i = 0; i < n; i++) {
        sscanf(str, "%f", &f);
        pS[i] = f;
        str = strtok(NULL, "\t ,/");
    }
}

// FUNCTION: CARMA2_HW 0x004904e0
void C2_HOOK_FASTCALL GetPairOfFloatPercents(FILE* pF, float* pF1, float* pF2) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF2);
    *pF1 = *pF1 / 100.0f;
    *pF2 = *pF2 / 100.0f;
}

// FUNCTION: CARMA2_HW 0x00490570
void C2_HOOK_FASTCALL GetThreeFloatPercents(FILE* pF, float* pF1, float* pF2, float* pF3) {
    char s[256];
    char* str;

    GetALineAndDontArgue(pF, s);
    str = strtok(s, "\t ,/");
    sscanf(str, "%f", pF1);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF2);
    str = strtok(NULL, "\t ,/");
    sscanf(str, "%f", pF3);
    *pF1 = *pF1 / 100.0f;
    *pF2 = *pF2 / 100.0f;
    *pF3 = *pF3 / 100.0f;
}

// FUNCTION: CARMA2_HW 0x00490630
void C2_HOOK_FASTCALL GetAString(FILE* pF, char* pString) {
    char s[256];
    char* str;

    PossibleService();
    GetALineWithNoPossibleService(pF, s);
    str = strtok(s, "\t ,/");
    strcpy(pString, str);
}

// FUNCTION: CARMA2_HW 0x00490690
void C2_HOOK_FASTCALL StripCRNL(char* line) {
    char* loc;

    loc = strchr(line, '\n');
    if (loc != NULL) {
        *loc = '\0';
    }

    loc = strchr(line, '\r');
    if (loc != NULL) {
        *loc = '\0';
    }
}

// FUNCTION: CARMA2_HW 0x004906c0
void C2_HOOK_CDECL SubsStringJob(char *pFormat, ...) {
    char *str;
    char temp[256];
    va_list ap;

    va_start(ap, pFormat);
    while ((str = strchr(pFormat, '%')) != NULL) {
        char *arg = va_arg(ap, char*);
        StripCRNL(arg);
        strcpy(temp, str + 1);
        strcpy(str, arg);
        strcat(pFormat, temp);
    }
    va_end(ap);
}

// FUNCTION: CARMA2_HW 0x004907b0
void C2_HOOK_FASTCALL EncodeLine_DEMO(char* pS) {
    int len;
    int seed;
    int i;

    len = strlen(pS);
    if (len != 0) {
        do {
            if (pS[len - 1] != '\r' && pS[len - 1] != '\n') {
                break;
            }
            pS[len - 1] = '\0';
            len--;
        } while (len != 0);
    }
    i = 0;
    seed = len % 16;
    if (len > 0) {
        do {
            if (pS[i] == '\t') {
                pS[i] = (char)0x9f;
            }
            pS[i] = ((gLong_key[seed] ^ (pS[i] - 0x20)) & 0x7f) + 0x20;
            seed += 7;
            seed %= 16;
            if (pS[i] == (char)0x9f) {
                pS[i] = '\t';
            }
            i++;
        } while (i < len);
    }
}

static void StripCRNLPrefix(char *line) {

    while (line[0] == ' ' || line[0] == '\t') {
        memmove(line, &line[1], strlen(line) - 1);
    }
}

static void C2_HOOK_FASTCALL DecodeLine2(char* pS) {
    int len;
    int seed;
    int i;
    unsigned char c;
    const tU8* key;

    len = strlen(pS);
    key = gLong_key;
    while (len > 0 && (pS[len - 1] == '\r' || pS[len - 1] == '\n')) {
        len--;
        pS[len] = '\0';
    }
    seed = len % 16;
    for (i = 0; i < len; i++) {
        c = pS[i];
        if (i >= 2) {
            if (pS[i - 1] == '/' && pS[i - 2] == '/') {
                key = gOther_long_key;
            }
        }
        if (c == '\t') {
            c = 0x9f;
        }

        c -= 0x20;
        c ^= key[seed];
        c &= 0x7f;
        c += 0x20;
        pS[i] = c;

        seed += 7;
        seed %= 16;

        if (c == 0x9f) {
            pS[i] = '\t';
        }
    }
}

static void C2_HOOK_FASTCALL EncodeLine2(char* pS) {
    int len;
    int seed;
    int i;
    int comment_count;
    unsigned char c;
    const tU8* key;

    len = strlen(pS);
    comment_count = 0;
    key = gLong_key;
    while (len > 0 && (pS[len - 1] == '\r' || pS[len - 1] == '\n')) {
        len--;
        pS[len] = '\0';
    }

    seed = len % 16;

    for (i = 0; i < len; i++) {
        if (comment_count == 2) {
            key = gOther_long_key;
        }
        if (pS[i] == '/') {
            comment_count += 1;
        } else {
            comment_count = 0;
        }
        if (pS[i] == '\t') {
            pS[i] = (char)0x9f;
        }

        c = pS[i] - 0x20;
        c ^= key[seed];
        c &= 0x7f;
        c += 0x20;
        pS[i] = c;

        seed += 7;
        seed %= 16;

        if (c == 0x9f) {
            pS[i] = '\t';
        }
    }
}

// FUNCTION: CARMA2_HW 0x00490840
void C2_HOOK_FASTCALL EncodeFile(char* pThe_path) {
    FILE* f;
    FILE* d;
    char line[257];
    char new_file[256];
    char* result;
    int ch;
    int decode;
    int len;
    int count;

    len = strlen(pThe_path);
    strcpy(new_file, pThe_path);
    memcpy(&new_file[len - 3], "ENC", 4);

    f = PFfopen(pThe_path, "rt");
    if (f == NULL) {
        FatalError(kFatalError_CantOpen_S, pThe_path);
    }

    ch = PFfgetc(f);
    PFungetc(ch, f);

    if (gDecode_thing == '@' && ch == '@') {
        PFfclose(f);
        return;
    }

    d = PFfopen(new_file, "wb");
    if (d == NULL) {
        FatalError(kFatalError_CantOpen_S, new_file);
    }

    result = &line[1];

    for (;;) {
        if (PFfgets(result, 256, f) != NULL) {
            if (result[0] == '@') {
                decode = 1;
            } else {
                decode = 0;
                StripCRNLPrefix(result);
            }

            if (decode) {
                DecodeLine2(&result[decode]);
            } else {
                EncodeLine2(&result[decode]);
            }

            line[0] = '@';
            fputs(&line[decode * 2], d);
            count = -1;
            while (1) {
                count++;
                ch = PFfgetc(f);
                if (ch != '\r' && ch != '\n') {
                    break;
                }
            }
            if (count > 2) {
                fputc('\r', d);
                fputc('\n', d);
            }
            fputc('\r', d);
            fputc('\n', d);

            if (ch != EOF) {
                PFungetc(ch, f);
            }
        }
        if (PFfeof(f)) {
            break;
        }
    }
    PFfclose(f);
    PFfclose(d);

    PDFileUnlock(pThe_path);
    remove(pThe_path);
    rename(new_file, pThe_path);
}


// FUNCTION: CARMA2_HW 0x00490b90
void C2_HOOK_FASTCALL EncodeAllFilesInDirectory(char* pThe_path) {
    char path[256];

    PathCat(path, gApplication_path, pThe_path);
    PFForEveryFile(path, (tPDForEveryFileRecurse_cbfn)EncodeFileWrapper);
}

// FUNCTION: CARMA2_HW 0x00490bc0
void C2_HOOK_FASTCALL EncodeFileWrapper(char* pThe_path) {
    int len;

    len = strlen(pThe_path);
    if (strcmp(&pThe_path[len - 4], ".TXT") != 0) {
        return;
    }
    if (strcmp(&pThe_path[len - 12], "DKEYMAP0.TXT") == 0
            || strcmp(&pThe_path[len - 12], "DKEYMAP1.TXT") == 0
            || strcmp(&pThe_path[len - 12], "DKEYMAP2.TXT") == 0
            || strcmp(&pThe_path[len - 12], "DKEYMAP3.TXT") == 0
            || strcmp(&pThe_path[len - 12], "KEYMAP_0.TXT") == 0
            || strcmp(&pThe_path[len - 12], "KEYMAP_1.TXT") == 0
            || strcmp(&pThe_path[len - 12], "KEYMAP_2.TXT") == 0
            || strcmp(&pThe_path[len - 12], "KEYMAP_3.TXT") == 0
            || strcmp(&pThe_path[len - 11], "OPTIONS.TXT") == 0
            || strcmp(&pThe_path[len - 12], "KEYNAMES.TXT") == 0
            || strcmp(&pThe_path[len - 10], "KEYMAP.TXT") == 0
            || strcmp(&pThe_path[len - 9], "PATHS.TXT") == 0) {
        return;
    }
    EncodeFile(pThe_path);
}

// FUNCTION: CARMA2_HW 0x00490ec0
// FUNCTION: CARMA2_SW 0x0048e130
void C2_HOOK_FASTCALL SkipNLines(FILE* pF) {
    int i;
    int count;
    char s[256];

    count = GetAnInt(pF);
    for (i = 0; i < count; i++) {
        GetALineAndDontArgue(pF, s);
    }
}

// FUNCTION: CARMA2_HW 0x00490f30
char * C2_HOOK_FASTCALL GetALineWithNoPossibleService(FILE* pF, char* pS) {
    char* result;
    size_t len;
    char s[256];
    int ch;

    do {
        result = PFfgets(s, sizeof(s), pF);
        if (result == NULL) {
            break;
        }
        while (*result == ' ' || *result == '\t') {
            result++;
        }

        while (1) {
            ch = PFfgetc(pF);
            if (ch != '\r' && ch != '\n') {
                break;
            }
        }
        if (ch != -1) {
            PFungetc(ch, pF);
        }
    } while (!isalnum((unsigned char)*result)
             && *result != '*'
             && *result != '-'
             && *result != '+'
             && *result != '.'
             && *result != '!'
             && *result != '&'
             && *result != '}'
             && *result != '{'
             && *result != '~'
             && *result != '('
             && *result != '\''
             && *result != '\"'
             && (unsigned char)*result < 0x80);

    if (result != NULL) {
        len = strlen(result);
        /* the original's && binds first, so it also tests result[len - 1] when len is 0 */
        if ((len != 0 && result[len - 1] == '\n') || result[len - 1] == '\r') {
            result[len - 1] = '\0';
            len--;
        }
        /* the original's && binds first, so it also tests result[len - 1] when len is 0 */
        if ((len != 0 && result[len - 1] == '\n') || result[len - 1] == '\r') {
            result[len - 1] = '\0';
            len--;
        }
        memcpy(pS, result, len + 1);
#ifdef REC2_FIX_BUGS
        result = pS;
#endif
    } else {
        pS[0] = '\0';
    }
    return result;

}

// FUNCTION: CARMA2_HW 0x00491090
char * C2_HOOK_FASTCALL GetALineAndDontArgue(FILE* pF, char* pS) {

    PossibleService();
    return GetALineWithNoPossibleService(pF, pS);
}

FILE* OldDRfopen(const char* pFilename, const char* pMode) {
    FILE* fp;

    fp = PFfopen(pFilename, pMode);
    if (fp == NULL) {
        const char* data_pos;
        char source_check[256];

        if (gCD_fully_installed) {
            return NULL;
        }
        if (g_source_exists == 1) {
            char general_file[256];
            char paths_file[256];
            char source_check[256];

            strcpy(general_file, "DATA");
            strcat(general_file, gDir_separator);
            strcat(general_file, "GENERAL.TXT");
            strcpy(paths_file, gApplication_path);
            strcat(paths_file, gDir_separator);
            strcat(paths_file, "PATHS.TXT");
            if (!PDCheckDriveExists(paths_file)) {
                g_source_exists = 0;
                return NULL;
            }
            fp = PFfopen(paths_file, "rt");
            if (fp == NULL) {
                g_source_exists = 0;
                return NULL;
            }
            source_check[0] = '\0';
            PossibleService();
            GetALineWithNoPossibleService(fp, source_check);
            if (strchr(gDir_separator, source_check[strlen(source_check) - 1]) == NULL) {
                strcat(source_check, gDir_separator);
            }
            strcat(source_check, general_file);
            PFfclose(fp);
            if (!PDCheckDriveExists(source_check)) {
                PDFatalError("Carmageddon CD not in drive.");
                if (gCD_fully_installed) {
                    g_source_exists = 0;
                }
            } else {
                g_source_exists += 1;
            }
        }
        if (g_source_exists == 0) {
            return NULL;
        }
        data_pos = strstr(pFilename, "DATA");
        if (data_pos == NULL) {
            return NULL;
        }

        if (!GetRegisterSourceLocation(source_check)) {
            return NULL;
        }
        if (strchr(gDir_separator, source_check[strlen(source_check) - 1]) == NULL) {
            strcat(source_check, gDir_separator);
        }
        strcat(source_check, data_pos);
        if (!PDCheckDriveExists(source_check)) {
            return NULL;
        }
        return PFfopen(source_check, pMode);
    } else {
        int len;
        char ch;

        if (!gDecode_thing) {
            return fp;
        }
        len = strlen(pFilename);
        if (strcmp(&pFilename[len - 4], ".TXT") != 0
                || strcmp(&pFilename[len - 12], "DKEYMAP0.TXT") == 0
                || strcmp(&pFilename[len - 12], "DKEYMAP1.TXT") == 0
                || strcmp(&pFilename[len - 12], "DKEYMAP2.TXT") == 0
                || strcmp(&pFilename[len - 12], "DKEYMAP3.TXT") == 0
                || strcmp(&pFilename[len - 12], "KEYMAP_0.TXT") == 0
                || strcmp(&pFilename[len - 12], "KEYMAP_1.TXT") == 0
                || strcmp(&pFilename[len - 12], "KEYMAP_2.TXT") == 0
                || strcmp(&pFilename[len - 12], "KEYMAP_3.TXT") == 0
                || strcmp(&pFilename[len - 11], "OPTIONS.TXT") == 0
                || strcmp(&pFilename[len - 12], "KEYNAMES.TXT") == 0
                || strcmp(&pFilename[len - 10], "KEYMAP.TXT") == 0
                || strcmp(&pFilename[len - 9], "PATHS.TXT") == 0
                || strcmp(&pFilename[len - 11], "PRATCAM.TXT") == 0) {
            return fp;
        }
        ch = PFfgetc(fp);
        if (ch == gDecode_thing) {
            PFungetc(ch, fp);
            return fp;
        }
        PFfclose(fp);
        return NULL;
    }
}

// FUNCTION: CARMA2_HW 0x004910b0
void C2_HOOK_FASTCALL AllowOpenToFail(void) {

    gAllow_open_to_fail = 1;
}

// FUNCTION: CARMA2_HW 0x004910c0
void C2_HOOK_FASTCALL DoNotAllowOpenToFail(void) {

}

// FUNCTION: CARMA2_HW 0x004910d0
int C2_HOOK_FASTCALL GetRegisterSourceLocation(char* pSource_location) {
#ifdef REC2_MATCHING
    HKEY hKey;
    LONG status;
    char message[256];

    DWORD size = 255;
    status = RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\SCI\\CARMAGEDDON2", 0, KEY_ALL_ACCESS, &hKey);
    if (status == ERROR_SUCCESS) {
        status = RegQueryValueExA(hKey, "SourceLocation", NULL, NULL, (LPBYTE)pSource_location, &size);
        if (status == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return 1;
        } else {
            FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, NULL, status, 0, message, size, NULL);
            RegCloseKey(hKey);
        }
    }
    return 0;
#else
    strcpy(pSource_location, "DATA");
    return 1;
#endif
}

// GetCDPathFromPathsTxtFile

// PARTIAL 8.57%: DRfopen 0x00491170 [rec2-worker] - frame size mismatch (ours 0x464 vs orig 0x560), missing code in most sections, structure diffs in S01, S06, S14, S16

#ifndef _WIN32
/* No registry or CD-install lookup outside Windows: open the file directly. */
FILE* C2_HOOK_FASTCALL DRfopen(const char* pFilename, const char* pMode) {
    return PFfopen(pFilename, pMode);
}
#else
// FUNCTION: CARMA2_HW 0x00491170
FILE* C2_HOOK_FASTCALL DRfopen(const char* pFilename, const char* pMode) {
    HKEY hKey;
    HKEY hKey2;
    LONG regStatus;
    DWORD regType;
    DWORD regSize;
    int driveCheck;
    int strCompareResult;
    const char* strPtr;
    char* strPtr2;
    char* writePtr;
    char buffer_A[256];
    char buffer_B[256];
    char buffer_C[256];
    char buffer_D[336];
    char lastChar;
    FILE* fp2;

    hKey = (HKEY)PFfopen(pFilename, pMode);
    if (hKey == (HKEY)0x0) {
        if (gCD_fully_installed != 0) {
            hKey = (HKEY)0x0;
            goto LAB_0049186a;
        }
        if (g_source_exists == 1) {
            lastChar = gDir_separator[0];
            buffer_A[0] = lastChar;
            *(DWORD*)&buffer_A[1] = *(DWORD*)"DATA";
            buffer_A[5] = '\0';
            strPtr = gDir_separator;
            while (*strPtr != '\0') {
                strPtr++;
            }
            strPtr2 = (char*)&buffer_A[1];
            while (*strPtr2 != '\0') {
                strPtr2++;
            }
            for (regSize = (DWORD)(strPtr - gDir_separator) >> 2; regSize != 0; regSize--) {
                *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                strPtr += 4;
                strPtr2 += 4;
            }
            for (regSize = (DWORD)(strPtr - gDir_separator) & 3; regSize != 0; regSize--) {
                *strPtr2 = *strPtr;
                strPtr++;
                strPtr2++;
            }
            regSize = 0xffffffff;
            strPtr = "GENERAL.TXT";
            while (*strPtr != '\0') {
                strPtr++;
                regSize--;
            }
            regSize = ~regSize;
            buffer_A[0] = '\0';
            strPtr2 = (char*)&buffer_A[1];
            while (*strPtr2 != '\0') {
                strPtr2++;
            }
            strPtr = strPtr - regSize;
            strPtr2 = strPtr2 - 1;
            for (regType = regSize >> 2; regType != 0; regType--) {
                *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                strPtr += 4;
                strPtr2 += 4;
            }
            for (regSize = regSize & 3; regSize != 0; regSize--) {
                *strPtr2 = *strPtr;
                strPtr++;
                strPtr2++;
            }
            regSize = 0xffffffff;
            strPtr = gApplication_path;
            while (*strPtr != '\0') {
                strPtr++;
                regSize--;
            }
            regSize = ~regSize;
            strPtr = strPtr - regSize;
            strPtr2 = buffer_B;
            for (regType = regSize >> 2; regType != 0; regType--) {
                *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                strPtr += 4;
                strPtr2 += 4;
            }
            for (regSize = regSize & 3; regSize != 0; regSize--) {
                *strPtr2 = *strPtr;
                strPtr++;
                strPtr2++;
            }
            regSize = 0xffffffff;
            strPtr = "PATHS.TXT";
            while (*strPtr != '\0') {
                strPtr++;
                regSize--;
            }
            regSize = ~regSize;
            strPtr = strPtr - regSize;
            for (regType = regSize >> 2; regType != 0; regType--) {
                *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                strPtr += 4;
                strPtr2 += 4;
            }
            for (regSize = regSize & 3; regSize != 0; regSize--) {
                *strPtr2 = *strPtr;
                strPtr++;
                strPtr2++;
            }
            driveCheck = PDCheckDriveExists(buffer_B);
            if (driveCheck == 0) {
                g_source_exists = 0;
                hKey = (HKEY)0x0;
                goto LAB_0049186a;
            }
            fp2 = PFfopen(buffer_B, "rt");
            if (fp2 == (FILE*)0x0) {
                g_source_exists = 0;
                hKey = (HKEY)0x0;
                goto LAB_0049186a;
            }
            buffer_C[0] = '\0';
            PossibleService();
            GetALineWithNoPossibleService(fp2, buffer_C);
            strPtr = strchr(gDir_separator, (int)buffer_C[strlen(buffer_C) - 1]);
            if (strPtr == (char*)0x0) {
                strPtr = gDir_separator;
                while (*strPtr != '\0') {
                    strPtr++;
                }
                regSize = 0xffffffff;
                strPtr2 = buffer_C;
                while (*strPtr2 != '\0') {
                    strPtr2++;
                    regSize--;
                }
                regSize = ~regSize;
                strPtr2 = strPtr2 - regSize;
                writePtr = (char*)(strPtr - 1);
                for (regType = regSize >> 2; regType != 0; regType--) {
                    *(DWORD*)writePtr = *(DWORD*)strPtr2;
                    strPtr2 += 4;
                    writePtr += 4;
                }
                for (regSize = regSize & 3; regSize != 0; regSize--) {
                    *writePtr = *strPtr2;
                    strPtr2++;
                    writePtr++;
                }
            }
            regSize = 0xffffffff;
            strPtr = (char*)&buffer_A[1];
            while (*strPtr != '\0') {
                strPtr++;
                regSize--;
            }
            regSize = ~regSize;
            strPtr2 = buffer_C;
            while (*strPtr2 != '\0') {
                strPtr2++;
            }
            strPtr = strPtr - regSize;
            strPtr2 = strPtr2 - 1;
            for (regType = regSize >> 2; regType != 0; regType--) {
                *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                strPtr += 4;
                strPtr2 += 4;
            }
            for (regSize = regSize & 3; regSize != 0; regSize--) {
                *strPtr2 = *strPtr;
                strPtr++;
                strPtr2++;
            }
            PFfclose(fp2);
            driveCheck = PDCheckDriveExists(buffer_C);
            if (driveCheck == 0) {
                PDFatalError((char*)0x658724);
                if (gCD_fully_installed != 0) {
                    g_source_exists = 0;
                }
            } else {
                g_source_exists = g_source_exists + 1;
            }
        }
        hKey = (HKEY)PFfopen(pFilename, pMode);
        if (g_source_exists == 0) goto LAB_0049186a;
        strPtr = strstr(pFilename, "DATA");
        if (strPtr == (char*)0x0) {
            hKey = (HKEY)0x0;
            goto LAB_0049186a;
        }
        regSize = 0xff;
        regStatus = RegOpenKeyExA((HKEY)0x80000002, "SOFTWARE\\SCI\\CARMAGEDDON2", 0, 0xf003f, &hKey2);
        if (regStatus == 0) {
            regType = 0;
            regSize = 0xff;
            regStatus = RegQueryValueExA(hKey2, "SourceLocation", (LPDWORD)0x0, (LPDWORD)0x0, (LPBYTE)buffer_C, &regSize);
            if (regStatus == 0) {
                RegCloseKey(hKey2);
                regSize = 0xffffffff;
                strPtr2 = buffer_C;
                while (*strPtr2 != '\0') {
                    strPtr2++;
                    regSize--;
                }
                strPtr = strchr(gDir_separator, (int)buffer_C[~regSize - 2]);
                if (strPtr == (char*)0x0) {
                    regSize = 0xffffffff;
                    strPtr = gDir_separator;
                    while (*strPtr != '\0') {
                        strPtr++;
                        regSize--;
                    }
                    regSize = ~regSize;
                    strPtr2 = buffer_C;
                    while (*strPtr2 != '\0') {
                        strPtr2++;
                    }
                    strPtr = strPtr - regSize;
                    strPtr2 = strPtr2 - 1;
                    for (regType = regSize >> 2; regType != 0; regType--) {
                        *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                        strPtr += 4;
                        strPtr2 += 4;
                    }
                    for (regSize = regSize & 3; regSize != 0; regSize--) {
                        *strPtr2 = *strPtr;
                        strPtr++;
                        strPtr2++;
                    }
                }
                regSize = 0xffffffff;
                while (*strPtr != '\0') {
                    strPtr++;
                    regSize--;
                }
                regSize = ~regSize;
                strPtr2 = buffer_C;
                while (*strPtr2 != '\0') {
                    strPtr2++;
                }
                strPtr = strPtr - regSize;
                strPtr2 = strPtr2 - 1;
                for (regType = regSize >> 2; regType != 0; regType--) {
                    *(DWORD*)strPtr2 = *(DWORD*)strPtr;
                    strPtr += 4;
                    strPtr2 += 4;
                }
                for (regSize = regSize & 3; regSize != 0; regSize--) {
                    *strPtr2 = *strPtr;
                    strPtr++;
                    strPtr2++;
                }
                driveCheck = PDCheckDriveExists(buffer_C);
                if (driveCheck == 0) {
                    hKey = (HKEY)0x0;
                } else {
                    hKey2 = (HKEY)PFfopen(pFilename, pMode);
                    hKey = hKey2;
                }
            } else {
                FormatMessageA(0x1000, (LPCVOID)0x0, regStatus, 0, (LPSTR)&buffer_A[4], regSize, (va_list*)0x0);
                RegCloseKey(hKey2);
                hKey = (HKEY)0x0;
            }
            goto LAB_0049186a;
        }
    } else {
        regSize = 0xffffffff;
        strPtr = pFilename;
        while (*strPtr != '\0') {
            strPtr++;
            regSize--;
        }
        regSize = ~regSize;
        regType = regSize - 1;
        hKey2 = hKey;
        if (gDecode_thing == 0) goto LAB_0049186a;
        strPtr2 = "DKEYMAP0.TXT";
        strPtr = pFilename + (regSize - 5);
        do {
            lastChar = *strPtr;
            if (lastChar < *strPtr2) {
                strCompareResult = 1;
                goto LAB_00491546;
            }
            if (lastChar != *strPtr2) {
                strCompareResult = -1;
                goto LAB_00491546;
            }
            if (lastChar == 0) break;
            lastChar = strPtr[1];
            if (lastChar < strPtr2[1]) {
                strCompareResult = 1;
                goto LAB_00491546;
            }
            if (lastChar != strPtr2[1]) {
                strCompareResult = -1;
                goto LAB_00491546;
            }
            strPtr += 2;
            strPtr2 += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_00491546:
        if (strCompareResult != 0) goto LAB_0049186a;
        strPtr = "DKEYMAP0.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_00491586;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_00491586;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_00491586;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_00491586;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_00491586:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "DKEYMAP1.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_004915be;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_004915be;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_004915be;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_004915be;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_004915be:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "DKEYMAP2.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_004915f6;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_004915f6;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_004915f6;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_004915f6;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_004915f6:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "DKEYMAP3.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_0049162e;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_0049162e;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_0049162e;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_0049162e;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_0049162e:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYMAP_0.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_00491666;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_00491666;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_00491666;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_00491666;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_00491666:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYMAP_1.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_0049169e;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_0049169e;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_0049169e;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_0049169e;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_0049169e:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYMAP_2.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_004916d6;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_004916d6;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_004916d6;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_004916d6;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_004916d6:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYMAP_3.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xd));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_0049170e;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_0049170e;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_0049170e;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_0049170e;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_0049170e:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "OPTIONS.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xc));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_0049174e;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_0049174e;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_0049174e;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_0049174e;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_0049174e:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYNAMES.TXT";
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_00491786;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_00491786;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_00491786;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_00491786;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_00491786:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "KEYMAP.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 0xb));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_004917c8;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_004917c8;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_004917c8;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_004917c8;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_004917c8:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "PATHS.TXT";
        strPtr2 = (char*)(pFilename + (regSize - 10));
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_00491806;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_00491806;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_00491806;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_00491806;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_00491806:
        if (strCompareResult == 0) goto LAB_0049186a;
        strPtr = "PRATCAM.TXT";
        do {
            lastChar = *strPtr2;
            if (lastChar < *strPtr) {
                strCompareResult = 1;
                goto LAB_0049183a;
            }
            if (lastChar != *strPtr) {
                strCompareResult = -1;
                goto LAB_0049183a;
            }
            if (lastChar == 0) break;
            lastChar = strPtr2[1];
            if (lastChar < strPtr[1]) {
                strCompareResult = 1;
                goto LAB_0049183a;
            }
            if (lastChar != strPtr[1]) {
                strCompareResult = -1;
                goto LAB_0049183a;
            }
            strPtr2 += 2;
            strPtr += 2;
        } while (lastChar != 0);
        strCompareResult = 0;
    LAB_0049183a:
        if (strCompareResult == 0) goto LAB_0049186a;
        lastChar = DRfgetc2((FILE*)hKey2);
        if (lastChar == gDecode_thing) {
            PFungetc(lastChar, (FILE*)hKey2);
            hKey = hKey2;
            goto LAB_0049186a;
        }
        PFfclose((FILE*)hKey2);
    }
    hKey = (HKEY)0x0;
LAB_0049186a:
    if (hKey == (HKEY)0x0 && gAllow_open_to_fail == 0) {
        regSize = 0xff;
        regStatus = RegOpenKeyExA((HKEY)0x80000002, "SOFTWARE\\SCI\\CARMAGEDDON2", 0, 0xf003f, &hKey2);
        if (regStatus == 0) {
            regType = 0;
            regSize = 0xff;
            regStatus = RegQueryValueExA(hKey2, "SourceLocation", (LPDWORD)0x0, (LPDWORD)0x0, (LPBYTE)buffer_C, &regSize);
            if (regStatus == 0) {
                RegCloseKey(hKey2);
                driveCheck = PDCheckDriveExists(buffer_C);
                if (driveCheck == 0) {
                    if (gMisc_strings[0] != 0) {
                        PFungetc((int)GetMiscString(eMiscString_could_not_find_carmageddon_cd), (FILE*)0xf3);
                    }
                    PDFatalError((char*)0x6586f4);
                }
            } else {
                FormatMessageA(0x1000, (LPCVOID)0x0, regStatus, 0, (LPSTR)&buffer_A[4], regSize, (va_list*)0x0);
                RegCloseKey(hKey2);
            }
        }
        sprintf(buffer_D, "DRfopen( \"%s\", \"%s\" ) failed", pFilename, pMode);
        PDFatalError(buffer_D);
    }
    return (FILE*)hKey;
}
#endif
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004fe180
void C2_HOOK_FASTCALL DisposeKevStuff(void) {
    int i;
    tShrapnel* shrapnel;
    tSplash* splash;
    extern tShrapnel gShrapnel[30];
    extern int gShrapnel_flags;
    extern br_model* gShrapnel_model[2];
    extern int gNum_splash_types;
    extern br_material* gSplash_material[20];
    extern int gSplash_flags;
    extern tSplash gSplash[32];
    extern br_model* gSplash_model;

    i = 0;
    shrapnel = gShrapnel;
    do {
        if ((gShrapnel_flags & (1 << i)) != 0 && shrapnel->actor->parent != NULL) {
            BrActorRemove(shrapnel->actor);
        }
        BrActorFree(shrapnel->actor);
        shrapnel++;
        i++;
    } while ((int)shrapnel < (int)&gShrapnel[REC2_ASIZE(gShrapnel)]);
    gShrapnel_flags = 0;
    BrModelRemove(gShrapnel_model[0]);
    BrModelRemove(gShrapnel_model[1]);
    BrModelFree(gShrapnel_model[0]);
    BrModelFree(gShrapnel_model[1]);
    DisposeFlame();
    for (i = 0; i < gNum_splash_types; i++) {
        BrMapRemove(gSplash_material[i]->colour_map);
        BrPixelmapFree(gSplash_material[i]->colour_map);
        BrMaterialRemove(gSplash_material[i]);
        BrMaterialFree(gSplash_material[i]);
    }
    i = 0;
    splash = gSplash;
    do {
        if ((gSplash_flags & (1 << i)) != 0 && splash->actor->parent != NULL) {
            BrActorRemove(splash->actor);
        }
        BrActorFree(splash->actor);
        splash++;
        i++;
    } while ((int)splash < (int)&gSplash[REC2_ASIZE(gSplash)]);
    BrModelRemove(gSplash_model);
    BrModelFree(gSplash_model);
}

// FUNCTION: CARMA2_HW 0x00506c20
void C2_HOOK_FASTCALL FreeTrack(tTrack_spec* pTrack_spec) {
    int i;
    int driver_type;
    tNon_car_spec* non_car;
    extern tU8* gTrack_flic_buffer;
    extern tFlic_descriptor gTrack_flic_descriptor;

    DisposeSmashableEnvironment();
    if (gAdditional_actors != NULL) {
        BrActorRemove(gAdditional_actors);
        BrActorFree(gAdditional_actors);
    }
    PossibleService();
    DisposeTexturingMaterials();
    PossibleService();
    DRActorEnumRecurse(pTrack_spec->the_actor, RemoveBounds, NULL);
    PossibleService();
    DisposeColumns(pTrack_spec);
    PossibleService();
    DisposeFunkotronics(-2);
    PossibleService();
    ClearOutStorageSpace(&gTrack_storage_space);
    gProgram_state.current_depth_effect.sky_texture = NULL;
    PossibleService();
    DisposeGroovidelics(-2);
    PossibleService();
    DisposeOpponentPaths();
    PossibleService();
    DisposeKevStuff();
    PossibleService();
    BrActorRemove(pTrack_spec->the_actor);
    BrActorFree(pTrack_spec->the_actor);
    pTrack_spec->the_actor = NULL;
    gTrack_actor = NULL;
    if (gProgram_state.special_volume_count != 0) {
        BrMemFree(gProgram_state.special_volumes);
    }
    if (gProgram_state.special_screens_count != 0) {
        BrMemFree(gProgram_state.special_screens);
    }
    PossibleService();
    i = 40;
    non_car = gProgram_state.non_cars;
    do {
        i--;
        non_car->collision_info->shape = NULL;
        non_car->collision_info->physics_joint1 = NULL;
        non_car->collision_info->physics_joint2 = NULL;
        non_car++;
    } while (i != 0);
    driver_type = eDriver_4;
    for (i = 0; i < gProgram_state.num_non_car_spaces; i++) {
        non_car = &gProgram_state.non_cars[i];
        PossibleService();
        if (non_car->driver == driver_type && non_car->actor != NULL) {
            if (non_car->actor->parent != NULL) {
                BrActorRemove(non_car->actor);
            }
            BrActorFree(non_car->actor);
        }
        DisposePhysicsObject(non_car->collision_info);
    }
    if (gProgram_state.non_cars != NULL) {
        BrMemFree(gProgram_state.non_cars);
    }
    FreeSmokeShadeTables();
    if (gTrack_flic_buffer != NULL) {
        BrMapRemove(gProgram_state.default_depth_effect.sky_texture);
        BrMemFree(gTrack_flic_buffer);
        EndFlic(&gTrack_flic_descriptor);
        BrMemFree(gProgram_state.default_depth_effect.sky_texture->pixels);
        gProgram_state.default_depth_effect.sky_texture->pixels = NULL;
        BrPixelmapFree(gProgram_state.default_depth_effect.sky_texture);
        gTrack_flic_buffer = NULL;
    }
}
