#include "53-controls.h"
#include "06-apo.h"
#include "62-graphics3.h"
#include "04-netgame.h"

#include "15-displays.h"
#include "17-world2.h"
#include "41-utility.h"
#include "70-packfile.h"
#include "globvars.h"
#include "globvrpb.h"
#include "platform.h"
#include "rec2_macros.h"
#include "rec2-gfx.h"

#include "c2_string.h"

#include <stdio.h>
#include "69-sound.h"
#include "42-input.h"
#include "globvrpb.h"
#include "17-world2.h"
#include "globvrkm.h"
#include "16-graphics1.h"
#include "43-pratcam.h"
#include "37-brucetrk.h"
#include "07-structur.h"
#include "00-car.h"
#include "01-network.h"
#include "13-crush1.h"
#include "18-graphics2.h"
#include "19-font.h"
#include "23-piping.h"
#include "25-grafdata.h"
#include "27-powerup.h"
#include "29-raycast.h"
#include "30-opponent.h"
#include "32-spark.h"
#include "49-physics.h"
#include "52-errors.h"
#include "58-crush2.h"
#include "59-camera.h"
#include "globvrbm.h"
#include "joystick.h"

// GLOBAL: CARMA2_HW 0x00659b2c
float gMap_render_x = 80.f;

// GLOBAL: CARMA2_HW 0x00659b30
float gMap_render_y = 6.f;

// GLOBAL: CARMA2_HW 0x00659b34
float gMap_render_width = 128.f;

// GLOBAL: CARMA2_HW 0x00659b38
float gMap_render_height = 80.f;

// GLOBAL: CARMA2_HW 0x0068d8d4
int gMap_trans;

// GLOBAL: CARMA2_HW 0x0074abac
int gHeadup_map_x;

// GLOBAL: CARMA2_HW 0x0074abb0
int gHeadup_map_y;

// GLOBAL: CARMA2_HW 0x0074aba8
int gHeadup_map_w;

// GLOBAL: CARMA2_HW 0x0074abb4
int gHeadup_map_h;

// GLOBAL: CARMA2_HW 0x0067c400
char gString[84];

// GLOBAL: CARMA2_HW 0x0067c3bc
int gRecover_timer;

// GLOBAL: CARMA2_HW 0x0067c3c8
char* gAbuse_text[10] = { 0 };

/* UNCERTAIN: unknown, unreferenced 4 bytes after gAbuse_text (only seen as its loop end); keeps the layout adjacent */
// GLOBAL: CARMA2_HW 0x0067c3f0
int gUNK_0067c3f0 = 0;

// GLOBAL: CARMA2_HW 0x0067c3f8
int gRecovery_voucher_count;

// GLOBAL: CARMA2_HW 0x0067c460
int gHad_auto_recover;

// GLOBAL: CARMA2_HW 0x0067c46c
int gAllow_car_flying;

// GLOBAL: CARMA2_HW 0x0067c470
int gINT_0067c470;

// GLOBAL: CARMA2_HW 0x0067c474
int gEntering_message;

// GLOBAL: CARMA2_HW 0x0067c478
tU32 gPalette_fade_time;

// GLOBAL: CARMA2_HW 0x0067c47c
tU32 gToo_poor_for_recovery_timeout;

// GLOBAL: CARMA2_HW 0x0079efa4
tCamera_key_flags gCamera_key_flags;

// CompleteRace


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// ViewNetPlayer - action proc of gToggle_array (key 0x46)
// FUNCTION: CARMA2_HW 0x0040e430
void C2_HOOK_FASTCALL ViewNetPlayer(void) {
    extern int gOpponent_viewing_mode;
    extern int gNet_player_to_view_index;
    tCar_spec* car;
    tNet_game_player_info* player;
    int best;
    int index;
    int i;

    if (gOpponent_viewing_mode == 0) {
        return;
    }
    gNet_player_to_view_index++;
    if (gNet_player_to_view_index >= gNumber_of_net_players) {
        gNet_player_to_view_index = -1;
    }
    index = gNet_player_to_view_index;
    if (index < 0) {
        best = *(int*)gNet_players[0].field_0x94;
        car = gNet_players[0].car;
        if (gCurrent_net_game->type != eNet_game_type_foxy || gIt_or_fox < 0 || gNumber_of_net_players <= gIt_or_fox) {
            if (gNumber_of_net_players > 1) {
                tNet_game_player_info* other;

                other = &gNet_players[1];
                i = gNumber_of_net_players - 1;
                do {
                    if (*(int*)other->field_0x94 < best) {
                        car = other->car;
                        best = *(int*)other->field_0x94;
                    }
                    other++;
                    i--;
                } while (i != 0);
            }
            goto have_car;
        }
        index = gIt_or_fox;
    }
    car = gNet_players[index].car;
have_car:
    player = NetPlayerFromCar(car);
    if (gNet_mode == eNet_mode_host) {
        gCar_to_view = car;
        gCamera_yaw = 0;
        InitialiseExternalCamera();
        PositionExternalCamera(gCar_to_view, 200);
        return;
    }
    if (gNet_mode == eNet_mode_client && gCar_to_view_id != player->ID) {
        tNet_message* message;

        gCar_to_view_id = player->ID;
        message = NetBuildGuaranteedMessage(0x2f, 0);
        *(tPlayer_ID*)((tU8*)message + 0x1c) = gCar_to_view_id;
        NetGuaranteedSendMessageToHost(gCurrent_net_game, message, NULL);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// (reference only)
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00413d00
void C2_HOOK_FASTCALL DamageEngine(int pDamage_amount) {
    tDamage_unit* the_damage;

    if (pDamage_amount > 0) {
        the_damage = &gProgram_state.current_car.damage_units[eDamage_engine];
        the_damage->damage_level += pDamage_amount;
        if (the_damage->damage_level >= 100) {
            the_damage->damage_level = 99;
        }
    }
    SortOutSmoke(&gProgram_state.current_car);
}


// FUNCTION: CARMA2_HW 0x0043b840
float C2_HOOK_FASTCALL RepairCar(tU16 pCar_ID, tU32 pFrame_period, br_scalar* pTotal_deflection) {

    return RepairCar2(
        VEHICLE_TYPE_FROM_ID(pCar_ID) == eVehicle_self
            ? &gProgram_state.current_car
            : GetCarSpec(VEHICLE_TYPE_FROM_ID(pCar_ID), pCar_ID & 0xff),
        pFrame_period,
        pTotal_deflection);
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00441490
void C2_HOOK_FASTCALL AbortRace(void) {

    if (!gRace_finished) {
        gAbandon_game = 1;
    }
}


extern int gWhich_edit_mode;
extern const char* gUNK_005904c0[12];


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004414b0
void C2_HOOK_FASTCALL F4Key(void) {

    if (gI_am_cheating != 0xa11ee75d && (gI_am_cheating != 0x564e78b9 || gNet_mode != eNet_mode_none)) {
        gWhich_edit_mode = 0;
    } else {
        char s[256];

        if (gINT_0068b8e4 == 1) {
            FUN_00511210();
        }
        if (gINT_0068b8e4 == 2) {
            FUN_00511200();
        }
        if (gINT_0068b8e8) {
            ToggleJoystickHeadup();
        }
        if (PDKeyDown(0)) {
            if (gWhich_edit_mode == 0) {
                gWhich_edit_mode = 1;
            } else {
                gWhich_edit_mode -= 1;
            }
        } else {
            gWhich_edit_mode += 1;
            if (gWhich_edit_mode >= 2) {
                gWhich_edit_mode = 0;
            }
        }
        sprintf(s, "Edit mode: %s", gUNK_005904c0[gWhich_edit_mode]);
        NewTextHeadupSlot2(4, 0, 2000, -4, s, 0);
    }
}

// FUNCTION: CARMA2_HW 0x00441580
void C2_HOOK_FASTCALL SetFlag(int i) {

    if (gI_am_cheating == i) {
        gI_am_cheating = 0;
        NewTextHeadupSlot(4, 0, 3000, -4, "Cheating Off");
    } else {
        gI_am_cheating = i;
    }
    F4Key();
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004415c0
void C2_HOOK_FASTCALL FinishRace(int i) {
    gRace_over_reason = eRace_over_0;
    gAbandon_game = 2;
}
// FUNCTION: CARMA2_HW 0x004415e0
void C2_HOOK_FASTCALL EnsureSpecialVolumesHidden(void) {

}

// FUNCTION: CARMA2_HW 0x004415f0
void C2_HOOK_FASTCALL ShowSpecialVolumesIfRequ(void) {

}

// GLOBAL: CARMA2_HW 0x0067c468
int gWhich_edit_mode;

// GLOBAL: CARMA2_HW 0x005904f0
tEdit_func* gEdit_funcs[2][18][8];

static void C2_HOOK_FASTCALL DoEditModeKey(int pIndex) {
    int modifiers;

    if (gI_am_cheating == 0xa11ee75d || (gI_am_cheating == 0x564e78b9 && gNet_mode == eNet_mode_none)) {
        modifiers = PDKeyDown(0) ? 4 : 0;
        modifiers |= PDKeyDown(1) ? 2 : 0;
        modifiers |= PDKeyDown(2) ? 1 : 0;
        if (gEdit_funcs[gWhich_edit_mode][pIndex][modifiers] != NULL) {
            gEdit_funcs[gWhich_edit_mode][pIndex][modifiers]();
        }
    } else {
        gWhich_edit_mode = 0;
    }
}

// FUNCTION: CARMA2_HW 0x00441600
void C2_HOOK_FASTCALL F5Key(void) {

    DoEditModeKey(0);
}

// FUNCTION: CARMA2_HW 0x00441680
void C2_HOOK_FASTCALL F6Key(void) {

    DoEditModeKey(1);
}

// FUNCTION: CARMA2_HW 0x00441700
void C2_HOOK_FASTCALL F7Key(void) {

    DoEditModeKey(2);
}

// FUNCTION: CARMA2_HW 0x00441780
void C2_HOOK_FASTCALL F8Key(void) {

    DoEditModeKey(3);
}

// FUNCTION: CARMA2_HW 0x00441800
void C2_HOOK_FASTCALL F10Key(void) {

    DoEditModeKey(4);
}

// FUNCTION: CARMA2_HW 0x00441880
void C2_HOOK_FASTCALL F11Key(void) {

    DoEditModeKey(5);
}

// FUNCTION: CARMA2_HW 0x00441900
void C2_HOOK_FASTCALL F12Key(void) {
}

// FUNCTION: CARMA2_HW 0x00441910
void C2_HOOK_FASTCALL NumberKey0(void) {

    DoEditModeKey(7);
}

// FUNCTION: CARMA2_HW 0x00441990
void C2_HOOK_FASTCALL NumberKey1(void) {

    DoEditModeKey(8);
}

// FUNCTION: CARMA2_HW 0x00441a10
void C2_HOOK_FASTCALL NumberKey2(void) {

    DoEditModeKey(9);
}

// FUNCTION: CARMA2_HW 0x00441a90
void C2_HOOK_FASTCALL NumberKey3(void) {

    DoEditModeKey(10);
}

// FUNCTION: CARMA2_HW 0x00441b10
void C2_HOOK_FASTCALL NumberKey4(void) {

    DoEditModeKey(11);
}

// FUNCTION: CARMA2_HW 0x00441b90
void C2_HOOK_FASTCALL NumberKey5(void) {

    DoEditModeKey(12);
}

// FUNCTION: CARMA2_HW 0x00441c10
void C2_HOOK_FASTCALL NumberKey6(void) {

    DoEditModeKey(13);
}

// FUNCTION: CARMA2_HW 0x00441c90
void C2_HOOK_FASTCALL NumberKey7(void) {

    DoEditModeKey(14);
}

// FUNCTION: CARMA2_HW 0x00441d10
void C2_HOOK_FASTCALL NumberKey8(void) {

    DoEditModeKey(15);
}

// FUNCTION: CARMA2_HW 0x00441d90
void C2_HOOK_FASTCALL NumberKey9(void) {

    DoEditModeKey(16);
}

// FUNCTION: CARMA2_HW 0x00441e10
void C2_HOOK_FASTCALL LookLeft(void) {

    PratcamEvent(27);
    gProgram_state.old_view = gProgram_state.which_view;
    if (gProgram_state.which_view == eView_left) {
        LookForward();
    } else if (gProgram_state.which_view == eView_right) {
        LookForward();
        gProgram_state.pending_view = eView_left;
    } else {
        ClearWobbles();
        gProgram_state.new_view = eView_left;
        gProgram_state.view_change_start = PDGetTotalTime();
        gProgram_state.pending_view = eView_undefined;
    }
}

// FUNCTION: CARMA2_HW 0x00441ec0
void C2_HOOK_FASTCALL LookForward(void) {

    if (gProgram_state.which_view == eView_right) {
        PratcamEvent(27);
    } else if (gProgram_state.which_view == eView_left) {
        PratcamEvent(28);
    }
    if (gProgram_state.which_view != eView_forward) {
        gProgram_state.old_view = gProgram_state.which_view;
        ClearWobbles();
        gProgram_state.new_view = eView_forward;
        gProgram_state.view_change_start = PDGetTotalTime();
        gProgram_state.pending_view = eView_undefined;
    }
}
// FUNCTION: CARMA2_HW 0x00441f20
void C2_HOOK_FASTCALL LookRight(void) {

    PratcamEvent(28);
    gProgram_state.old_view = gProgram_state.which_view;
    if (gProgram_state.which_view == eView_right) {
        LookForward();
    } else if (gProgram_state.which_view == eView_left) {
        LookForward();
        gProgram_state.pending_view = eView_right;
    } else {
        ClearWobbles();
        gProgram_state.new_view = eView_right;
        gProgram_state.view_change_start = PDGetTotalTime();
        gProgram_state.pending_view = eView_undefined;
    }
}


// FUNCTION: CARMA2_HW 0x00441fd0
// FUNCTION: CARMA2_SW 0x004420b0
void C2_HOOK_FASTCALL DamageTest(void) {

}

// (reference only)
// FUNCTION: CARMA2_HW 0x00441fe0
void C2_HOOK_FASTCALL TDamageEngine(void) {

    DamageEngine(21);
}
// F4Key


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00441ff0
// FUNCTION: CARMA2_SW 0x004420d0
void C2_HOOK_FASTCALL TDamageDriver(void) {
    if (gProgram_state.current_car.damage_units[eDamage_driver].damage_level < 80) {
        DamageUnit(&gProgram_state.current_car, eDamage_driver, 80 - gProgram_state.current_car.damage_units[eDamage_driver].damage_level);
    } else {
        DamageUnit(&gProgram_state.current_car, eDamage_driver, 2);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004420e0
void C2_HOOK_FASTCALL ToggleMiniMap(void) {

    if (gMap_view == 2) {
        return;
    }
    gMini_map_visible = !gMini_map_visible;
    if (gMini_map_visible) {
        NewTextHeadupSlot(4, 0, 500, -4, GetMiscString(eMiscString_minimap_on));
    } else {
        NewTextHeadupSlot(4, 0, 500, -4, GetMiscString(eMiscString_minimap_off));
    }
    MapChanged();
}

// CheckToggles


// FUNCTION: CARMA2_HW 0x00442130
int C2_HOOK_FASTCALL HasCarFallenOffWorld(tCar_spec* pCar) {

    return CarWorldOffFallenCheckThingy(pCar, 1);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00442140
int C2_HOOK_FASTCALL CarWorldOffFallenCheckThingy(tCar_spec* pCar, int pCheck_around) {

    if (gCar_flying && pCar != NULL && pCar->driver == eDriver_local_human) {
        return 0;
    }
    if (gAction_replay_mode) {
        return 0;
    }
    if (pCar->number_of_wheels_on_ground != 0) {
        int i;
        const tFace_ref* face_ref;

        for (i = pCar->collision_info->box_face_start; i < pCar->collision_info->box_face_end; i++) {
            face_ref = &gFace_list__car[i];
            if (face_ref->material != NULL && face_ref->material->identifier != NULL
                    && face_ref->material->identifier[0] == '^') {
                return 1;
            }
        }
        return 0;
    } else {
        br_vector3 car_pos;
        br_vector3 offset_c;
        br_vector3 offset_w;
        int result;

        BrVector3Copy(&car_pos, &pCar->car_master_actor->t.t.translate.t);
        car_pos.v[1] -= -0.5f;
        if (FindYVerticallyBelow2(&car_pos) < -100.0f) {
            BrVector3Set(&offset_c, 0.0f, 1.0f, 0.0f);
            BrMatrix34ApplyV(&offset_w, &offset_c, &pCar->car_master_actor->t.t.mat);
            BrVector3Add(&car_pos, &pCar->car_master_actor->t.t.translate.t, &offset_w);
            if (FindYVerticallyBelow2(&car_pos) < -100.0f) {
                if (pCheck_around) {
                    pCar->car_master_actor->t.t.translate.t.v[0] -= -0.05f;
                    result = CarWorldOffFallenCheckThingy(pCar, 0);
                    pCar->car_master_actor->t.t.translate.t.v[0] -= 0.05f;
                    if (result == 0) {
                        return 0;
                    }
                    pCar->car_master_actor->t.t.translate.t.v[2] -= -0.05f;
                    result = CarWorldOffFallenCheckThingy(pCar, 0);
                    pCar->car_master_actor->t.t.translate.t.v[2] -= 0.05f;
                    return result;
                }
                return 1;
            }
            return 0;
        } else {
            if (gMaterial_below->identifier != NULL && gMaterial_below->identifier[0] == '^') {
                return 1;
            }
            return 0;
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// CheckHorns

// SetQuickRecovery

// PARTIAL 31.86%: SetRecovery 0x00442300 - MSVC keeps a zero register (esi) for the whole body after 2+ `gToo_late = 0` stores; original uses imm 0 and mov/test; see state/findings/SetRecovery.md
// FUNCTION: CARMA2_HW 0x00442300
void C2_HOOK_FASTCALL SetRecovery(void) {
    extern int gCancel_recover;
    extern int gToo_late;

    if (gINT_0068b8e4
        || gINT_0068b8e8
        || gRace_finished
        || gProgram_state.current_car.knackered
        || gWait_for_it
        || gHad_auto_recover
        || gPalette_fade_time != 0) {
        return;
    }
    if (gNet_mode == eNet_mode_none) {
        gRecover_car = 1;
        gRecover_timer = 0;
    } else if (gProgram_state.current_car.time_to_recover == 0) {
        gCancel_recover = 1;
        if (CheckRecoverCost()) {
            if (gCurrent_net_game->type == eNet_game_type_foxy) {
                if (gThis_net_player_index == gIt_or_fox) {
                    int race_time = GetRaceTime() + 5000;
                    gToo_late = 0;
                    gProgram_state.current_car.time_to_recover = race_time;
                } else {
                    int race_time = GetRaceTime() + 1000;
                    gToo_late = 0;
                    gProgram_state.current_car.time_to_recover = race_time;
                }
            } else {
                if (gCurrent_net_game->type == 6 &&
                    gNet_players[gThis_net_player_index].field_0x80 != 0) {
                    int race_time = GetRaceTime() + 500;
                    gToo_late = 0;
                    gProgram_state.current_car.time_to_recover = race_time;
                } else {
                    int race_time = GetRaceTime() + 3000;
                    gToo_late = 0;
                    gProgram_state.current_car.time_to_recover = race_time;
                }
            }
        }
    }
    else if (gCancel_recover) {
        if (GetRaceTime() + 600 < gProgram_state.current_car.time_to_recover) {
            gProgram_state.current_car.time_to_recover = 0;
            if (!gINT_0067c470) {
                float cost = (gNet_mode != eNet_mode_none) ? gRecovery_cost.initial_network[gCurrent_net_game->type] : gRecovery_cost.initial[gProgram_state.skill_level];
                EarnCredits((int)cost);
            }
            NewTextHeadupSlot2(4, 0, 2000, -4, GetMiscString(eMiscString_recovery_cancelled), 0);
        } else {
            NewTextHeadupSlot2(4, 0, 2000, -4, GetMiscString(eMiscString_too_late_to_cancel), 1);
            gToo_late = 1;
        }
    }
}

// RecoverCar

// CheckMapRenderMove

// ExplodeCar

static inline void C2_HOOK_FASTCALL RecoverCar(void) {

    if (gNet_mode == eNet_mode_none || gPalette_fade_time == 0) {
        gRecover_car = 1;
    }
    gProgram_state.current_car.time_to_recover = 0;
}

static inline void C2_HOOK_FASTCALL ExplodeCar(tCar_spec* pCar) {
    br_vector3 tv;
    br_vector3 v;
    br_vector3 pos;

    pCar->collision_info->field_0x49c = 0;
    BrVector3Copy(&tv, &pCar->collision_info->cmpos);
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(push)
#pragma warning(disable : 4244) // '=' : conversion from 'double ' to 'br_scalar ', possible loss of data
#endif
    BrVector3Scale(&v, &pCar->collision_info->v, 6.9);
    tv.v[2] = (pCar->collision_info->bb2.max.v[2] - pCar->collision_info->bb2.min.v[2]) * 0.3 + pCar->collision_info->bb2.min.v[2];
    BrMatrix34ApplyP(&pos, &tv, &pCar->car_master_actor->t.t.mat);
    CreatePuffOfSmoke(&pos, &v, 1.0f, 1.0f, 7);
    tv.v[2] = (pCar->collision_info->bb2.max.v[2] - pCar->collision_info->bb2.min.v[2]) * 0.7 + pCar->collision_info->bb2.min.v[2];
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(pop)
#endif
    BrMatrix34ApplyP(&pos, &tv, &pCar->car_master_actor->t.t.mat);
    CreatePuffOfSmoke(&pos, &v, 1.0f, 1.0f, 7);
    if (pCar->car_crush_spec->field_0x4b8) {
        WeldCar(pCar);
    }
    DisableCar(pCar);
}

// FUNCTION: CARMA2_HW 0x00442500
// FUNCTION: CARMA2_SW 0x004425e0
// FUNCTION: CARMA2_CHEAT 0x00442620
void C2_HOOK_FASTCALL CheckRecoveryOfCars(tU32 pEndFrameTime) {
    extern int gToo_late;
    extern int gCancel_recover;
    int i;
    int time;
    int index;
    char str[256];

    if (gProgram_state.current_car.time_to_recover != 0) {
        if (gProgram_state.current_car.knackered) {
            gProgram_state.current_car.time_to_recover = 0;
        } else {
            time = (gProgram_state.current_car.time_to_recover - pEndFrameTime + 1000) / 1000;
            index = eMiscString_seconds;
            if (time <= 1) {
                index = eMiscString_second;
            }
            sprintf(str, "%s %d %s", GetMiscString(eMiscString_recovery_in), time, GetMiscString(index));
            if (!gToo_late && gCancel_recover) {
                NewTextHeadupSlot2(4, 0, 2000, -4, str, 0);
            }
            if (gProgram_state.current_car.time_to_recover <= pEndFrameTime) {
                RecoverCar();
            }
        }
    }
    if (gNet_mode != eNet_mode_none) {
        for (i = 0; i < gNumber_of_net_players; i++) {
            if (i != gThis_net_player_index && gNet_players[i].car->time_to_recover != 0 && gNet_players[i].car->time_to_recover <= pEndFrameTime) {
                gNet_players[i].player_status = ePlayer_status_recovering;
                gNet_players[i].car->collision_info->field_0x261 = 0xff;
                gNet_players[i].car->collision_info->message_time = pEndFrameTime;
                ExplodeCar(gNet_players[i].car);
                gNet_players[i].car->time_to_recover = 0;
            }
        }
    }
}

// TradeInAPO

// CheckOtherRacingKeys


// FUNCTION: CARMA2_HW 0x00442750
int C2_HOOK_FASTCALL CheckRecoverCost(void) {
    int recovery_cost;
    int remaining_cost;
    int which;
    int part_value;

    if (gNet_mode != eNet_mode_none) {
    if (gProgram_state.current_car.knackered
        || gRecovery_voucher_count != 0
        || (NetPlayerFromCar(&gProgram_state.current_car) != NULL && NetPlayerFromCar(&gProgram_state.current_car)->field_0x80 != 0)) {
        gINT_0067c470 = 1;
    } else {
    gINT_0067c470 = 0;
    if (gProgram_state.credits < (gNet_mode ? gRecovery_cost.initial_network[gCurrent_net_game->type] : gRecovery_cost.initial[gProgram_state.skill_level])) {
        recovery_cost = (int)(gNet_mode ? gRecovery_cost.initial_network[gCurrent_net_game->type] : gRecovery_cost.initial[gProgram_state.skill_level]);
        remaining_cost = recovery_cost;
        while (remaining_cost > 0
            && (gProgram_state.current_car.power_up_levels[0] != 0
                || gProgram_state.current_car.power_up_levels[1] != 0
                || gProgram_state.current_car.power_up_levels[2] != 0)) {
            which = IRandomBetween(0, 2);
            if (gProgram_state.current_car.power_up_levels[which] != 0) {
                gProgram_state.current_car.power_up_levels[which] -= 1;
                if (gNet_mode) {
                    part_value = gTrade_in_value_APO.initial_network[gCurrent_net_game->type];
                } else {
                    part_value = gTrade_in_value_APO.initial[gProgram_state.skill_level];
                }
                remaining_cost -= part_value;
                gProgram_state.credits += gNet_mode ? gTrade_in_value_APO.initial_network[gCurrent_net_game->type] : gTrade_in_value_APO.initial[gProgram_state.skill_level];
            }
        }
    }
    if (gProgram_state.credits < (gNet_mode ? gRecovery_cost.initial_network[gCurrent_net_game->type] : gRecovery_cost.initial[gProgram_state.skill_level])) {
        gToo_poor_for_recovery_timeout = PDGetTotalTime() + 2000;
        NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_press_return_to_commit_suicide));
        return 0;
    }
    SpendCredits((int)(gNet_mode ? gRecovery_cost.initial_network[gCurrent_net_game->type] : gRecovery_cost.initial[gProgram_state.skill_level]));
    return 1;
    }
    }
    return 1;
}

// SortOutRecover

// and upstream controls.c (reference only)

static void AlignChildrenStatic(tPhysics_object* pCollision_info) {
    tPhysics_object* child;
    int i;
    int j;

    for (child = pCollision_info->child; child != NULL; child = child->next) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                child->transform_matrix.m[i][j] = pCollision_info->transform_matrix.m[i][j];
            }
        }
        BrVector3SetFloat(&child->v, 0.f, 0.f, 0.f);
        BrVector3SetFloat(&child->omega, 0.f, 0.f, 0.f);
        AlignChildren(child);
    }
}

// FUNCTION: CARMA2_HW 0x00442970
void C2_HOOK_FASTCALL SetFlipUpCar(tCar_spec* pCar) {

    if (gNet_mode != eNet_mode_none && pCar != NULL && pCar->driver == eDriver_local_human) {
        DisableCar(pCar);
        gPalette_fade_time = GetRaceTime();
        NetPlayerStatusChanged(ePlayer_status_recovering);
    } else {
        FlipUpCar(pCar);
    }
}

// FUNCTION: CARMA2_HW 0x004429b0
void C2_HOOK_FASTCALL FlipUpCar(tCar_spec* pCar_spec) {
    int new_pos;
    int i = 0;
    int j;
    int k;
    br_scalar t;
    br_material* mat;
    br_vector3 nor;
    br_vector3 p;
    br_vector3 dir;

    if (pCar_spec != NULL && pCar_spec->driver == eDriver_local_human && gNet_mode == eNet_mode_none) {
        FadePaletteDown();
#ifdef REC2_MATCHING
        while (KeyIsDown(0x3c)) {
        }
#else
        /* The original waits here until the recover key is up. The key array is only refreshed by
         * CheckKeysForMouldiness after 500 ms, so a recovery froze the game for half a second, which the
         * original hid behind its blacked-out palette (FadePaletteDown is empty here). The race loop
         * itself keeps a held key from recovering twice, so the native build does not wait. */
#endif
    }

    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
    if (pCar_spec->car_crush_spec != NULL && pCar_spec->car_crush_spec->field_0x4b8) {
        WeldCar(pCar_spec);
    }
    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
    SetHierarchyDoingNothingFlag(pCar_spec->collision_info, 0);
    EnableCar(pCar_spec);

    new_pos = 1;
    for (k = 0; k < 4; k++) {
        if (pCar_spec->oldd[k] >= pCar_spec->susp_height[k >> 1]) {
            new_pos = 0;
        }
    }
    do {
        BrVector3Sub(&nor, &pCar_spec->car_master_actor->t.t.translate.t, (br_vector3*)pCar_spec->last_safe_positions[0].m[3]);
        if (BrVector3LengthSquared(&nor) > 8.3015966f) {
            new_pos = 0;
        }
        BrMatrix34Copy(&pCar_spec->car_master_actor->t.t.mat, &pCar_spec->last_safe_positions[new_pos]);
        BrMatrix34Copy(&pCar_spec->collision_info->transform_matrix, &pCar_spec->last_safe_positions[new_pos]);
        BrMatrix34Copy(&pCar_spec->old_frame_mat, &pCar_spec->last_safe_positions[new_pos]);
        BrVector3Set(&dir, 0.f, 0.28985506f, 0.f);
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        FindFace(&pCar_spec->car_master_actor->t.t.translate.t, &dir, &nor, &t, &mat);
        if (t > 1.f) {
            BrVector3Accumulate(&pCar_spec->car_master_actor->t.t.translate.t, &dir);
            BrVector3Copy((br_vector3*)pCar_spec->collision_info->transform_matrix.m[3], &pCar_spec->car_master_actor->t.t.translate.t);
            BrVector3Copy((br_vector3*)pCar_spec->old_frame_mat.m[3], &pCar_spec->car_master_actor->t.t.translate.t);
        }
        BrVector3Set(&nor, 0.f, 0.f, -0.0002f);
        BrMatrix34ApplyV(&pCar_spec->collision_info->v, &nor, &pCar_spec->car_master_actor->t.t.mat);
        BrVector3Set(&pCar_spec->collision_info->omega, 0.f, 0.f, 0.f);
        BrVector3Negate(&pCar_spec->direction, (br_vector3*)pCar_spec->collision_info->transform_matrix.m[2]);

        for (j = 0; j <= new_pos; j++) {
            for (k = 0; k < REC2_ASIZE(pCar_spec->last_safe_positions) - 1; k++) {
                BrMatrix34Copy(&pCar_spec->last_safe_positions[k], &pCar_spec->last_safe_positions[k + 1]);
            }
        }
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        AlignChildrenStatic(pCar_spec->collision_info);
        PositionChildren(pCar_spec->collision_info);
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        for (j = 0; !TestForCarInSensiblePlace(pCar_spec, &p) && j < 10; j++) {
            BrVector3InvScale(&p, &p, 2.f * WORLD_SCALE);
            BrVector3Accumulate(&pCar_spec->car_master_actor->t.t.translate.t, &p);
            BrVector3Copy((br_vector3*)pCar_spec->collision_info->transform_matrix.m[3], &pCar_spec->car_master_actor->t.t.translate.t);
            BrVector3Copy((br_vector3*)pCar_spec->old_frame_mat.m[3], &pCar_spec->car_master_actor->t.t.translate.t);
        }
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        i++;
    } while (j == 10 && i < 3);
    BrVector3Copy((br_vector3*)pCar_spec->collision_info->transform_matrix.m[3],
        &pCar_spec->car_master_actor->t.t.translate.t);
    pCar_spec->curvature = 0.f;
    for (i = 0; i < REC2_ASIZE(pCar_spec->oldd); i++) {
        pCar_spec->oldd[i] = pCar_spec->ride_height;
    }
    pCar_spec->revs = 0.f;
    pCar_spec->gear = 0;
    pCar_spec->collision_info->auto_special_volume = NULL;
    if (pCar_spec != NULL && pCar_spec->driver == eDriver_local_human) {
        InitialiseExternalCamera();
        PositionExternalCamera(pCar_spec, 100);
    }
    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
}


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// (reference only)
// FUNCTION: CARMA2_HW 0x00442e10
void C2_HOOK_FASTCALL AlignChildren(tPhysics_object* pCollision_info) {
    tPhysics_object* child;

    for (child = pCollision_info->child; child != NULL; child = child->next) {
        int i;
        int j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                child->transform_matrix.m[i][j] = pCollision_info->transform_matrix.m[i][j];
            }
        }
        BrVector3SetFloat(&child->v, 0.f, 0.f, 0.f);
        BrVector3SetFloat(&child->omega, 0.f, 0.f, 0.f);
        AlignChildren(child);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00442e80
void C2_HOOK_FASTCALL GetPowerup(int pNum) {

    GotPowerup(&gProgram_state.current_car, pNum);
}


// GLOBAL: CARMA2_HW 0x005900a0
tToggle_element gToggle_array[44] = {
    { 0x23, -2, 1, 1, 0, ToggleMiniMap },
    { 0x4a, -2, 1, 1, 0, ToggleFlaps },
    { 0x39, -2, 1, 1, 0, ToggleMap },
    { 0x39, 8, 1, 1, 0, (void (C2_HOOK_FASTCALL *)(void))ToggleHeadupMap },
    { 0x39, 7, 1, 1, 0, CycleMapOptions },
    { 0x39, 9, 1, 1, 0, ToggleMapTrans },
    { 0x3c, -2, 1, 1, 0, SetRecovery },
    { 0x04, 7, 1, 0, 0, AbortRace },
    { 0x25, -2, 0, 1, 0, ToggleSoundEnable },
    { 0x05, 8, 0, 1, 0, PrintScreen },
    { 0x4c, -2, 1, 0, 0, ToggleHeadupLevel },
    { 0x12, -2, 0, 0, 0, F4Key },
    { 0x13, -2, 1, 0, 0, F5Key },
    { 0x14, -2, 1, 0, 0, F6Key },
    { 0x15, -2, 1, 0, 0, F7Key },
    { 0x16, -2, 1, 0, 0, F8Key },
    { 0x17, -2, 1, 0, 0, F10Key },
    { 0x18, -2, 1, 0, 0, F11Key },
    { 0x19, -2, 1, 0, 0, F12Key },
    { 0x0f, -2, 1, 0, 0, NumberKey0 },
    { 0x26, -2, 1, 0, 0, NumberKey1 },
    { 0x27, -2, 1, 0, 0, NumberKey2 },
    { 0x28, -2, 1, 0, 0, NumberKey3 },
    { 0x29, -2, 1, 0, 0, NumberKey4 },
    { 0x2a, -2, 1, 0, 0, NumberKey5 },
    { 0x2b, -2, 1, 0, 0, NumberKey6 },
    { 0x2c, -2, 1, 0, 0, NumberKey7 },
    { 0x10, -2, 1, 0, 0, NumberKey8 },
    { 0x11, -2, 1, 0, 0, NumberKey9 },
    { 0x0b, 7, 1, 1, 0, ToggleFlying },
    { 0x41, -2, 1, 0, 0, ScreenSmaller },
    { 0x42, -2, 1, 0, 0, ScreenLarger },
    { 0x43, -2, 1, 0, 0, BuyArmour },
    { 0x44, -2, 1, 0, 0, BuyPower },
    { 0x45, -2, 1, 0, 0, BuyOffense },
    { 0x46, -2, 1, 0, 0, ViewNetPlayer },
    { 0x47, -2, 1, 0, 0, UserSendMessage },
    { 0x48, -2, 1, 0, 0, ToggleTargetLock },
    { 0x49, -2, 1, 0, 0, CycleTargetLock },
    { 0x3e, -2, 1, 0, 0, ToggleInventory },
    { 0x3f, -2, 1, 0, 0, LeftInventory },
    { 0x40, -2, 1, 0, 0, RightInventory },
    { 0x48, -2, 1, 0, 0, ChangeCameraTypeInGame },
    { 0x2e, -2, 1, 0, 0, ToggleCockpit },
};

// GLOBAL: CARMA2_HW 0x005904c0
const char* gUNK_005904c0[12] = { 0 };

// FUNCTION: CARMA2_HW 0x00442e90
void C2_HOOK_FASTCALL CheckSystemKeys(int pRacing) {
    tU32 start_menu_time;
    tToggle_element* toggle;
    int new_state;

    start_menu_time = PDGetTotalTime();
    CheckQuit();
    AddLostTime(PDGetTotalTime() - start_menu_time);
    CheckKeysForMouldiness();
    for (toggle = gToggle_array; toggle < &gToggle_array[44]; toggle++) {
        if (toggle->in_game_only && !pRacing) {
            continue;
        }
        if (gTyping || gEntering_message) {
            if (toggle->key2 == -2) {
                continue;
            }
        }
        new_state = 0;
        if (toggle->key1 == -2 || KeyIsDownNoMouldiness(toggle->key1)) {
            if (toggle->key2 == -2 && toggle->exact_modifiers) {
                if (!PDKeyDown(0) && !PDKeyDown(1) && !PDKeyDown(2) && !PDKeyDown(3)) {
                    new_state = 1;
                }
            } else {
                if (KeyIsDown(toggle->key2)) {
                    new_state = 1;
                }
            }
        }
        if (toggle->on_last_time != new_state) {
            toggle->on_last_time = new_state;
            if (new_state) {
                toggle->action_proc();
            }
        }
    }
    if (pRacing && !gAction_replay_mode) {
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        CheckOtherRacingKeys();
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// GLOBAL: CARMA2_HW 0x0067c45c
int gRepair_last_time;

// GLOBAL: CARMA2_HW 0x0067c464
tU32 gLast_repair_time;

// PARTIAL 73.86%: block layout of recover-timer section and SortOutRecover clamp differ
// FUNCTION: CARMA2_HW 0x00442f90
void C2_HOOK_FASTCALL CheckOtherRacingKeys(void) {
    extern tS3_outlet* gCar_outlet;
    extern int gAuto_repair;
    extern int gCancel_recover;
    int i;
    int new_level;
    int old_level;
    char s[256];
    tU32 cost;
    br_scalar ts;
    tCar_spec* car;
    float bodywork_repair_amount;
    float cost_float;
    int amt;
    float old_x;
    float old_y;
    int val;
    int the_race_time;
    tS32 trade_cost;
    int type;
    // GLOBAL: CARMA2_HW 0x0067c484
    static tU32 total_repair_cost;
    // GLOBAL: CARMA2_HW 0x0067c488
    static tS3_sound_tag sound_tag;
    // GLOBAL: CARMA2_HW 0x0067c3fc
    static br_scalar amount;
    // GLOBAL: CARMA2_HW 0x0067c48c
    static int NeedToExpandBoundingBox;
    // GLOBAL: CARMA2_HW 0x0067c3c0
    static int total_difference;
    // GLOBAL: CARMA2_HW 0x0067c490
    static int stopped_repairing;
    // GLOBAL: CARMA2_HW 0x0067c3f4
    static tU32 the_time;
    // GLOBAL: CARMA2_HW 0x0067c480
    static tU32 sLast_check;
    int skip_fall_checks;
    // GLOBAL: CARMA2_HW 0x0067c494
    static int old_time;

    car = GetCarSpec(eVehicle_self, 0);
    old_x = gMap_render_x;
    old_y = gMap_render_y;
    if (gMap_view == 2) {
        amt = (int)(gFrame_period * 0.1);
        KeyIsDown(8);
        if (KeyIsDown(31)) {
            gMap_render_y -= (float)amt;
        } else if (KeyIsDown(32)) {
            gMap_render_y += (float)amt;
        }
        if (KeyIsDown(33)) {
            gMap_render_x -= (float)amt;
        } else if (KeyIsDown(34)) {
            gMap_render_x += (float)amt;
        }
        if (old_x != gMap_render_x || old_y != gMap_render_y) {
            SetIntegerMapRenders();
            if (gMap_render_x_i < gCurrent_graf_data->map_render_x_marg) {
                if (gGraf_data_index != 0) {
                    gMap_render_x = (float)((gCurrent_graf_data->map_render_x_marg + 3) & ~3);
                } else {
                    gMap_render_x = (float)((gCurrent_graf_data->map_render_x_marg + 3) & ~3);
                }
            }
            if (gMap_render_y_i < gCurrent_graf_data->map_render_y_marg) {
                if (gGraf_data_index != 0) {
                    gMap_render_y = (float)((gCurrent_graf_data->map_render_y_marg + 1) & ~1);
                } else {
                    gMap_render_y = (float)((gCurrent_graf_data->map_render_y_marg + 1) & ~1);
                }
            }
            if (gMap_render_x_i > gBack_screen->width - gMap_render_width_i - gCurrent_graf_data->map_render_x_marg) {
                if (gGraf_data_index != 0) {
                    gMap_render_x = (float)((gBack_screen->width - gMap_render_width_i - gCurrent_graf_data->map_render_x_marg) & ~3);
                } else {
                    gMap_render_x = (float)((gBack_screen->width - gMap_render_width_i - gCurrent_graf_data->map_render_x_marg) & ~3);
                }
            }
            if (gMap_render_y_i > gBack_screen->height - gMap_render_height_i - gCurrent_graf_data->map_render_y_marg) {
                if (gGraf_data_index != 0) {
                    gMap_render_y = (float)((gBack_screen->height - gMap_render_height_i - gCurrent_graf_data->map_render_y_marg) & ~1);
                } else {
                    gMap_render_y = (float)((gBack_screen->height - gMap_render_height_i - gCurrent_graf_data->map_render_y_marg) & ~1);
                }
            }
            SetIntegerMapRenders();
            AdjustRenderScreenSize();
        }
    }

    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
    if (gNet_mode == eNet_mode_none) {
        if (gProgram_state.current_car.keys.horn && gProgram_state.current_car.horn_sound_tag == 0) {
            gProgram_state.current_car.horn_sound_tag = DRS3StartSound(gEffects_outlet, eSoundId_Horn);
        } else if (!gProgram_state.current_car.keys.horn && gProgram_state.current_car.horn_sound_tag != 0) {
            while (S3SoundStillPlaying(gProgram_state.current_car.horn_sound_tag) != 0) {
                DRS3StopSound(gProgram_state.current_car.horn_sound_tag);
                DRS3StopOutletSound(gEffects_outlet);
            }
            if (!S3SoundStillPlaying(gProgram_state.current_car.horn_sound_tag)) {
                gProgram_state.current_car.horn_sound_tag = 0;
            }
        }
    } else {
        for (i = 0; i < gNumber_of_net_players; i++) {
            CheckHorn3D(gNet_players[i].car);
        }
    }

    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
    the_time = PDGetTotalTime();
    skip_fall_checks = 0;
    if (gProgram_state.current_car.disabled) {
        gRecover_timer = 0;
    } else {
        if (gRecover_timer != 0) {
            if ((!gProgram_state.current_car.frame_collision_flag && gProgram_state.current_car.number_of_wheels_on_ground == 0) || IsCarInTheSea()) {
                gRecover_timer -= gFrame_period;
                if (gRecover_timer > 0 && IsCarInTheSea() != 2) {
                    skip_fall_checks = 1;
                } else {
                    gRecover_timer = 0;
                    if (gNet_mode == eNet_mode_none) {
                        gRecover_car = 1;
                        gProgram_state.current_car.time_to_recover = 0;
                    } else {
                        if (gProgram_state.current_car.time_to_recover == 0 && !CheckRecoverCost()) {
                            NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_cant_afford_to_recover));
                            DoFancyHeadup(27);
                            KnackerThisCar(&gProgram_state.current_car);
                            SendGameplayToHost(3, 0, 0, 0, 0);
                            gHad_auto_recover = 1;
                            goto recover_timer_done;
                        }
                        if (gProgram_state.current_car.time_to_recover == 0 || GetRaceTime() + 500 < gProgram_state.current_car.time_to_recover) {
                            gProgram_state.current_car.time_to_recover = GetRaceTime() + 500;
                            gCancel_recover = 0;
                        }
                    }
                    gHad_auto_recover = 1;
                recover_timer_done:
                    skip_fall_checks = 1;
                }
            } else {
                gRecover_timer = 0;
            }
        }
        if (!skip_fall_checks && the_time - sLast_check > 200) {
            sLast_check = the_time;
            if (HasCarFallenOffWorld(&gProgram_state.current_car)) {
                gRecover_timer = 3000;
            }
        }
        if (!skip_fall_checks && IsCarInTheSea() && gRecover_timer == 0) {
            gRecover_timer = 3000;
        }
    }

    if (gPalette_fade_time != 0) {
        val = GetRaceTime() - gPalette_fade_time;
        if (val < 0) {
            gPalette_fade_time = 0;
            old_time = 0;
        }
        if (val < 500) {
            the_race_time = 256 - (val * 256) / 500;
        } else {
            if (old_time < 500) {
                FlipUpCar(car);
                PipeSingleSpecial(ePipe_special_fade);
            }
            the_race_time = ((val - 1000) * 256) / 500;
            if (the_race_time >= 256) {
                the_race_time = 256;
                gPalette_fade_time = 0;
                old_time = 0;
                SetHierarchyDoingNothingFlag(car->collision_info, 0);
            } else if (!car->collision_info->disable_move_rotate) {
                SetHierarchyDoingNothingFlag(car->collision_info, 1);
            }
        }
        if (the_race_time <= 0) {
            the_race_time = 0;
        }
        SetFadedPalette(the_race_time);
        old_time = val;
    } else if (gNet_mode != eNet_mode_none && NetGetPlayerStatus() == ePlayer_status_recovering) {
        NetPlayerStatusChanged(ePlayer_status_racing);
    }

    if ((gAuto_repair || KeyIsDown(45)) && !gRace_finished && !gProgram_state.current_car.knackered && !gWait_for_it && !gEntering_message) {
        if (gProgram_state.current_car.car_crush_spec != NULL && gProgram_state.current_car.car_crush_spec->field_0x4b8 != 0) {
            FlipUpCar(&gProgram_state.current_car);
        }
        Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
        if (!gAuto_repair && gRepair_last_time == 0 && GetTotalTime() - gLast_repair_time < 1200) {
            gAuto_repair = 1;
        }
        gLast_repair_time = GetTotalTime();
        gRepair_last_time = 1;
        if (!NeedToExpandBoundingBox) {
            bodywork_repair_amount = RepairCar(gProgram_state.current_car.car_ID, gFrame_period, &amount);
            NeedToExpandBoundingBox = bodywork_repair_amount > 0.f;
            cost = 0;
            for (i = 0; i < 12; i++) {
                tDamage_unit* unit = &gProgram_state.current_car.damage_units[i];

                old_level = unit->damage_level;
                if (amount == 0.0f) {
                    new_level = 0;
                } else {
                    new_level = (int)((float)unit->damage_level - floor((double)((float)unit->damage_level * (bodywork_repair_amount / amount))));
                }
                if (new_level < 0) {
                    unit->damage_level = 0;
                } else if (new_level >= 100) {
                    unit->damage_level = 99;
                } else {
                    unit->damage_level = new_level;
                }
                unit->smoke_last_level = unit->damage_level;
                if (gNet_mode == eNet_mode_none) {
                    ts = gRepair_cost.initial[gProgram_state.skill_level];
                } else {
                    ts = gRepair_cost.initial_network[gCurrent_net_game->type];
                }
                cost = (int)((float)cost + (float)(old_level - unit->damage_level) * ts);
                total_difference += old_level - new_level;
            }
            total_difference %= 100;
            cost = 10 * (cost / 10);
            if (((total_repair_cost == 0 && cost != 0) || bodywork_repair_amount != 0.0f) && sound_tag == 0) {
                sound_tag = DRS3StartSound(gCar_outlet, eSoundId_DamageRepair);
            }
            StopCarSmoking(&gProgram_state.current_car);
            if (cost == 0 && bodywork_repair_amount == 0.0f) {
                gAuto_repair = 0;
            }
            if (!gFree_repairs) {
                if (cost > (tU32)gProgram_state.credits) {
                    trade_cost = cost;
                    while (trade_cost > 0
                            && (gProgram_state.current_car.power_up_levels[0] != 0
                                    || gProgram_state.current_car.power_up_levels[1] != 0
                                    || gProgram_state.current_car.power_up_levels[2] != 0)) {
                        type = IRandomBetween(0, 2);
                        if (gProgram_state.current_car.power_up_levels[type] != 0) {
                            gProgram_state.current_car.power_up_levels[type] -= 1;
                            if (gNet_mode == eNet_mode_none) {
                                trade_cost -= gTrade_in_value_APO.initial[gProgram_state.skill_level];
                            } else {
                                trade_cost -= gTrade_in_value_APO.initial_network[gCurrent_net_game->type];
                            }
                            if (gNet_mode == eNet_mode_none) {
                                gProgram_state.credits += gTrade_in_value_APO.initial[gProgram_state.skill_level];
                            } else {
                                gProgram_state.credits += gTrade_in_value_APO.initial_network[gCurrent_net_game->type];
                            }
                        }
                    }
                }
                SpendCredits(cost);
            }
            total_repair_cost += cost;
            if (total_repair_cost) {
                if (gFree_repairs) {
                    NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_repairing_for_free));
                } else {
                    sprintf(s, "%s %d", GetMiscString(eMiscString_repair_cost_colon), total_repair_cost);
                    NewTextHeadupSlot(4, 0, 1000, -4, s);
                }
            }
        }
    } else {
        (void)stopped_repairing;

        gRepair_last_time = 0;
        stopped_repairing = 0;
        total_repair_cost = 0;
        total_difference = 0;
        if (sound_tag != 0) {
            while (S3SoundStillPlaying(sound_tag)) {
                DRS3StopSound(sound_tag);
            }
            sound_tag = 0;
        }
    }
    if (NeedToExpandBoundingBox) {
        NeedToExpandBoundingBox = gProgram_state.current_car.car_crush_spec->expand_bounding_box;
    }
    if (gToo_poor_for_recovery_timeout) {
        if (PDGetTotalTime() < gToo_poor_for_recovery_timeout) {
            if (PDKeyDown(51)) {
                NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_cant_afford_to_recover));
                DoFancyHeadup(27);
                KnackerThisCar(&gProgram_state.current_car);
                SendGameplayToHost(3, 0, 0, 0, 0);
            }
        } else {
            gToo_poor_for_recovery_timeout = 0;
        }
    }

    if (!gRecover_car || gProgram_state.current_car.knackered) {
        gHad_auto_recover = 0;
    } else {
        gRecover_timer = 0;
        if (gNet_mode != eNet_mode_none && car != NULL && car->driver == eDriver_local_human) {
            DisableCar(car);
            gPalette_fade_time = GetRaceTime();
            NetPlayerStatusChanged(ePlayer_status_recovering);
        } else {
            FlipUpCar(car);
        }
        if (gNet_mode != eNet_mode_none) {
            NewTextHeadupSlot(4, 0, 1500, -4, " ");
        }
        if (gRecovery_voucher_count != 0
                || (gNet_mode != eNet_mode_none && NetPlayerFromCar(&gProgram_state.current_car) != NULL && NetPlayerFromCar(&gProgram_state.current_car)->field_0x80)) {
            if (gRecovery_voucher_count != 0) {
                gRecovery_voucher_count -= 1;
            }
            sprintf(s, "%s", GetMiscString(eMiscString_recovering_for_free));
            NewTextHeadupSlot(4, 0, 1500, -4, s);
        } else {
            if (gNet_mode == eNet_mode_none) {
                if (!gProgram_state.current_car.knackered) {
                    if (gNet_mode == eNet_mode_none) {
                        cost_float = gRecovery_cost.initial[gProgram_state.skill_level];
                    } else {
                        cost_float = gRecovery_cost.initial_network[gCurrent_net_game->type];
                    }
                    if (cost_float > (float)gProgram_state.credits) {
                        if (gNet_mode == eNet_mode_none) {
                            cost_float = gRecovery_cost.initial[gProgram_state.skill_level];
                        } else {
                            cost_float = gRecovery_cost.initial_network[gCurrent_net_game->type];
                        }
                        trade_cost = (int)cost_float;
                        while (trade_cost > 0
                                && (gProgram_state.current_car.power_up_levels[0] != 0
                                        || gProgram_state.current_car.power_up_levels[1] != 0
                                        || gProgram_state.current_car.power_up_levels[2] != 0)) {
                            type = IRandomBetween(0, 2);
                            if (gProgram_state.current_car.power_up_levels[type] != 0) {
                                gProgram_state.current_car.power_up_levels[type] -= 1;
                                if (gNet_mode == eNet_mode_none) {
                                    trade_cost -= gTrade_in_value_APO.initial[gProgram_state.skill_level];
                                } else {
                                    trade_cost -= gTrade_in_value_APO.initial_network[gCurrent_net_game->type];
                                }
                                if (gNet_mode == eNet_mode_none) {
                                    gProgram_state.credits += gTrade_in_value_APO.initial[gProgram_state.skill_level];
                                } else {
                                    gProgram_state.credits += gTrade_in_value_APO.initial_network[gCurrent_net_game->type];
                                }
                            }
                        }
                    }
                }
                if (gNet_mode == eNet_mode_none) {
                    cost_float = gRecovery_cost.initial[gProgram_state.skill_level];
                } else {
                    cost_float = gRecovery_cost.initial_network[gCurrent_net_game->type];
                }
                SpendCredits((int)cost_float);
            }
            if (gNet_mode == eNet_mode_none) {
                cost_float = gRecovery_cost.initial[gProgram_state.skill_level];
            } else {
                cost_float = gRecovery_cost.initial_network[gCurrent_net_game->type];
            }
            sprintf(s, "%s %d", GetMiscString(eMiscString_recovery_cost_colon), (int)cost_float);
            NewTextHeadupSlot(4, 0, 1500, -4, s);
        }
        CancelPendingCunningStunt();
        PipeSingleSpecial(ePipe_special_fade);
    }
    gRecover_car = 0;
    Rec2PerfMark(kRec2PerfMark_ctl + __LINE__); /* TEST-AID */
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// CheckForBeingOutOfThisWorld

// CheckHornLocal

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x00443ba0
void C2_HOOK_FASTCALL CheckHorn3D(tCar_spec* pCar) {

    if (pCar->keys.horn && pCar->horn_sound_tag == 0) {
        pCar->horn_sound_tag = DRS3StartSound3D(gEffects_outlet, eSoundId_Horn,
                                                &pCar->car_master_actor->t.t.translate.t, &pCar->vel,
                                                0, 0xff, ((pCar->car_ID & 0x7) + 0xc) << 12, 0x10000);
    } else if (!pCar->keys.horn && pCar->horn_sound_tag != 0) {
        while (S3SoundStillPlaying(pCar->horn_sound_tag) != 0) {
            DRS3StopSound(pCar->horn_sound_tag);
            DRS3StopOutletSound(gEffects_outlet);
        }
        if (!S3SoundStillPlaying(pCar->horn_sound_tag)) {
            pCar->horn_sound_tag = 0;
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00443c50
void C2_HOOK_FASTCALL CheckForCheatingGits(void) {
    tU32* keys;

    keys = KevKeyService();
    if (keys[0] == 0x616fb8e4 && keys[1] == 0x7c6100a8) {
        ToggleSoundEnable();
        gProgram_state.game_completed = 1;
        DRS3StartSound(gEffects_outlet, eSoundId_FlaskGone);
    }
}


extern tCheat gKev_keys[];

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// (reference only)
// PARTIAL 99.44%: body and codegen match; the only diff is the memory-indirect call at 0x443e51
// (call dword ptr [ebx + gKev_keys[0].action_proc]). reccmp never resolves a call-through-table
// operand to a symbol, so the two binaries' data addresses are compared as raw numbers
// (documented reccmp limitation). Not source-controllable; keep as partial.
// FUNCTION: CARMA2_HW 0x00443c90
void C2_HOOK_FASTCALL CheckKevKeys(void) {
    int i;
    tU32* value;
    char s[128];

    value = KevKeyService();
    if (value[0] == 0) {
        return;
    }

    for (i = 0; gKev_keys[i].action_proc != NULL; i++) {
        if (gKev_keys[i].code == value[0] && gKev_keys[i].code2 == value[1]) {
            break;
        }
    }

    if (gKev_keys[i].action_proc != NULL) {
        if (gNet_mode != eNet_mode_none) {
            if (gKev_keys[i].num != 0xa11ee75d) {
                strcpy(s, gNet_players[gThis_net_player_index].player_name);
                strcat(s, " ");
                strcat(s, GetMiscString(224));
                NetSendHeadupToAllPlayers(s);
            } else {
                strcpy(s, gNet_players[gThis_net_player_index].player_name);
                strcat(s, " ");
                strcat(s, GetMiscString(225));
                NetSendHeadupToEverybody(s);
                gKev_keys[i].action_proc(gKev_keys[i].num);
            }
            return;
        }
        gKev_keys[i].action_proc(gKev_keys[i].num);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// BrakeInstantly

extern tS3_outlet* gCar_outlet;

#ifndef REC2_MATCHING
/*
 * TEST-AID (non-matching builds only): REC2_AUTOPILOT=1 drives the player car along the AI path
 * network. Each frame it finds the nearest path section, walks a look-ahead distance along the
 * path (choosing the best-aligned section at junctions) and steers/throttles towards that point.
 * When the car is stuck it reverses for a moment; if it has not moved 1.5 units away from one spot for
 * 10 seconds, it recovers the car (as the recover key does). REC2_AUTOPILOT_LOG=1 prints its state once a second.
 */
#include <math.h>
#include <stdlib.h>
#include "27-powerup.h"
extern tPowerup* gPowerup_array;
extern int gNumber_of_powerups;
extern tS16 C2_HOOK_FASTCALL FindNearestPathSection(br_vector3* pActor_coords, br_vector3* pPath_direction, br_vector3* pIntersect, br_scalar* pDistance);

static int gAutopilot = -1;
static int gAutopilot_log;
static tU32 gAutopilot_slow_since;
static tU32 gAutopilot_reverse_until;
static tU32 gAutopilot_last_log;
static tU32 gAutopilot_anchor_time;
static br_vector3 gAutopilot_anchor_pos;

static int AutopilotNextSection(int pSection, int pEnd_node, const br_vector3* pIn_dir) {
    const tPath_node* node;
    int i;
    int best;
    float best_dot;

    node = &gProgram_state.AI_vehicles.path_nodes[pEnd_node];
    best = -1;
    best_dot = -2.f;
    for (i = 0; i < node->number_of_sections; i++) {
        int s = node->sections[i];
        const tPath_section* sec = &gProgram_state.AI_vehicles.path_sections[s];
        int other;
        br_vector3 d;
        float len;
        float dot;

        if (s == pSection) {
            continue;
        }
        if (sec->node_indices[0] == pEnd_node) {
            other = sec->node_indices[1];
        } else {
            if (sec->one_way) {
                continue;
            }
            other = sec->node_indices[0];
        }
        BrVector3Sub(&d, &gProgram_state.AI_vehicles.path_nodes[other].pos, &node->pos);
        d.v[1] = 0.f;
        len = BrVector3Length(&d);
        if (len < 1e-4f) {
            continue;
        }
        dot = (d.v[0] * pIn_dir->v[0] + d.v[2] * pIn_dir->v[2]) / len;
        if (dot > best_dot) {
            best_dot = dot;
            best = s;
        }
    }
    return best;
}

static void Autopilot(tCar_spec* pCar, tCar_controls* pKeys) {
    br_vector3 pos;
    br_vector3 heading;
    br_vector3 path_dir;
    br_vector3 point;
    br_vector3 target;
    br_vector3 to_target;
    br_scalar distance;
    float speed;
    float remaining;
    float cross;
    float dot;
    float angle;
    int section;
    int end_node;
    int hops;
    tU32 now;

    if (gAutopilot < 0) {
        gAutopilot = getenv("REC2_AUTOPILOT") != NULL;
        gAutopilot_log = getenv("REC2_AUTOPILOT_LOG") != NULL;
    }
    if (!gAutopilot || gProgram_state.AI_vehicles.number_of_path_sections <= 0
            || pCar->car_master_actor == NULL || pCar->collision_info == NULL) {
        return;
    }
    now = PDGetTotalTime();
    pos = pCar->car_master_actor->t.t.translate.t;
    heading.v[0] = -pCar->car_master_actor->t.t.mat.m[2][0];
    heading.v[1] = 0.f;
    heading.v[2] = -pCar->car_master_actor->t.t.mat.m[2][2];
    speed = BrVector3Length(&pCar->collision_info->v);

    section = FindNearestPathSection(&pos, &path_dir, &point, &distance);
    if (section < 0) {
        return;
    }
    /* travel along the section in the direction the car is facing (one-way sections only forwards) */
    if (path_dir.v[0] * heading.v[0] + path_dir.v[2] * heading.v[2] >= 0.f
            || gProgram_state.AI_vehicles.path_sections[section].one_way) {
        end_node = gProgram_state.AI_vehicles.path_sections[section].node_indices[1];
    } else {
        end_node = gProgram_state.AI_vehicles.path_sections[section].node_indices[0];
        BrVector3Negate(&path_dir, &path_dir);
    }
    /* walk the look-ahead distance along the path */
    remaining = 1.5f + speed * 8.f;
    if (remaining > 8.f) {
        remaining = 8.f;
    }
    target = point;
    for (hops = 0; hops < 8; hops++) {
        br_vector3 seg;
        float seg_len;
        const br_vector3* end_pos = &gProgram_state.AI_vehicles.path_nodes[end_node].pos;
        int next;

        BrVector3Sub(&seg, end_pos, &target);
        seg_len = BrVector3Length(&seg);
        if (seg_len >= remaining) {
            BrVector3Scale(&seg, &seg, remaining / seg_len);
            BrVector3Accumulate(&target, &seg);
            break;
        }
        remaining -= seg_len;
        target = *end_pos;
        if (seg_len > 1e-4f) {
            BrVector3Scale(&path_dir, &seg, 1.f / seg_len);
        }
        next = AutopilotNextSection(section, end_node, &path_dir);
        if (next < 0) {
            break;
        }
        end_node = gProgram_state.AI_vehicles.path_sections[next].node_indices[0] == end_node
            ? gProgram_state.AI_vehicles.path_sections[next].node_indices[1]
            : gProgram_state.AI_vehicles.path_sections[next].node_indices[0];
        section = next;
    }

    BrVector3Sub(&to_target, &target, &pos);
    cross = heading.v[0] * to_target.v[2] - heading.v[2] * to_target.v[0];
    dot = heading.v[0] * to_target.v[0] + heading.v[2] * to_target.v[2];
    angle = (float)atan2(cross, dot); /* > 0: target is to the right */

    pKeys->left = 0;
    pKeys->right = 0;
    pKeys->acc = 0;
    pKeys->dec = 0;
    if (now < gAutopilot_reverse_until) {
        /* reversing out of a wall: opposite lock */
        pKeys->dec = 1;
        pKeys->left = angle > 0.f;
        pKeys->right = angle <= 0.f;
    } else {
        if (angle > 0.06f) {
            pKeys->right = 1;
        } else if (angle < -0.06f) {
            pKeys->left = 1;
        }
        if (fabs(angle) > 1.2f && speed > 0.15f) {
            pKeys->dec = 1;
        } else {
            pKeys->acc = 1;
        }
        if (speed < 0.02f && !gWait_for_it && gCountdown == 0) {
            if (gAutopilot_slow_since == 0) {
                gAutopilot_slow_since = now;
            } else if (now - gAutopilot_slow_since > 2000) {
                gAutopilot_reverse_until = now + 1500;
                gAutopilot_slow_since = 0;
            }
        } else {
            gAutopilot_slow_since = 0;
        }
    }
    if (gWait_for_it || pCar->knackered) {
        pKeys->acc = 0;
        pKeys->dec = 0;
    }
    /* no progress for 10 s (countdown excluded): recover the car */
    if (gWait_for_it || gCountdown != 0 || gAutopilot_anchor_time == 0
            || (pos.v[0] - gAutopilot_anchor_pos.v[0]) * (pos.v[0] - gAutopilot_anchor_pos.v[0])
                + (pos.v[1] - gAutopilot_anchor_pos.v[1]) * (pos.v[1] - gAutopilot_anchor_pos.v[1])
                + (pos.v[2] - gAutopilot_anchor_pos.v[2]) * (pos.v[2] - gAutopilot_anchor_pos.v[2]) > 1.5f * 1.5f) {
        gAutopilot_anchor_pos = pos;
        gAutopilot_anchor_time = now;
    } else if (now - gAutopilot_anchor_time > 10000) {
        fprintf(stderr, "AUTOPILOT t=%u no progress for 10 s at (%.2f %.2f %.2f), recovering\n", now, pos.v[0], pos.v[1], pos.v[2]);
        SetRecovery();
        gAutopilot_anchor_time = 0;
        gAutopilot_reverse_until = 0;
        gAutopilot_slow_since = 0;
    }
    if (gAutopilot_log && now - gAutopilot_last_log > 1000) {
        gAutopilot_last_log = now;
        fprintf(stderr, "AUTOPILOT t=%u pos=(%.2f %.2f %.2f) section=%d off=%.2f speed=%.3f angle=%.2f keys=%c%c%c%c%s\n",
            now, pos.v[0], pos.v[1], pos.v[2], section, distance, speed, angle,
            pKeys->acc ? 'A' : '-', pKeys->dec ? 'B' : '-', pKeys->left ? 'L' : '-', pKeys->right ? 'R' : '-',
            now < gAutopilot_reverse_until ? " reversing" : "");
    }
}

/*
 * TEST-AID: REC2_AUTOPILOT=2: the player's car drives the race route with the code that drives the opponents. A private
 * tOpponent_spec for the player's car follows the route (the objective "complete race"); what ProcessFollowPath asks
 * of the car (drive force, brake force and steering curvature) is applied after ControlOurCar has turned the (empty)
 * controls into forces (Rec2AutodriveApply).
 *
 * REC2_AUTOPILOT=3 drives like a player instead of only racing: every 10 to 30 seconds it picks a new goal --
 *   race   the race route, as with 2
 *   ram    drive into the nearest opponent car (a new one when it is wasted)
 *   peds   run over the nearest pedestrians
 *   stunt  full throttle, handbrake turns, reversing at speed and swerving, off the route
 * The choices come from a random generator of its own (REC2_AUTOPILOT_SEED, logged), the game's rand() is not touched.
 *
 * In both modes a car that does not move while it should reverses for a moment, steering so that the nose turns to
 * where it wants to go; after three such escapes without getting away, or 12 seconds on the same spot, the car is
 * recovered (as with the recover key). A ram or peds target the car cannot get to (two escapes or a recovery) is
 * left alone for 30 s and a new goal is chosen. Goal changes, escapes and recoveries are logged to stderr, and with
 * REC2_AUTOPILOT_LOG=1 a status line once a second.
 */
extern tU32 gTime_stamp_for_this_munging;
extern int gPed_count;
extern tPedestrian* gPedestrian_array;

enum { kAutodrive_race, kAutodrive_ram, kAutodrive_peds, kAutodrive_powerup, kAutodrive_stunt, kAutodrive_goal_count };
static const char* const kAutodrive_goal_names[kAutodrive_goal_count] = { "race", "ram", "peds", "powerup", "stunt" };

static tOpponent_spec gAutodrive_spec;
static int gAutodrive_mode = -1;
static int gAutodrive_log;
static tU32 gAutodrive_rng;
static int gAutodrive_started;
static int gAutodrive_valid;
static float gAutodrive_acc;
static float gAutodrive_brake;
static float gAutodrive_curvature;
static int gAutodrive_goal;
static int gAutodrive_tail_chase; /* TEST-AID: TAIL_TEST */
static tU32 gAutodrive_goal_until;
static tCar_spec* gAutodrive_target_car;
static int gAutodrive_target_ped = -1;
static tU32 gAutodrive_next_retarget;
static tCar_spec* gAutodrive_blocked_car; /* a target it could not get to, left alone until gAutodrive_blocked_until */
static int gAutodrive_blocked_ped = -1;
static tU32 gAutodrive_blocked_until;
static br_actor* gAutodrive_target_box; /* power-up box it drives to */
static br_vector3 gAutodrive_box_pos;
static br_actor* gAutodrive_blocked_boxes[16]; /* boxes it could not get to, each left alone for 60 s */
static tU32 gAutodrive_blocked_box_until[16];
static tU32 gAutodrive_next_use; /* when it next uses the selected power-up from the inventory */
static int gAutodrive_stunt_action;
static tU32 gAutodrive_stunt_until;
static tU32 gAutodrive_slow_since;
static br_vector3 gAutodrive_slow_pos;
static tU32 gAutodrive_reverse_until;
static int gAutodrive_reverse_left;
static int gAutodrive_escapes;
static br_vector3 gAutodrive_escape_pos;
static tU32 gAutodrive_anchor_time;
static br_vector3 gAutodrive_anchor_pos;
static tU32 gAutodrive_last_log;
static int gAutodrive_last_damage[12];
static int gAutodrive_damage_valid;

/* logs the total damage and, when it jumps by 10 or more in one frame, which parts were hit (to see what wastes the car) */
static int AutodriveDamage(tCar_spec* pCar, tU32 pNow, float pSpeed) {
    int i;
    int total = 0;
    int jump = 0;
    char parts[128];
    int len = 0;

    parts[0] = '\0';
    for (i = 0; i < 12; i++) {
        int level = pCar->damage_units[i].damage_level;

        total += level;
        if (gAutodrive_damage_valid && level - gAutodrive_last_damage[i] > 0) {
            jump += level - gAutodrive_last_damage[i];
            if (len < (int)sizeof(parts) - 16) {
                len += sprintf(parts + len, " %d:%d->%d", i, gAutodrive_last_damage[i], level);
            }
        }
        gAutodrive_last_damage[i] = level;
    }
    if (gAutodrive_damage_valid && jump >= 10) {
        const br_vector3* pos = &pCar->car_master_actor->t.t.translate.t;

        fprintf(stderr, "DAMAGE t=%u +%d total=%d speed=%.3f pos=(%.2f %.2f %.2f) parts%s\n", pNow, jump, total, pSpeed,
            pos->v[0], pos->v[1], pos->v[2], parts);
    }
    gAutodrive_damage_valid = 1;
    return total;
}

static int AutodriveRandom(int pMin, int pMax) {

    gAutodrive_rng = gAutodrive_rng * 1664525u + 1013904223u;
    return pMin + (int)((gAutodrive_rng >> 8) % (tU32)(pMax - pMin + 1));
}

/* > 0: the target is to the right of the car's nose (radians) */
static float AutodriveAngleTo(tCar_spec* pCar, const br_vector3* pTarget) {
    const br_matrix34* m = &pCar->car_master_actor->t.t.mat;
    float hx = -m->m[2][0];
    float hz = -m->m[2][2];
    float tx = pTarget->v[0] - m->m[3][0];
    float tz = pTarget->v[2] - m->m[3][2];

    return (float)atan2(hx * tz - hz * tx, hx * tx + hz * tz);
}

/* a point a few units ahead on the nearest section of the AI path, in the direction the car is facing */
static int AutodriveRouteTarget(tCar_spec* pCar, br_vector3* pTarget) {
    br_vector3 pos = pCar->car_master_actor->t.t.translate.t;
    br_vector3 dir;
    br_vector3 point;
    br_scalar distance;
    float hx = -pCar->car_master_actor->t.t.mat.m[2][0];
    float hz = -pCar->car_master_actor->t.t.mat.m[2][2];

    if (FindNearestPathSection(&pos, &dir, &point, &distance) < 0) {
        return 0;
    }
    if (dir.v[0] * hx + dir.v[2] * hz < 0.f) {
        BrVector3Negate(&dir, &dir);
    }
    pTarget->v[0] = point.v[0] + dir.v[0] * 4.f;
    pTarget->v[1] = point.v[1];
    pTarget->v[2] = point.v[2] + dir.v[2] * 4.f;
    return 1;
}

static float AutodriveDistance2(const br_vector3* pA, const br_vector3* pB) {
    float dx = pA->v[0] - pB->v[0];
    float dy = pA->v[1] - pB->v[1];
    float dz = pA->v[2] - pB->v[2];

    return dx * dx + dy * dy + dz * dz;
}

static tCar_spec* AutodriveNearestCar(tCar_spec* pCar) {
    tCar_spec* best = NULL;
    float best_d2 = 1e30f;
    int i;

    for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
        tCar_spec* other = gProgram_state.AI_vehicles.opponents[i].car_spec;
        float d2;

        if (other == NULL || other == pCar || other->knackered || other->car_master_actor == NULL
                || (other == gAutodrive_blocked_car && PDGetTotalTime() < gAutodrive_blocked_until)) {
            continue;
        }
        d2 = AutodriveDistance2(&other->car_master_actor->t.t.translate.t, &pCar->car_master_actor->t.t.translate.t);
        if (d2 < best_d2) {
            best_d2 = d2;
            best = other;
        }
    }
    return best;
}

static int AutodriveNearestPed(tCar_spec* pCar) {
    int best = -1;
    float best_d2 = 60.f * 60.f; /* only pedestrians that can be reached */
    int i;

    if (gPedestrian_array == NULL) {
        return -1;
    }
    for (i = 0; i < gPed_count; i++) {
        const tPedestrian* ped = &gPedestrian_array[i];
        float d2;

        if (ped->hit_points <= 0 || ped->action == ePed_action_dead
                || (i == gAutodrive_blocked_ped && PDGetTotalTime() < gAutodrive_blocked_until)) {
            continue;
        }
        d2 = AutodriveDistance2(&ped->pos, &pCar->car_master_actor->t.t.translate.t);
        if (d2 < best_d2) {
            best_d2 = d2;
            best = i;
        }
    }
    return best;
}

static int AutodriveBoxBlocked(br_actor* pBox, tU32 pNow) {
    int i;

    for (i = 0; i < (int)(sizeof(gAutodrive_blocked_boxes) / sizeof(gAutodrive_blocked_boxes[0])); i++) {
        if (gAutodrive_blocked_boxes[i] == pBox && pNow < gAutodrive_blocked_box_until[i]) {
            return 1;
        }
    }
    return 0;
}

static void AutodriveBlockBox(br_actor* pBox, tU32 pNow) {
    int i;
    int oldest = 0;

    for (i = 0; i < (int)(sizeof(gAutodrive_blocked_boxes) / sizeof(gAutodrive_blocked_boxes[0])); i++) {
        if (gAutodrive_blocked_box_until[i] < gAutodrive_blocked_box_until[oldest]) {
            oldest = i;
        }
    }
    gAutodrive_blocked_boxes[oldest] = pBox;
    gAutodrive_blocked_box_until[oldest] = pNow + 60000;
}

/* Power-up boxes are actors named "?\xa3NN..." (NN = power-up number), hidden (BR_RSTYLE_NONE) while taken.
 * Number 14 is a mine: never drive to it. Searches the actor tree below pActor for the nearest visible box. */
static void AutodriveFindBox(br_actor* pActor, const br_vector3* pFrom, int pDepth, tU32 pNow, br_actor** pBest, float* pBest_d2) {
    br_actor* a;

    for (a = pActor; a != NULL; a = a->next) {
        const char* id = a->identifier;

        if (id != NULL && id[0] != '\0' && (tU8)id[1] == 0xa3 && id[2] >= '0' && id[2] <= '9' && id[3] >= '0' && id[3] <= '9'
                && a->render_style != BR_RSTYLE_NONE && a->model != NULL
                && 10 * (id[2] - '0') + (id[3] - '0') != 14 && !AutodriveBoxBlocked(a, pNow)) {
            br_matrix34 m;
            br_vector3 centre;
            br_vector3 world;
            float d2;

            BrActorToActorMatrix34_2(&m, a, gUniverse_actor);
            centre.v[0] = (a->model->bounds.min.v[0] + a->model->bounds.max.v[0]) * .5f;
            centre.v[1] = (a->model->bounds.min.v[1] + a->model->bounds.max.v[1]) * .5f;
            centre.v[2] = (a->model->bounds.min.v[2] + a->model->bounds.max.v[2]) * .5f;
            BrMatrix34ApplyP(&world, &centre, &m);
            d2 = AutodriveDistance2(&world, pFrom);
            /* only boxes at about the car's height: the others sit on ledges and roofs or under water */
            if (d2 < *pBest_d2 && fabsf(world.v[1] - pFrom->v[1]) < 1.5f) {
                *pBest_d2 = d2;
                *pBest = a;
                gAutodrive_box_pos = world;
            }
        }
        if (a->children != NULL && pDepth < 24) {
            AutodriveFindBox(a->children, pFrom, pDepth + 1, pNow, pBest, pBest_d2);
        }
    }
}

static br_actor* AutodriveNearestBox(tCar_spec* pCar, tU32 pNow) {
    br_actor* best = NULL;
    float best_d2 = 1e30f;

    if (gUniverse_actor != NULL) {
        AutodriveFindBox(gUniverse_actor->children, &pCar->car_master_actor->t.t.translate.t, 0, pNow, &best, &best_d2);
    }
    return best;
}

static void AutodriveStartRoute(tCar_spec* pCar) {
    tOpponent_spec* spec = &gAutodrive_spec;

    memset(spec, 0, sizeof(*spec));
    spec->index = gProgram_state.AI_vehicles.number_of_opponents > 0 ? gProgram_state.AI_vehicles.opponents[0].index : 0;
    spec->car_spec = pCar;
    spec->time_last_processed = gTime_stamp_for_this_munging;
    spec->time_this_objective_started = gTime_stamp_for_this_munging;
    spec->last_moved_ok = gTime_stamp_for_this_munging;
    spec->next_out_of_world_check = gTime_stamp_for_this_munging + 500;
    spec->players_section_when_last_calced_full_path = -1;
    spec->physics_me = 1;
    spec->nastiness = 1.f;
    spec->current_objective = eOOT_complete_race;
    gAutodrive_curvature = pCar->curvature;
    ProcessCurrentObjective(spec, ePOC_start);
    gAutodrive_started = 1;
}

static void AutodriveChooseGoal(tCar_spec* pCar, tU32 pNow) {
    int roll = AutodriveRandom(0, 99);
    int goal = roll < 30 ? kAutodrive_race : roll < 55 ? kAutodrive_ram : roll < 72 ? kAutodrive_peds
        : roll < 88 ? kAutodrive_powerup : kAutodrive_stunt;
    int seconds = AutodriveRandom(10, 30);
    const char* forced = getenv("REC2_AUTOPILOT_GOAL"); /* TEST-AID: AUTOPILOT_GOAL <name> always picks that goal */
    int i;

    for (i = 0; forced != NULL && i < kAutodrive_goal_count; i++) {
        if (strcmp(forced, kAutodrive_goal_names[i]) == 0) {
            goal = i;
        }
    }
    gAutodrive_target_car = NULL;
    gAutodrive_target_ped = -1;
    gAutodrive_target_box = NULL;
    gAutodrive_escapes = 0; /* a new goal starts with a clean count (12 s on one spot still recovers the car) */
    if (goal == kAutodrive_ram && (gAutodrive_target_car = AutodriveNearestCar(pCar)) == NULL) {
        goal = kAutodrive_race;
    }
    if (goal == kAutodrive_peds && (gAutodrive_target_ped = AutodriveNearestPed(pCar)) < 0) {
        goal = kAutodrive_race;
    }
    if (goal == kAutodrive_powerup && (gAutodrive_target_box = AutodriveNearestBox(pCar, pNow)) == NULL) {
        goal = kAutodrive_race;
    }
    if (goal == kAutodrive_race) {
        gAutodrive_started = 0; /* the car is somewhere else now: plan the route again */
    }
    gAutodrive_goal = goal;
    gAutodrive_goal_until = pNow + 1000u * (tU32)seconds;
    gAutodrive_next_retarget = pNow + 1000;
    gAutodrive_stunt_until = 0;
    fprintf(stderr, "AUTOPILOT t=%u goal %s for %d s%s%s\n", pNow, kAutodrive_goal_names[goal], seconds,
        gAutodrive_target_car != NULL ? ", target " : "", gAutodrive_target_car != NULL ? gAutodrive_target_car->driver_name : "");
    if (gAutodrive_target_box != NULL) {
        fprintf(stderr, "AUTOPILOT t=%u power-up box %s at (%.2f %.2f %.2f)\n", pNow, gAutodrive_target_box->identifier,
            gAutodrive_box_pos.v[0], gAutodrive_box_pos.v[1], gAutodrive_box_pos.v[2]);
    }
}

static void AutodriveSteer(tCar_controls* pKeys, float pAngle) {

    pKeys->left = pAngle < -0.06f;
    pKeys->right = pAngle > 0.06f;
}

/* steers towards pTarget at full throttle, braking for sharp turns */
static void AutodriveChase(tCar_spec* pCar, tCar_controls* pKeys, const br_vector3* pTarget, float pSpeed) {
    float angle = AutodriveAngleTo(pCar, pTarget);

    AutodriveSteer(pKeys, angle);
    if (fabs(angle) > 1.6f && pSpeed > 0.08f) {
        pKeys->dec = 1;
    } else {
        pKeys->acc = 1;
    }
}

static void AutodriveStunt(tCar_controls* pKeys, tU32 pNow) {

    if (pNow >= gAutodrive_stunt_until) {
        gAutodrive_stunt_action = AutodriveRandom(0, 3);
        gAutodrive_stunt_until = pNow + (tU32)AutodriveRandom(800, 3000);
        gAutodrive_reverse_left = AutodriveRandom(0, 1);
        fprintf(stderr, "AUTOPILOT t=%u stunt %s\n", pNow,
            (const char* const[]) { "full throttle", "handbrake turn", "fast reverse", "swerving" }[gAutodrive_stunt_action]);
    }
    switch (gAutodrive_stunt_action) {
    case 0:
        pKeys->acc = 1;
        break;
    case 1:
        pKeys->acc = 1;
        pKeys->brake = 1;
        pKeys->left = gAutodrive_reverse_left;
        pKeys->right = !gAutodrive_reverse_left;
        break;
    case 2:
        pKeys->dec = 1;
        pKeys->left = gAutodrive_reverse_left;
        pKeys->right = !gAutodrive_reverse_left;
        break;
    default:
        pKeys->acc = 1;
        pKeys->left = ((pNow / 400) & 1) != 0;
        pKeys->right = ((pNow / 400) & 1) == 0;
        break;
    }
}

/* ram/peds steer straight at the target: when it is behind a wall the car only runs into the wall again. Leave the
 * target alone for 30 s and choose a new goal. */
static void AutodriveGiveUpTarget(tU32 pNow) {

    if (gAutodrive_goal != kAutodrive_ram && gAutodrive_goal != kAutodrive_peds && gAutodrive_goal != kAutodrive_powerup) {
        return;
    }
    gAutodrive_blocked_car = gAutodrive_goal == kAutodrive_ram ? gAutodrive_target_car : NULL;
    gAutodrive_blocked_ped = gAutodrive_goal == kAutodrive_peds ? gAutodrive_target_ped : -1;
    if (gAutodrive_goal == kAutodrive_powerup && gAutodrive_target_box != NULL) {
        AutodriveBlockBox(gAutodrive_target_box, pNow);
    }
    gAutodrive_blocked_until = pNow + 30000;
    fprintf(stderr, "AUTOPILOT t=%u giving up on %s: cannot get there\n", pNow,
        gAutodrive_blocked_car != NULL ? gAutodrive_blocked_car->driver_name
        : gAutodrive_goal == kAutodrive_powerup ? "this power-up box" : "this pedestrian");
    gAutodrive_goal_until = pNow; /* a new goal in the next frame */
}

static void AutodriveRecover(tCar_spec* pCar, tU32 pNow, const char* pWhy) {
    const br_vector3* pos = &pCar->car_master_actor->t.t.translate.t;

    fprintf(stderr, "AUTOPILOT t=%u recovering the car (%s) at (%.2f %.2f %.2f)\n", pNow, pWhy, pos->v[0], pos->v[1], pos->v[2]);
    SetRecovery();
    AutodriveGiveUpTarget(pNow);
    gAutodrive_escapes = 0;
    gAutodrive_anchor_time = 0;
    gAutodrive_reverse_until = 0;
    gAutodrive_slow_since = 0;
    gAutodrive_started = 0;
}

/*
 * TEST-AID: power-up sweep. POWERUP_SWEEP <seconds> gives the player's car every power-up in turn, one each <seconds>,
 * starting at POWERUP_FIRST <index> (default 0), while the autopilot drives. Half a second later a SWEEP line tells what
 * happened: active (and for how long), instant, stored in the inventory (then used 1.5 s later), or refused.
 * The POWERUP got/apply/ends lines (27-powerup.c) show the rest.
 */
static int gSweep_next = -1;
static tU32 gSweep_time;
static int gSweep_check = -1;
static tU32 gSweep_check_time;

static void AutodriveSweep(tU32 pNow) {
    const char* sweep = getenv("REC2_POWERUP_SWEEP");
    tPowerup* powerup;
    int i;

    if (sweep == NULL || atoi(sweep) <= 0 || gPowerup_array == NULL) {
        return;
    }
    if (gSweep_next < 0) {
        const char* first = getenv("REC2_POWERUP_FIRST");

        gSweep_next = first != NULL ? atoi(first) : 0;
        gSweep_time = pNow + 2000;
        fprintf(stderr, "SWEEP t=%u start: power-ups %d to %d, one every %d s\n", pNow, gSweep_next, gNumber_of_powerups - 1, atoi(sweep));
    }
    if (gSweep_check >= 0 && pNow >= gSweep_check_time) {
        powerup = &gPowerup_array[gSweep_check];
        if (powerup->initial_value != 0) {
            for (i = 0; i < (int)REC2_ASIZE(gInventory) && gInventory[i] != gSweep_check; i++) {
            }
            if (i < (int)REC2_ASIZE(gInventory)) {
                fprintf(stderr, "SWEEP t=%u result %d: in the inventory, slot %d, value %d\n", pNow, gSweep_check, i, powerup->value);
                gAutodrive_next_use = pNow + 1500;
            } else {
                fprintf(stderr, "SWEEP t=%u result %d: refused (not in the inventory)\n", pNow, gSweep_check);
            }
        } else if (powerup->got_time != 0) {
            fprintf(stderr, "SWEEP t=%u result %d: active%s, ends in %d ms\n", pNow, gSweep_check,
                powerup->type == ePowerup_whole_race ? " for the whole race" : "",
                powerup->type == ePowerup_timed ? (int)(powerup->lose_time - GetTotalTime()) : -1);
        } else {
            fprintf(stderr, "SWEEP t=%u result %d: %s\n", pNow, gSweep_check,
                powerup->type == ePowerup_instantaneous ? "instant (or refused)" : "not active (refused?)");
        }
        gSweep_check = -1;
    }
    if (gSweep_next >= gNumber_of_powerups) {
        if (gSweep_next == gNumber_of_powerups) {
            fprintf(stderr, "SWEEP t=%u done\n", pNow);
            gSweep_next += 1;
        }
        return;
    }
    if (pNow < gSweep_time) {
        return;
    }
    powerup = &gPowerup_array[gSweep_next];
    fprintf(stderr, "SWEEP t=%u give %d \"%s\" type %d duration %d initial_value %d\n", pNow, gSweep_next, powerup->message,
        (int)powerup->type, powerup->duration, powerup->initial_value);
    GotPowerup(&gProgram_state.current_car, gSweep_next);
    gSweep_check = gSweep_next;
    gSweep_check_time = pNow + 500;
    gSweep_next += 1;
    gSweep_time = pNow + 1000u * (tU32)atoi(sweep);
}

/* TEST-AID: a power-up number written to /tmp/rec2-give (or $REC2_GIVE_TRIGGER) is given to the player's car, with or without
 * the autopilot (checked twice a second during a race) */
static void Rec2GiveTrigger(tCar_spec* pCar) {
    static tU32 last_check;
    tU32 now = PDGetTotalTime();

#ifdef __SWITCH__
    /* on the Switch only with GIVE_TRIGGER set: no SD card access twice a second */
    if (getenv("REC2_GIVE_TRIGGER") == NULL) {
        return;
    }
#endif
    if (now - last_check > 500 && gCountdown == 0 && !gRace_finished && gPowerup_array != NULL) {
        const char* name = getenv("REC2_GIVE_TRIGGER") != NULL ? getenv("REC2_GIVE_TRIGGER") : "/tmp/rec2-give";
        FILE* f = fopen(name, "rb");
        int index;

        last_check = now;
        if (f != NULL) {
            if (fscanf(f, "%d", &index) == 1 && index >= 0 && index < gNumber_of_powerups) {
                fprintf(stderr, "GIVE t=%u power-up %d \"%s\" (trigger file); use-power-up key code %d\n", now, index,
                    gPowerup_array[index].message, gKey_mapping[0x3d]);
                GotPowerup(pCar, index);
            }
            fclose(f);
            remove(name);
        }
    }
}

static void AutodriveOpponent(tCar_spec* pCar, tCar_controls* pKeys) {
    tU32 now;
    br_vector3 pos;
    br_vector3 target;
    float speed;
    int damage;
    int have_target = 0;

    gAutodrive_valid = 0;
    gRec2_autopilot_key = -1; /* the use key is held for one frame only */
    if (gAutodrive_mode < 0) {
        const char* seed = getenv("REC2_AUTOPILOT_SEED");

        gAutodrive_mode = atoi(getenv("REC2_AUTOPILOT"));
        gAutodrive_log = getenv("REC2_AUTOPILOT_LOG") != NULL;
        gAutodrive_rng = seed != NULL ? (tU32)strtoul(seed, NULL, 0) : (tU32)PDGetTotalTime() ^ 0x5eedu;
        fprintf(stderr, "AUTOPILOT mode %d seed %u\n", gAutodrive_mode, gAutodrive_rng);
    }
    if (gProgram_state.AI_vehicles.number_of_path_sections <= 0 || gCountdown != 0 || gWait_for_it || gRace_finished
            || pCar->knackered || pCar->car_master_actor == NULL || pCar->collision_info == NULL) {
        gAutodrive_started = 0;
        gAutodrive_goal_until = 0;
        gAutodrive_slow_since = 0;
        gAutodrive_reverse_until = 0;
        gAutodrive_anchor_time = 0;
        return;
    }
    now = PDGetTotalTime();
    pos = pCar->car_master_actor->t.t.translate.t;
    target = pos;
    speed = BrVector3Length(&pCar->collision_info->v);
    damage = AutodriveDamage(pCar, now, speed);
    {
        /* TEST-AID: repair like a player now and then (as a double tap on the repair key: auto repair until whole) */
        extern int gAuto_repair;
        static tU32 last_repair;
        int worst = 0;
        int i;

        for (i = 0; i < 12; i++) {
            if (pCar->damage_units[i].damage_level > worst) {
                worst = pCar->damage_units[i].damage_level;
            }
        }
        if (gAutodrive_mode >= 3 && !gAuto_repair && (worst >= 60 || damage >= 300) && now - last_repair > 20000) {
            last_repair = now;
            gAuto_repair = 1;
            fprintf(stderr, "AUTOPILOT t=%u repair (worst unit %d, total damage %d)\n", now, worst, damage);
        }
    }
    {
        /* TEST-AID: logs a sudden upward speed (the car thrown or jumping), with the power-ups active at that moment */
        static tU32 last_jump;
        float up = pCar->collision_info->v.v[1];

        if (up > 2.f && now - last_jump > 2000) {
            char active[160];
            int len = 0;
            int i;

            last_jump = now;
            active[0] = '\0';
            for (i = 0; i < gNumber_of_powerups && len < (int)sizeof(active) - 8; i++) {
                if (gPowerup_array[i].got_time != 0) {
                    len += sprintf(active + len, " %d", i);
                }
            }
            fprintf(stderr, "JUMP t=%u up=%.2f speed=%.2f pos=(%.2f %.2f %.2f) damage=%d active power-ups:%s\n", now, up, speed,
                pos.v[0], pos.v[1], pos.v[2], damage, len != 0 ? active : " none");
        }
    }
    {
        /* TEST-AID: REC2_RACE_TIME=<seconds> sets the race clock once when the race starts, to get to the end of a race quickly */
        static int race_time_set;
        const char* race_time = getenv("REC2_RACE_TIME");

        if (!race_time_set && race_time != NULL && atoi(race_time) > 0) {
            race_time_set = 1;
            gTimer = 1000u * (tU32)atoi(race_time);
            fprintf(stderr, "AUTOPILOT t=%u race clock set to %s s\n", now, race_time);
        }
    }

    if (gAutodrive_mode >= 3) {
        if (gAutodrive_goal_until == 0 || now >= gAutodrive_goal_until) {
            AutodriveChooseGoal(pCar, now);
        }
    } else {
        gAutodrive_goal = kAutodrive_race;
    }
    if (gAutodrive_goal == kAutodrive_ram) {
        if (gAutodrive_target_car == NULL || gAutodrive_target_car->knackered) {
            if (gAutodrive_target_car != NULL) {
                fprintf(stderr, "AUTOPILOT t=%u %s is wasted\n", now, gAutodrive_target_car->driver_name);
            }
            gAutodrive_target_car = AutodriveNearestCar(pCar);
            if (gAutodrive_target_car == NULL) {
                gAutodrive_goal_until = now; /* nobody left: next goal */
                return;
            }
            fprintf(stderr, "AUTOPILOT t=%u ramming %s\n", now, gAutodrive_target_car->driver_name);
        }
        target = gAutodrive_target_car->car_master_actor->t.t.translate.t;
        have_target = 1;
    } else if (gAutodrive_goal == kAutodrive_peds) {
        if (now >= gAutodrive_next_retarget || gAutodrive_target_ped < 0 || gAutodrive_target_ped >= gPed_count
                || gPedestrian_array[gAutodrive_target_ped].hit_points <= 0) {
            gAutodrive_target_ped = AutodriveNearestPed(pCar);
            gAutodrive_next_retarget = now + 1000;
            if (gAutodrive_target_ped < 0) {
                gAutodrive_goal_until = now; /* nobody near: next goal */
                return;
            }
        }
        target = gAutodrive_target_ped >= 0 ? gPedestrian_array[gAutodrive_target_ped].pos : pos;
        have_target = 1;
    } else if (gAutodrive_goal == kAutodrive_powerup) {
        /* keep the box until it is taken or given up (switching every second made it dither between neighbours) */
        if (gAutodrive_target_box == NULL || gAutodrive_target_box->render_style == BR_RSTYLE_NONE || AutodriveBoxBlocked(gAutodrive_target_box, now)) {
            if (gAutodrive_target_box != NULL && gAutodrive_target_box->render_style == BR_RSTYLE_NONE) {
                fprintf(stderr, "AUTOPILOT t=%u power-up box %s taken\n", now, gAutodrive_target_box->identifier);
            }
            gAutodrive_target_box = AutodriveNearestBox(pCar, now);
            if (gAutodrive_target_box == NULL) {
                gAutodrive_goal_until = now; /* none left: next goal */
                return;
            }
            fprintf(stderr, "AUTOPILOT t=%u power-up box %s at (%.2f %.2f %.2f)\n", now, gAutodrive_target_box->identifier,
                gAutodrive_box_pos.v[0], gAutodrive_box_pos.v[1], gAutodrive_box_pos.v[2]);
        }
        target = gAutodrive_box_pos;
        have_target = 1;
    } else if (gAutodrive_goal == kAutodrive_race) {
        have_target = AutodriveRouteTarget(pCar, &target);
    }
    {
        /* TEST-AID: REC2_TAIL_TEST=<s> (TAIL_TEST in test-config.txt): for <s> seconds after the mutant tail was cut off,
         * drive into the loose tail (it caused 200-300 ms physics frames when the car stayed near it) */
        extern int gMutant_tail_state;
        extern tPhysics_object* gMutant_tail_first_collision_info;
        extern tU32 gINT_00705b70;
        static tU32 tail_last_log;
        const char* tail_test = getenv("REC2_TAIL_TEST");

        static tU32 tail_grown_at;
        static tU32 tail_first_seen;
        static int tail_cycle;

        gAutodrive_tail_chase = 0;
        if (tail_test != NULL && atoi(tail_test) > 0) {
            /* repeat: grow the tail, cut it off 4 s later, chase it for <s> seconds, grow it again */
            if (tail_first_seen == 0) {
                tail_first_seen = now;
            }
            if (gMutant_tail_state == 2 && tail_grown_at != 0 && now - tail_grown_at > 4000) {
                tail_grown_at = 0;
                fprintf(stderr, "TAILTEST t=%u cycle %d: cut\n", now, tail_cycle);
                CutOffTail(&gPowerup_array[95], pCar);
            } else if ((gMutant_tail_state == 0 && now - tail_first_seen > 10000)
                    || (gMutant_tail_state == 1 && GetTotalTime() - gINT_00705b70 >= 1000u * (tU32)atoi(tail_test))) {
                tail_cycle += 1;
                tail_grown_at = now;
                fprintf(stderr, "TAILTEST t=%u cycle %d: grow\n", now, tail_cycle);
                GrowATail(&gPowerup_array[94], pCar);
            }
        }
        if (tail_test != NULL && gMutant_tail_state == 1 && gMutant_tail_first_collision_info != NULL
                && gMutant_tail_first_collision_info->actor != NULL
                && GetTotalTime() - gINT_00705b70 < 1000u * (tU32)atoi(tail_test)) {
            const br_matrix34* m = &gMutant_tail_first_collision_info->actor->t.t.mat;

            BrVector3Set(&target, m->m[3][0], m->m[3][1], m->m[3][2]);
            have_target = 1;
            gAutodrive_tail_chase = 1;
            if (now - tail_last_log >= 1000) {
                tail_last_log = now;
                fprintf(stderr, "TAILTEST t=%u tail=(%.2f %.2f %.2f) car=(%.2f %.2f %.2f) dist=%.2f\n", now, target.v[0],
                    target.v[1], target.v[2], pos.v[0], pos.v[1], pos.v[2], sqrtf(AutodriveDistance2(&pos, &target)));
            }
        }
    }
    AutodriveSweep(now);
    /* use the power-up selected in the inventory now and then (one frame on the use key; sometimes pick another first) */
    if (gAutodrive_mode >= 3 && gInventory_selected >= 0) {
        if (gAutodrive_next_use == 0) {
            gAutodrive_next_use = now + (tU32)AutodriveRandom(3000, 10000);
        } else if (now >= gAutodrive_next_use) {
            if (AutodriveRandom(0, 2) == 0) {
                RightInventory();
            }
            if (gInventory_selected >= 0) {
                fprintf(stderr, "AUTOPILOT t=%u using power-up %d \"%s\" from the inventory\n", now, gInventory[gInventory_selected],
                    gPowerup_array[gInventory[gInventory_selected]].message);
                gRec2_autopilot_key = 0x3d;
            }
            gAutodrive_next_use = 0;
        }
    }

    /* stuck: less than 0.6 units in 2 s although it should drive (stunts excepted, they stop on purpose). The distance
     * and not the speed: pressed against a wall or a car the speed jitters above any small threshold. */
    if (gAutodrive_reverse_until != 0 || gAutodrive_goal == kAutodrive_stunt || gAutodrive_slow_since == 0
            || AutodriveDistance2(&pos, &gAutodrive_slow_pos) > 0.6f * 0.6f) {
        gAutodrive_slow_since = now;
        gAutodrive_slow_pos = pos;
    } else if (now - gAutodrive_slow_since > 2000) {
        if (gAutodrive_escapes == 0) {
            gAutodrive_escape_pos = pos;
        }
        gAutodrive_escapes += 1;
        gAutodrive_slow_since = 0;
        if (gAutodrive_escapes > 3) {
            AutodriveRecover(pCar, now, "three escapes did not help");
            return;
        }
        gAutodrive_reverse_until = now + (tU32)AutodriveRandom(1000, 1600);
        /* reversing turns the nose the other way than the wheels point */
        gAutodrive_reverse_left = have_target ? AutodriveAngleTo(pCar, &target) > 0.f : AutodriveRandom(0, 1);
        fprintf(stderr, "AUTOPILOT t=%u stuck at (%.2f %.2f %.2f), reversing with %s lock (escape %d)\n", now,
            pos.v[0], pos.v[1], pos.v[2], gAutodrive_reverse_left ? "left" : "right", gAutodrive_escapes);
        if (gAutodrive_escapes >= 2) {
            AutodriveGiveUpTarget(now);
        }
    }
    /* escapes count until the car gets well away from where it first got stuck (not just backs up and runs in again) */
    if (gAutodrive_escapes != 0 && AutodriveDistance2(&pos, &gAutodrive_escape_pos) > 8.f * 8.f) {
        gAutodrive_escapes = 0;
    }
    /* no progress: 12 s within 1.5 units of the same spot (not while doing stunts: spins stay on the spot) */
    if (gAutodrive_anchor_time == 0 || gAutodrive_goal == kAutodrive_stunt
            || AutodriveDistance2(&pos, &gAutodrive_anchor_pos) > 1.5f * 1.5f) {
        gAutodrive_anchor_pos = pos;
        gAutodrive_anchor_time = now;
    } else if (now - gAutodrive_anchor_time > 12000) {
        AutodriveRecover(pCar, now, "no progress for 12 s");
        return;
    }

    pKeys->left = 0;
    pKeys->right = 0;
    pKeys->acc = 0;
    pKeys->dec = 0;
    pKeys->brake = 0;
    if (gAutodrive_reverse_until != 0) {
        if (now < gAutodrive_reverse_until) {
            pKeys->dec = 1;
            pKeys->left = gAutodrive_reverse_left;
            pKeys->right = !gAutodrive_reverse_left;
        } else {
            gAutodrive_reverse_until = 0;
            gAutodrive_started = 0; /* plan the route again from here */
        }
    } else if (gAutodrive_tail_chase) { /* TEST-AID: TAIL_TEST */
        AutodriveChase(pCar, pKeys, &target, speed);
    } else {
        switch (gAutodrive_goal) {
        case kAutodrive_ram:
        case kAutodrive_peds:
        case kAutodrive_powerup:
            AutodriveChase(pCar, pKeys, &target, speed);
            break;
        case kAutodrive_stunt:
            AutodriveStunt(pKeys, now);
            break;
        default:
            if (!gAutodrive_started) {
                AutodriveStartRoute(pCar);
            }
            if (gAutodrive_spec.current_objective != eOOT_complete_race) {
                /* the route ran out; start over */
                gAutodrive_spec.current_objective = eOOT_complete_race;
                ProcessCurrentObjective(&gAutodrive_spec, ePOC_start);
            }
            gAutodrive_spec.new_objective_required = 0;
            gAutodrive_spec.last_in_view = gTime_stamp_for_this_munging;
            pCar->curvature = gAutodrive_curvature;
            ProcessCurrentObjective(&gAutodrive_spec, ePOC_run);
            gAutodrive_acc = pCar->acc_force;
            gAutodrive_brake = pCar->brake_force;
            gAutodrive_curvature = pCar->curvature;
            gAutodrive_valid = 1;
            /* the gears of the human car are driven by the keys */
            pKeys->acc = gAutodrive_acc > 0.f;
            pKeys->dec = gAutodrive_brake > 0.f && gAutodrive_acc <= 0.f;
            break;
        }
    }
    if (gAutodrive_log && now - gAutodrive_last_log >= 1000) {
        gAutodrive_last_log = now;
        fprintf(stderr, "AUTOPILOT t=%u goal=%s pos=(%.2f %.2f %.2f) speed=%.3f damage=%d keys=%c%c%c%c%c%s\n", now,
            kAutodrive_goal_names[gAutodrive_goal], pos.v[0], pos.v[1], pos.v[2], speed, damage,
            pKeys->acc ? 'A' : '-', pKeys->dec ? 'B' : '-', pKeys->left ? 'L' : '-', pKeys->right ? 'R' : '-',
            pKeys->brake ? 'H' : '-', gAutodrive_reverse_until != 0 ? " reversing" : "");
    }
}

/* TEST-AID: the autopilot's goal, target and seconds left at the left of the screen, under the frame rate (also in screenshots) */
void C2_HOOK_FASTCALL Rec2DrawAutopilot(void) {
    static const char* const stunts[] = { "FULL THROTTLE", "HANDBRAKE TURN", "FAST REVERSE", "SWERVING" };
    char text[96];
    const char* target = "";
    tU32 now;
    int left;
    int i;

    if (gAutodrive_mode < 2 || gAutodrive_goal_until == 0 || gRace_finished) {
        return;
    }
    now = PDGetTotalTime();
    left = gAutodrive_goal_until > now ? (int)((gAutodrive_goal_until - now) / 1000) : 0;
    if (gAutodrive_goal == kAutodrive_ram && gAutodrive_target_car != NULL) {
        target = gAutodrive_target_car->driver_name;
    } else if (gAutodrive_goal == kAutodrive_powerup && gAutodrive_target_box != NULL) {
        target = "BOX";
    } else if (gAutodrive_goal == kAutodrive_stunt && gAutodrive_stunt_action >= 0 && gAutodrive_stunt_action < 4) {
        target = stunts[gAutodrive_stunt_action];
    }
    snprintf(text, sizeof(text), "AUTOPILOT %s %s %dS%s", kAutodrive_goal_names[gAutodrive_goal], target, left,
        gAutodrive_reverse_until != 0 ? " REVERSING" : "");
    for (i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] -= 'a' - 'A';
        }
    }
    DRPixelmapText(gRender_screen, 8, 124, &gFonts[4], text, 400);
}

void C2_HOOK_FASTCALL Rec2AutodriveApply(void) {
    tCar_spec* c = &gProgram_state.current_car;

    if (gAutodrive_valid) {
        c->acc_force = gAutodrive_acc;
        c->brake_force = gAutodrive_brake;
        c->curvature = gAutodrive_curvature;
    }
}
#endif

// (reference only)
// FUNCTION: CARMA2_HW 0x00443e80
void C2_HOOK_FASTCALL PollCarControls(void) {
    tCar_controls keys;
    tJoystick joystick;
    tCar_spec* c;
    br_scalar speed_squared;
    int i;

    c = &gProgram_state.current_car;
    memset(&keys, 0, sizeof(tCar_controls));
    joystick.left = -1;
    joystick.right = -1;
    joystick.acc = -1;
    joystick.dec = -1;
    CheckKeysForMouldiness();
    if (gEntering_message) {
        c->keys = keys;
        c->joystick = joystick;
        return;
    }
    if (KEYMAP_IS_DIGITAL(gKey_mapping[47]) && KEYMAP_IS_DIGITAL(gKey_mapping[48])) {
        if (KeyIsDownNoMouldiness(47)) {
            keys.left = 1;
        }
        if (KeyIsDownNoMouldiness(48)) {
            keys.right = 1;
        }
    }
    if (!(keys.left || keys.right)) {
        if (PDIsJoystickDPadEnabled()) {
            if (gJoy_array[0] > 10) {
                keys.left = 1;
            }
            if (gJoy_array[1] > 10) {
                keys.right = 1;
            }
        } else {
            joystick.left = gJoy_array[0];
            joystick.right = gJoy_array[1];
            if (gJoy_array[0] < 0 && gJoy_array[1] < 0) {
                joystick.left = 0;
            }
        }
    }
    if (KeyIsDownNoMouldiness(13)) {
        keys.holdw = 1;
    }
    if (KeyIsDownNoMouldiness(54) || gRace_finished) {
        if (gInstant_handbrake && !gRace_finished) {
            gProgram_state.current_car.revs = 0.f;
            speed_squared = BrVector3LengthSquared(&gProgram_state.current_car.collision_info->v);
            if (gProgram_state.current_car.number_of_wheels_on_ground != 0 && speed_squared > .0001f) {
                PratcamEvent(41);
                for (i = 0; i < 5; i++) {
                    DRS3StartSound(gCar_outlet, eSoundId_TyreScreeching + i);
                }
            }
            if (speed_squared > .1f) {
                PDPlayFFBEffect("Instant_Handbrake");
            }
            BrVector3Set(&gProgram_state.current_car.collision_info->v, 0.f, 0.f, 0.f);
        } else {
            keys.brake = 1;
        }
    }
    if (KeyIsDownNoMouldiness(49) && !gRace_finished && !c->knackered && !gWait_for_it) {
        keys.acc = 1;
    }
    if (!keys.acc) {
        if (PDIsJoystickDPadEnabled()) {
            if (gJoy_array[2] > 10) {
                keys.acc = 1;
            }
        } else {
            if (HasCurrentJoystick()) {
                joystick.acc = gJoy_array[2];
            }
        }
    }
    if (KeyIsDownNoMouldiness(50) && !gRace_finished && !c->knackered && !gWait_for_it) {
        keys.dec = 1;
    }
    if (!keys.dec) {
        if (PDIsJoystickDPadEnabled()) {
            if (gJoy_array[3] > 10) {
                keys.dec = 1;
            }
        } else {
            if (HasCurrentJoystick()) {
                joystick.dec = gJoy_array[3];
            }
        }
    }

    if (gCredit_multiplier) {

        int temp;

        temp = joystick.acc;
        joystick.acc = joystick.dec;
        joystick.dec = temp;

        temp = joystick.left;
        joystick.left = joystick.right;
        joystick.right = temp;

        {
            int acc = keys.acc;
            int dec = keys.dec;
            keys.dec = acc;
            keys.acc = dec;
        }

        {
            int l = keys.left;
            int r = keys.right;
            keys.left = r;
            keys.right = l;
        }
    }

    if (KeyIsDownNoMouldiness(56) && c->gear >= 0) {
        keys.change_down = 1;
        c->just_changed_gear = 1;
        if (keys.acc || joystick.acc > 32000) {
            c->traction_control = 0;
        } else if (c->gear > 1) {
            c->gear -= !c->keys.change_down;
        }
        if (gCountdown != 0 && !c->keys.change_down) {
            JumpTheStart();
        }
    }
    if (gCar_flying) {
        if (KeyIsDownNoMouldiness(14)) {
            keys.up = 1;
        }
        if (KeyIsDownNoMouldiness(12)) {
            keys.down = 1;
        }
    }
    if (KeyIsDownNoMouldiness(59)) {
        if (!gEntering_message) {
            keys.horn = 1;
        }
    }
#ifndef REC2_MATCHING
    /* TEST-AID: autopilot */
    Rec2PerfBegin(kRec2Perf_autopilot);
    Rec2GiveTrigger(c);
    if (getenv("REC2_AUTOPILOT") != NULL && atoi(getenv("REC2_AUTOPILOT")) >= 2) {
        AutodriveOpponent(c, &keys);
        /* the autopilot drives with keys only: a gamepad's released triggers (0) would count as zero throttle once the
           car reverses (acc and dec swap) and the car would not move backwards */
        joystick.left = -1;
        joystick.right = -1;
        joystick.acc = -1;
        joystick.dec = -1;
    } else {
        Autopilot(c, &keys);
    }
    Rec2PerfEnd(kRec2Perf_autopilot);
#endif
    c->keys = keys;
    c->joystick = joystick;
}

// FUNCTION: CARMA2_HW 0x00444270
void C2_HOOK_FASTCALL PollCameraControls(tU32 pCamera_period) {
    int down0;
    int down1;

    down0 = PDKeyDown(0);
    down1 = PDKeyDown(1);
    if (down0 || down1) {
        CheckMapMoveKeys(down0, down1);
        gCamera_key_flags.field_0x0_bit1 = 0;
        gCamera_key_flags.field_0x0_bit2 = 0;
        gCamera_key_flags.field_0x0_bit3 = 0;
        gCamera_key_flags.field_0x0_bit4 = 0;
    } else {
        gCamera_key_flags.field_0x0_bit1 = KeyIsDownNoMouldiness(31);
        gCamera_key_flags.field_0x0_bit2 = KeyIsDownNoMouldiness(32);
        gCamera_key_flags.field_0x0_bit3 = KeyIsDownNoMouldiness(33);
        gCamera_key_flags.field_0x0_bit4 = KeyIsDownNoMouldiness(34);
        gCamera_key_flags.field_0x0_bit0 = PDKeyDown(2);
    }
}
// FUNCTION: CARMA2_HW 0x00444350
void C2_HOOK_FASTCALL SetFlag2(int i) {

    gAllow_car_flying = 1;
    if (gNet_mode == eNet_mode_none) {
        gCar_flying = !gCar_flying;
        if (gCar_flying) {
            NewTextHeadupSlot(4, 0, 500, -4, "We have lift off!!");
        } else {
            NewTextHeadupSlot(4, 0, 500, -4, "Back down to Earth");
        }
    } else {
        gCar_flying = 0;
    }
    gAllow_car_flying = gCar_flying;
}
// FUNCTION: CARMA2_HW 0x004443c0
void C2_HOOK_FASTCALL ToggleFlying(void) {

    if (gAllow_car_flying && gNet_mode == eNet_mode_none) {
        gCar_flying = !gCar_flying;
        if (gCar_flying) {
            NewTextHeadupSlot(4, 0, 500, -4, "We have lift off!!");
        } else {
            NewTextHeadupSlot(4, 0, 500, -4, "Back down to Earth");
        }
    } else {
        gCar_flying = 0;
    }
}
// GLOBAL: CARMA2_HW 0x0067c498
int gInvulnerability;

// FUNCTION: CARMA2_HW 0x00444420
void C2_HOOK_FASTCALL CycleInvulnerability(void) {
    char message[256];

    gInvulnerability = (gInvulnerability + 1) % 8;
    gCar_to_view->invulnerable_no_damage = gInvulnerability & 1;
    gCar_to_view->invulnerable_no_crushage = gInvulnerability & 2;
    gCar_to_view->invulnerable_no_wastage = gInvulnerability & 4;
    message[0] = '\0';
    if (gInvulnerability == 0) {
        strcpy(message, "FULLY VULNERABLE");
    }
    if (gCar_to_view->invulnerable_no_damage) {
        strcat(message, " NO DAMAGE");
    }
    if (gCar_to_view->invulnerable_no_crushage != 0) {
        strcat(message, " NO CRUSHAGE");
    }
    if (gCar_to_view->invulnerable_no_wastage != 0) {
        strcat(message, " NO WASTAGE");
    }
    NewTextHeadupSlot(4, 0, 1000, -4, message);
}

// FUNCTION: CARMA2_HW 0x00444590
void C2_HOOK_FASTCALL ToggleTimerFreeze(void) {

    gFreeze_timer = !gFreeze_timer;
    if (gFreeze_timer) {
        NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_timer_frozen));
    } else {
        NewTextHeadupSlot(4, 0, 1000, -4, "Timer thawed out");
    }
}

// FUNCTION: CARMA2_HW 0x004445e0
// FUNCTION: CARMA2_SW 0x004446c0
void C2_HOOK_FASTCALL EarnDosh(void) {

    EarnCredits(5000);
}

// FUNCTION: CARMA2_HW 0x004445f0
// FUNCTION: CARMA2_SW 0x004446d0
void C2_HOOK_FASTCALL LoseDosh(void) {
    EarnCredits(-5000);
}

// FUNCTION: CARMA2_HW 0x00444600
void C2_HOOK_FASTCALL ToggleHeadupMap(int pArg) {

}

// HackyMapFixForMac3dfx


// GLOBAL: CARMA2_HW 0x0067c458
static int old_indent;

// FUNCTION: CARMA2_HW 0x00444610
void C2_HOOK_FASTCALL ToggleMap(void) {

    if (gMap_view == 2) {
        gMap_view = 1;
        gRender_indent = old_indent;
        if (gCurrent_race.map_image != NULL) {
            PixelmapSwapByteOrder(gCurrent_race.map_image);
        }
    } else if (gAction_replay_mode == 0) {
        if (gNet_mode != eNet_mode_none && gCurrent_net_game->type == eNet_game_type_foxy && gThis_net_player_index == gIt_or_fox) {
            NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_fox_cant_do_that));
        } else {
            old_indent = gRender_indent;
            gRender_indent = 0;
            gMap_view = 2;
            gMap_time = PDGetTotalTime();
            if (gCurrent_race.map_image != NULL) {
                PixelmapSwapByteOrder(gCurrent_race.map_image);
            }
        }
    }
    AdjustRenderScreenSize();
}

// FUNCTION: CARMA2_HW 0x004446f0
int C2_HOOK_FASTCALL GetRecoverVoucherCount(void) {

    return gRecovery_voucher_count;
}

// FUNCTION: CARMA2_HW 0x00444700
void C2_HOOK_FASTCALL AddVouchers(int amount) {

    gRecovery_voucher_count += amount;
}

// FUNCTION: CARMA2_HW 0x00444710
void C2_HOOK_FASTCALL ResetRecoveryVouchers(void) {

    gRecovery_voucher_count = 0;
}
// FUNCTION: CARMA2_HW 0x00444720
void C2_HOOK_FASTCALL CycleYonFactor(void) {
    float factor;

    factor = 0.5f * GetYonFactor();
    if (factor < 0.1f) {
        factor = 1.0f;
    }
    SetYonFactor(factor);
    if (factor > 0.75f) {
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_track_appears_very_quickly));
    } else if (factor > 0.375f) {
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_track_appears_quite_quickly));
    } else if (factor > 0.187f) {
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_track_appears_quite_late));
    } else {
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_track_appears_very_late));
    }
}
extern int gSound_detail_level;

// FUNCTION: CARMA2_HW 0x004447c0
void C2_HOOK_FASTCALL CycleSoundDetailLevel(void) {
    int new_level;

    new_level = (gSound_detail_level + 1) % 3;
    ReallySetSoundDetailLevel(new_level);
    SetSoundDetailLevel(new_level);
    switch (gSound_detail_level) {
    case 0:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_fewest_sounds));
        break;
    case 1:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_partial_sound));
        break;
    case 2:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_all_sounds));
        break;
    }
}

extern int gCar_simplification_level;

// FUNCTION: CARMA2_HW 0x00444820
void C2_HOOK_FASTCALL CycleCarSimplificationLevel(void) {
    const char* src;
    char* dst;

    gCar_simplification_level++;
    gCar_simplification_level = gCar_simplification_level % 5u;
    src = GetMiscString(eMiscString_car_simplification_level_D);
    dst = BrMemAllocate(strlen(src) + 21, kMem_simp_level);
    sprintf(dst, src, gCar_simplification_level);
    NewTextHeadupSlot(4, 0, 2000, -4, dst);
    BrMemFree(dst);
}

// FUNCTION: CARMA2_HW 0x004448a0
// FUNCTION: CARMA2_SW 0x00444980
void C2_HOOK_FASTCALL ToggleAccessoryRendering(void) {
    int on;

    if (gNet_mode != eNet_mode_none) {
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_net_games_always_accessorized));
    } else {
        on = !GetAccessoryRendering();
        SetAccessoryRendering(on);
        if (on) {
            NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_accessories_on));
        } else {
            NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(eMiscString_accessories_off));
        }
    }
}
// FUNCTION: CARMA2_HW 0x004448f0
void C2_HOOK_FASTCALL UserSendMessage(void) {

    if (gNet_mode != eNet_mode_none && gCurrent_net_game->options.enable_text_messages) {
        gEntering_message = 1;
    }
}
// FUNCTION: CARMA2_HW 0x00444910
void C2_HOOK_FASTCALL EnterUserMessage(void) {
    // GLOBAL: CARMA2_HW 0x00590f64
    static int last_key = -1;
    // GLOBAL: CARMA2_HW 0x0067c49c
    static int about_to_die;
    // GLOBAL: CARMA2_HW 0x0067c454
    static tU32 next_time;
    char* the_message;
    int len;
    int the_key;
    int abuse_num;

    if (!gEntering_message) {
        return;
    }
    if (gNet_mode == eNet_mode_none) {
        return;
    }
    if (!gCurrent_net_game->options.enable_text_messages) {
        return;
    }
    the_key = PDAnyKeyDown();
    if (gEntering_message == 1) {
        if (the_key != -1) {
            return;
        }
        gEntering_message = 2;
        PDClearKeyboardBuffer();
    }
    if (about_to_die) {
        if (the_key != -1) {
            return;
        }
        about_to_die = 0;
        gEntering_message = 0;
        return;
    }
    if (the_key == last_key) {
        if (PDGetTotalTime() > next_time) {
            next_time += 100;
        } else {
            the_key = -1000;
        }
    } else {
        last_key = the_key;
        next_time = PDGetTotalTime() + 500;
    }
    switch (the_key) {
    default:
        if (the_key == gKey_mapping[71]) {
            about_to_die = 1;
        } else if (the_key < 75 || the_key > 105) {
            for (;;) {
                int raw_ch = PDGetKeyboardCharacter();
                unsigned char ch;
                if (raw_ch == '\0') {
                    break;
                }
                ch = PDConvertToASCIILessThan128(raw_ch);
                len = strlen(&gString[20]);
                if (len < 64 - 1) {
                    gString[20 + len] = ch;
                    if (ch < gFonts[4].offset || ch >= gFonts[4].offset + gFonts[4].num_entries) {
                        gString[20 + len] = '\0';
                    }
                    gString[20 + len + 1] = '\0';
                    dr_dprintf("NETMESSAGE: '%s'", &gString[20]);
                }
            }
        } else if (the_key >= 81 && the_key <= 90) {
            if (the_key == 81) {
                abuse_num = 9;
            } else {
                abuse_num = the_key - 82;
            }
            if (gAbuse_text[abuse_num] != NULL) {
                strcpy(&gString[20], gAbuse_text[abuse_num]);
            }
        } else {
            gEntering_message = 0;
        }
        break;
    case 2:
    case 3:
    case 53:
    case 63:
        about_to_die = 1;
        break;
    case 51:
    case 52:
        len = strlen(gNet_players[gThis_net_player_index].player_name);
        if (len <= 18) {
            the_message = gString + 18 - len;
            strcpy(the_message, gNet_players[gThis_net_player_index].player_name);
            the_message[len + 0] = ':';
            the_message[len + 1] = ' ';
            gString[REC2_ASIZE(gString) - 1] = '\0';
            NetSendHeadupToAllPlayers(the_message);
            gString[20] = '\0';
            NewTextHeadupSlot(4, 0, 1000, -4, GetMiscString(eMiscString_message_sent));
            about_to_die = 1;
        }
        break;
    case 50:
    case 65:
    case 70:
        len = strlen(&gString[20]);
        if (len > 0) {
            gString[20 + len - 1] = '\0';
        }
        break;
    case -1:
    case 0:
        break;
    }
}


// FUNCTION: CARMA2_HW 0x00444c00
// FUNCTION: CARMA2_SW 0x00444ce0
void C2_HOOK_FASTCALL DisplayUserMessage(void) {
    int len;

    if (!gEntering_message || gNet_mode == eNet_mode_none) {
        return;
    }
    len = strlen(&gString[20]);
    if (len < 63 && (PDGetTotalTime() & 0x200)) {
        gString[20 + len] = '_';
        gString[21 + len] = '\0';
    }
    DimRectangle(gBack_screen,
        15 * gBack_screen->width / 100,
        gCurrent_graf_data->net_message_enter_y - gFonts[6].height,
        85 * gBack_screen->width / 100,
        gCurrent_graf_data->net_message_enter_y + 6 * gFonts[6].height,
        1);
    DRPixelmapText(gBack_screen,
        20 * gBack_screen->width / 100,
        gCurrent_graf_data->net_message_enter_y,
        &gFonts[6],
        GetMiscString(eMiscString_enter_message),
        100);
    OoerrIveGotTextInMeBoxMissus(6,
        &gString[20],
        gBack_screen,
        20 * gBack_screen->width / 100,
        gCurrent_graf_data->net_message_enter_y + 2 * gFonts[6].height,
        80 * gBack_screen->width / 100,
        gCurrent_graf_data->net_message_enter_y + 6 * gFonts[6].height,
        0);
    gString[20 + len] = '\0';
}

// FUNCTION: CARMA2_HW 0x00444d70
void C2_HOOK_FASTCALL InitAbuseomatic(void) {
    char path[256];
    char s[256];
    FILE* f;
    int i;
    int len;

    gString[20] = '\0';
    PDBuildAppPath(path);
    strcat(path, "ABUSE.TXT");
    for (i = 0; i < REC2_ASIZE(gAbuse_text); i++) {
        gAbuse_text[i] = NULL;
    }
    f = PFfopen(path, "rt");
    if (f == NULL) {
        return;
    }
    for (i = 0; i < (int)REC2_ASIZE(gAbuse_text); i++) {
        if (PFfgets(s, REC2_ASIZE(s) - 1, f) == NULL) {
            break;
        }
        // len = strlen(s);
        if (strlen(s) > 63) {
            s[63] = '\0';
        }
        len = strlen(s);
        while (len != 0 && s[len - 1] < ' ') {
            s[--len] = '\0';
        }
        gAbuse_text[i] = BrMemAllocate(strlen(s) + 1, kMem_abuse_text);
        strcpy(gAbuse_text[i], s);
    }
    PFfclose(f);
}

// FUNCTION: CARMA2_HW 0x00444ea0
void C2_HOOK_FASTCALL DisposeAbuseomatic(void) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(gAbuse_text); i++) {
        if (gAbuse_text[i] != NULL) {
            BrMemFree(gAbuse_text[i]);
        }
    }
}

/* local declarations (no new includes in this file) */

// FUNCTION: CARMA2_HW 0x00444ed0
void C2_HOOK_FASTCALL ChangeCameraTypeInGame(void) {

    if (!gAction_replay_mode) {
        ChangeCameraType();
        NewTextHeadupSlot2(4, 0, 1000, -4, GetMiscString(eMiscString_standard_cam + gAction_replay_camera_mode), 0);
    }
}

// SteelBollock


// FUNCTION: CARMA2_HW 0x00444f10
void C2_HOOK_FASTCALL RichardsSphere(int pNum) {

    TotallyRepairACar(gCar_to_view);
    SphericizeCar(gCar_to_view);
    NewTextHeadupSlot(4, 0, 2000, -4, "STEEL GONAD O' DEATH");
}

// FUNCTION: CARMA2_HW 0x00444f40
void C2_HOOK_FASTCALL ToggleHeadupLevel(void) {

    if (PDKeyDown(0)) {
        gHeadup_detail_level -= 1;
        if (gHeadup_detail_level < 0) {
            gHeadup_detail_level = kMax_headup_detail_level;
        }
    } else {
        gHeadup_detail_level += 1;
        if (gHeadup_detail_level > kMax_headup_detail_level) {
            gHeadup_detail_level = 0;
        }
    }
    NewTextHeadupSlot2(4, 0, 250, -4, GetMiscString(eMiscString_no_HUD + (gHeadup_detail_level % 3)), 0);
}

// (reference only)
// FUNCTION: CARMA2_HW 0x00444fa0
void C2_HOOK_FASTCALL SwitchModelComplexity(void) {

    gCar_to_view->use_shell_model = !gCar_to_view->use_shell_model;
    if (gCar_to_view->use_shell_model) {
        NewTextHeadupSlot(4, 0, 2000, -4, "SHELL MODEL");
    } else {
        NewTextHeadupSlot(4, 0, 2000, -4, "COMPLEX MODELS");
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// GLOBAL: CARMA2_HW 0x00594e9c
const char gAct_file_extension[] = ".ACT";
// GLOBAL: CARMA2_HW 0x005962f8
br_token_value gAccent_poly_prims[3] = {
    { BRT_BLEND_B, { 1 } },
    { BRT_OPACITY_X, { 0x4b0000 } },
    { BR_NULL_TOKEN, { 0 } },
};

// GLOBAL: CARMA2_HW 0x0079d860
tHeadup_text_buffer gHeadup_text_buffer_0079d860;

// GLOBAL: CARMA2_HW 0x0079d880
tHeadup_text_buffer gHeadup_text_buffer_0079d880;

// GLOBAL: CARMA2_HW 0x00686174
br_actor* gAcc_poly_actor;

// GLOBAL: CARMA2_HW 0x00686178
br_material* gAcc_poly_material;

// GLOBAL: CARMA2_HW 0x0068617c
br_model* gAcc_poly_model;

// GLOBAL: CARMA2_HW 0x00686180
int gRender_acc_poly_actor;
// FUNCTION: CARMA2_HW 0x0045a670
void C2_HOOK_FASTCALL FUN_0045a670(void) {
    tPath_name the_path;
    struct {
        int ext[3];
        void* args[3];
    } l;
    int i;

    if (gINT_0068b8e4) {
        gINT_0068b8e4 = 0;
        if (gAcc_poly_actor != NULL && gRender_acc_poly_actor != 0) {
            BrActorRemove(gAcc_poly_actor);
            gRender_acc_poly_actor = 0;
        }
    } else {
        gINT_0068b8e4 = 1;
        FUN_0044a8a0(gProgram_state.frame_rate_headup, 10, 350);
        for (i = 0; i < 22; i++) {
            FUN_0044a8a0(gRace_head_ups[i], 10, 120 + i * 10);
            ChangeHeadupFont(gRace_head_ups[i], -2);
        }
        CreateAccentPolyActor(8.f, 118.f, 130.f, 224.f);
        if (gHeadup_text_buffer_0079d860.count == 0) {
            PathCat(the_path, gRace_path, "");
            if (gHeadup_text_buffer_0079d860.field_0x14 < 5) {
                gHeadup_text_buffer_0079d860.field_0x14 = 10;
            }
            strcpy((char*)l.ext, gAct_file_extension);
            gHeadup_text_buffer_0079d860.texts = NULL;
            gHeadup_text_buffer_0079d860.count = 0;
            gHeadup_text_buffer_0079d860.pos_last_add = 0;
            gHeadup_text_buffer_0079d860.text_last_add = NULL;
            gHeadup_text_buffer_0079d860.field_0x4 = NULL;
            gHeadup_text_buffer_0079d860.field_0x10 = 22;
            l.args[0] = &gHeadup_text_buffer_0079d860;
            DRstrlwr((char*)l.ext);
            l.args[1] = l.ext;
            PDEnumPath(the_path, (tEnumPathCallback)AddToTextBufferCallback, l.args);
            gHeadup_text_buffer_0079d860.pos_last_add = 0;
            gHeadup_text_buffer_0079d860.text_last_add = gHeadup_text_buffer_0079d860.texts;
        }
    }
}

// FUNCTION: CARMA2_HW 0x0045a7f0
int C2_HOOK_FASTCALL AddToTextBufferCallback(char* pFilename, void** pArg2) {
#ifdef _WIN32
    extern void* C2_HOOK_CDECL malloc(unsigned int pSize);
#endif
    extern int C2_HOOK_CDECL toupper(int pChar);
    char local_100[256];
    char* substr;
    void* this_ptr;
    tHeadup_text* mem;

    this_ptr = pArg2[0];
    substr = (char*)pArg2[1];
    strcpy(local_100, pFilename);
    DRstrlwr(local_100);
    if (strstr(local_100, "POWERUP") == NULL && strstr(local_100, "CPOINT") == NULL && strstr(local_100, "TRACKX") == NULL) {
        if (strstr(local_100, substr) == NULL) {
            if (strcmp(substr, ".*") != 0) {
                return 0;
            }
        }
        mem = malloc(sizeof(tHeadup_text));
        if (mem != NULL) {
            mem->next = NULL;
            strncpy(mem->text, local_100, 0x28);
            StringTransformToLower(mem->text);
            mem->text[0] = (char)toupper((int)mem->text[0]);
            StoreTextHeadup(this_ptr, mem, 1);
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0045a920
int C2_HOOK_FASTCALL StoreTextHeadup(tHeadup_text_buffer* pBuffer, tHeadup_text* pText, int pArg3) {
    tHeadup_text* pNode;
    tHeadup_text* pCur;
    tHeadup_text* pInsert_before;
    int count;
    int found;

    pCur = pBuffer->texts;
    found = 0;
    count = 0;
    if (pCur == NULL) {
        pBuffer->texts = pText;
        pText->next = NULL;
        pBuffer->count = 1;
        pBuffer->pos_last_add = 0;
        pBuffer->text_last_add = pText;
        return 0;
    }
    if (pArg3 == 0) {
        pNode = pCur->next;
        while (pNode != NULL) {
            pCur = pNode;
            count++;
            pNode = pCur->next;
        }
        pText->next = NULL;
        pCur->next = pText;
    } else {
        if (strcmp(pCur->text, pText->text) > 0) {
            pBuffer->texts = pText;
            pText->next = pCur;
        } else {
            pInsert_before = NULL;
            pNode = pCur->next;
            while (pNode != NULL && !found) {
                if (strcmp(pNode->text, pText->text) > 0) {
                    found = 1;
                    pInsert_before = pNode;
                } else {
                    pCur = pNode;
                }
                pNode = pCur->next;
                count++;
            }
            pText->next = pInsert_before;
            pCur->next = pText;
        }
    }
    pBuffer->count = pBuffer->count + 1;
    pBuffer->pos_last_add = count;
    pBuffer->text_last_add = pCur;
    return count;
}

// FUNCTION: CARMA2_HW 0x0045aa60
void C2_HOOK_STDCALL CreateAccentPolyActor(float pX, float pY, float pWidth, float pHeight) {

    if (gAcc_poly_material == NULL) {
        gAcc_poly_material = BrMaterialAllocate("Acc Poly Mat");
        gAcc_poly_material->colour = 0x80;
        gAcc_poly_material->flags = BR_MATF_ALWAYS_VISIBLE;
        BrMaterialAdd(gAcc_poly_material);
        gAcc_poly_material->extra_prim = gAccent_poly_prims;
        gAcc_poly_material->extra_prim[1].v.x = 0x800000;
        BrMaterialUpdate(gAcc_poly_material, BR_MATU_EXTRA_PRIM);
    }
    if (gAcc_poly_actor == NULL) {
        gAcc_poly_model = BrModelAllocate("Tint Poly", 6, 2);
        BrVector3Set(&gAcc_poly_model->vertices[0].p, pX, -pY, -1.01f);
        BrVector3Set(&gAcc_poly_model->vertices[1].p, pX + pWidth, -pY, -1.01f);
        BrVector3Set(&gAcc_poly_model->vertices[2].p, pX, -(pY + pHeight), -1.01f);
        BrVector3Set(&gAcc_poly_model->vertices[3].p, pX + pWidth, -pY, -1.01f);
        BrVector3Set(&gAcc_poly_model->vertices[4].p, pX + pWidth, -(pY + pHeight), -1.01f);
        BrVector3Set(&gAcc_poly_model->vertices[5].p, pX, -(pY + pHeight), -1.01f);
        gAcc_poly_model->faces[0].vertices[0] = 0;
        gAcc_poly_model->faces[0].vertices[1] = 1;
        gAcc_poly_model->faces[0].vertices[2] = 2;
        gAcc_poly_model->faces[1].vertices[0] = 3;
        gAcc_poly_model->faces[1].vertices[1] = 4;
        gAcc_poly_model->faces[1].vertices[2] = 5;
        gAcc_poly_actor = BrActorAllocate(BR_ACTOR_MODEL, NULL);
        gAcc_poly_actor->material = gAcc_poly_material;
        gAcc_poly_model->faces[0].material = gAcc_poly_material;
        gAcc_poly_model->faces[1].material = gAcc_poly_material;
        gAcc_poly_actor->model = gAcc_poly_model;
        BrModelAdd(gAcc_poly_model);
    }
    if (!gRender_acc_poly_actor) {
        gRender_acc_poly_actor = 1;
        BrActorAdd(g2d_camera, gAcc_poly_actor);
    }
}

// FUNCTION: CARMA2_HW 0x0045acf0
void C2_HOOK_FASTCALL FUN_0045acf0(void) {
#ifdef _WIN32
    extern void* C2_HOOK_CDECL malloc(unsigned int pSize);
#endif
    tHeadup_text* text;
    int i;

    if (gINT_0068b8e4) {
        gINT_0068b8e4 = 0;
        if (gAcc_poly_actor != NULL && gRender_acc_poly_actor != 0) {
            BrActorRemove(gAcc_poly_actor);
            gRender_acc_poly_actor = 0;
        }
    } else {
        gINT_0068b8e4 = 2;
        FUN_0044a8a0(gProgram_state.frame_rate_headup, 10, 350);
        for (i = 0; i < 22; i++) {
            FUN_0044a8a0(gRace_head_ups[i], 10, 120 + i * 10);
            ChangeHeadupFont(gRace_head_ups[i], -2);
        }
        CreateAccentPolyActor(8.f, 118.f, 130.f, 224.f);
        if (gHeadup_text_buffer_0079d880.count == 0) {
            if (gHeadup_text_buffer_0079d880.field_0x14 < 5) {
                gHeadup_text_buffer_0079d880.field_0x14 = 10;
            }
            gHeadup_text_buffer_0079d880.texts = NULL;
            gHeadup_text_buffer_0079d880.count = 0;
            gHeadup_text_buffer_0079d880.pos_last_add = 0;
            gHeadup_text_buffer_0079d880.text_last_add = NULL;
            gHeadup_text_buffer_0079d880.field_0x4 = NULL;
            gHeadup_text_buffer_0079d880.field_0x10 = 22;
            for (i = 0; i < 10; i++) {
                text = malloc(sizeof(tHeadup_text));
                if (text != NULL) {
                    *(int*)text = 0;
                    sprintf(text->text, "WANKER  %02d", i);
                    StoreTextHeadup(&gHeadup_text_buffer_0079d880, text, 0);
                }
            }
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x00590970
tCheat gKev_keys[] = {
    { 0xa11ee75d, 0xf805eddd, SetFlag      , 0xa11ee75d },
    { 0x398da28c, 0x44339dd4, SetFlag      , 0x564e78b9 },
    { 0x7dc510f3, 0x65c61537, SetFlag2     , 0x00000001 },
    { 0x309e4f55, 0xecc7daaf, FinishRace   , 0x00000000 },
    { 0x1bcbe148, 0x040161b1, GetPowerup   , 0x00000000 },
    { 0x1d5e7725, 0x0ed62a70, GetPowerup   , 0x00000001 },
    { 0x22c65063, 0xe4331bc8, GetPowerup   , 0x00000002 },
    { 0x1a37d28a, 0x139787e4, GetPowerup   , 0x00000003 },
    { 0x1dcba360, 0x1e38bfa1, GetPowerup   , 0x00000004 },
    { 0x24c99afb, 0xd908f952, GetPowerup   , 0x00000005 },
    { 0x200c1bd4, 0x663de391, GetPowerup   , 0x00000006 },
    { 0x252a2e6b, 0x3304d647, GetPowerup   , 0x00000007 },
    { 0x218f555c, 0xe2d3ac58, GetPowerup   , 0x00000008 },
    { 0x1fc7655b, 0xa12f9258, GetPowerup   , 0x00000009 },
    { 0x2b2e6891, 0x4bd611c2, GetPowerup   , 0x0000000a },
    { 0x2db8b34a, 0x4418ac58, GetPowerup   , 0x0000000b },
    { 0x3001467e, 0xb323f944, GetPowerup   , 0x0000000c },
    { 0x23968eda, 0x9259246e, GetPowerup   , 0x0000000d },
    { 0x1f3baa55, 0x56c505a9, GetPowerup   , 0x0000000f },
    { 0x214a2558, 0x56cbf421, GetPowerup   , 0x00000010 },
    { 0x373ae69a, 0xef8c998f, GetPowerup   , 0x00000011 },
    { 0x327ebd75, 0x605a9e3e, GetPowerup   , 0x00000012 },
    { 0x350c0384, 0x73e576d2, GetPowerup   , 0x00000013 },
    { 0x17f03c24, 0x0071650c, GetPowerup   , 0x00000014 },
    { 0x32aeca21, 0x689d3168, GetPowerup   , 0x00000015 },
    { 0x191841aa, 0x10fbd770, GetPowerup   , 0x00000016 },
    { 0x26026896, 0x630e5fa9, GetPowerup   , 0x00000017 },
    { 0x2440ca1b, 0x2e68304c, GetPowerup   , 0x00000018 },
    { 0x37a11b1b, 0x6820b87d, GetPowerup   , 0x00000019 },
    { 0x2f2ea509, 0x6bb804b7, GetPowerup   , 0x0000001a },
    { 0x28f522f1, 0x2f52f8c0, GetPowerup   , 0x0000001b },
    { 0x26c15553, 0xba19a354, GetPowerup   , 0x00000020 },
    { 0x3964b52b, 0x40c94648, GetPowerup   , 0x00000021 },
    { 0x18bf123a, 0x0080c0a9, GetPowerup   , 0x00000022 },
    { 0x2a439e13, 0x3356c0b0, GetPowerup   , 0x00000023 },
    { 0x28769902, 0x50a5d8d1, GetPowerup   , 0x00000024 },
    { 0x2d5aa4e5, 0x427f9d82, GetPowerup   , 0x00000025 },
    { 0x1e73b354, 0x17741619, GetPowerup   , 0x00000026 },
    { 0x1cac0a7c, 0x0a461bb1, GetPowerup   , 0x00000027 },
    { 0x1e3c613a, 0x6b56e92c, GetPowerup   , 0x00000028 },
    { 0x2f4c3519, 0x082321f8, GetPowerup   , 0x00000029 },
    { 0x21f0d261, 0xdae090b9, GetPowerup   , 0x0000002a },
    { 0x1c727344, 0x78f65c91, GetPowerup   , 0x0000002b },
    { 0x2f574845, 0x75ff1428, GetPowerup   , 0x0000002c },
    { 0x1f0601e3, 0x9455c4c8, GetPowerup   , 0x0000002d },
    { 0x26219ff3, 0xfdfd8b46, GetPowerup   , 0x0000002f },
    { 0x26afbb31, 0xe3275e40, GetPowerup   , 0x00000030 },
    { 0x25205546, 0xcf86a14c, GetPowerup   , 0x00000031 },
    { 0x1a0a8e5b, 0x02035340, GetPowerup   , 0x00000033 },
    { 0x1bdea925, 0x5d98fd0c, GetPowerup   , 0x00000034 },
    { 0x2d4dd2a9, 0xf01ba696, GetPowerup   , 0x00000035 },
    { 0x2e7a7505, 0x8920e4f6, GetPowerup   , 0x00000036 },
    { 0x17290940, 0x00901801, GetPowerup   , 0x00000037 },
    { 0x1d4e7a9c, 0x030e2650, GetPowerup   , 0x00000038 },
    { 0x3579d64a, 0x3d2e34c3, GetPowerup   , 0x00000039 },
    { 0x28f4d49c, 0xb3418148, GetPowerup   , 0x0000003a },
    { 0x1d6ba9c3, 0x0e017749, GetPowerup   , 0x0000003b },
    { 0x310971ab, 0xcb973702, GetPowerup   , 0x0000003c },
    { 0x28451eeb, 0x30ff63cb, GetPowerup   , 0x0000003d },
    { 0x1ebfa5ba, 0x92e034ec, GetPowerup   , 0x0000003e },
    { 0x27079773, 0xd1ef511c, GetPowerup   , 0x0000003f },
    { 0x388de72c, 0x047a8dca, GetPowerup   , 0x00000040 },
    { 0x1a0da9fc, 0x0180e010, GetPowerup   , 0x00000041 },
    { 0x2975a10c, 0xefd65f5d, GetPowerup   , 0x00000042 },
    { 0x1e5cc6ca, 0x17b76391, GetPowerup   , 0x00000043 },
    { 0x250c6f99, 0xbdda24cc, GetPowerup   , 0x00000044 },
    { 0x33950e49, 0x2890738c, GetPowerup   , 0x00000045 },
    { 0x4e5f487a, 0x3dc635b8, GetPowerup   , 0x00000046 },
    { 0x3815584c, 0x91bbc26e, GetPowerup   , 0x00000047 },
    { 0x459732b2, 0xb571e010, GetPowerup   , 0x00000048 },
    { 0x62871003, 0x79b15084, GetPowerup   , 0x00000049 },
    { 0x2d72ebb4, 0x5fd4d3ca, GetPowerup   , 0x0000004a },
    { 0x2c3be2aa, 0x90e0eb9c, GetPowerup   , 0x0000004b },
    { 0x2b2be28b, 0x30e0eb7b, GetPowerup   , 0x0000004c },
    { 0x29be089d, 0x635ceb96, GetPowerup   , 0x0000004d },
    { 0x4897982d, 0x06c4fa99, GetPowerup   , 0x0000004e },
    { 0x44d50f49, 0x010edb42, GetPowerup   , 0x0000004f },
    { 0x403afae5, 0x0104a7d2, GetPowerup   , 0x00000050 },
    { 0x45c19e5e, 0x011b2cf9, GetPowerup   , 0x00000051 },
    { 0x2f790ebd, 0x2fd87f6b, GetPowerup   , 0x00000052 },
    { 0x244f60c9, 0x31f4fda3, GetPowerup   , 0x00000053 },
    { 0x2b0794d3, 0x12927dc9, GetPowerup   , 0x00000054 },
    { 0x2a44b628, 0x0c3e7edb, GetPowerup   , 0x00000055 },
    { 0x2998e46d, 0x1360a63e, GetPowerup   , 0x00000056 },
    { 0x23248728, 0xc84d9d51, GetPowerup   , 0x00000057 },
    { 0x289c1822, 0x136e9fc3, GetPowerup   , 0x00000058 },
    { 0x35abb7d0, 0xa08da57c, GetPowerup   , 0x0000005a },
    { 0x1c1fdd92, 0x01dd060c, GetPowerup   , 0x0000005b },
    { 0x253069c1, 0x4972796a, GetPowerup   , 0x0000005c },
    { 0x33ca4873, 0x3b005b24, GetPowerup   , 0x0000005d },
    { 0x1f56cde5, 0x8f213aae, GetPowerup   , 0x0000005e },
    { 0x1784995b, 0x0163c389, GetPowerup   , 0x00000060 },
    { 0x3003eccb, 0x1d74f36f, GetPowerup   , 0x00000061 },
    { 0x4b054b60, 0x6b6736cb, RichardsSphere, 0x00000000 },
    { 0x00000000, 0x00000000, NULL,        0x00000000 },
};


typedef struct tJoystick_headup_text {
    const char* text;
    int key;
} tJoystick_headup_text;

// GLOBAL: CARMA2_HW 0x00596250
tJoystick_headup_text gJoystick_headup_texts[21] = {
    { "Recover", 60 },
    { "Reapir", 45 },
    { "Hand Brake", 54 },
    { "Use Powerup", 61 },
    { "Next Powerup", 64 },
    { "Prev Powerup", 63 },
    { "Wheel Spin", 56 },
    { "Map", 57 },
    { "Cockpit View", 46 },
    { "Buy Armour", 67 },
    { "Buy Power", 68 },
    { "Buy Offensive", 69 },
    { "Target Lock", 72 },
    { "Cycle Target", 73 },
    { "Camera Mode", 75 },
    { "Doors", 74 },
    { "Horn", 59 },
    { "Accelerate", 49 },
    { "Brake", 50 },
    { "Left", 47 },
    { "Right", 48 },
};


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x0045c240
void C2_HOOK_FASTCALL FUN_0045c240(void) {
#ifdef _WIN32
    extern void* C2_HOOK_CDECL malloc(unsigned int pSize);
#endif
    extern tHeadup_text_buffer gJoystick_headup_buffer_0079d8a0;
    tJoystick_headup_text* entry;
    tHeadup_text* text;
    int i;

    if (gINT_0068b8e8) {
        gINT_0068b8e8 = 0;
        if (gAcc_poly_actor != NULL && gRender_acc_poly_actor != 0) {
            BrActorRemove(gAcc_poly_actor);
            gRender_acc_poly_actor = 0;
        }
    } else {
        gINT_0068b8e8 = 1;
        FUN_0044a8a0(gProgram_state.frame_rate_headup, 10, 350);
        for (i = 0; i < 22; i++) {
            FUN_0044a8a0(gRace_head_ups[i], 10, 120 + i * 10);
            ChangeHeadupFont(gRace_head_ups[i], -2);
        }
        CreateAccentPolyActor(8.f, 118.f, 130.f, 224.f);
        if (gJoystick_headup_buffer_0079d8a0.count == 0) {
            if (gJoystick_headup_buffer_0079d8a0.field_0x14 < 5) {
                gJoystick_headup_buffer_0079d8a0.field_0x14 = 10;
            }
            gJoystick_headup_buffer_0079d8a0.texts = NULL;
            gJoystick_headup_buffer_0079d8a0.count = 0;
            gJoystick_headup_buffer_0079d8a0.pos_last_add = 0;
            gJoystick_headup_buffer_0079d8a0.text_last_add = NULL;
            gJoystick_headup_buffer_0079d8a0.field_0x4 = NULL;
            gJoystick_headup_buffer_0079d8a0.field_0x10 = 22;
            entry = gJoystick_headup_texts;
            do {
                text = malloc(sizeof(tHeadup_text));
                if (text != NULL) {
                    text->next = NULL;
                    strncpy(text->text, entry->text, 0x28);
                    StoreTextHeadup(&gJoystick_headup_buffer_0079d8a0, text, 0);
                }
                entry++;
            } while (entry < gJoystick_headup_texts + 21);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x0067c3b8
int gToo_late;

// GLOBAL: CARMA2_HW 0x00590f60
int gCancel_recover = 1;

extern int gINT_00659d34;
extern tPlayer_ID gLocal_net_ID;

// inlined helpers of NetSendHeadupToAllPlayers/NetSendHeadupToEverybody (see NetStartBroadcastContents/NetBroadcastContents)
static inline tNet_message_chunk* C2_HOOK_FASTCALL NetHeadupStartBroadcastContents(tNet_message_type pType, tS32 pSize_decider) {
    int i;
    int size;
    int offset;
    tNet_message* message;
    tNet_message_chunk* chunk;
    tNet_game_player_info* player;
    tPlayer_ID key;

    if (gINT_00659d34 >= 0) {
        PDFatalError("Broadcast stacks messed up");
    }
    i = 0;
    if (gNumber_of_net_players <= 0) {
        return NULL;
    }
    for (; i < gNumber_of_net_players; i++) {
        if (i != gThis_net_player_index) {
            goto found_player;
        }
    }
    return NULL;

found_player:
    gINT_00659d34 = i;
    key = gNet_players[i].ID;
    size = (int)NetGetContentsSize(pType, pSize_decider);
    for (i = 0; i < gNumber_of_net_players; i++) {
        if (gNet_players[i].ID == key) {
            goto found_target;
        }
    }
    return NULL;

found_target:
    player = &gNet_players[i];
    if (player == &gNet_players[gThis_net_player_index]) {
        PDFatalError("Trying to send network message to self");
    }
    message = player->field_0xcc;
    if (message != NULL && message->header.field_0x16 + size > 0x200) {
        tPlayer_ID player_id = player->ID;
        tNet_game_details* game = gCurrent_net_game;

        if (gNet_mode != eNet_mode_none) {
            message->header.field_0x8 = gLocal_net_ID;
            message->header.field_0x10 = PDGetTotalTime();
            for (i = 0; i < gNumber_of_net_players; i++) {
                if (gNet_players[i].ID == player_id) {
                    PDNetSendMessageToAddress(game, message, &gNet_players[i].pd_net_info);
                    break;
                }
            }
        }
        player->field_0xcc = message = NULL;
    }
    if (message == NULL) {
        message = player->field_0xcc = NetAllocateMessage(0x200);
        message->header.field_0x16 = (tU16)sizeof(tNet_message_header);
        message->header.field_0x14 = 0;
    }
    offset = message->header.field_0x16;
    chunk = (tNet_message_chunk*)((tU8*)message + offset);
    message->header.field_0x16 += (tU16)size;
    message->header.field_0x14 += 1;
    chunk->raw.header.type = pType;
    chunk->raw.header.size = (tU8)size;
    return chunk;
}

static inline void C2_HOOK_FASTCALL NetHeadupBroadcastContents(tNet_message_chunk* pMessage) {
    int i;
    int j;
    int size;
    tPlayer_ID player_id;
    tNet_game_details* game;
    tNet_message* message;
    tU8* destination;

    i = 0;
    if (0 < gNumber_of_net_players) {
        do {
            if (i != gThis_net_player_index && i != gINT_00659d34) {
                size = pMessage->raw.header.size;
                if (&gNet_players[i] == &gNet_players[gThis_net_player_index]) {
                    PDFatalError("Trying to send network message to self");
                }
                message = gNet_players[i].field_0xcc;
                if (message != NULL && message->header.field_0x16 + size > 0x200) {
                    player_id = gNet_players[i].ID;
                    game = gCurrent_net_game;
                    if (gNet_mode != eNet_mode_none) {
                        message->header.field_0x8 = gLocal_net_ID;
                        message->header.field_0x10 = PDGetTotalTime();
                        for (j = 0; j < gNumber_of_net_players; j++) {
                            if (gNet_players[j].ID == player_id) {
                                PDNetSendMessageToAddress(game, message, &gNet_players[j].pd_net_info);
                                break;
                            }
                        }
                    }
                    gNet_players[i].field_0xcc = message = NULL;
                }
                if (message == NULL) {
                    message = gNet_players[i].field_0xcc = NetAllocateMessage(0x200);
                    message->header.field_0x16 = (tU16)sizeof(tNet_message_header);
                    message->header.field_0x14 = 0;
                }
                destination = (tU8*)message + message->header.field_0x16;
                message->header.field_0x14++;
                message->header.field_0x16 += (tU16)size;
                memcpy(destination, pMessage, size);
            }
            i++;
        } while (i < gNumber_of_net_players);
    }
    gINT_00659d34 = -1;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x0049d430
void C2_HOOK_FASTCALL NetSendHeadupToAllPlayers(char* pMessage) {
    tNet_message_chunk* chunk;

    if (gNet_mode == eNet_mode_none) {
        return;
    }
    chunk = NetHeadupStartBroadcastContents(0xd, 0);
    if (chunk == NULL) {
        return;
    }
    strcpy((char*)chunk->raw.data, pMessage);
    NetHeadupBroadcastContents(chunk);
}

// FUNCTION: CARMA2_HW 0x0049d780
void C2_HOOK_FASTCALL NetSendHeadupToEverybody(const char* pMessage) {
    tNet_message* message;
    tNet_message_chunk* chunk;
    tNet_game_player_info* player;
    tPlayer_ID key;
    tPlayer_ID player_id;
    tNet_game_details* game;
    tU8* destination;
    int size;
    int i;
    int j;

    if (gNet_mode == eNet_mode_none) {
        return;
    }
    if (gProgram_state.racing) {
        NewTextHeadupSlot(4, 0, 3000, -4, pMessage);
    }
    if (gINT_00659d34 >= 0) {
        PDFatalError("Broadcast stacks messed up");
    }
    for (i = 0; i < gNumber_of_net_players; i++) {
        if (i != gThis_net_player_index) {
            goto found_player;
        }
    }
    chunk = NULL;
    goto have_chunk;

found_player:
    gINT_00659d34 = i;
    key = gNet_players[i].ID;
    size = (int)NetGetContentsSize(0xd, 0);
    for (j = 0; j < gNumber_of_net_players; j++) {
        if (gNet_players[j].ID == key) {
            goto found_target;
        }
    }
    chunk = NULL;
    goto have_chunk;

found_target:
    player = &gNet_players[j];
    if (player == &gNet_players[gThis_net_player_index]) {
        PDFatalError("Trying to send network message to self");
    }
    message = player->field_0xcc;
    if (message != NULL && message->header.field_0x16 + size > 0x200) {
        player_id = player->ID;
        game = gCurrent_net_game;
        if (gNet_mode != eNet_mode_none) {
            message->header.field_0x8 = gLocal_net_ID;
            message->header.field_0x10 = PDGetTotalTime();
            for (i = 0; i < gNumber_of_net_players; i++) {
                if (gNet_players[i].ID == player_id) {
                    PDNetSendMessageToAddress(game, message, &gNet_players[i].pd_net_info);
                    break;
                }
            }
        }
        player->field_0xcc = message = NULL;
    }
    if (message == NULL) {
        message = player->field_0xcc = NetAllocateMessage(0x200);
        message->header.field_0x16 = (tU16)sizeof(tNet_message_header);
        message->header.field_0x14 = 0;
    }
    chunk = (tNet_message_chunk*)((tU8*)message + message->header.field_0x16);
    message->header.field_0x16 += (tU16)size;
    message->header.field_0x14 += 1;
    chunk->raw.header.type = 0xd;
    chunk->raw.header.size = (tU8)size;

have_chunk:
    if (chunk == NULL) {
        return;
    }
    strcpy((char*)chunk->raw.data, pMessage);
    i = 0;
    if (0 < gNumber_of_net_players) {
        do {
            if (i != gThis_net_player_index && i != gINT_00659d34) {
                size = chunk->raw.header.size;
                if (&gNet_players[i] == &gNet_players[gThis_net_player_index]) {
                    PDFatalError("Trying to send network message to self");
                }
                message = gNet_players[i].field_0xcc;
                if (message != NULL && message->header.field_0x16 + size > 0x200) {
                    player_id = gNet_players[i].ID;
                    game = gCurrent_net_game;
                    if (gNet_mode != eNet_mode_none) {
                        message->header.field_0x8 = gLocal_net_ID;
                        message->header.field_0x10 = PDGetTotalTime();
                        for (j = 0; j < gNumber_of_net_players; j++) {
                            if (gNet_players[j].ID == player_id) {
                                PDNetSendMessageToAddress(game, message, &gNet_players[j].pd_net_info);
                                break;
                            }
                        }
                    }
                    gNet_players[i].field_0xcc = message = NULL;
                }
                if (message == NULL) {
                    message = gNet_players[i].field_0xcc = NetAllocateMessage(0x200);
                    message->header.field_0x16 = (tU16)sizeof(tNet_message_header);
                    message->header.field_0x14 = 0;
                }
                destination = (tU8*)message + message->header.field_0x16;
                message->header.field_0x14++;
                message->header.field_0x16 += (tU16)size;
                memcpy(destination, chunk, size);
            }
            i++;
        } while (i < gNumber_of_net_players);
    }
    gINT_00659d34 = -1;
}
// Key: ']'
// FUNCTION: CARMA2_HW 0x004daa00
void C2_HOOK_FASTCALL RightInventory(void) {
    extern tPowerup* gPowerup_array;
    extern int gNumber_of_icons;
    extern tPlayer_ID gLocal_net_ID;
    int old_index;
    int new_index;
    tPowerup* powerup;
    tNet_message* msg;
    int i;

    gInventory_timeout = GetTotalTime() + 3000;
    old_index = gInventory_selected;
    gInventory_cycling = 1;
    if (old_index < 0) {
        return;
    }
    new_index = old_index;
    do {
        new_index--;
        if (new_index < 0) {
            new_index = (int)REC2_ASIZE(gInventory) - 1;
        }
        if (gInventory[new_index] >= 0) {
            powerup = &gPowerup_array[gInventory[gInventory_selected]];
            if (powerup->initial_value >= 0 && gINT_006a0a6c == 0) {
                goto select_new;
            }
            if (powerup->got_time != 0 && powerup->lose_proc != NULL) {
                powerup->lose_proc(powerup, powerup->car);
            }
            if (powerup->net_type & 0x80) {
                PipeSinglePowerupLose(powerup, powerup->car);
            }
            if (gNet_mode != eNet_mode_none) {
                msg = NetBuildGuaranteedMessage(0x16, 0);
                *(int*)((tU8*)msg + 0x28) = 2;
                *(tPlayer_ID*)((tU8*)msg + 0x1c) = gLocal_net_ID;
                *(int*)((tU8*)msg + 0x20) = powerup - gPowerup_array;
                NetGuaranteedSendMessageToAllPlayers(gCurrent_net_game, msg, NULL);
            }
            gProgram_state.current_car.powerups[powerup - gPowerup_array] = 0;
            if (powerup->initial_value == 0) {
                for (i = 0; i < gNumber_of_icons; i++) {
                    if (powerup == gPickedup_powerups[i].powerup) {
                        gPickedup_powerups[i].fizzle_stage = 3;
                        gPickedup_powerups[i].fizzle_direction = -1;
                        gPickedup_powerups[i].fizzle_start = GetTotalTime();
                        break;
                    }
                }
            }
            powerup->got_time = 0;
select_new:
            gINT_006a0a5c = 1;
            gInventory_selected = new_index;
        }
    } while (new_index != gInventory_selected);
}
// PARTIAL 80.51%: loop-tail and regalloc differ (orig shares one bottom compare, zero-reg ebp, delayed pushes)
// FUNCTION: CARMA2_HW 0x004dab80
void C2_HOOK_FASTCALL LeftInventory(void) {
    extern tPowerup* gPowerup_array;
    extern int gNumber_of_icons;
    extern tPlayer_ID gLocal_net_ID;
    int old_index;
    int new_index;
    tPowerup* powerup;
    tNet_message* msg;
    int i;

    gInventory_timeout = GetTotalTime() + 3000;
    old_index = gInventory_selected;
    gInventory_cycling = 1;
    if (old_index < 0) {
        return;
    }
    new_index = old_index;
    do {
        new_index++;
        if (new_index >= (int)REC2_ASIZE(gInventory)) {
            new_index = 0;
        }
        if (gInventory[new_index] >= 0) {
            powerup = &gPowerup_array[gInventory[gInventory_selected]];
            if (powerup->initial_value >= 0 && gINT_006a0a6c == 0) {
                goto select_new;
            }
            if (powerup->got_time != 0 && powerup->lose_proc != NULL) {
                powerup->lose_proc(powerup, powerup->car);
            }
            if (powerup->net_type & 0x80) {
                PipeSinglePowerupLose(powerup, powerup->car);
            }
            if (gNet_mode != eNet_mode_none) {
                msg = NetBuildGuaranteedMessage(0x16, 0);
                *(int*)((tU8*)msg + 0x28) = 2;
                *(tPlayer_ID*)((tU8*)msg + 0x1c) = gLocal_net_ID;
                *(int*)((tU8*)msg + 0x20) = powerup - gPowerup_array;
                NetGuaranteedSendMessageToAllPlayers(gCurrent_net_game, msg, NULL);
            }
            gProgram_state.current_car.powerups[powerup - gPowerup_array] = 0;
            if (powerup->initial_value == 0) {
                for (i = 0; i < gNumber_of_icons; i++) {
                    if (gPickedup_powerups[i].powerup == powerup) {
                        gPickedup_powerups[i].fizzle_stage = 3;
                        gPickedup_powerups[i].fizzle_direction = -1;
                        gPickedup_powerups[i].fizzle_start = GetTotalTime();
                        break;
                    }
                }
            }
            powerup->got_time = 0;
select_new:
            gINT_006a0a5c = 1;
            gInventory_selected = new_index;
        }
    } while (new_index != gInventory_selected);
}

// FUNCTION: CARMA2_HW 0x00511200
void C2_HOOK_FASTCALL FUN_00511200(void) {

    FUN_0045acf0();
}

// FUNCTION: CARMA2_HW 0x00511210
void C2_HOOK_FASTCALL FUN_00511210(void) {

    FUN_0045a670();
}

// FUNCTION: CARMA2_HW 0x00511240
void C2_HOOK_FASTCALL ToggleJoystickHeadup(void) {

    if (gINT_0068b8e8 != 0) {
        SaveJoystickPreferences();
    }
    FUN_0045c240();
    if (gINT_0068b8e8 == 0) {
        LoadJoystickPreferences();
    }
}
