#include "30-opponent.h"

#include <c2_hooks.h>
#include "00-car.h"
#include "08-loading1.h"
#include "globvars.h"
#include "globvrme.h"
#include "globvrpb.h"
#include "60-phil.h"
#include "23-piping.h"
#include "rec2_macros.h"
#include "41-utility.h"

#include <math.h>
#include <stdarg.h>
#include <string.h>
#include "13-crush1.h"
#include "15-displays.h"
#include "26-oppoproc.h"
#include "34-finteray.h"
#include "36-trig.h"
#include "53-controls.h"
#include "55-volume.h"
#include "56-aiworld.h"
#include "globvrkm.h"
#include "platform.h"


// GLOBAL: CARMA2_HW 0x0065a3c4
// GLOBAL: CARMA2_SW 0x00654cdc
int gBIG_APC_index = -1;




extern tNon_car_spec* gActive_non_car_list[99];

static int C2_HOOK_FASTCALL NetCarIsActive(const tCar_spec* pCar);


// GLOBAL: CARMA2_HW 0x0065a3cc
float gOpponent_nastyness_frigger = 1.0f;

// GLOBAL: CARMA2_HW 0x0074a684
int gMinTimeOpponentRepair;

// GLOBAL: CARMA2_HW 0x0074a688
int gMaxTimeOpponentRepair;

// GLOBAL: CARMA2_HW 0x00691744
int gNumber_of_cops_before_faffage;

// GLOBAL: CARMA2_HW 0x0069173c
int gActive_car_list_rebuild_required;

// GLOBAL: CARMA2_HW 0x00691764
br_scalar gIn_view_distance;

// GLOBAL: CARMA2_HW 0x0069175c
// GLOBAL: CARMA2_SW 0x0068b7b4
tU8* gBit_per_node;

// GLOBAL: CARMA2_HW 0x0058a478
float gOppo_render_zero = 0.0f;


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// GLOBAL: CARMA2_HW 0x0069177c
int gRematerialisation_count;

// GLOBAL: CARMA2_HW 0x00691780
int gRematerialisation_extra_attempts;

// GLOBAL: CARMA2_HW 0x00691784
int gRematerialisation_max_extra_attempts;


// FUNCTION: CARMA2_HW 0x0041e360
void C2_HOOK_FASTCALL findfloor(br_vector3* pPos, br_vector3* pDir, br_vector3* pNormal, br_scalar* pDist) {
    br_vector3 pos;
    br_vector3 dir;

    pos.v[1] = pPos->v[1] * 0.14492753f;
    pos.v[2] = pPos->v[2] * 0.14492753f;
    pos.v[0] = pPos->v[0] * 0.14492753f;
    dir.v[1] = pDir->v[1] * 0.14492753f;
    dir.v[2] = pDir->v[2] * 0.14492753f;
    dir.v[0] = pDir->v[0] * 0.14492753f;
    ActorFindFace(&pos, &dir, gTrack_actor, pNormal, pDist, (br_material**)&pDist, NULL);
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// WeightedFindNearestNodeAndSection

// FindNearestGeneralSection

// FindNearestPathSection

// DeadStopCar

// FUNCTION: CARMA2_HW 0x004a7960
void C2_HOOK_FASTCALL TurnOpponentPhysicsOn(tOpponent_spec* pOpponent_spec) {
    pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_DEFAULT;
    PipeSingleOppoRenderage(pOpponent_spec, 1);
    if (!pOpponent_spec->physics_me) {
        pOpponent_spec->physics_me = 1;
        gActive_car_list_rebuild_required = 1;
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004a79a0
void C2_HOOK_FASTCALL TurnOpponentPhysicsOff(tOpponent_spec* pOpponent_spec) {
    tCar_spec* car = pOpponent_spec->car_spec;

    car->acc_force = 0.f;
    car->brake_force = 0.f;
    car->curvature = 0.f;
    car->gear = 0;
    car->revs = 0.f;
    BrVector3Set(&car->collision_info->omega, 0.f, 0.f, 0.f);
    BrVector3Set(&car->collision_info->v, 0.f, 0.f, 0.f);
    if (pOpponent_spec->physics_me) {
        pOpponent_spec->physics_me = 0;
        pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_NONE;
        PipeSingleOppoRenderage(pOpponent_spec, 0);
        gActive_car_list_rebuild_required = 1;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ProcessGetNearPlayer

// ProcessFrozen

// HeadOnWithPlayerPossible

// AlreadyPursuingCar

// LastTwatteeAPlayer

// LastTwatterAPlayer

// ObjectiveComplete

// TeleportOpponentToNearestSafeLocation

// ChooseNewObjective


// ProcessThisOpponent

// IsNetCarActive

// NoteCarsCurrentlyUsed

// AddIfNotInList

// FUNCTION: CARMA2_HW 0x004a7a20
void C2_HOOK_FASTCALL ApplyOppoRenderage2(tOpponent_spec* pOpponent_spec, int pRender) {
    if (gAction_replay_mode && ARGetReplayRate() < gOppo_render_zero) {
        pRender = (pRender == 0);
    }
    pOpponent_spec->car_spec->car_master_actor->render_style = (pRender == 0) ? BR_RSTYLE_NONE : BR_RSTYLE_DEFAULT;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004a7a60
void C2_HOOK_FASTCALL ForceRebuildActiveCarList(void) {

    gActive_car_list_rebuild_required = 1;
    if (gProgram_state.racing) {
        RebuildActiveCarList();
    }
}
// FUNCTION: CARMA2_HW 0x004a7a80
void C2_HOOK_FASTCALL RebuildActiveCarList(void) {
    int new_count_active_cars = gNum_active_cars;

    if (gActive_car_list_rebuild_required) {
        int i;
        tPhysics_object* used_cars[1000];
        int count_used_cars;
        tPhysics_object* info;
        tPhysics_object* next_info;
        tCar_spec* car;

        gActive_car_list_rebuild_required = 0;

        count_used_cars = 0;
        info = PHILGetFirstObject();
        while (info != NULL) {
            next_info = PHILGetNextObject(info);
            if (info != NULL && info->owner != NULL && info->flags_0x238 == 1 && ((tCar_spec*)info->owner)->driver > 5) {
                used_cars[count_used_cars] = info;
                count_used_cars += 1;
            }
            info = next_info;
        }

        new_count_active_cars = 0;
        for (i = 0; i < GetCarCount(eVehicle_self); i++) {
            if (i > 0) {
                PDFatalError("mGet_car_count( eVehicle_self ) > 1 - I didn't know this could happen!");
            }
            car = &gProgram_state.current_car;
            if (!car->disabled || gAction_replay_mode) {
                gActive_car_list[new_count_active_cars] = car;
                new_count_active_cars += 1;
                car->active = 1;
                AddIfNotInList(car->collision_info, used_cars, count_used_cars);
            }
        }
        if (gNet_mode == eNet_mode_host) {
            for (i = 0; i < GetCarCount(eVehicle_net_player); i++) {
                if (i < gThis_net_player_index) {
                    car = gNet_players[i].car;
                } else {
                    car = gNet_players[i + 1].car;
                }
                if (!car->disabled) {
                    gActive_car_list[new_count_active_cars] = car;
                    new_count_active_cars += 1;
                    car->active = 1;
                    AddIfNotInList(car->collision_info, used_cars, count_used_cars);
                } else {
                    car->active = 0;
                }
            }
        } else if (gNet_mode == eNet_mode_client) {
            for (i = 0; i < GetCarCount(eVehicle_net_player); i++) {
                if (i < gThis_net_player_index) {
                    car = gNet_players[i].car;
                } else {
                    car = gNet_players[i + 1].car;
                }
                if (!car->disabled && NetCarIsActive(car)) {
                    gActive_car_list[new_count_active_cars] = car;
                    new_count_active_cars += 1;
                    car->active = 1;
                    AddIfNotInList(car->collision_info, used_cars, count_used_cars);
                } else {
                    car->active = 0;
                }
            }
        }

        for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
            car = GetCarSpec(eVehicle_opponent, i);
            if (gProgram_state.AI_vehicles.opponents[i].physics_me || gAction_replay_mode) {
                gActive_car_list[new_count_active_cars] = car;
                new_count_active_cars += 1;
                car->active = 1;
                AddIfNotInList(car->collision_info, used_cars, count_used_cars);
            } else {
                car->active = 0;
            }
        }

        for (i = 0; i < gNumber_of_cops_before_faffage; i++) {
            car = GetCarSpec(eVehicle_rozzer, i);
            if (gProgram_state.AI_vehicles.cops[i].physics_me || gAction_replay_mode) {
                gActive_car_list[new_count_active_cars] = car;
                new_count_active_cars += 1;
                car->active = 1;
                AddIfNotInList(car->collision_info, used_cars, count_used_cars);
            } else {
                car->active = 0;
            }
        }
        RemoveAnythingStillInList(used_cars, count_used_cars);
    }
    if (gNum_active_cars != new_count_active_cars) {
        gNum_active_cars = new_count_active_cars;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x004a7ea0
void C2_HOOK_FASTCALL AddIfNotInList(tPhysics_object* pObject, tPhysics_object** pList, int pCount) {
    int i;

    for (i = 0; i < pCount; i++) {
        if (pList[i] == pObject) {
            pList[i] = NULL;
            return;
        }
    }
    PHILAddActiveObject(pObject, NULL, NULL, NULL);
}

// FUNCTION: CARMA2_HW 0x004a7ef0
void C2_HOOK_FASTCALL RemoveAnythingStillInList(tPhysics_object** pList, int pCount) {
    int i;

    for (i = 0; i < pCount; i++) {
        if (pList[i] != NULL) {
            PHILRemoveObject(pList[i]);
            pList[i]->field183_0x1d8 = 0;
        }
    }
}

// MassageOpponentPosition


// PARTIAL 36.67%: RematerialiseOpponentOnThisSection 0x004a7f20 - frame/regalloc mismatch (extra ebx/esi pushes, esi used for pOpponent_spec instead of edi), if-chain structure differs (nested vs flat cascade), x87 spill layout differs
// FUNCTION: CARMA2_HW 0x004a7f20
int C2_HOOK_FASTCALL RematerialiseOpponentOnThisSection(tOpponent_spec* pOpponent_spec, tS16 pSection_no, br_scalar pSpeed) {
    const br_vector3* start;
    const br_vector3* finish;
    br_vector3 dir;
    br_scalar dx;
    br_scalar dy;
    br_scalar dz;
    br_scalar len_sq;
    br_scalar t;
    br_scalar new_x;
    br_scalar new_y;
    br_scalar new_z;

    if (pOpponent_spec->physics_me) {
        DoNotDprintf_opponent("%s: Actually, we're already materialised", pOpponent_spec->car_spec->driver_name);
        return 1;
    }
    if (pSection_no < 20000 || pOpponent_spec->nnext_sections <= (int)pSection_no - 20000) {
        if (pSection_no < 15000) {
            if (pSection_no == 10000) {
                start = &pOpponent_spec->pursue_car_data.direct_line_nodes[0].pos;
            } else {
                DoNotDprintf_opponent("BIG ERROR - GetOpponentsSectionStartNodePoint() - section not found in next_section array for opponent %s", pOpponent_spec->car_spec->driver_name);
                PDEnterDebugger("BIG ERROR - GetOpponentsSectionStartNodePoint()");
                start = NULL;
            }
        } else {
            /* raw +0x114 is pursue_car_data.pursuee (a pointer, 8 bytes on LP64) */
            start = (const br_vector3*)((char*)pOpponent_spec->pursue_car_data.pursuee + ((int)pSection_no - 0x38ee) * 12);
        }
    } else {
        int node_index_index;
        node_index_index = pOpponent_spec->next_sections[pSection_no - 20000].direction == 0;
        start = &gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[pSection_no - 20000].section_no].node_indices[node_index_index]].pos;
    }
    finish = GetOpponentsSectionFinishNodePoint(pOpponent_spec, pSection_no);
    dx = finish->v[0] - start->v[0];
    dy = finish->v[1] - start->v[1];
    dz = finish->v[2] - start->v[2];
    len_sq = dz * dz + dy * dy + dx * dx;
    if (sqrt(len_sq) != gOppo_render_zero) {
        t = ((pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] - start->v[0]) * dx
            + (pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] - start->v[1]) * dy
            + (pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] - start->v[2]) * dz) / len_sq;
        if (t >= gOppo_render_zero) {
            if (t <= 1.0f) {
                new_x = t * dx + start->v[0];
                new_y = t * dy + start->v[1];
                new_z = t * dz + start->v[2];
            } else {
                new_x = finish->v[0];
                new_y = finish->v[1];
                new_z = finish->v[2];
            }
        } else {
            new_x = start->v[0];
            new_y = start->v[1];
            new_z = start->v[2];
        }
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] = new_x;
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] = new_y;
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] = new_z;
        dir.v[0] = finish->v[0] - start->v[0];
        dir.v[1] = finish->v[1] - start->v[1];
        dir.v[2] = finish->v[2] - start->v[2];
        PointActorAlongThisBloodyVector(pOpponent_spec->car_spec->car_master_actor, &dir);
        return RematerialiseOpponent(pOpponent_spec, pSpeed);
    }
    return RematerialiseOpponent(pOpponent_spec, pSpeed);
}
// FUNCTION: CARMA2_HW 0x004a8160
void C2_HOOK_CDECL DoNotDprintf_opponent(const char* pMessage, ...) {

}


// FUNCTION: CARMA2_HW 0x004a8170
int C2_HOOK_FASTCALL RematerialiseOpponentOnNearestSection(tOpponent_spec* pOpponent_spec, br_scalar pSpeed) {
    br_vector3 intersect;
    br_vector3 direction_v;
    br_vector3 car_to_end;
    br_vector3* finish;
    br_scalar distance;
    br_scalar distance_to_end;
    tS16 section_no;

    if (pOpponent_spec->physics_me) {
        DoNotDprintf_opponent("%s: Actually, we're already materialised", pOpponent_spec->car_spec->driver_name);
        return 1;
    }
    section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
    finish = &gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[section_no].node_indices[1]].pos;
    BrVector3Copy(&pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &intersect);
    PointActorAlongThisBloodyVector(pOpponent_spec->car_spec->car_master_actor, &direction_v);
    BrVector3Sub(&car_to_end, finish, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t);
    if (RematerialiseOpponent(pOpponent_spec, pSpeed)) {
        pOpponent_spec->car_spec->brake_force = 0.0f;
        pOpponent_spec->car_spec->acc_force = 0.0f;

        distance_to_end = BrVector3Length(&car_to_end);
        if (distance_to_end < 5.0f) {
            pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.0f;
        } else {
            pOpponent_spec->car_spec->acc_force = pOpponent_spec->car_spec->collision_info->M / 2.0f;
        }
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// (GPL-3.0), WeightedFindNearestNodeAndSection inlined with weight 2
// FUNCTION: CARMA2_HW 0x004a82d0
tS16 C2_HOOK_FASTCALL FindNearestGeneralSection(tCar_spec* pCar, br_vector3* pActor_coords, br_vector3* pPath_direction, br_vector3* pIntersect, br_scalar* pDistance) {
    tS16 nearest_node_section_no;
    tS16 nearest_node;
    float t;
    float nearest_t;
    br_vector3 delta;
    int section_no;
    int no_sections;
    tS16 nearest_projected;
    br_scalar nearest_node_distance_squared;
    br_scalar closest_distance_squared;
    br_scalar the_distance_squared;
    br_scalar length_squared_a;
    br_vector3 a;
    br_vector3 p;
    br_vector3 temp;

    nearest_node = -1;
    nearest_projected = -1;
    nearest_node_distance_squared = BR_SCALAR_MAX;
    closest_distance_squared = BR_SCALAR_MAX;
    if (pCar != NULL) {
        no_sections = pCar->my_trail.number_of_nodes - 1;
    } else {
        no_sections = gProgram_state.AI_vehicles.number_of_path_sections;
    }
    for (section_no = 0; section_no < no_sections; section_no++) {
        br_vector3* start;
        br_vector3* finish;

        if (pCar != NULL) {
            start = &pCar->my_trail.trail_nodes[section_no + 0];
            finish = &pCar->my_trail.trail_nodes[section_no + 1];
        } else {
            start = &gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[section_no].node_indices[0]].pos;
            finish = &gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[section_no].node_indices[1]].pos;
        }
        BrVector3Sub(&a, finish, start);
        a.v[1] *= 2.f;
        BrVector3Sub(&p, pActor_coords, start);
        p.v[1] *= 2.f;
        the_distance_squared = Vector3DistanceSquared(&p, &a);
        if (the_distance_squared < closest_distance_squared) {
            if (pCar != NULL) {
                nearest_node = section_no;
            } else {
                nearest_node = gProgram_state.AI_vehicles.path_sections[section_no].node_indices[1];
            }
            nearest_node_section_no = section_no;
            closest_distance_squared = the_distance_squared;
        }
        the_distance_squared = BrVector3LengthSquared(&p);
        if (the_distance_squared < closest_distance_squared) {
            if (pCar != NULL) {
                nearest_node = section_no + 1;
            } else {
                nearest_node = gProgram_state.AI_vehicles.path_sections[section_no].node_indices[0];
            }
            nearest_node_section_no = section_no;
            closest_distance_squared = the_distance_squared;
        }
        length_squared_a = BrVector3LengthSquared(&a);
        if (length_squared_a >= 0.0001f) {
            t = BrVector3Dot(&p, &a) / length_squared_a;
            if (t >= 0.f && t <= 1.f) {
                temp.v[0] = p.v[0] - a.v[0] * t;
                temp.v[1] = p.v[1] - a.v[1] * t;
                temp.v[2] = p.v[2] - a.v[2] * t;
                the_distance_squared = temp.v[2] * temp.v[2] + temp.v[1] * temp.v[1] + temp.v[0] * temp.v[0];
                if (the_distance_squared < nearest_node_distance_squared) {
                    nearest_projected = section_no;
                    nearest_node_distance_squared = the_distance_squared;
                    nearest_t = t;
                }
            }
        }
    }
    if (nearest_node_distance_squared <= closest_distance_squared) {
        nearest_node = -1;
        nearest_node_section_no = nearest_projected;
    }
    if (pCar != NULL) {
        delta.v[0] = pCar->my_trail.trail_nodes[nearest_node_section_no + 1].v[0] - pCar->my_trail.trail_nodes[nearest_node_section_no + 0].v[0];
        delta.v[1] = pCar->my_trail.trail_nodes[nearest_node_section_no + 1].v[1] - pCar->my_trail.trail_nodes[nearest_node_section_no + 0].v[1];
        delta.v[2] = pCar->my_trail.trail_nodes[nearest_node_section_no + 1].v[2] - pCar->my_trail.trail_nodes[nearest_node_section_no + 0].v[2];
    } else {
        delta.v[0] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[1]].pos.v[0] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[0];
        delta.v[1] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[1]].pos.v[1] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[1];
        delta.v[2] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[1]].pos.v[2] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[2];
    }
    if (nearest_node < 0) {
        pIntersect->v[0] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[0] + delta.v[0] * nearest_t;
        pIntersect->v[1] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[1] + delta.v[1] * nearest_t;
        pIntersect->v[2] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[nearest_node_section_no].node_indices[0]].pos.v[2] + delta.v[2] * nearest_t;
    } else if (pCar != NULL) {
        BrVector3Copy(pIntersect, &pCar->my_trail.trail_nodes[nearest_node]);
    } else {
        BrVector3Copy(pIntersect, &gProgram_state.AI_vehicles.path_nodes[nearest_node].pos);
    }
    BrVector3InvScale(pPath_direction, &delta, BrVector3Length(&delta));
    *pDistance = (br_scalar)sqrt((pActor_coords->v[0] - pIntersect->v[0]) * (pActor_coords->v[0] - pIntersect->v[0])
            + (pActor_coords->v[1] - pIntersect->v[1]) * (pActor_coords->v[1] - pIntersect->v[1])
            + (pActor_coords->v[2] - pIntersect->v[2]) * (pActor_coords->v[2] - pIntersect->v[2]));
    if (pCar != NULL) {
        nearest_node_section_no += 15000;
    }
    return nearest_node_section_no;
}

static __inline int C2_HOOK_FASTCALL MassageOpponentPosition_inl(tOpponent_spec* pOpponent_spec, int pMassage_count) {
    br_matrix34* mat;
    br_vector3* car_trans;
    br_vector3 displacement;
    br_vector3 positive_y_vector;
    br_vector3 direction_v;

    mat = &pOpponent_spec->car_spec->car_master_actor->t.t.mat;
    car_trans = &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t;
    if (pMassage_count > 22) {
        return 0;
    }
    if (pMassage_count > 20) {
        car_trans->v[1] += (pMassage_count - 20) * 2.0f;
    } else {
        direction_v.v[0] = -mat->m[2][0];
        direction_v.v[1] = -mat->m[2][1];
        direction_v.v[2] = -mat->m[2][2];
        if (pMassage_count % 4 < 2) {
            BrVector3Normalise(&displacement, &direction_v);
            BrVector3Scale(&displacement, &displacement, (pMassage_count / 4) * 0.5f);
        } else {
            BrVector3Set(&positive_y_vector, 0.f, 1.f, 0.f);
            BrVector3Cross(&displacement, &positive_y_vector, &direction_v);
            BrVector3Normalise(&displacement, &displacement);
            BrVector3Scale(&displacement, &displacement, (pMassage_count / 4) * 0.1f);
        }
        if (pMassage_count % 2) {
            BrVector3Negate(&displacement, &displacement);
        }
        BrVector3Accumulate(car_trans, &displacement);
    }
    return 1;
}

// PARTIAL 82.13%: x87 scheduling of scale/normalise/dot sequences differs; Massage helper inlined via __inline
// FUNCTION: CARMA2_HW 0x004a87a0
int C2_HOOK_FASTCALL RematerialiseOpponent(tOpponent_spec* pOpponent_spec, br_scalar pSpeed) {
    int this_total;
    br_matrix34* mat;
    br_matrix34 original_mat;
    br_vector3 a;
    br_vector3 b;
    br_vector3 norm;
    br_vector3 norm2;
    br_scalar dist;
    br_scalar dist2;
    br_scalar ts;
    br_angle phi;
    int i;
    int massage_count;
    int theta;
    int sensible_place;
    br_vector3 tmp_vec;
    int j;

    this_total = 0;
    mat = &pOpponent_spec->car_spec->car_master_actor->t.t.mat;
    massage_count = 0;
    theta = 0x3ffc - (tS32)(atan2(mat->m[2][2], mat->m[2][0]) * (32768.0 / PI));
    if (pOpponent_spec->physics_me) {
        DoNotDprintf_opponent("%s: Actually, we're already materialised", pOpponent_spec->car_spec->driver_name);
        return 1;
    }
    gRematerialisation_count++;
    BrMatrix34Copy(&original_mat, mat);
    pOpponent_spec->car_spec->collision_info->flags |= 0x100;
    pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_DEFAULT;
    PipeSingleOppoRenderage(pOpponent_spec, 1);
    if (!pOpponent_spec->physics_me) {
        pOpponent_spec->physics_me = 1;
    }
    gActive_car_list_rebuild_required = 1;
    RebuildActiveCarList();
    do {
        gRematerialisation_extra_attempts++;
        this_total++;
        BrVector3Scale((br_vector3*)mat->m[3], (br_vector3*)mat->m[3], 6.9);
        BrVector3Copy(&b, (br_vector3*)mat->m[3]);
        BrMatrix34RotateY(mat, theta);
        BrVector3Copy((br_vector3*)mat->m[3], &b);
        BrVector3SetFloat(&b, 0.f, -100.f, 0.f);
        BrVector3Copy(&a, (br_vector3*)mat->m[3]);
        a.v[1] = a.v[1] - -1.f;
        findfloor(&a, &b, &norm, &dist);
        a.v[1] = a.v[1] - -100.f;
        findfloor(&a, &b, &norm2, &dist2);
        if (dist2 <= 1.f) {
            BrVector3SetFloat(&b, 0.f, -5.01f, 0.f);
            a.v[1] = a.v[1] - 100.f;
            for (i = 0; i < 20; i++) {
                a.v[1] = a.v[1] - -5.f;
                findfloor(&a, &b, &norm2, &dist2);
                if (dist2 <= 1.f) {
                    break;
                }
            }
            dist2 = dist2 * -0.05f - (i + 1) * -0.05f;
        }
        if (dist2 < dist) {
            dist = -dist2;
            BrVector3Copy(&norm, &norm2);
        }
        if ((float)fabs(dist) <= 1.f) {
            mat->m[3][1] -= dist * 100.f - 2.f;
            ts = BrVector3Dot((br_vector3*)mat->m[2], &norm);
            phi = BrRadianToAngle(asin(ts));
            BrMatrix34PreRotateX(mat, phi);
            ts = BrVector3Dot((br_vector3*)mat->m[0], &norm);
            phi = (tS32)(asin(ts) * -(32768.0 / PI));
            BrMatrix34PreRotateZ(mat, phi);
        }
        BrVector3Negate(&pOpponent_spec->car_spec->direction, (br_vector3*)mat->m[2]);
        BrMatrix34ApplyP(&pOpponent_spec->car_spec->pos, &pOpponent_spec->car_spec->centre_of_mass_world_scale, mat);
        BrVector3InvScale(&pOpponent_spec->car_spec->pos, &pOpponent_spec->car_spec->pos, WORLD_SCALE);
        BrVector3Scale((br_vector3*)mat->m[3], (br_vector3*)mat->m[3], 1.0 / 6.9);
        BrVector3Copy(&pOpponent_spec->car_spec->collision_info->v, (br_vector3*)pOpponent_spec->car_spec->car_master_actor->t.t.mat.m[2]);
        BrVector3Negate(&pOpponent_spec->car_spec->collision_info->v, &pOpponent_spec->car_spec->collision_info->v);
        BrVector3Normalise(&pOpponent_spec->car_spec->collision_info->v, &pOpponent_spec->car_spec->collision_info->v);
        BrVector3Scale(&pOpponent_spec->car_spec->collision_info->v, &pOpponent_spec->car_spec->collision_info->v, 10.f < pSpeed ? 10.f : pSpeed);
        BrVector3Set(&pOpponent_spec->car_spec->collision_info->omega, 0.f, 0.f, 0.f);
        pOpponent_spec->car_spec->curvature = 0.f;
        BrMatrix34Copy(&pOpponent_spec->car_spec->collision_info->transform_matrix, mat);
        BrMatrix34Copy(&pOpponent_spec->car_spec->old_frame_mat, mat);
        for (j = 0; j < 4; j++) {
            pOpponent_spec->car_spec->oldd[j] = pOpponent_spec->car_spec->ride_height;
        }
        pOpponent_spec->car_spec->gear = 0;
        pOpponent_spec->car_spec->revs = 0.f;
        pOpponent_spec->car_spec->traction_control = 1;
        BrMatrix34ApplyP(&pOpponent_spec->car_spec->pos, &pOpponent_spec->car_spec->centre_of_mass_world_scale, mat);
        BrVector3InvScale(&pOpponent_spec->car_spec->pos, &pOpponent_spec->car_spec->pos, WORLD_SCALE);
        BrVector3Negate(&pOpponent_spec->car_spec->direction, (br_vector3*)&pOpponent_spec->car_spec->collision_info->transform_matrix.m[2]);
        pOpponent_spec->car_spec->collision_info->box_face_ref = gFace_num__car - 2;
        pOpponent_spec->car_spec->collision_info->disable_move_rotate = 0;
        sensible_place = TestForCarInSensiblePlace(pOpponent_spec->car_spec, &tmp_vec);
        if (!sensible_place) {
            BrMatrix34Copy(mat, &original_mat);
        }
    } while (!sensible_place && MassageOpponentPosition_inl(pOpponent_spec, massage_count++));

    gRematerialisation_extra_attempts--;
    this_total--;
    if (sensible_place) {
        DoNotDprintf_opponent("%s: Rematerialised (took %d attempts, orig. pos. (%7.3f,%7.3f,%7.3f), actual pos. (%7.3f,%7.3f,%7.3f))",
            pOpponent_spec->car_spec->driver_name,
            this_total + 1,
            original_mat.m[3][0], original_mat.m[3][1], original_mat.m[3][2],
            mat->m[3][0], mat->m[3][1], mat->m[3][2]);
    }
    if (this_total > gRematerialisation_max_extra_attempts) {
        gRematerialisation_max_extra_attempts = this_total;
    }
    if (gRematerialisation_extra_attempts != 0) {
        DoNotDprintf_opponent("MassageOpponentPosition() called an avg of %.1f times (max %d) per ReMaterialisation",
            (double)gRematerialisation_extra_attempts / gRematerialisation_count, gRematerialisation_max_extra_attempts);
    }
    if (!sensible_place) {
        pOpponent_spec->car_spec->acc_force = 0.f;
        pOpponent_spec->car_spec->brake_force = 0.f;
        pOpponent_spec->car_spec->curvature = 0.f;
        pOpponent_spec->car_spec->gear = 0;
        pOpponent_spec->car_spec->revs = 0.f;
        BrVector3Set(&pOpponent_spec->car_spec->collision_info->omega, 0.f, 0.f, 0.f);
        BrVector3Set(&pOpponent_spec->car_spec->collision_info->v, 0.f, 0.f, 0.f);
        if (pOpponent_spec->physics_me) {
            pOpponent_spec->physics_me = 0;
            pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_NONE;
            PipeSingleOppoRenderage(pOpponent_spec, 0);
        }
        gActive_car_list_rebuild_required = 1;
        RebuildActiveCarList();
        TeleportOpponentToNearestSafeLocation(pOpponent_spec);
        return 1;
    }
    ResetCarSpecialVolume(pOpponent_spec->car_spec->collision_info);
    return 1;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
static int C2_HOOK_FASTCALL NetCarIsActive(const tCar_spec* pCar) {
    br_vector3 tv;

    BrVector3Sub(&tv, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &pCar->car_master_actor->t.t.translate.t);
    if (BrVector3LengthSquared(&tv) < 100.f) {
        return 1;
    }
    if (gCar_to_view != &gProgram_state.current_car) {
        BrVector3Sub(&tv, &gCar_to_view->car_master_actor->t.t.translate.t, &pCar->car_master_actor->t.t.translate.t);
        return BrVector3LengthSquared(&tv) < 100.f;
    }
    return 0;
}

// GLOBAL: CARMA2_HW 0x0079eda0
tNon_car_spec* gActive_non_car_list[99];

// GLOBAL: CARMA2_HW 0x00691718
int gNum_of_opponents_pursuing;

// GLOBAL: CARMA2_HW 0x00691740
int gNum_of_opponents_getting_near;

// GLOBAL: CARMA2_HW 0x00691758
int gNum_of_opponents_completing_race;

// GLOBAL: CARMA2_HW 0x00676854
int gStop_opponents_moving;

// GLOBAL: CARMA2_HW 0x00691734
float gDefinite_no_cop_pursuit_speed;

// GLOBAL: CARMA2_HW 0x00691748
float gCop_pursuit_speed_percentage_multiplier;

extern int gFirst_frame;
extern br_scalar gHead_on_cos_value;

// PARTIAL 99.99%: effective match; the only diff is the x87 schedule of the 3-term dot product at 0x4a9233.
//   Original loads car_direction.v[2],v[1],v[0] then multiplies direction_v.v[2],v[1],v[0]; MSVC gives
//   (v[2],v[0],v[1]) for the BrVector3Dot/BR_MAC3 form and an interleaved (left-to-right) schedule for any
//   hand-written sum, both invariant under every permutation of the term order. Not source-controllable.
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// PARTIAL 99.99%: TeleportOpponentToNearestSafeLocation 0x004a9180 [x87-schedule: effective match; fld/fxch order of the inline direction dot differs]
// FUNCTION: CARMA2_HW 0x004a9180
void C2_HOOK_FASTCALL TeleportOpponentToNearestSafeLocation(tOpponent_spec* pOpponent_spec) {
    int found_safe_place;
    tS16 section_no;
    tU8 section_direction;
    br_scalar distance;
    br_vector3 direction_v;
    br_vector3 intersect;
    int section_counter;
    int i;
    int pPlaces;
    tCar_spec* car;
    br_scalar car_direction_x;
    br_scalar car_direction_y;
    br_scalar car_direction_z;

    found_safe_place = 0;
    section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
    if (section_no < 0) {
        return;
    }
    pOpponent_spec->last_in_view = 0;
    car = pOpponent_spec->car_spec;
    car->acc_force = 0.f;
    car->brake_force = 0.f;
    car->curvature = 0.f;
    car->gear = 0;
    car->revs = 0.f;
    BrVector3Set(&car->collision_info->omega, 0.f, 0.f, 0.f);
    BrVector3Set(&car->collision_info->v, 0.f, 0.f, 0.f);
    if (pOpponent_spec->physics_me) {
        pOpponent_spec->physics_me = 0;
        pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_NONE;
        PipeSingleOppoRenderage(pOpponent_spec, 0);
        gActive_car_list_rebuild_required = 1;
    }
    car_direction_z = pOpponent_spec->car_spec->direction.v[2];
    car_direction_y = pOpponent_spec->car_spec->direction.v[1];
    car_direction_x = pOpponent_spec->car_spec->direction.v[0];
    section_direction = car_direction_x * direction_v.v[0] + car_direction_y * direction_v.v[1] + car_direction_z * direction_v.v[2] < gOppo_render_zero;
    pOpponent_spec->nnext_sections = 0;
    pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no = section_no;
    pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].direction = section_direction;
    pOpponent_spec->nnext_sections += 1;
    TopUpRandomRoute(pOpponent_spec, -1);
    section_counter = 1;
    while (!found_safe_place) {
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[section_counter].section_no].node_indices[pOpponent_spec->next_sections[section_counter].direction]].pos.v[0];
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[section_counter].section_no].node_indices[pOpponent_spec->next_sections[section_counter].direction]].pos.v[1];
        pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[section_counter].section_no].node_indices[pOpponent_spec->next_sections[section_counter].direction]].pos.v[2];
        CalcOpponentConspicuousnessWithAViewToCheatingLikeFuck(pOpponent_spec);
        if (pOpponent_spec->player_to_oppo_d > gIn_view_distance) {
            found_safe_place = 1;
        }
        section_counter++;
        if (section_counter >= pOpponent_spec->nnext_sections) {
            pPlaces = section_counter - 1;
            if (pOpponent_spec->nnext_sections > pPlaces) {
                for (i = 0; i < (int)REC2_ASIZE(pOpponent_spec->next_sections) - pPlaces; i++) {
                    pOpponent_spec->next_sections[i].section_no = pOpponent_spec->next_sections[pPlaces + i].section_no;
                    pOpponent_spec->next_sections[i].direction = pOpponent_spec->next_sections[pPlaces + i].direction;
                }
                pOpponent_spec->nnext_sections -= pPlaces;
            }
            section_counter = 0;
            TopUpRandomRoute(pOpponent_spec, -1);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x0069171c
br_scalar gSFS_shortest_dist;

// GLOBAL: CARMA2_HW 0x0069172c
int gSFS_routes_found;

// GLOBAL: CARMA2_HW 0x0069174c
int gSFS_routes_found_copy;

// GLOBAL: CARMA2_HW 0x0069176c
int gSFS_cycles_this_time;

// GLOBAL: CARMA2_HW 0x00691770
int gSFS_count;

// GLOBAL: CARMA2_HW 0x00691774
int gSFS_total_cycles;

// GLOBAL: CARMA2_HW 0x00691778
int gSFS_max_cycles;

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004a93c0
void C2_HOOK_FASTCALL TopUpRandomRoute(tOpponent_spec* pOpponent_spec, int pSections_to_add) {
    tS16 previous;
    tU8 direction;
    tS16 node;
    tS16 section;
    tS16 candidates[8];
    tPath_node* path_node;
    int count;
    int i;
    int target;

    if (pSections_to_add == 0) {
        PDEnterDebugger("TopUpRandomRoute() called with no seed (woof, bark, etc.)");
    }
    target = pOpponent_spec->nnext_sections + pSections_to_add;
    if (pSections_to_add < 0 || target >= 12) {
        target = 12;
    }
    while (pOpponent_spec->nnext_sections < target) {
        previous = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no;
        direction = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].direction;
        node = gProgram_state.AI_vehicles.path_sections[previous].node_indices[direction];
        path_node = &gProgram_state.AI_vehicles.path_nodes[node];
        if (path_node->number_of_sections > 1) {
            count = 0;
            for (i = 0; i < path_node->number_of_sections; i++) {
                section = path_node->sections[i];
                if (section != previous
                        && (!gProgram_state.AI_vehicles.path_sections[section].one_way || node != gProgram_state.AI_vehicles.path_sections[section].node_indices[1])
                        && (pOpponent_spec->cheating || gProgram_state.AI_vehicles.path_sections[section].type != ePST_cheat_only)) {
                    candidates[count] = section;
                    count++;
                }
            }
            if (count > 1) {
                section = candidates[IRandomBetween(0, count - 1)];
                direction = node != gProgram_state.AI_vehicles.path_sections[section].node_indices[1];
            } else if (count == 1) {
                section = candidates[0];
                direction = node != gProgram_state.AI_vehicles.path_sections[section].node_indices[1];
            } else {
                section = previous;
                direction = direction == 0;
            }
        } else {
            section = previous;
            direction = direction == 0;
        }
        if (pOpponent_spec->nnext_sections < 12) {
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no = section;
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].direction = direction;
            pOpponent_spec->nnext_sections += 1;
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// RematerialiseOpponent

// FUNCTION: CARMA2_HW 0x004a9550
void C2_HOOK_FASTCALL CalcOpponentConspicuousnessWithAViewToCheatingLikeFuck(tOpponent_spec* pOpponent_spec) {

    BrVector3Sub(&pOpponent_spec->player_to_oppo_v, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &gProgram_state.current_car.car_master_actor->t.t.translate.t);
    pOpponent_spec->player_to_oppo_d = BrVector3Length(&pOpponent_spec->player_to_oppo_v);
    if (pOpponent_spec->player_to_oppo_d < gIn_view_distance) {
        pOpponent_spec->last_in_view = gTime_stamp_for_this_munging;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004a95f0
void C2_HOOK_FASTCALL SetChallengerIndexIf(int pIndex, int pSet) {
    extern int gChallenger_index__opponent;

    if (pSet) {
        gChallenger_index__opponent = pIndex;
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// NumberOfOpponentsStillRunning

// ResetPredominantJobbies

// FUNCTION: CARMA2_HW 0x004a9600
void C2_HOOK_FASTCALL LoadCopCars(tRace_info* pRace_info) {

    gProgram_state.AI_vehicles.number_of_cops = 0;
}


// GetOpponentMood

// FUNCTION: CARMA2_HW 0x004a9610
void C2_HOOK_FASTCALL LoadInOppoPaths(FILE* pF) {
    br_vector3 dp;
    br_scalar scalars[8];
    br_vector3 pos;
    br_vector3 intersect;
    br_scalar distance;
    char s[256];
    char* line;
    int count;
    int i;
    int j;

    DoNotDprintf_opponent("Start of LoadInOppoPaths()...");
    gProgram_state.AI_vehicles.number_of_path_nodes = 0;
    gProgram_state.AI_vehicles.number_of_path_sections = 0;
    gProgram_state.AI_vehicles.path_nodes = NULL;
    gProgram_state.AI_vehicles.path_sections = NULL;
    gBit_per_node = NULL;
    gBIG_APC_index = -1;

    for (;;) {
        if ((line = GetALineAndDontArgue(pF, s)) == NULL) {
            return;
        }
        if (strcmp(s, "START OF OPPONENT PATHS") == 0) {
            break;
        }
    }
    if (line == NULL) {
        return;
    }

    count = GetAnInt(pF);
    if (count != 0) {
        tPath_node* nodes;

        nodes = BrMemAllocate((count + gProgram_state.AI_vehicles.number_of_path_nodes) * sizeof(tPath_node), kMem_oppo_new_nodes);
        memcpy(nodes, gProgram_state.AI_vehicles.path_nodes, gProgram_state.AI_vehicles.number_of_path_nodes * sizeof(tPath_node));

        if (gProgram_state.AI_vehicles.path_nodes != NULL) {
            BrMemFree(gProgram_state.AI_vehicles.path_nodes);
        }
        gProgram_state.AI_vehicles.path_nodes = nodes;
        gProgram_state.AI_vehicles.number_of_path_nodes += count;
    }
    DoNotDprintf_opponent("ReallocExtraPathNodes(): Allocated %d bytes for %d path nodes", (count + gProgram_state.AI_vehicles.number_of_path_nodes) * sizeof(tPath_node), count);

    if (gProgram_state.AI_vehicles.number_of_path_nodes != 0) {
        for (i = 0; i < gProgram_state.AI_vehicles.number_of_path_nodes; i++) {
            GetThreeFloats(pF, &pos.v[1], &pos.v[2], &pos.v[0]);
            gProgram_state.AI_vehicles.path_nodes[i].pos.v[0] = pos.v[1];
            gProgram_state.AI_vehicles.path_nodes[i].pos.v[1] = pos.v[2];
            gProgram_state.AI_vehicles.path_nodes[i].pos.v[2] = pos.v[0];
            gProgram_state.AI_vehicles.path_nodes[i].number_of_sections = 0;
        }
    }

    count = GetAnInt(pF);
    if (count != 0) {
        tPath_section* sections;

        sections = BrMemAllocate((count + gProgram_state.AI_vehicles.number_of_path_sections) * sizeof(tPath_section), kMem_oppo_new_sections);
        memcpy(sections, gProgram_state.AI_vehicles.path_sections, gProgram_state.AI_vehicles.number_of_path_sections * sizeof(tPath_section));

        if (gProgram_state.AI_vehicles.path_sections != NULL) {
            BrMemFree(gProgram_state.AI_vehicles.path_sections);
        }
        gProgram_state.AI_vehicles.path_sections = sections;
        gProgram_state.AI_vehicles.number_of_path_sections += count;
    }
    DoNotDprintf_opponent("ReallocExtraPathSections(): Allocated %d bytes for %d path sections", (count + gProgram_state.AI_vehicles.number_of_path_sections) * sizeof(tPath_section), count);

    if (gProgram_state.AI_vehicles.number_of_path_sections != 0) {
        for (i = 0; i < gProgram_state.AI_vehicles.number_of_path_sections; i++) {
            PossibleService();

            GetNScalars(pF, BR_ASIZE(scalars), scalars);
            gProgram_state.AI_vehicles.path_sections[i].node_indices[0] = (tS16)scalars[0];
            gProgram_state.AI_vehicles.path_sections[i].node_indices[1] = (tS16)scalars[1];
            gProgram_state.AI_vehicles.path_sections[i].min_speed[0] = (tU8)scalars[2];
            gProgram_state.AI_vehicles.path_sections[i].max_speed[0] = (tU8)scalars[3];
            gProgram_state.AI_vehicles.path_sections[i].min_speed[1] = (tU8)scalars[4];
            gProgram_state.AI_vehicles.path_sections[i].max_speed[1] = (tU8)scalars[5];
            gProgram_state.AI_vehicles.path_sections[i].width = scalars[6];

            dp.v[0] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[1]].pos.v[0] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[0]].pos.v[0];
            dp.v[1] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[1]].pos.v[1] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[0]].pos.v[1];
            dp.v[2] = gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[1]].pos.v[2] - gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[0]].pos.v[2];
            gProgram_state.AI_vehicles.path_sections[i].length = BrVector3Length(&dp);

            if (scalars[7] >= 1000.f) {
                gProgram_state.AI_vehicles.path_sections[i].type = (tU8)(scalars[7] - 1000.f);
                gProgram_state.AI_vehicles.path_sections[i].one_way = 1;
            } else {
                gProgram_state.AI_vehicles.path_sections[i].type = (tU8)scalars[7];
                gProgram_state.AI_vehicles.path_sections[i].one_way = 0;
            }

            for (j = 0; j < 2; j++) {
                tPath_node* node;

                node = &gProgram_state.AI_vehicles.path_nodes[gProgram_state.AI_vehicles.path_sections[i].node_indices[j]];
                if (node->number_of_sections < 8) {
                    node->sections[node->number_of_sections] = (tU16)i;
                    node->number_of_sections += 1;
                } else {
                    DoNotDprintf_opponent("ERROR: Too many sections (including section #%d) attached to node #%d", i, gProgram_state.AI_vehicles.path_sections[i].node_indices[j]);
                }
            }
        }
    }

    if (gAusterity_mode != 0 || gNet_mode != eNet_mode_none) {

        gProgram_state.AI_vehicles.number_of_cops = GetAnInt(pF);
        for (i = 0; i < gProgram_state.AI_vehicles.number_of_cops; i++) {
            GetALineAndDontArgue(pF, s);
        }
        gProgram_state.AI_vehicles.number_of_cops = 0;
    } else {

        gProgram_state.AI_vehicles.number_of_cops = GetAnInt(pF);
        if (gProgram_state.AI_vehicles.number_of_cops != 0) {
            for (i = 0; i < gProgram_state.AI_vehicles.number_of_cops; i++) {
                PossibleService();

                GetNScalars(pF, 6, scalars);
                gProgram_state.AI_vehicles.cop_start_points[i].v[0] = scalars[0];
                gProgram_state.AI_vehicles.cop_start_points[i].v[1] = scalars[1];
                gProgram_state.AI_vehicles.cop_start_points[i].v[2] = scalars[2];

                if (scalars[3] == 9.f && scalars[4] == 9.f && scalars[5] == 9.f) {
                    gBIG_APC_index = i;
                }

                FindNearestGeneralSection(NULL, &gProgram_state.AI_vehicles.cop_start_points[i], &dp, &intersect, &distance);

                gProgram_state.AI_vehicles.cop_start_vectors[i].v[0] = dp.v[2] - gOppo_render_zero;
                gProgram_state.AI_vehicles.cop_start_vectors[i].v[1] = 0.f;
                gProgram_state.AI_vehicles.cop_start_vectors[i].v[2] = gOppo_render_zero - dp.v[0];

                if (gProgram_state.AI_vehicles.cop_start_vectors[i].v[0] * (intersect.v[0] - gProgram_state.AI_vehicles.cop_start_points[i].v[0]) + gProgram_state.AI_vehicles.cop_start_vectors[i].v[1] * (intersect.v[1] - gProgram_state.AI_vehicles.cop_start_points[i].v[1]) + gProgram_state.AI_vehicles.cop_start_vectors[i].v[2] * (intersect.v[2] - gProgram_state.AI_vehicles.cop_start_points[i].v[2]) < gOppo_render_zero) {
                    gProgram_state.AI_vehicles.cop_start_vectors[i].v[0] = -gProgram_state.AI_vehicles.cop_start_vectors[i].v[0];
                    gProgram_state.AI_vehicles.cop_start_vectors[i].v[1] = -gProgram_state.AI_vehicles.cop_start_vectors[i].v[1];
                    gProgram_state.AI_vehicles.cop_start_vectors[i].v[2] = -gProgram_state.AI_vehicles.cop_start_vectors[i].v[2];
                }
            }
        }
    }

    do {
        GetALineAndDontArgue(pF, s);
    } while (strcmp(s, "END OF OPPONENT PATHS") != 0);

    if (gProgram_state.AI_vehicles.number_of_path_sections != 0) {
        gBit_per_node = BrMemAllocate((gProgram_state.AI_vehicles.number_of_path_nodes + 7) / 8, kMem_oppo_bit_per_node);
    } else {
        gBit_per_node = NULL;
    }
    DoNotDprintf_opponent("End of LoadInOppoPaths(), totals:");
    DoNotDprintf_opponent("Nodes: %d", gProgram_state.AI_vehicles.number_of_path_nodes);
    DoNotDprintf_opponent("Sections: %d", gProgram_state.AI_vehicles.number_of_path_sections);
}
// LoadInOppoPaths

// FUNCTION: CARMA2_HW 0x004a9c50
// FUNCTION: CARMA2_SW 0x004a5dc0
void C2_HOOK_FASTCALL DisposeOpponentPaths(void) {

    if (gProgram_state.AI_vehicles.path_nodes != NULL) {
        BrMemFree(gProgram_state.AI_vehicles.path_nodes);
    }
    if (gProgram_state.AI_vehicles.path_sections != NULL) {
        BrMemFree(gProgram_state.AI_vehicles.path_sections);
    }
    if (gBit_per_node != NULL) {
        BrMemFree(gBit_per_node);
    }

    gProgram_state.AI_vehicles.number_of_path_nodes = 0;
    gProgram_state.AI_vehicles.number_of_path_sections = 0;
    gProgram_state.AI_vehicles.path_nodes = NULL;
    gProgram_state.AI_vehicles.path_sections = NULL;
    gBit_per_node = NULL;
}

/* local declarations for MungeOpponents (no new includes/externs in headers) */
extern int gAcknowledged_start;
extern int gStart_jumped;
extern int gNum_of_opponents_pursuing;
extern int gNum_of_opponents_getting_near;
extern int gNum_of_opponents_completing_race;
extern tU32 gNext_grudge_reduction;
extern int gGrudge_reduction_per_period;
extern int gFirst_frame;
extern tU32 gAcme_frame_count;

/* inlined copy of UnStunTheBugger (0x4a????) at this call site in the original */
static __inline void C2_HOOK_FASTCALL UnStunTheBugger_Impl(tOpponent_spec* pOpponent_spec) {
    pOpponent_spec->stun_time_ends = 0;
}

/* inlined copy of ClearTwattageOccurrenceVariables (0x4a????) at this call site in the original */
static __inline void C2_HOOK_FASTCALL ClearTwattageOccurrenceVariables_Impl(tOpponent_spec* pOpponent_spec) {
    pOpponent_spec->car_spec->big_bang = 0;
    pOpponent_spec->car_spec->scary_bang = 0;
    pOpponent_spec->car_spec->grudge_raised_recently = 0;
    pOpponent_spec->car_spec->last_person_to_hit_us = NULL;
    pOpponent_spec->car_spec->last_person_we_hit = NULL;
}

// FUNCTION: CARMA2_HW 0x004a9e10
void C2_HOOK_FASTCALL MungeOpponents(void) {
    int i;
    int un_stun_flag;
    int pursuing;
    int near_player;
    int completing;

    un_stun_flag = 0;
    if (gProgram_state.AI_vehicles.number_of_opponents == 0 && gNumber_of_cops_before_faffage == 0) {
        return;
    }
    if (gProgram_state.AI_vehicles.number_of_path_nodes == 0) {
        return;
    }
    if (gProgram_state.AI_vehicles.number_of_path_sections == 0) {
        return;
    }
    gAcme_frame_count += 1;
    if (!gAcknowledged_start && gCountdown == 0) {
        gAcknowledged_start = 1;
        if (!gStart_jumped) {
            un_stun_flag = 1;
        }
    }
    if (gProgram_state.current_car.no_of_processes_recording_my_trail == 0) {
        StartRecordingTrail(&gProgram_state.current_car);
    } else {
        tPursuee_trail* trail;
        br_scalar length;
        br_vector3 car_to_last_point_v;
        br_vector3 offset_v;
        br_vector3 start1;
        br_vector3 finish1;
        br_vector3 start2;
        br_vector3 finish2;
        int visible;

        trail = &gProgram_state.current_car.my_trail;
        trail->nodes_shifted_this_frame = 0;
        if (gTime_stamp_for_this_munging > trail->time_of_next_recording) {
            trail->time_of_next_recording = gTime_stamp_for_this_munging + 500;
            if (BrVector3Dot(&gProgram_state.current_car.direction, &trail->base_heading) < FastScalarCos(30)) {
                trail->has_deviated_recently = 1;
            }
            BrVector3Sub(&car_to_last_point_v, &trail->trail_nodes[trail->number_of_nodes - 2], &gProgram_state.current_car.car_master_actor->t.t.translate.t);
            length = BrVector3Length(&car_to_last_point_v);
            if (length >= .3f) {
                CalcNegativeXVector(&offset_v, &trail->trail_nodes[trail->number_of_nodes - 2], &gProgram_state.current_car.car_master_actor->t.t.translate.t, .5f);
                BrVector3Add(&start1, &trail->trail_nodes[trail->number_of_nodes - 2], &offset_v);
                BrVector3Add(&finish1, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &offset_v);
                BrVector3Sub(&finish2, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &offset_v);
                BrVector3Sub(&start2, &trail->trail_nodes[trail->number_of_nodes - 2], &offset_v);
                visible = 1;
                if (!trail->has_deviated_recently) {
                    visible = PointVisibleFromHere(&start1, &finish1)
                        && PointVisibleFromHere(&start2, &finish2)
                        && PointVisibleFromHere(&trail->trail_nodes[trail->number_of_nodes - 2], &gProgram_state.current_car.car_master_actor->t.t.translate.t);
                }
                if ((visible && length > 2.0f) || (!visible && length > 1.5f)) {
                    if (trail->number_of_nodes < BR_ASIZE(trail->trail_nodes)) {
                        trail->number_of_nodes += 1;
                    } else {
                        memmove(&trail->trail_nodes[0], &trail->trail_nodes[1], sizeof(trail->trail_nodes) - sizeof(trail->trail_nodes[0]));
                        trail->nodes_shifted_this_frame = 1;
                    }
                    trail->has_deviated_recently = 0;
                    BrVector3Copy(&trail->base_heading, &gProgram_state.current_car.direction);
                }
                BrVector3Copy(&trail->trail_nodes[trail->number_of_nodes - 1], &gProgram_state.current_car.car_master_actor->t.t.translate.t);
            }
        }
    }
    pursuing = 0;
    near_player = 0;
    completing = 0;
    gNum_of_opponents_pursuing = 0;
    gNum_of_opponents_getting_near = 0;
    gNum_of_opponents_completing_race = 0;
    for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
        tOpponent_spec* oppo = &gProgram_state.AI_vehicles.opponents[i];

        if (!oppo->finished_for_this_race) {
            if (oppo->current_objective == eOOT_pursue_and_twat) {
                pursuing += 1;
            } else if (oppo->current_objective == eOOT_get_near_player) {
                near_player += 1;
            } else if (oppo->current_objective == eOOT_complete_race) {
                completing += 1;
            }
        }
        gNum_of_opponents_pursuing = pursuing;
        gNum_of_opponents_getting_near = near_player;
        gNum_of_opponents_completing_race = completing;
    }
    for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
        tOpponent_spec* oppo = &gProgram_state.AI_vehicles.opponents[i];

        if (!oppo->finished_for_this_race) {
            if (un_stun_flag) {
                UnStunTheBugger_Impl(oppo);
            }
            CalcOpponentConspicuousnessWithAViewToCheatingLikeFuck(oppo);
            CalcPlayerConspicuousness(oppo);
            ProcessThisOpponent(oppo);
            ClearTwattageOccurrenceVariables_Impl(oppo);
        }
    }
    for (i = 0; i < gNumber_of_cops_before_faffage; i++) {
        tOpponent_spec* oppo = &gProgram_state.AI_vehicles.cops[i];

        if (!oppo->finished_for_this_race) {
            if (un_stun_flag) {
                UnStunTheBugger_Impl(oppo);
            }
            CalcDistanceFromHome(oppo);
            CalcOpponentConspicuousnessWithAViewToCheatingLikeFuck(oppo);
            CalcPlayerConspicuousness(oppo);
            ProcessThisOpponent(oppo);
            ClearTwattageOccurrenceVariables_Impl(oppo);
            oppo->murder_reported = 0;
        }
    }
    if (gNext_grudge_reduction < gTime_stamp_for_this_munging) {
        gNext_grudge_reduction = gTime_stamp_for_this_munging + 5000;

        for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
            tOpponent_spec* oppo = &gProgram_state.AI_vehicles.opponents[i];

            if (!oppo->finished_for_this_race) {
                if (gOpponents[oppo->index].psyche.grudge_against_player > gGrudge_reduction_per_period) {
                    gOpponents[oppo->index].psyche.grudge_against_player -= gGrudge_reduction_per_period;
                }
            }
        }
    }
    RebuildActiveCarList();
    gFirst_frame = 0;
}


// ProcessCurrentObjective

// ReallocExtraPathNodes

// ReallocExtraPathSections

// FUNCTION: CARMA2_HW 0x004aa400
int C2_HOOK_FASTCALL PointVisibleFromHere(br_vector3* pFrom, br_vector3* pTo) {
    br_vector3 norm;
    br_vector3 dir;
    br_vector3 from;
    br_material* material;
    br_scalar t;

    BrVector3Sub(&dir, pTo, pFrom);
    BrVector3Copy(&from, pFrom);
    from.v[1] += 0.15f;
    dir.v[1] += 0.15f;
    FindFace(&from, &dir, &norm, &t, &material);
    return t > 1.f;
}

// FUNCTION: CARMA2_HW 0x004aa490
void C2_HOOK_FASTCALL StartRecordingTrail(tCar_spec* pPursuee) {

    if (pPursuee->no_of_processes_recording_my_trail == 0) {
        DoNotDprintf_opponent("StartRecordingTrail - starting from scratch");
        pPursuee->no_of_processes_recording_my_trail = 1;
        pPursuee->my_trail.nodes_shifted_this_frame = 0;
        pPursuee->my_trail.has_deviated_recently = 0;
        pPursuee->my_trail.number_of_nodes = 2;
        pPursuee->my_trail.time_of_next_recording = gTime_stamp_for_this_munging + 500;
        BrVector3Copy(&pPursuee->my_trail.base_heading, &pPursuee->direction);
        BrVector3Copy(&pPursuee->my_trail.trail_nodes[0], &pPursuee->car_master_actor->t.t.translate.t);
        BrVector3Copy(&pPursuee->my_trail.trail_nodes[1], &pPursuee->car_master_actor->t.t.translate.t);
        pPursuee->my_trail.trail_nodes[0].v[2] += 0.2f;
    } else {
        DoNotDprintf_opponent("StartRecordingTrail - another pursuer attaching");
        pPursuee->no_of_processes_recording_my_trail += 1;
    }
}

// ,1206,1269 (reference only)
// PARTIAL 50.69%: ProcessThisOpponent 0x004aa570 - view/visibility branch order now matches the
// original (gMap_view, then gShow_opponents, then the time check); residual is frame/stack layout
// and several sections still short of the original's code (39.05 -> 50.69)
// FUNCTION: CARMA2_HW 0x004aa570
void C2_HOOK_FASTCALL ProcessThisOpponent(tOpponent_spec* pOpponent_spec) {
    extern int gStop_opponents_moving;
    br_scalar distance;
    br_vector3 intersect;
    br_vector3 direction_v;
    br_vector3 dir;

    if (gMap_view == 2) {
        if (gShow_opponents) {
            goto in_view;
        }
    } else if (gTime_stamp_for_this_munging <= pOpponent_spec->last_in_view + 3000) {
        goto in_view;
    }
    if (!pOpponent_spec->cheating) {
        if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
            DoNotDprintf_opponent("%s: StartToCheat() - Turning physics OFF", pOpponent_spec->car_spec->driver_name);
            TurnOpponentPhysicsOff(pOpponent_spec);
            RebuildActiveCarList();
        } else {
            DoNotDprintf_opponent("%s: StartToCheat() - Starting to cheat", pOpponent_spec->car_spec->driver_name);
            pOpponent_spec->cheating = 1;
            switch (pOpponent_spec->current_objective) {
            case eOOT_levitate:
            case eOOT_knackered_and_freewheeling:
            case eOOT_none:
                break;
            default:
                if (!pOpponent_spec->car_spec->knackered
                        && (pOpponent_spec->car_spec->collision_info->last_special_volume == NULL
                            || pOpponent_spec->car_spec->collision_info->last_special_volume->gravity_multiplier >= 1.f)
                        && pOpponent_spec->follow_path_data.has_moved_during_this_task
                        && pOpponent_spec->follow_path_data.struggle_time != 0) {
                    TimeToStopStruggling(pOpponent_spec);
                }
                break;
            }
            switch (pOpponent_spec->current_objective) {
            case eOOT_complete_race:
            case eOOT_pursue_and_twat:
            case eOOT_run_away:
            case eOOT_get_near_player:
            case eOOT_return_to_start:
                if (pOpponent_spec->follow_path_data.section_no < 15000
                        || pOpponent_spec->follow_path_data.section_no >= 20000) {
                    int section = pOpponent_spec->follow_path_data.section_no - 20000;
                    if (section >= 0 && section < pOpponent_spec->nnext_sections - 1) {
                        tS16 nearest_section;
                        tS16 real_section;
                        int i;

                        nearest_section = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
                        real_section = GetOpponentsRealSection(pOpponent_spec, pOpponent_spec->follow_path_data.section_no);
                        if (nearest_section != real_section) {
                            for (i = section; i < pOpponent_spec->nnext_sections; i++) {
                                if (pOpponent_spec->next_sections[i].section_no == nearest_section) {
                                    break;
                                }
                            }
                            if (i < pOpponent_spec->nnext_sections) {
                                ShiftOpponentsProjectedRoute(pOpponent_spec, i);
                                pOpponent_spec->follow_path_data.section_no = 20000;
                            } else {
                                pOpponent_spec->follow_path_data.section_no = 20000;
                                pOpponent_spec->nnext_sections = 1;
                                pOpponent_spec->next_sections[0].section_no = nearest_section;
                                BrVector3Sub(&dir, &intersect, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t);
                                pOpponent_spec->next_sections[0].direction = BrVector3Dot(&dir, (br_vector3*)pOpponent_spec->car_spec->car_master_actor->t.t.mat.m[2]) >= gOppo_render_zero;
                            }
                        }
                    }
                }
                break;
            default:
                break;
            }
        }
    }
    goto after_cheat_check;
in_view:
    if (pOpponent_spec->cheating) {
        DoNotDprintf_opponent("%s: OiStopCheating() - End of cheating sesh", pOpponent_spec->car_spec->driver_name);
        pOpponent_spec->cheating = 0;
        if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
            DoNotDprintf_opponent("%s: OiStopCheating() - Turning physics ON", pOpponent_spec->car_spec->driver_name);
            pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_DEFAULT;
            PipeSingleOppoRenderage(pOpponent_spec, 1);
            if (!pOpponent_spec->physics_me) {
                pOpponent_spec->physics_me = 1;
                gActive_car_list_rebuild_required = 1;
            }
            RebuildActiveCarList();
        }
    }
after_cheat_check:
    PossiblyRepairOpponent(pOpponent_spec);
    ChooseNewObjective(pOpponent_spec, pOpponent_spec->new_objective_required != 0 || gTime_stamp_for_this_munging > pOpponent_spec->time_for_this_objective_to_finish);
    pOpponent_spec->new_objective_required = 0;
    if (gCountdown != 0 || gRace_finished) {
        pOpponent_spec->car_spec->brake_force = 10.f * pOpponent_spec->car_spec->collision_info->M;
    }
    if (!pOpponent_spec->finished_for_this_race && !gStop_opponents_moving && !gRace_finished && pOpponent_spec->stun_time_ends < gTime_stamp_for_this_munging) {
        ProcessCurrentObjective(pOpponent_spec, ePOC_run);
    }
    if (pOpponent_spec->cheating) {
        BrVector3Copy(&pOpponent_spec->car_spec->pos, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t);
    }
}

// ,2756,2809,2828 (reference only)
// FUNCTION: CARMA2_HW 0x004aa900
void C2_HOOK_FASTCALL ProcessCurrentObjective(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {
    extern int gNum_of_opponents_pursuing;
    extern int gNum_of_opponents_getting_near;
    extern int gNum_of_opponents_completing_race;
    tS16 section_no;
    br_scalar distance;
    br_vector3 direction_v;
    br_vector3 intersect;
    char str[256];
    tFollow_path_result result;

    switch (pOpponent_spec->current_objective) {
    case eOOT_complete_race:
        switch (pCommand) {
        case ePOC_start:
            DoNotDprintf_opponent("%s: ProcessCompleteRace() - new objective started", pOpponent_spec->car_spec->driver_name);
            pOpponent_spec->nnext_sections = 0;
            CalcRaceRoute(pOpponent_spec);
            ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
            return;
        case ePOC_run:
            if (pOpponent_spec->follow_path_data.section_no > 20000) {
                ShiftOpponentsProjectedRoute(pOpponent_spec, pOpponent_spec->follow_path_data.section_no - 20000);
                pOpponent_spec->follow_path_data.section_no = 20000;
            }
            if (pOpponent_spec->nnext_sections <= (int)REC2_ASIZE(pOpponent_spec->next_sections) - 2 && !pOpponent_spec->complete_race_data.finished_calcing_race_route) {
                CalcRaceRoute(pOpponent_spec);
            }
            if (pOpponent_spec->nnext_sections == 0 || (result = ProcessFollowPath(pOpponent_spec, ePOC_run, 0, 0, 0)) == eFPR_end_of_path) {
                DoNotDprintf_opponent("%s: Giving up following race path because ran out of race path", pOpponent_spec->car_spec->driver_name);
                NewObjective(pOpponent_spec, eOOT_get_near_player);
            }
            if (result != eFPR_OK) {
                if (result == eFPR_given_up) {
                    pOpponent_spec->nnext_sections = 0;
                    CalcRaceRoute(pOpponent_spec);
                    ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
                    return;
                }
                DoNotDprintf_opponent("%s: Objective Completed", pOpponent_spec->car_spec->driver_name);
                pOpponent_spec->new_objective_required = 1;
                switch (pOpponent_spec->current_objective) {
                case eOOT_complete_race:
                    gNum_of_opponents_completing_race--;
                    return;
                case eOOT_pursue_and_twat:
                    gNum_of_opponents_pursuing--;
                    return;
                case eOOT_get_near_player:
                    gNum_of_opponents_getting_near--;
                    return;
                default:
                    break;
                }
            }
            return;
        default:
            break;
        }
        break;
    case eOOT_pursue_and_twat:
        ProcessPursueAndTwat(pOpponent_spec, pCommand);
        return;
    case eOOT_run_away:
        switch (pCommand) {
        case ePOC_start:
            DoNotDprintf_opponent("%s: ProcessRunAway() - new objective started", pOpponent_spec->car_spec->driver_name);
            pOpponent_spec->run_away_data.time_to_stop = gTime_stamp_for_this_munging + 1000 * IRandomBetween(30, 90);
            pOpponent_spec->nnext_sections = 0;
            section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
            if (BrVector3Dot(&pOpponent_spec->car_spec->direction, &direction_v) >= gOppo_render_zero) {
                AddToOpponentsProjectedRoute(pOpponent_spec, section_no, 1);
            } else {
                AddToOpponentsProjectedRoute(pOpponent_spec, section_no, 0);
            }
            TopUpRandomRoute(pOpponent_spec, -1);
            ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
            sprintf(str, "%s: Shit! I'm out of here...", pOpponent_spec->car_spec->driver_name);
            return;
        case ePOC_run:
            if (gTime_stamp_for_this_munging > pOpponent_spec->run_away_data.time_to_stop) {
                ObjectiveComplete(pOpponent_spec);
                return;
            }
            if (pOpponent_spec->follow_path_data.section_no > 20000) {
                ShiftOpponentsProjectedRoute(pOpponent_spec, pOpponent_spec->follow_path_data.section_no - 20000);
                pOpponent_spec->follow_path_data.section_no = 20000;
            }
            if (pOpponent_spec->nnext_sections < (int)REC2_ASIZE(pOpponent_spec->next_sections)) {
                TopUpRandomRoute(pOpponent_spec, (int)REC2_ASIZE(pOpponent_spec->next_sections) - pOpponent_spec->nnext_sections);
            }
            if (ProcessFollowPath(pOpponent_spec, ePOC_run, 0, 0, 0) == eFPR_given_up) {
                pOpponent_spec->nnext_sections = 0;
                section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
                if (BrVector3Dot(&pOpponent_spec->car_spec->direction, &direction_v) >= gOppo_render_zero) {
                    AddToOpponentsProjectedRoute(pOpponent_spec, section_no, 1);
                } else {
                    AddToOpponentsProjectedRoute(pOpponent_spec, section_no, 0);
                }
                TopUpRandomRoute(pOpponent_spec, -1);
                ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
            }
            return;
        default:
            break;
        }
        break;
    case eOOT_get_near_player:
        ProcessGetNearPlayer(pOpponent_spec, pCommand);
        return;
    case eOOT_levitate:
        ProcessLevitate(pOpponent_spec, pCommand);
        return;
    case eOOT_knackered_and_freewheeling:
        memset(&pOpponent_spec->car_spec->keys, 0, sizeof(pOpponent_spec->car_spec->keys));
        pOpponent_spec->car_spec->acc_force = 0.f;
        pOpponent_spec->car_spec->brake_force = 0.f;
        pOpponent_spec->car_spec->curvature = 0.f;
        return;
    case eOOT_frozen:
        switch (pCommand) {
        case ePOC_start:
            DoNotDprintf_opponent("%d ProcessFrozen() - new task started", pOpponent_spec->index);
            DoNotDprintf_opponent("%s: Rematerialising from ePOC_start in ProcessFrozen()...", pOpponent_spec->car_spec->driver_name);
            RematerialiseOpponentOnNearestSection(pOpponent_spec, 0.f);
            pOpponent_spec->car_spec->acc_force = 0.f;
            pOpponent_spec->car_spec->brake_force = 15.f * pOpponent_spec->car_spec->collision_info->M;
            return;
        case ePOC_run:
            pOpponent_spec->car_spec->brake_force = 15.f * pOpponent_spec->car_spec->collision_info->M;
            return;
        case ePOC_die:
            pOpponent_spec->car_spec->brake_force = 0.f;
            return;
        }
        break;
    case eOOT_wait_for_some_hapless_sod:
        ProcessWaitForSomeHaplessSod(pOpponent_spec, pCommand);
        return;
    case eOOT_return_to_start:
        ProcessReturnToStart(pOpponent_spec, pCommand);
        break;
    default:
        break;
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// (reference only)
// FUNCTION: CARMA2_HW 0x004aad70
void C2_HOOK_CDECL NewObjective(tOpponent_spec* pOpponent_spec, tOpponent_objective_type pObjective_type, ...) {
    va_list ap;

    if (pOpponent_spec->current_objective != eOOT_none) {
        ProcessCurrentObjective(pOpponent_spec, ePOC_die);
    }
    pOpponent_spec->current_objective = pObjective_type;
    pOpponent_spec->time_this_objective_started = gTime_stamp_for_this_munging;
    pOpponent_spec->time_for_this_objective_to_finish = gTime_stamp_for_this_munging + IRandomBetween(20, 60) * 1000;
    if (pObjective_type == eOOT_pursue_and_twat) {
        pOpponent_spec->time_for_this_objective_to_finish += 90000;
    }
    switch (pObjective_type) {
    case eOOT_complete_race:
        gNum_of_opponents_completing_race += 1;
        break;
    case eOOT_pursue_and_twat:
        va_start(ap, pObjective_type);
        pOpponent_spec->pursue_car_data.pursuee = va_arg(ap, tCar_spec*);
        va_end(ap);
        gNum_of_opponents_pursuing += 1;
        break;
    case eOOT_get_near_player:
        gNum_of_opponents_getting_near += 1;
        break;
    default:
        break;
    }
    DoNotDprintf_opponent("%s: NewObjective() - type %d", pOpponent_spec->car_spec->driver_name, pObjective_type);
    ProcessCurrentObjective(pOpponent_spec, ePOC_start);
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ApplyOppoRenderage2

// NewObjective

// PARTIAL 45.40%: CalcRaceRoute 0x004aae20 - regalloc mismatch: original keeps this in esi, zero in edi, const 1 in bl; MSVC allocates this to edi, zero to ebx
// FUNCTION: CARMA2_HW 0x004aae20
void C2_HOOK_FASTCALL CalcRaceRoute(tOpponent_spec* pOpponent_spec) {
    tS16 section_no;
    tS16 node_no;
    tS16 race_section_count;
    tS16 normal_section_ok_direction_count;
    tS16 normal_section_wrong_direction_count;
    tS16 temp_section_array[8];
    br_scalar distance;
    br_vector3 direction_v;
    br_vector3 intersect;
    tS16 i;

    if (pOpponent_spec->nnext_sections >= (int)REC2_ASIZE(pOpponent_spec->next_sections)) {
        DoNotDprintf_opponent("%s: CalcRaceRoute() - Pissing off 'cos projected route full up", pOpponent_spec->car_spec->driver_name);
        return;
    }
    if (pOpponent_spec->nnext_sections == 0) {
        DoNotDprintf_opponent("%s: CalcRaceRoute() - Projected route empty; starting from nearest section", pOpponent_spec->car_spec->driver_name);
        pOpponent_spec->complete_race_data.finished_calcing_race_route = 0;
        pOpponent_spec->complete_race_data.found_race_section = 0;
        section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction_v, &intersect, &distance);
        if (section_no < 0) {
            return;
        }
        AddToOpponentsProjectedRoute(pOpponent_spec, section_no, 1);
        if (gProgram_state.AI_vehicles.path_sections[section_no].type == ePST_race_path) {
            pOpponent_spec->complete_race_data.found_race_section = 1;
        }
    }
    while (pOpponent_spec->nnext_sections < (int)REC2_ASIZE(pOpponent_spec->next_sections) && !pOpponent_spec->complete_race_data.finished_calcing_race_route) {
        node_no = gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no].node_indices[pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].direction];
        race_section_count = 0;
        normal_section_ok_direction_count = 0;
        normal_section_wrong_direction_count = 0;
        for (i = 0; i < gProgram_state.AI_vehicles.path_nodes[node_no].number_of_sections; i++) {
            section_no = gProgram_state.AI_vehicles.path_nodes[node_no].sections[i];
            if (section_no != pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no) {
                if (gProgram_state.AI_vehicles.path_sections[section_no].type == ePST_race_path && node_no == gProgram_state.AI_vehicles.path_sections[section_no].node_indices[0]) {
                    pOpponent_spec->complete_race_data.found_race_section = 1;
                    temp_section_array[race_section_count] = section_no;
                    race_section_count += 1;
                } else if (race_section_count == 0 && node_no == gProgram_state.AI_vehicles.path_sections[section_no].node_indices[0]) {
                    temp_section_array[normal_section_ok_direction_count] = section_no;
                    normal_section_ok_direction_count++;
                } else if (race_section_count == 0 && normal_section_ok_direction_count == 0 && (!gProgram_state.AI_vehicles.path_sections[section_no].one_way || node_no != gProgram_state.AI_vehicles.path_sections[section_no].node_indices[1])) {
                    temp_section_array[normal_section_wrong_direction_count] = section_no;
                    normal_section_wrong_direction_count++;
                }
            }
        }
        if (race_section_count != 0) {
            AddToOpponentsProjectedRoute(pOpponent_spec, temp_section_array[IRandomBetween(0, race_section_count - 1)], 1);
        } else if (normal_section_ok_direction_count != 0) {
            AddToOpponentsProjectedRoute(pOpponent_spec, temp_section_array[IRandomBetween(0, normal_section_ok_direction_count - 1)], 1);
        } else if (normal_section_wrong_direction_count != 0) {
            AddToOpponentsProjectedRoute(pOpponent_spec, temp_section_array[IRandomBetween(0, normal_section_wrong_direction_count - 1)], 0);
        } else if (!pOpponent_spec->complete_race_data.found_race_section) {
            AddToOpponentsProjectedRoute(pOpponent_spec, pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no, pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].direction == 0);
        } else {
            pOpponent_spec->complete_race_data.finished_calcing_race_route = 1;
        }
    }
}

// TopUpRandomRoute

// SearchForSection

// UpdatePlayersSection

// AllowForDecel

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004ab100
// FUNCTION: CARMA2_SW 0x004a7270
int C2_HOOK_FASTCALL ShiftOpponentsProjectedRoute(tOpponent_spec* pOpponent_spec, int pPlaces) {
    int i;

    C2_HOOK_BUG_ON(REC2_ASIZE(pOpponent_spec->next_sections) != 12);

    if (pOpponent_spec->nnext_sections > pPlaces) {
        for (i = 0; i < (int)REC2_ASIZE(pOpponent_spec->next_sections) - pPlaces; i++) {
            pOpponent_spec->next_sections[i].section_no = pOpponent_spec->next_sections[pPlaces + i].section_no;
            pOpponent_spec->next_sections[i].direction = pOpponent_spec->next_sections[pPlaces + i].direction;
        }
        pOpponent_spec->nnext_sections -= pPlaces;
        return 1;
    } else {
        return 0;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// ClearOpponentsProjectedRoute

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004ab150
int C2_HOOK_FASTCALL AddToOpponentsProjectedRoute(tOpponent_spec* pOpponent_spec, tS16 pSection_no, int pDirection) {

    if (pOpponent_spec->nnext_sections < (int)REC2_ASIZE(pOpponent_spec->next_sections)) {
        pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no = pSection_no;
        pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].direction = pDirection;
        pOpponent_spec->nnext_sections += 1;
        return 1;
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004ab190
void C2_HOOK_FASTCALL ProcessPursueAndTwat(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {
    br_scalar distance;
    br_scalar t;
    br_vector3 dir;
    br_vector3 pos;
    br_material* material;
    br_vector3 intersect;
    br_vector3 normal;
    br_vector3 direction;
    char str[256];
    tFollow_path_result res;
    tS16 new_section;
    br_scalar factor;

    switch (pCommand) {
    case ePOC_run:
        if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300 && pOpponent_spec->distance_from_home > 75.f) {
            DoNotDprintf_opponent("%s: Completing pursuit objective because I'm out of my precinct", pOpponent_spec->car_spec->driver_name);
            NewObjective(pOpponent_spec, eOOT_return_to_start);
            return;
        }
        pOpponent_spec->pursue_car_data.direct_line_section.length = MAX(pOpponent_spec->player_to_oppo_d, 3.f);
        if (pOpponent_spec->player_to_oppo_d > 3.f) {
            pOpponent_spec->pursue_car_data.time_last_away_from_pursuee = gTime_stamp_for_this_munging;
        }
        if (pOpponent_spec->field_0xb4 != 3 && gOpponents[pOpponent_spec->index].psyche.grudge_against_player < 15) {
            DoNotDprintf_opponent("%s: Completing pursuit objective because I'm happy now", pOpponent_spec->car_spec->driver_name);
            DoNotDprintf_opponent("%s: Objective Completed", pOpponent_spec->car_spec->driver_name);
            pOpponent_spec->new_objective_required = 1;
            switch (pOpponent_spec->current_objective) {
            case eOOT_complete_race:
                gNum_of_opponents_completing_race -= 1;
                break;
            case eOOT_pursue_and_twat:
                gNum_of_opponents_pursuing -= 1;
                break;
            case eOOT_get_near_player:
                gNum_of_opponents_getting_near -= 1;
                break;
            default:
                break;
            }
            return;
        }
        if (pOpponent_spec->pursue_car_data.state != ePCS_backing_up) {
            if ((pOpponent_spec->pursue_car_data.time_last_twatted_em + 1000 < gTime_stamp_for_this_munging
                        && gTime_stamp_for_this_munging < pOpponent_spec->pursue_car_data.time_last_twatted_em + 3000)
                    && BrVector3Length(&pOpponent_spec->pursue_car_data.pursuee->collision_info->v) < 0.043478261f) {
                DoNotDprintf_opponent("%s: Backing up because we're 'stationary' after colliding with pursuee", pOpponent_spec->car_spec->driver_name);
                pOpponent_spec->pursue_car_data.start_backup_time = gTime_stamp_for_this_munging;
                pOpponent_spec->pursue_car_data.state = ePCS_backing_up;
            } else if (pOpponent_spec->pursue_car_data.time_last_away_from_pursuee + 7000 < gTime_stamp_for_this_munging
                    && pOpponent_spec->pursue_car_data.time_last_twatted_em + 7000 < gTime_stamp_for_this_munging
                    && pOpponent_spec->pursue_car_data.start_backup_time + 10000 < gTime_stamp_for_this_munging) {
                DoNotDprintf_opponent("%s: Backing up because we're too close to pursuee without having twatted him", pOpponent_spec->car_spec->driver_name);
                pOpponent_spec->pursue_car_data.start_backup_time = gTime_stamp_for_this_munging;
                pOpponent_spec->pursue_car_data.state = ePCS_backing_up;
            } else {
                if (pOpponent_spec->cheating) {
                    if (pOpponent_spec->player_to_oppo_d < 30.f) {
                        dir.v[0] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0];
                        dir.v[1] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1] - -0.15f;
                        dir.v[2] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2];
                        pos.v[0] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0];
                        pos.v[1] = (pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1]) - -0.15f;
                        pos.v[2] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2];
                        FindFace(&dir, &pos, &normal, &t, &material);
                        if (t > 1.f) {
                            pOpponent_spec->pursue_car_data.time_pursuee_last_visible = gTime_stamp_for_this_munging;
                            goto visible_done;
                        }
                    }
                    pOpponent_spec->pursue_car_data.time_pursuee_last_visible = 0;
                } else {
                    if (pOpponent_spec->player_in_view_now) {
                        goto visible_now;
                    }
                    if (pOpponent_spec->pursue_car_data.time_of_next_visibility_check < gTime_stamp_for_this_munging
                            && pOpponent_spec->player_to_oppo_d < 35.f) {
                        dir.v[0] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0];
                        dir.v[1] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1] - -0.15f;
                        dir.v[2] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2];
                        pos.v[0] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0];
                        pos.v[1] = (pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1]) - -0.15f;
                        pos.v[2] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] - pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2];
                        FindFace(&dir, &pos, &normal, &t, &material);
                        if (t > 1.f) {
visible_now:
                            pOpponent_spec->pursue_car_data.time_pursuee_last_visible = gTime_stamp_for_this_munging;
                            pOpponent_spec->pursue_car_data.time_of_next_visibility_check = gTime_stamp_for_this_munging + 900;
                        }
                    }
                }
visible_done:
                if (gTime_stamp_for_this_munging < pOpponent_spec->pursue_car_data.time_pursuee_last_visible + 3000) {
                    if (pOpponent_spec->pursue_car_data.state != ePCS_following_line_of_sight) {
                        DoNotDprintf_opponent("%s: Commencing ePCS_following_line_of_sight state", pOpponent_spec->car_spec->driver_name);
                        pOpponent_spec->pursue_car_data.state = ePCS_following_line_of_sight;
                        sprintf(str, "%s: I've spotted you!", pOpponent_spec->car_spec->driver_name);
                        ProcessFollowPath(pOpponent_spec, ePOC_start, 1, 1, 0);
                    }
                } else {
                    if (pOpponent_spec->pursue_car_data.pursuee->my_trail.number_of_nodes < 2) {
                        DoNotDprintf_opponent("%s: Giving up pursuit - not visible & no trail yet", pOpponent_spec->car_spec->driver_name);
                        NewObjective(pOpponent_spec, eOOT_get_near_player);
                        return;
                    }
                    if (pOpponent_spec->pursue_car_data.state != ePCS_following_trail) {
                        new_section = FindNearestGeneralSection(pOpponent_spec->pursue_car_data.pursuee, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction, &intersect, &distance);
                        pOpponent_spec->pursue_car_data.state = ePCS_following_trail;
                        if (distance > 20.f || new_section == -1) {
                            DoNotDprintf_opponent("%s: Giving up pursuit - not visible & trail ain't close enough (%f)", pOpponent_spec->car_spec->driver_name, distance);
                            NewObjective(pOpponent_spec, eOOT_get_near_player);
                            return;
                        }
                        DoNotDprintf_opponent("%s: Commencing ePCS_following_trail state", pOpponent_spec->car_spec->driver_name);
                        pOpponent_spec->follow_path_data.section_no = new_section;
                        ProcessFollowPath(pOpponent_spec, ePOC_start, 1, 0, 0);
                    }
                }
            }
        }
        switch (pOpponent_spec->pursue_car_data.state) {
        case ePCS_backing_up:
            if (pOpponent_spec->pursue_car_data.start_backup_time + 2200 < gTime_stamp_for_this_munging) {
                pOpponent_spec->car_spec->acc_force = 0.f;
                pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.f;
                if (pOpponent_spec->pursue_car_data.start_backup_time + 3000 < gTime_stamp_for_this_munging) {
                    pOpponent_spec->car_spec->brake_force = 0.f;
                    pOpponent_spec->pursue_car_data.state = ePCS_what_now;
                    DoNotDprintf_opponent("%s: Finished backing up.", pOpponent_spec->car_spec->driver_name);
                }
                return;
            }
            pOpponent_spec->car_spec->curvature = 0.f;
            pOpponent_spec->car_spec->brake_force = 0.f;
            pOpponent_spec->car_spec->acc_force = pOpponent_spec->car_spec->collision_info->M * -8.f;
            return;
        case ePCS_following_line_of_sight:
            pOpponent_spec->pursue_car_data.direct_line_nodes[0].pos.v[0] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0];
            pOpponent_spec->pursue_car_data.direct_line_nodes[0].pos.v[1] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1];
            pOpponent_spec->pursue_car_data.direct_line_nodes[0].pos.v[2] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2];
            pos.v[0] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0] - pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0];
            pos.v[1] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1] - pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1];
            pos.v[2] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2] - pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2];
            dir.v[0] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[0] - pOpponent_spec->car_spec->collision_info->v.v[0];
            dir.v[1] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[1] - pOpponent_spec->car_spec->collision_info->v.v[1];
            dir.v[2] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[2] - pOpponent_spec->car_spec->collision_info->v.v[2];
            distance = BrVector3Length(&pos);
            t = BrVector3Length(&dir);
            if (t < 1.f) {
                factor = 0.f;
            } else {
                factor = (distance / t) * 0.5f;
            }
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[0] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[0] * factor;
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[1] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[1] * factor;
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[2] = pOpponent_spec->pursue_car_data.pursuee->collision_info->v.v[2] * factor;
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[0] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[0] + pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[0];
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[1] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[1] + pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[1];
            pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[2] = pOpponent_spec->pursue_car_data.pursuee->car_master_actor->t.t.translate.t.v[2] + pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos.v[2];
            ProcessFollowPath(pOpponent_spec, ePOC_run, 1, 1, distance < 2.f);
            return;
        case ePCS_following_trail:
            if (pOpponent_spec->pursue_car_data.pursuee->my_trail.nodes_shifted_this_frame) {
                if (pOpponent_spec->follow_path_data.section_no <= 15000) {
                    new_section = FindNearestGeneralSection(pOpponent_spec->pursue_car_data.pursuee, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction, &intersect, &distance);
                    pOpponent_spec->pursue_car_data.state = ePCS_following_trail;
                    DoNotDprintf_opponent("%s: Trail got away; found new trail section %d", pOpponent_spec->car_spec->driver_name, new_section);
                    if (new_section == -1 || distance > 20.f) {
                        DoNotDprintf_opponent("%s: ...which unfortunately is too far away (%fBRU) or not visible - end of pursuit", pOpponent_spec->car_spec->driver_name, distance);
                        NewObjective(pOpponent_spec, eOOT_get_near_player);
                        return;
                    }
                    dir.v[0] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] - intersect.v[0];
                    dir.v[1] = (pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] - intersect.v[1]) - -0.15f;
                    dir.v[2] = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] - intersect.v[2];
                    pos.v[0] = intersect.v[0];
                    pos.v[1] = intersect.v[1] - -0.15f;
                    pos.v[2] = intersect.v[2];
                    FindFace(&pos, &dir, &normal, &t, &material);
                    if (t > 1.f) {
                        pOpponent_spec->follow_path_data.section_no = new_section;
                        ProcessFollowPath(pOpponent_spec, ePOC_start, 1, 0, 0);
                        goto rejoined;
                    }
                    DoNotDprintf_opponent("%s: ...which unfortunately is too far away (%fBRU) or not visible - end of pursuit", pOpponent_spec->car_spec->driver_name, distance);
                    NewObjective(pOpponent_spec, eOOT_get_near_player);
                    return;
                }
                pOpponent_spec->follow_path_data.section_no -= 1;
rejoined:
                DoNotDprintf_opponent("%s: Following re-jobbied section %d/%d", pOpponent_spec->car_spec->driver_name, pOpponent_spec->follow_path_data.section_no, pOpponent_spec->pursue_car_data.pursuee->my_trail.number_of_nodes - 1);
            }
            sprintf(str, "%s: Trail section %d/%d", pOpponent_spec->car_spec->driver_name, pOpponent_spec->follow_path_data.section_no, pOpponent_spec->pursue_car_data.pursuee->my_trail.number_of_nodes - 1);
            res = ProcessFollowPath(pOpponent_spec, ePOC_run, 1, 0, 0);
            if (res == eFPR_given_up) {
                NewObjective(pOpponent_spec, eOOT_get_near_player);
                return;
            }
            if (res == eFPR_end_of_path) {
                NewObjective(pOpponent_spec, eOOT_get_near_player);
                return;
            }
            break;
        case ePCS_what_now:
            PDEnterDebugger("ERROR: what_now state called in ProcessPursueAndTwat()");
            return;
        default:
            break;
        }
        break;
    case ePOC_start:
        DoNotDprintf_opponent("%s: ProcessPursueAndTwat() - new objective started", pOpponent_spec->car_spec->driver_name);
        pOpponent_spec->pursue_car_data.direct_line_nodes[0].number_of_sections = 1;
        pOpponent_spec->pursue_car_data.direct_line_nodes[0].sections[0] = 10000;
        pOpponent_spec->pursue_car_data.direct_line_nodes[1].sections[0] = 10000;
        pOpponent_spec->pursue_car_data.direct_line_section.node_indices[0] = 10000;
        pOpponent_spec->pursue_car_data.direct_line_nodes[1].number_of_sections = 1;
        pOpponent_spec->pursue_car_data.direct_line_section.node_indices[1] = 10001;
        pOpponent_spec->pursue_car_data.direct_line_section.min_speed[0] = 0;
        pOpponent_spec->pursue_car_data.direct_line_section.min_speed[1] = 0;
        pOpponent_spec->pursue_car_data.direct_line_section.max_speed[0] = 0xff;
        pOpponent_spec->pursue_car_data.direct_line_section.max_speed[1] = 0xff;
        pOpponent_spec->pursue_car_data.direct_line_section.width = 0.5f;
        pOpponent_spec->pursue_car_data.direct_line_section.type = 0;
        pOpponent_spec->pursue_car_data.start_backup_time = 0;
        pOpponent_spec->pursue_car_data.time_of_next_visibility_check = 0;
        pOpponent_spec->pursue_car_data.time_pursuee_last_visible = 0;
        pOpponent_spec->pursue_car_data.time_last_twatted_em = 0;
        pOpponent_spec->pursue_car_data.time_last_away_from_pursuee = gTime_stamp_for_this_munging;
        pOpponent_spec->pursue_car_data.state = ePCS_what_now;
        break;
    default:
        break;
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// StunTheBugger

// UnStunTheBugger

// ProcessCompleteRace

// StartRecordingTrail

// RecordNextTrailNode

// FindNearestTrailSection

// CalcNextTrailSection

// ProcessPursueAndTwat

// ProcessRunAway

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004abc00
// FUNCTION: CARMA2_SW 0x004a7d70
void C2_HOOK_FASTCALL ProcessWaitForSomeHaplessSod(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {

    switch (pCommand) {
    case ePOC_start:
        pOpponent_spec->car_spec->brake_force = 15.f * pOpponent_spec->car_spec->collision_info->M;
        return;
    case ePOC_run:
        pOpponent_spec->car_spec->brake_force = 15.f * pOpponent_spec->car_spec->collision_info->M;
        return;
    case ePOC_die:
        return;
    }
}

// No standalone symbol in the original: it is inlined into every caller there
// (e.g. ProcessReturnToStart 0x004abc40 at 0x004abf28), so the body is written
// out at each call site and this copy is never called.
tS16 C2_HOOK_FASTCALL FindNearestPathSection(br_vector3* pActor_coords, br_vector3* pPath_direction, br_vector3* pIntersect, br_scalar* pDistance) {
    return FindNearestGeneralSection(NULL, pActor_coords, pPath_direction, pIntersect, pDistance);
}

// No standalone symbol in the original: it is inlined into ProcessReturnToStart
// 0x004abc40 at 0x004abc5c, so the body is written out there and this copy is
// never called.
int C2_HOOK_FASTCALL TeleportCopToStart(tOpponent_spec* pOpponent_spec) {
    br_vector3 cop_to_start;

    if (pOpponent_spec->cheating && ((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
        BrVector3Sub(&cop_to_start, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &pOpponent_spec->start_pos);
        if (BrVector3Length(&cop_to_start) > gIn_view_distance) {
            pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] = pOpponent_spec->start_pos.v[0];
            pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] = pOpponent_spec->start_pos.v[1];
            pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] = pOpponent_spec->start_pos.v[2];
            PointActorAlongThisBloodyVector(pOpponent_spec->car_spec->car_master_actor, &pOpponent_spec->start_direction);
            pOpponent_spec->physics_me = 0;
            RematerialiseOpponent(pOpponent_spec, 0.f);
            TurnOpponentPhysicsOff(pOpponent_spec);
            RebuildActiveCarList();
            NewObjective(pOpponent_spec, eOOT_wait_for_some_hapless_sod);
            return 1;
        }
    }
    return 0;
}

// No standalone symbol in the original: it is inlined into every caller there
// (e.g. ProcessReturnToStart 0x004abc40 at 0x004abeb8), so this copy is never
// called.
void C2_HOOK_FASTCALL ClearOpponentsProjectedRoute(tOpponent_spec* pOpponent_spec) {
    pOpponent_spec->nnext_sections = 0;
}

// FUNCTION: CARMA2_HW 0x004abc40
void C2_HOOK_FASTCALL ProcessReturnToStart(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {
    br_vector3 section_v;
    br_vector3 our_pos_xz;
    br_vector3 cop_to_start;
    br_scalar distance;
    int res;
    tCar_spec* car;

    switch (pCommand) {
    case ePOC_start:
        DoNotDprintf_opponent("%s: ProcessReturnToStart() - new objective started", pOpponent_spec->car_spec->driver_name);
        pOpponent_spec->return_to_start_data.waiting_near_start = 0;
        pOpponent_spec->return_to_start_data.section_no = FindNearestGeneralSection(NULL, &pOpponent_spec->start_pos, &section_v, &pOpponent_spec->return_to_start_data.nearest_path_point, &distance);
        pOpponent_spec->return_to_start_data.nearest_path_point.v[1] = 0.0;
        CalcReturnToStartPointRoute(pOpponent_spec);
        ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
        break;
    case ePOC_run:
        if (pOpponent_spec->cheating && ((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
            BrVector3Sub(&cop_to_start, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &pOpponent_spec->start_pos);
            if (BrVector3Length(&cop_to_start) > gIn_view_distance) {
                pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[0] = pOpponent_spec->start_pos.v[0];
                pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] = pOpponent_spec->start_pos.v[1];
                pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[2] = pOpponent_spec->start_pos.v[2];
                PointActorAlongThisBloodyVector(pOpponent_spec->car_spec->car_master_actor, &pOpponent_spec->start_direction);
                pOpponent_spec->physics_me = 0;
                RematerialiseOpponent(pOpponent_spec, 0.f);
                car = pOpponent_spec->car_spec;
                car->acc_force = 0.f;
                car->brake_force = 0.f;
                car->curvature = 0.f;
                car->gear = 0;
                car->revs = 0.f;
                BrVector3Set(&car->collision_info->omega, 0.f, 0.f, 0.f);
                BrVector3Set(&car->collision_info->v, 0.f, 0.f, 0.f);
                if (pOpponent_spec->physics_me) {
                    pOpponent_spec->physics_me = 0;
                    pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_NONE;
                    PipeSingleOppoRenderage(pOpponent_spec, 0);
                    gActive_car_list_rebuild_required = 1;
                }
                RebuildActiveCarList();
                NewObjective(pOpponent_spec, eOOT_wait_for_some_hapless_sod);
                return;
            }
        }
        if (!pOpponent_spec->return_to_start_data.waiting_near_start) {
            BrVector3Copy(&our_pos_xz, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t);
            our_pos_xz.v[1] = 0.0f;
            BrVector3Sub(&cop_to_start, &pOpponent_spec->start_pos, &our_pos_xz);
            if (BrVector3Length(&cop_to_start) < 10.0f) {
                pOpponent_spec->return_to_start_data.waiting_near_start = 1;
                pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.0f;
            } else {
                if (pOpponent_spec->follow_path_data.section_no > 20000) {
                    int places = pOpponent_spec->follow_path_data.section_no - 20000;
                    if (pOpponent_spec->nnext_sections > places) {
                        int i;
                        for (i = 0; i < (int)REC2_ASIZE(pOpponent_spec->next_sections) - places; i++) {
                            pOpponent_spec->next_sections[i].section_no = pOpponent_spec->next_sections[places + i].section_no;
                            pOpponent_spec->next_sections[i].direction = pOpponent_spec->next_sections[places + i].direction;
                        }
                        pOpponent_spec->nnext_sections -= places;
                    }
                    pOpponent_spec->follow_path_data.section_no = 20000;
                }
                if (pOpponent_spec->nnext_sections <= (int)REC2_ASIZE(pOpponent_spec->next_sections) - 2) {
                    CalcReturnToStartPointRoute(pOpponent_spec);
                }
                res = ProcessFollowPath(pOpponent_spec, ePOC_run, 0, 0, 0);
                if (res == eFPR_given_up || res == eFPR_end_of_path) {
                    if (res == eFPR_given_up) {
                        DoNotDprintf_opponent("%s: Restarting return_to_start route because ProcessFollowPath() gave up.", pOpponent_spec->car_spec->driver_name);
                    } else {
                        DoNotDprintf_opponent("%s: Restarting return_to_start route because ran out of path!", pOpponent_spec->car_spec->driver_name);
                    }
                    pOpponent_spec->nnext_sections = 0;
                    CalcReturnToStartPointRoute(pOpponent_spec);
                    ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
                }
            }
        } else {
            pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.0f;
        }
        break;
    default:
        break;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x004abf60
void C2_HOOK_FASTCALL CalcReturnToStartPointRoute(tOpponent_spec* pOpponent_spec) {
    int best_count;
    br_scalar distance;
    br_vector3 direction;
    br_vector3 intersect;
    tRoute_section route[10];
    tRoute_section best[10];
    br_scalar length;
    tS16 section;
    int count;

    pOpponent_spec->nnext_sections = 0;
    section = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction, &intersect, &distance);
    length = sqrt(direction.v[0] * direction.v[0] + direction.v[1] * direction.v[1] + direction.v[2] * direction.v[2]);
    if (length > 2.384185791015625e-07f) {
        direction.v[0] = 1.0 / length * direction.v[0];
        direction.v[1] = 1.0 / length * direction.v[1];
        direction.v[2] = 1.0 / length * direction.v[2];
    } else {
        direction.v[0] = 1.f;
        direction.v[1] = 0.f;
        direction.v[2] = 0.f;
    }
    if (pOpponent_spec->car_spec->direction.v[2] * direction.v[2]
            + pOpponent_spec->car_spec->direction.v[0] * direction.v[0]
            + pOpponent_spec->car_spec->direction.v[1] * direction.v[1] > gOppo_render_zero) {
        if (pOpponent_spec->nnext_sections < (int)REC2_ASIZE(pOpponent_spec->next_sections)) {
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no = section;
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].direction = 1;
            pOpponent_spec->nnext_sections += 1;
        }
    } else {
        if (pOpponent_spec->nnext_sections < (int)REC2_ASIZE(pOpponent_spec->next_sections)) {
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no = section;
            pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].direction = 0;
            pOpponent_spec->nnext_sections += 1;
        }
    }
    route[0].section_no = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no;
    route[0].direction = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].direction;
    gSFS_cycles_this_time = 0;
    gSFS_count = (int)((unsigned int)gSFS_count + 1u);
    SearchForSection(route, best, &best_count, pOpponent_spec->return_to_start_data.section_no, 1, 0.f, pOpponent_spec);
    gSFS_total_cycles = (int)((unsigned int)gSFS_total_cycles + (unsigned int)gSFS_cycles_this_time);
    if (gSFS_cycles_this_time > gSFS_max_cycles) {
        gSFS_max_cycles = gSFS_cycles_this_time;
    }
    DoNotDprintf_opponent(">>>SearchForSection() - max %d, avg %.1f", gSFS_max_cycles, (double)gSFS_total_cycles / (double)gSFS_count);
    if (best_count > 1) {
        count = best_count - 1;
        if (count >= 12 - pOpponent_spec->nnext_sections) {
            count = 12 - pOpponent_spec->nnext_sections;
        }
        memcpy(&pOpponent_spec->next_sections[pOpponent_spec->nnext_sections], &best[1], (size_t)count * sizeof(tRoute_section));
        pOpponent_spec->nnext_sections += count;
        TopUpRandomRoute(pOpponent_spec, 2);
        return;
    }
    DoNotDprintf_opponent("%s: CalcReturnToStartPointRoute() - SearchForSection() produced bugger all", pOpponent_spec->car_spec->driver_name);
    if (pOpponent_spec->nnext_sections <= 12) {
        TopUpRandomRoute(pOpponent_spec, 14 - pOpponent_spec->nnext_sections);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// 100%: the earlier loop-back-edge reload-order tie (0x4ac2d1/0x4ac2d5) is not present in the current TU context.
// FUNCTION: CARMA2_HW 0x004ac180
int C2_HOOK_FASTCALL SearchForSection(tRoute_section* pTemp_store, tRoute_section* pPerm_store, int* pNum_of_perm_store_sections, tS16 pTarget_section, int pDepth, br_scalar pDistance_so_far, tOpponent_spec* pOpponent_spec) {
    char depth_indent[32];
    tS16 node;
    const tPath_node* path_node;
    tS16 next_node;
    tS16 section;
    tS16 i;
    int direction;
    br_scalar length;

    DoNotDprintf_opponent("%sSearchForSection() - START: depth %d", depth_indent, pDepth);
    gSFS_cycles_this_time = gSFS_cycles_this_time + 1;
    if (pDepth == 1) {
        DoNotDprintf_opponent("%sSearchForSection() - First time called", depth_indent);
        memset(gBit_per_node, 0, (gProgram_state.AI_vehicles.number_of_path_nodes + 7) / 8);
        gSFS_shortest_dist = BR_SCALAR_MAX;
        gSFS_routes_found = 0;
        *pNum_of_perm_store_sections = 0;
    }
    if (pDepth >= 10) {
        DoNotDprintf_opponent("%sSearchForSection() - *** Reached max depth ***", depth_indent);
        return 0;
    }
    node = gProgram_state.AI_vehicles.path_sections[pTemp_store[pDepth - 1].section_no].node_indices[pTemp_store[pDepth - 1].direction];
    path_node = &gProgram_state.AI_vehicles.path_nodes[node];
    gBit_per_node[node / 8] |= 1 << (node % 8);
    DoNotDprintf_opponent("%sSearchForSection() - node #%d has %d sections", depth_indent, node, path_node->number_of_sections);
    for (i = 0; i < path_node->number_of_sections; i++) {
        section = path_node->sections[i];
        direction = node != gProgram_state.AI_vehicles.path_sections[section].node_indices[1];
        DoNotDprintf_opponent("%sSearchForSection() - node's section #%d is #%d", depth_indent, i, section);
        next_node = gProgram_state.AI_vehicles.path_sections[section].node_indices[direction];
        if (gBit_per_node[next_node / 8] & (1 << (next_node % 8))) {
            DoNotDprintf_opponent("%sSearchForSection() - *** node #%d already visited ***", depth_indent, next_node);
            continue;
        }
        if (gProgram_state.AI_vehicles.path_sections[section].one_way && node == gProgram_state.AI_vehicles.path_sections[section].node_indices[1]) {
            DoNotDprintf_opponent("%sSearchForSection() - *** no entry ***", depth_indent);
            continue;
        }
        if (!pOpponent_spec->cheating && gProgram_state.AI_vehicles.path_sections[section].type == ePST_cheat_only) {
            continue;
        }
        DoNotDprintf_opponent("%sSearchForSection() - adding section #%d to list", depth_indent, section);
        pTemp_store[pDepth].section_no = section;
        pTemp_store[pDepth].direction = direction;
        length = gProgram_state.AI_vehicles.path_sections[section].length + pDistance_so_far;
        if (section == pTarget_section && length < gSFS_shortest_dist) {
            gSFS_shortest_dist = length;
            *pNum_of_perm_store_sections = pDepth + 1;
            memcpy(pPerm_store, pTemp_store, (pDepth + 1) * sizeof(tRoute_section));
            gSFS_routes_found_copy = gSFS_routes_found + 1;
            gSFS_routes_found = gSFS_routes_found + 1;
            if (gSFS_routes_found >= 2) {
                DoNotDprintf_opponent("%sSearchForSection() - Found final target", depth_indent);
                return 1;
            }
            DoNotDprintf_opponent("%sSearchForSection() - Found a target", depth_indent);
            DoNotDprintf_opponent("%sSearchForSection() - Returning to depth %d", depth_indent, pDepth - 1);
            gBit_per_node[node / 8] &= ~(1 << (node % 8));
            return 0;
        }
        if (pDepth < 9 && SearchForSection(pTemp_store, pPerm_store, pNum_of_perm_store_sections, pTarget_section, pDepth + 1, length, pOpponent_spec)) {
            return 1;
        }
    }
    gBit_per_node[node / 8] &= ~(1 << (node % 8));
    DoNotDprintf_opponent("%sSearchForSection() - Returning to depth %d", depth_indent, pDepth - 1);
    return 0;
}
typedef struct {
    float initial_y;
    int time_started;
    unsigned int waiting_to_levitate : 1;
} tLevitate_data;

// FUNCTION: CARMA2_HW 0x004ac540
void C2_HOOK_FASTCALL ProcessLevitate(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {
    float t;
    float y;

    switch (pCommand) {
    case ePOC_start:
        DoNotDprintf_opponent("%s: ProcessLevitate() - new objective started", pOpponent_spec->car_spec->driver_name);
        ((tLevitate_data*)pOpponent_spec->field_0x184)->waiting_to_levitate = 1;
        pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.f;
        pOpponent_spec->car_spec->acc_force = 0.f;
        ((tLevitate_data*)pOpponent_spec->field_0x184)->time_started = gTime_stamp_for_this_munging;
        return;
    case ePOC_run:
        if (((tLevitate_data*)pOpponent_spec->field_0x184)->waiting_to_levitate) {
            if ((BrVector3Length(&pOpponent_spec->car_spec->collision_info->v) < 0.0014492754f
                        && BrVector3Length(&pOpponent_spec->car_spec->collision_info->omega) < 1.f)
                    || gTime_stamp_for_this_munging - ((tLevitate_data*)pOpponent_spec->field_0x184)->time_started > 4000) {
                ((tLevitate_data*)pOpponent_spec->field_0x184)->waiting_to_levitate = 0;
                ((tLevitate_data*)pOpponent_spec->field_0x184)->time_started = gTime_stamp_for_this_munging;
                ((tLevitate_data*)pOpponent_spec->field_0x184)->initial_y = pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1];
                if (pOpponent_spec->car_spec->has_been_stolen) {
                    NewTextHeadupSlot(4, 250, 5000, -4, GetMiscString(170));
                }
            } else {
                pOpponent_spec->car_spec->brake_force = pOpponent_spec->car_spec->collision_info->M * 15.f;
                pOpponent_spec->car_spec->acc_force = 0.f;
                pOpponent_spec->car_spec->collision_info->omega.v[0] /= (double)(float)pow(2.0, gFrame_period_for_this_munging / 1000.0);
                pOpponent_spec->car_spec->collision_info->omega.v[1] /= (double)(float)pow(2.0, gFrame_period_for_this_munging / 1000.0);
                pOpponent_spec->car_spec->collision_info->omega.v[2] /= (double)(float)pow(2.0, gFrame_period_for_this_munging / 1000.0);
            }
        }
        if (!((tLevitate_data*)pOpponent_spec->field_0x184)->waiting_to_levitate) {
            tCar_spec* car = pOpponent_spec->car_spec;

            car->acc_force = 0.f;
            car->brake_force = 0.f;
            car->curvature = 0.f;
            car->gear = 0;
            car->revs = 0.f;
            BrVector3Set(&car->collision_info->omega, 0.f, 0.f, 0.f);
            BrVector3Set(&car->collision_info->v, 0.f, 0.f, 0.f);
            if (pOpponent_spec->physics_me) {
                pOpponent_spec->physics_me = 0;
                pOpponent_spec->car_spec->car_master_actor->render_style = BR_RSTYLE_NONE;
                PipeSingleOppoRenderage(pOpponent_spec, 0);
                gActive_car_list_rebuild_required = 1;
            }
            t = (gTime_stamp_for_this_munging - ((tLevitate_data*)pOpponent_spec->field_0x184)->time_started) / 1000.0;
            if (t < 20.f) {
                y = t * t * 0.25f;
            } else {
                y = (t - 20.f) * 10.0 - -100.0;
            }
            pOpponent_spec->car_spec->car_master_actor->t.t.translate.t.v[1] = ((tLevitate_data*)pOpponent_spec->field_0x184)->initial_y + y;
            if (y > 200.f) {
                pOpponent_spec->finished_for_this_race = 1;
            }
        }
        return;
    default:
        return;
    }
}
// FUNCTION: CARMA2_HW 0x004ac890
void C2_HOOK_FASTCALL ProcessGetNearPlayer(tOpponent_spec* pOpponent_spec, tProcess_objective_command pCommand) {
    tFollow_path_result res;
    int i;

    switch (pCommand) {
    case ePOC_start:
        DoNotDprintf_opponent("%s: ProcessGetNearPlayer() - new objective started", pOpponent_spec->car_spec->driver_name);
        break;
    case ePOC_run:
        if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300 && pOpponent_spec->distance_from_home > 75.f) {
            DoNotDprintf_opponent("%s: Completing get_near objective because I'm out of my precinct", pOpponent_spec->car_spec->driver_name);
            NewObjective(pOpponent_spec, eOOT_return_to_start);
            return;
        }
        if (pOpponent_spec->follow_path_data.section_no > 20000) {
            int shift;

            shift = pOpponent_spec->follow_path_data.section_no - 20000;
            if (pOpponent_spec->nnext_sections > shift) {
                for (i = 0; i < (int)REC2_ASIZE(pOpponent_spec->next_sections) - shift; i++) {
                    pOpponent_spec->next_sections[i].section_no = pOpponent_spec->next_sections[shift + i].section_no;
                    pOpponent_spec->next_sections[i].direction = pOpponent_spec->next_sections[shift + i].direction;
                }
                pOpponent_spec->nnext_sections -= shift;
            }
            pOpponent_spec->follow_path_data.section_no = 20000;
        }
        if (pOpponent_spec->nnext_sections <= 10) {
            NewCalcGetNearPlayerRoute(pOpponent_spec, &gProgram_state.current_car, 0);
        }
        res = ProcessFollowPath(pOpponent_spec, ePOC_run, 0, 0, 0);
        if (res == eFPR_given_up || res == eFPR_end_of_path) {
            if (res == eFPR_given_up) {
                NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                return;
            }
            DoNotDprintf_opponent("%s: Restarting get_near_player route because ran out of path!", pOpponent_spec->car_spec->driver_name);
            break;
        }
        return;
    default:
        return;
    }
    NewCalcGetNearPlayerRoute(pOpponent_spec, &gProgram_state.current_car, 1);
    ProcessFollowPath(pOpponent_spec, ePOC_start, 0, 0, 0);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// PARTIAL 47.54%: NewCalcGetNearPlayerRoute 0x004ac9e0 [tier1] - frame/regalloc mismatch (edi vs esi zero reg, stack offsets differ), main loop structure differs (while vs original's dual-check goto), x87 schedule of stopping calc differs
// (GPL-3.0), plain float arithmetic
// FUNCTION: CARMA2_HW 0x004ac9e0
void C2_HOOK_FASTCALL NewCalcGetNearPlayerRoute(tOpponent_spec* pOpponent_spec, tCar_spec* pPursuee, int pForce) {
    br_vector3 direction;
    br_vector3 intersect;
    br_vector3 player_direction;
    br_vector3 player_intersect;
    br_scalar distance;
    tRoute_section route[10];
    tRoute_section best[10];
    int best_count;
    int i;
    int index;
    int count;
    int failed = 0;
    tS16 section;
    tS16 node;
    tU32 now;
    double x;
    double y;
    double z;
    double stopping;
    double length;
    const br_vector3* point;
    const br_matrix34* transform;
    int add;

    if (pOpponent_spec->nnext_sections >= 12) {
        return;
    }
    now = gTime_stamp_for_this_munging;
    if (pPursuee->field_0x155c < 0 || now > pPursuee->field_0x1540) {
        add = IRandomBetween(-100, 100);
        pPursuee->field_0x1540 = gTime_stamp_for_this_munging + (tU32)add + 1000u;
        pPursuee->field_0x155c = FindNearestGeneralSection(NULL, &pPursuee->car_master_actor->t.t.translate.t, &player_direction, &player_intersect, &distance);
    }
    if (pPursuee->field_0x155c < 0) {
        PDEnterDebugger("No path section near player. THIS CAN'T HAPPEN!");
        return;
    }
    if (pOpponent_spec->nnext_sections == 0) {
        pForce = 1;
    }
    if (pForce || pPursuee->field_0x155c != pOpponent_spec->players_section_when_last_calced_full_path) {
        section = FindNearestGeneralSection(NULL, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t, &direction, &intersect, &distance);
        if (section < 0) {
            PDEnterDebugger("No path section near us. THIS CAN'T HAPPEN!");
            return;
        }
        index = -1;
        for (i = 0; i < pOpponent_spec->nnext_sections; i++) {
            /* The original writes before testing section against zero. */
            pOpponent_spec->next_sections[i].section_no = section;
            if (section != 0) {
                index = i;
                break;
            }
        }
        if (index >= 0) {
            const br_vector3* velocity = &pOpponent_spec->car_spec->collision_info->v;

            length = velocity->v[0] * velocity->v[0] + velocity->v[1] * velocity->v[1] + velocity->v[2] * velocity->v[2];
            stopping = (100.f - length) * -0.0625f * 0.14492753623188406;
            if (stopping > 0.f) {
                /* This first lookup uses the route ordinal, not section_no. */
                node = (tS16)gProgram_state.AI_vehicles.path_sections[index].node_indices[pOpponent_spec->next_sections[index].direction];
                point = &gProgram_state.AI_vehicles.path_nodes[node].pos;
                x = point->v[0] - intersect.v[0];
                y = point->v[1] - intersect.v[1];
                z = point->v[2] - intersect.v[2];
                length = sqrt(x * x + y * y + z * z);
                while (index < pOpponent_spec->nnext_sections - 1 && (length < stopping || length != length || stopping != stopping)) {
                    stopping -= length;
                    index++;
                    length = (double)gProgram_state.AI_vehicles.path_sections[pOpponent_spec->next_sections[index].section_no].length;
                }
            }
            ShiftOpponentsProjectedRoute(pOpponent_spec, index);
        } else {
            pOpponent_spec->nnext_sections = 0;
            transform = &pOpponent_spec->car_spec->car_master_actor->t.t.mat;
            x = intersect.v[0] - transform->m[3][0];
            y = intersect.v[1] - transform->m[3][1];
            z = intersect.v[2] - transform->m[3][2];
            length = z * transform->m[2][2] + x * transform->m[2][0] + y * transform->m[2][1];
            AddToOpponentsProjectedRoute(pOpponent_spec, section, length >= 0.f);
        }
    }
    while (pOpponent_spec->nnext_sections < 12 && !failed) {
        route[0].section_no = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].section_no;
        route[0].direction = pOpponent_spec->next_sections[pOpponent_spec->nnext_sections - 1].direction;
        gSFS_cycles_this_time = 0;
        gSFS_count = (int)((unsigned int)gSFS_count + 1u);
        SearchForSection(route, best, &best_count, pPursuee->field_0x155c, 1, 0.f, pOpponent_spec);
        gSFS_total_cycles = (int)((unsigned int)gSFS_total_cycles + (unsigned int)gSFS_cycles_this_time);
        if (gSFS_cycles_this_time > gSFS_max_cycles) {
            gSFS_max_cycles = gSFS_cycles_this_time;
        }
        if (best_count > 1) {
            count = best_count - 1;
            if (count >= 12 - pOpponent_spec->nnext_sections) {
                count = 12 - pOpponent_spec->nnext_sections;
            }
            memcpy(&pOpponent_spec->next_sections[pOpponent_spec->nnext_sections], &best[1], (size_t)count * sizeof(tRoute_section));
            pOpponent_spec->nnext_sections += count;
            if (pOpponent_spec->next_sections[pOpponent_spec->nnext_sections].section_no == pPursuee->field_0x155c) {
                add = gOpponents[pOpponent_spec->index].strength_rating >= 5 ? 1 : IRandomBetween(1, 2);
                TopUpRandomRoute(pOpponent_spec, add);
            }
        } else {
            failed = 1;
            if (pOpponent_spec->nnext_sections < 12) {
                TopUpRandomRoute(pOpponent_spec, gOpponents[pOpponent_spec->index].strength_rating >= 5 ? 2 : 4);
            }
        }
    }
    pOpponent_spec->players_section_when_last_calced_full_path = pPursuee->field_0x155c;
}
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004ace20
void C2_HOOK_FASTCALL ObjectiveComplete(tOpponent_spec* pOpponent_spec) {

    DoNotDprintf_opponent("%s: Objective Completed", pOpponent_spec->car_spec->driver_name);
    pOpponent_spec->new_objective_required = 1;
    switch (pOpponent_spec->current_objective) {
    case eOOT_complete_race:
        gNum_of_opponents_completing_race -= 1;
        break;
    case eOOT_pursue_and_twat:
        gNum_of_opponents_pursuing -= 1;
        break;
    case eOOT_get_near_player:
        gNum_of_opponents_getting_near -= 1;
        break;
    default:
        break;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
static int C2_HOOK_FASTCALL ChooseNewObjective_AlreadyPursuingCar(tOpponent_spec* pOpponent_spec, tCar_spec* pPursuee) {
    return pOpponent_spec->current_objective == eOOT_pursue_and_twat && pOpponent_spec->pursue_car_data.pursuee == pPursuee;
}

static int C2_HOOK_FASTCALL ChooseNewObjective_LastTwatterAPlayer(tOpponent_spec* pOpponent_spec) {
    return pOpponent_spec->car_spec->last_person_to_hit_us != NULL && pOpponent_spec->car_spec->last_person_to_hit_us->driver == eDriver_local_human;
}

static int C2_HOOK_FASTCALL ChooseNewObjective_LastTwatteeAPlayer(tOpponent_spec* pOpponent_spec) {
    return pOpponent_spec->car_spec->last_person_we_hit != NULL && pOpponent_spec->car_spec->last_person_we_hit->driver == eDriver_local_human;
}

static int C2_HOOK_FASTCALL ChooseNewObjective_HeadOnWithPlayerPossible(tOpponent_spec* pOpponent_spec) {
    br_vector3 oppo_to_player_norm;

    BrVector3Sub(&oppo_to_player_norm,
        &gProgram_state.current_car.car_master_actor->t.t.translate.t,
        &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t);
    BrVector3Normalise(&oppo_to_player_norm, &oppo_to_player_norm);
    if (BrVector3Dot(&pOpponent_spec->car_spec->direction, &oppo_to_player_norm) > gHead_on_cos_value
            && BrVector3Dot(&gProgram_state.current_car.direction, &oppo_to_player_norm) < -gHead_on_cos_value) {
        DoNotDprintf_opponent("HOORAY! Head-on imminent");
        return 1;
    }
    return 0;
}

// (reference only)
// FUNCTION: CARMA2_HW 0x004ace70
void C2_HOOK_FASTCALL ChooseNewObjective(tOpponent_spec* pOpponent_spec, int pMust_choose_one) {
    char str[256];
    int general_grudge_increase;
    int pursuit_percentage;
    int do_it;

    if (pOpponent_spec->current_objective == eOOT_knackered_and_freewheeling || pOpponent_spec->knackeredness_detected) {
        return;
    }
    if (gTime_stamp_for_this_munging > pOpponent_spec->next_out_of_world_check) {
        pOpponent_spec->next_out_of_world_check = gTime_stamp_for_this_munging + 500;
        if (HasCarFallenOffWorld(pOpponent_spec->car_spec)) {
            TeleportOpponentToNearestSafeLocation(pOpponent_spec);
            NewObjective(pOpponent_spec, eOOT_get_near_player);
            return;
        }
    }
    if (pOpponent_spec->car_spec->knackered && !pOpponent_spec->knackeredness_detected) {
        pOpponent_spec->knackeredness_detected = 1;
        DoNotDprintf_opponent("%s: Knackered - dealing with appropriately", pOpponent_spec->car_spec->driver_name);
        if (pOpponent_spec->car_spec->has_been_stolen) {
            NewObjective(pOpponent_spec, eOOT_levitate);
        } else {
            NewObjective(pOpponent_spec, eOOT_knackered_and_freewheeling);
        }
        return;
    }
    if (pOpponent_spec->current_objective == eOOT_frozen) {
        if ((((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300 ? gCop_speed_factor : gOpponent_speed_factor) == gOppo_render_zero) {
            return;
        }
        DoNotDprintf_opponent("%s: Time to unfreeze", pOpponent_spec->car_spec->driver_name);
        if (pOpponent_spec->pursuing_player_before_freeze) {
            NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
        } else {
            NewObjective(pOpponent_spec, eOOT_get_near_player);
        }
        return;
    }
    if ((((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300 ? gCop_speed_factor : gOpponent_speed_factor) == gOppo_render_zero) {
        DoNotDprintf_opponent("%s: Decided to freeze", pOpponent_spec->car_spec->driver_name);
        pOpponent_spec->pursuing_player_before_freeze = ChooseNewObjective_AlreadyPursuingCar(pOpponent_spec, &gProgram_state.current_car);
        NewObjective(pOpponent_spec, eOOT_frozen);
        return;
    }
    if (!gFirst_frame) {
        general_grudge_increase = (int)(pOpponent_spec->nastiness * 40.0f + 10.0f);
        if (pOpponent_spec->car_spec->scary_bang && pOpponent_spec->player_to_oppo_d < 10.f) {
            if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
                if (PercentageChance(20)) {
                    DoNotDprintf_opponent("%s: Decided to run away", pOpponent_spec->car_spec->driver_name);
                    NewObjective(pOpponent_spec, eOOT_run_away);
                    return;
                }
            } else if (gOpponents[pOpponent_spec->index].strength_rating < 5) {
                if (PercentageChance((int)((pOpponent_spec->current_objective == eOOT_pursue_and_twat ? 100 : 60) - 50.f * pOpponent_spec->nastiness))) {
                    DoNotDprintf_opponent("%s: Decided to run away", pOpponent_spec->car_spec->driver_name);
                    NewObjective(pOpponent_spec, eOOT_run_away);
                    return;
                }
            }
        }
        if (pOpponent_spec->current_objective != eOOT_run_away || gTime_stamp_for_this_munging >= pOpponent_spec->time_this_objective_started + 20000) {
            if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300
                    && pOpponent_spec->murder_reported
                    && pOpponent_spec->player_to_oppo_d < 20.f
                    && !ChooseNewObjective_AlreadyPursuingCar(pOpponent_spec, &gProgram_state.current_car)) {
                gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, MAX(20, gOpponents[pOpponent_spec->index].psyche.grudge_against_player) + general_grudge_increase);
                sprintf(str, "%s: Furderous melon!", pOpponent_spec->car_spec->driver_name);
                DoNotDprintf_opponent("%s: Decided to pursue after MURDER", pOpponent_spec->car_spec->driver_name);
                NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                return;
            }
            if (pOpponent_spec->car_spec->big_bang
                    && ChooseNewObjective_LastTwatterAPlayer(pOpponent_spec)
                    && !ChooseNewObjective_AlreadyPursuingCar(pOpponent_spec, pOpponent_spec->car_spec->last_person_to_hit_us)) {
                gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, MAX(20, gOpponents[pOpponent_spec->index].psyche.grudge_against_player) + general_grudge_increase);
                sprintf(str, "%s: Christ! What was that?", pOpponent_spec->car_spec->driver_name);
                DoNotDprintf_opponent("%s: Decided to pursue after big bang; last person to twat us was %s",
                    pOpponent_spec->car_spec->driver_name,
                    pOpponent_spec->car_spec->last_person_to_hit_us->driver_name);
                NewObjective(pOpponent_spec, eOOT_pursue_and_twat, pOpponent_spec->car_spec->last_person_to_hit_us);
                return;
            }
            if (ChooseNewObjective_LastTwatteeAPlayer(pOpponent_spec)
                    && !ChooseNewObjective_AlreadyPursuingCar(pOpponent_spec, pOpponent_spec->car_spec->last_person_we_hit)) {
                gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, MAX(20, gOpponents[pOpponent_spec->index].psyche.grudge_against_player) + general_grudge_increase);
                sprintf(str, "%s: Ha! Bet you weren't expecting that!", pOpponent_spec->car_spec->driver_name);
                DoNotDprintf_opponent("%s: Decided to pursue %s after accidentally hitting them",
                    pOpponent_spec->car_spec->driver_name,
                    pOpponent_spec->car_spec->last_person_we_hit->driver_name);
                NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                return;
            }
            if (!ChooseNewObjective_AlreadyPursuingCar(pOpponent_spec, &gProgram_state.current_car)) {
                if (pOpponent_spec->car_spec->grudge_raised_recently
                        && (!(((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) || pOpponent_spec->player_to_oppo_d <= 20.f)
                        && ChooseNewObjective_LastTwatterAPlayer(pOpponent_spec)) {
                    int grudge = gOpponents[pOpponent_spec->index].psyche.grudge_against_player;
                    if (grudge > 20) {
                        gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, grudge + general_grudge_increase);
                        sprintf(str, "%s: Right! That's enough, %s!", pOpponent_spec->car_spec->driver_name, gProgram_state.current_car.driver_name);
                        DoNotDprintf_opponent("%s: Decided to pursue after grudginess raised; last person to twat us was %s",
                            pOpponent_spec->car_spec->driver_name, pOpponent_spec->car_spec->last_person_to_hit_us->driver_name);
                        NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                        return;
                    }
                }
                if (pOpponent_spec->player_in_view_now && !pOpponent_spec->acknowledged_piv) {
                    pOpponent_spec->acknowledged_piv = 1;
                    if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
                        pursuit_percentage = (int)((BrVector3Length(&gProgram_state.current_car.collision_info->v) * WORLD_SCALE - gDefinite_no_cop_pursuit_speed) * gCop_pursuit_speed_percentage_multiplier);
                    } else if (gProgram_state.skill_level + 3 > gNum_of_opponents_pursuing) {
                        pursuit_percentage = (int)((float)(gOpponents[pOpponent_spec->index].psyche.grudge_against_player - 20) + 30.f * pOpponent_spec->nastiness);
                    } else {
                        pursuit_percentage = 0;
                    }
                    pursuit_percentage += ChooseNewObjective_HeadOnWithPlayerPossible(pOpponent_spec) ? 50 : 0;
                    do_it = PercentageChance(pursuit_percentage);
                    DoNotDprintf_opponent("%s: Spotted player; chance of pursuing %d%%: %s", pOpponent_spec->car_spec->driver_name, pursuit_percentage, do_it ? "YES, Decided to pursue" : "NO, Decided NOT to pursue");
                    if (do_it) {
                        gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, MAX(20, gOpponents[pOpponent_spec->index].psyche.grudge_against_player) + general_grudge_increase);
                        sprintf(str, "%s: I've decided to kill you for the fun of it", pOpponent_spec->car_spec->driver_name);
                        NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                        return;
                    }
                }
            }
        }
    }
    if (pMust_choose_one) {
        DoNotDprintf_opponent("%s: Choosing new objective because we have to...", pOpponent_spec->car_spec->driver_name, pOpponent_spec->car_spec->last_person_to_hit_us);
        if (pOpponent_spec->has_moved_at_some_point) {
            if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
                NewObjective(pOpponent_spec, eOOT_return_to_start);
                return;
            }
            switch (pOpponent_spec->field_0xb4) {
            case 1:
                NewObjective(pOpponent_spec, eOOT_complete_race);
                break;
            case 2:
                NewObjective(pOpponent_spec, eOOT_get_near_player);
                break;
            case 3:
                NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
                break;
            default:
                pursuit_percentage = (int)pOpponent_spec->player_to_oppo_d - 15;
                if (PercentageChance(pursuit_percentage)) {
                    DoNotDprintf_opponent("%s: Choosing to get_near because chance dictated it (%d%%)", pOpponent_spec->car_spec->driver_name, pursuit_percentage);
                    NewObjective(pOpponent_spec, eOOT_get_near_player);
                } else {
                    DoNotDprintf_opponent("%s: Choosing to complete_race because chance dictated it (%d%%)", pOpponent_spec->car_spec->driver_name, pursuit_percentage);
                    NewObjective(pOpponent_spec, eOOT_complete_race);
                }
                return;
            }
        } else if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
            NewObjective(pOpponent_spec, eOOT_wait_for_some_hapless_sod);
            return;
        } else if (pOpponent_spec->pursue_from_start) {
            gOpponents[pOpponent_spec->index].psyche.grudge_against_player = MIN(100, MAX(20, gOpponents[pOpponent_spec->index].psyche.grudge_against_player) + 20 + 40 * pOpponent_spec->nastiness);
            NewObjective(pOpponent_spec, eOOT_pursue_and_twat, &gProgram_state.current_car);
            return;
        } else {
            NewObjective(pOpponent_spec, eOOT_complete_race);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004ad910
void C2_HOOK_FASTCALL PossiblyRepairOpponent(tOpponent_spec* pOpponent_spec) {
    int i;
    tDamage_unit* damage;
    char message[256];
    char headup[256];

    if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300
            || gTime_stamp_for_this_munging <= pOpponent_spec->next_repair_check
            || !pOpponent_spec->cheating
            || pOpponent_spec->current_objective == eOOT_levitate
            || pOpponent_spec->current_objective == eOOT_knackered_and_freewheeling
            || pOpponent_spec->car_spec->knackered) {
        return;
    }
    pOpponent_spec->next_repair_check = IRandomBetween(0, 2000) + 3000 + gTime_stamp_for_this_munging;
    if (gTime_stamp_for_this_munging > pOpponent_spec->car_spec->last_time_we_touched_a_player + pOpponent_spec->repair_interval) {
        for (i = 0, damage = pOpponent_spec->car_spec->damage_units; i < (int)REC2_ASIZE(pOpponent_spec->car_spec->damage_units); i++, damage++) {
            if (i != eDamage_driver && damage != NULL) {
                DoNotDprintf_opponent("*** Opponent %d, REPAIRING, timestamp %d", pOpponent_spec->car_spec->driver_name, gTime_stamp_for_this_munging);
                TotallyRepairACar(pOpponent_spec->car_spec);
                sprintf(message, "%s %s", pOpponent_spec->car_spec->driver_name, GetMiscString(273));
                strcpy(headup, message);
                pOpponent_spec->repair_interval = IRandomBetween(gMinTimeOpponentRepair, gMaxTimeOpponentRepair) * 60000;
                pOpponent_spec->last_repair_time = gTime_stamp_for_this_munging;
                DoNotDprintf_opponent("*** Opponent %s, repair_interval is %d", pOpponent_spec->car_spec->driver_name, pOpponent_spec->repair_interval);
                return;
            }
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// OpponentRepairNecessary

// PossiblyRepairOpponent

// DisplayOpponentRecoveringHeadup

// StartToCheat

// OiStopCheating

// TeleportCopToStart

// FUNCTION: CARMA2_HW 0x004ada90
void C2_HOOK_FASTCALL CalcDistanceFromHome(tOpponent_spec* pOpponent_spec) {
    br_vector3 wank;

    BrVector3Sub(&wank, (br_vector3*)pOpponent_spec->car_spec->car_master_actor->t.t.mat.m[3], &pOpponent_spec->start_pos);
    pOpponent_spec->distance_from_home = BrVector3Length(&wank);
}

// FUNCTION: CARMA2_HW 0x004adae0
void C2_HOOK_FASTCALL CalcPlayerConspicuousness(tOpponent_spec* pOpponent_spec) {
    br_vector3 pos_in_cop_space;
    br_matrix34 inverse_transform;

    if (gTime_stamp_for_this_munging <= pOpponent_spec->next_player_visibility_check) {
        return;
    }
    pOpponent_spec->player_in_view_now = 0;
    if (((tU16)pOpponent_spec->car_spec->car_ID & ~0xff) == 0x300) {
        pOpponent_spec->next_player_visibility_check = gTime_stamp_for_this_munging + IRandomBetween(0, 900) + 100;
        if (pOpponent_spec->player_to_oppo_d < 20.f) {
            BrMatrix34LPInverse(&inverse_transform, &pOpponent_spec->car_spec->car_master_actor->t.t.mat);
            BrMatrix34ApplyP(&pos_in_cop_space, &gProgram_state.current_car.car_master_actor->t.t.translate.t, &inverse_transform);
            if (pos_in_cop_space.v[2] < gOppo_render_zero && PointVisibleFromHere(&gProgram_state.current_car.car_master_actor->t.t.translate.t, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t)) {
                pOpponent_spec->player_in_view_now = 1;
                pOpponent_spec->acknowledged_piv = 0;
            }
        }
    } else {
        pOpponent_spec->next_player_visibility_check = gTime_stamp_for_this_munging + IRandomBetween(0, 900) + 4000;
        DoNotDprintf_opponent("%s: Time now: %9.2f; next vis check at %9.2f", pOpponent_spec->car_spec->driver_name, gTime_stamp_for_this_munging * 0.001, pOpponent_spec->next_player_visibility_check * 0.001);
        if (pOpponent_spec->player_to_oppo_d < 50.f && PointVisibleFromHere(&gProgram_state.current_car.car_master_actor->t.t.translate.t, &pOpponent_spec->car_spec->car_master_actor->t.t.translate.t)) {
            pOpponent_spec->player_in_view_now = 1;
            pOpponent_spec->acknowledged_piv = 0;
        }
    }
}

extern int gBig_bang;
extern br_scalar gMinimum_yness_before_knackerisation;
extern tU32 gNext_grudge_reduction;
extern int gFirst_frame;
extern int gGrudge_reduction_per_period;
extern tU32 gAcme_frame_count;
extern br_scalar gHead_on_cos_value;
extern int gChallenger_index__opponent;
extern int gAcknowledged_start;
extern int gStart_jumped;

static tCar_spec* GetCarSpecFromGlobalOppoIndex_Impl(int pIndex) {
    int i;

    i = 0;
    while (i < gProgram_state.AI_vehicles.number_of_opponents) {
        if (gProgram_state.AI_vehicles.opponents[i].index == pIndex) {
            return gProgram_state.AI_vehicles.opponents[i].car_spec;
        }
        i++;
    }
    return NULL;
}

static tOpponent_spec* GetOpponentSpecFromCarSpec_Impl(tCar_spec* pCar_spec) {
    int i;
    int type;

    type = (tU16)pCar_spec->car_ID & ~0xff;
    if (type == 0x200) {
        i = 0;
        while (i < gProgram_state.AI_vehicles.number_of_opponents) {
            if (gProgram_state.AI_vehicles.opponents[i].car_spec == pCar_spec) {
                return &gProgram_state.AI_vehicles.opponents[i];
            }
            i++;
        }
    } else if (type == 0x300) {
        i = 0;
        while (i < gNumber_of_cops_before_faffage) {
            if (gProgram_state.AI_vehicles.cops[i].car_spec == pCar_spec) {
                return &gProgram_state.AI_vehicles.cops[i];
            }
            i++;
        }
    }
    return NULL;
}

static int NumberOfOpponentsStillRunning_Impl(void) {
    int i;
    int car_count;
    int result;
    tCar_spec* the_car;

    result = 0;
    car_count = gProgram_state.AI_vehicles.number_of_opponents;
    for (i = 0; i < car_count; i++) {
        the_car = gProgram_state.AI_vehicles.opponents[i].car_spec;
        if (!the_car->knackered) {
            result++;
        }
    }
    return result;
}

static void StunTheBugger(tOpponent_spec* pOpponent_spec, int pMilliseconds) {
    tU32 stun_end;

    pOpponent_spec->car_spec->acc_force = 0.f;
    pOpponent_spec->car_spec->brake_force = 0.f;
    pOpponent_spec->car_spec->curvature = 0.f;
    stun_end = gTime_stamp_for_this_munging + pMilliseconds;
    if (pOpponent_spec->stun_time_ends > stun_end) {
        stun_end = pOpponent_spec->stun_time_ends;
    }
    pOpponent_spec->stun_time_ends = stun_end;
}

// FUNCTION: CARMA2_HW 0x004add50
void C2_HOOK_FASTCALL InitOpponents(tRace_info* pRace_info) {
    int i;
    int opponent_number;
    int rank_dependent_difficulty;
    br_bounds bounds;
    tCar_spec* car_spec;
    tOpponent_spec* opponent_spec;
    int opponents_left;
    int count_type_2;
    int count_type_1;

    gNext_grudge_reduction = gTime_stamp_for_this_munging + 10000;
    gFirst_frame = 1;
    gNum_viewable_cars = 1;
    gGrudge_reduction_per_period = 3 - gProgram_state.skill_level;
    gAcknowledged_start = 0;
    gStart_jumped = 0;
    gViewable_car_list[0] = &gProgram_state.current_car;
    BrActorToBounds(&bounds, gProgram_state.track_spec.the_actor);
    gMinimum_yness_before_knackerisation = bounds.min.v[1] - 2.f;
    gAcme_frame_count = 0;
    gProgram_state.current_car.no_of_processes_recording_my_trail = 0;
    gProgram_state.current_car.field_0x1540 = 0;
    gProgram_state.current_car.field_0x155c = -1;
    gHead_on_cos_value = (br_scalar)cos(0.5235668420791626);
    rank_dependent_difficulty = (int)((101.0 - 99.0 * (1.0 - (float)gCurrent_race.index / gNumber_of_races)) * -0.1);
    gBig_bang = (int)(70.f - (10 * gProgram_state.skill_level - 3 * rank_dependent_difficulty) * gOpponent_nastyness_frigger);
    if (gCamera_yon - -10.f < 45.f) {
        gIn_view_distance = 45.f;
    } else {
        gIn_view_distance = gCamera_yon - -10.f;
    }
    if (gNet_mode != eNet_mode_none) {
        gProgram_state.AI_vehicles.number_of_opponents = 0;
    } else {
        gProgram_state.AI_vehicles.number_of_opponents = pRace_info->number_of_racers - 1;
    }
    for (i = 0, opponent_number = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++, opponent_number++) {
        PossibleService();
        if (pRace_info->opponent_list[opponent_number].index < 0) {
            opponent_number++;
        }
        gProgram_state.AI_vehicles.opponents[i].car_spec = pRace_info->opponent_list[opponent_number].car_spec;
        gProgram_state.AI_vehicles.opponents[i].car_spec->car_ID = i + 0x200;
        DoNotDprintf_opponent("Car '%s', car_ID %x", gProgram_state.AI_vehicles.opponents[i].car_spec->driver_name, (tU16)gProgram_state.AI_vehicles.opponents[i].car_spec->car_ID);
        gProgram_state.AI_vehicles.opponents[i].index = pRace_info->opponent_list[opponent_number].index;
        gProgram_state.AI_vehicles.opponents[i].time_last_processed = gTime_stamp_for_this_munging;
        gProgram_state.AI_vehicles.opponents[i].next_repair_check = 0;
        gProgram_state.AI_vehicles.opponents[i].repair_interval = 60000 * IRandomBetween(gMinTimeOpponentRepair, gMaxTimeOpponentRepair);
        gProgram_state.AI_vehicles.opponents[i].last_repair_time = gTime_stamp_for_this_munging;
        DoNotDprintf_opponent("*** Opponent %s, repair_interval is %d", gProgram_state.AI_vehicles.opponents[i].car_spec->driver_name, gProgram_state.AI_vehicles.opponents[i].repair_interval);
        gProgram_state.AI_vehicles.opponents[i].time_this_objective_started = gTime_stamp_for_this_munging;
        gProgram_state.AI_vehicles.opponents[i].last_moved_ok = gTime_stamp_for_this_munging;
        gProgram_state.AI_vehicles.opponents[i].last_in_view = 0;
        gProgram_state.AI_vehicles.opponents[i].stun_time_ends = 0;
        gProgram_state.AI_vehicles.opponents[i].next_player_visibility_check = gTime_stamp_for_this_munging + IRandomBetween(0, 900) + 2000;
        gProgram_state.AI_vehicles.opponents[i].next_out_of_world_check = gTime_stamp_for_this_munging + 500;
        gProgram_state.AI_vehicles.opponents[i].finished_for_this_race = 0;
        gProgram_state.AI_vehicles.opponents[i].physics_me = 1;
        gProgram_state.AI_vehicles.opponents[i].pursue_from_start = 0;
        gProgram_state.AI_vehicles.opponents[i].cheating = 0;
        gProgram_state.AI_vehicles.opponents[i].knackeredness_detected = 0;
        gProgram_state.AI_vehicles.opponents[i].players_section_when_last_calced_full_path = -1;
        gProgram_state.AI_vehicles.opponents[i].car_spec->last_person_to_hit_us = NULL;
        gProgram_state.AI_vehicles.opponents[i].car_spec->last_person_we_hit = NULL;
        gProgram_state.AI_vehicles.opponents[i].car_spec->field_0x1544 = 0;
        gProgram_state.AI_vehicles.opponents[i].car_spec->last_time_we_touched_a_player = gTime_stamp_for_this_munging;
        gProgram_state.AI_vehicles.opponents[i].car_spec->grudge_raised_recently = 1;
        gProgram_state.AI_vehicles.opponents[i].car_spec->no_of_processes_recording_my_trail = 0;
        gProgram_state.AI_vehicles.opponents[i].nnext_sections = 0;
        gProgram_state.AI_vehicles.opponents[i].new_objective_required = 1;
        gProgram_state.AI_vehicles.opponents[i].current_objective = eOOT_none;
        gProgram_state.AI_vehicles.opponents[i].has_moved_at_some_point = 0;
        gProgram_state.AI_vehicles.opponents[i].player_in_view_now = 0;
        gProgram_state.AI_vehicles.opponents[i].acknowledged_piv = 0;
        gProgram_state.AI_vehicles.opponents[i].field_0xb4 = 0;
        gProgram_state.AI_vehicles.opponents[i].nastiness = (gCurrent_race.race_spec->opponent_nastiness_level
            - ((gOpponents[gProgram_state.AI_vehicles.opponents[i].index].strength_rating - 1) * -0.25
               + gProgram_state.skill_level * -0.5)) * (1.0 / 3.0) * gOpponent_nastyness_frigger;
        BrVector3Set(&gProgram_state.AI_vehicles.opponents[i].pos_last_frame, 0.f, 0.f, 0.f);
        gOpponents[gProgram_state.AI_vehicles.opponents[i].index].psyche.grudge_against_player = 10;
        gViewable_car_list[gNum_viewable_cars] = gProgram_state.AI_vehicles.opponents[i].car_spec;
        gNum_viewable_cars++;
        StunTheBugger(&gProgram_state.AI_vehicles.opponents[i], 0xfffffff);
    }
    if (gChallenger_index__opponent >= 0) {
        car_spec = GetCarSpecFromGlobalOppoIndex_Impl(gChallenger_index__opponent);
        opponent_spec = GetOpponentSpecFromCarSpec_Impl(car_spec);
        if (opponent_spec != NULL) {
            opponent_spec->pursue_from_start = 1;
        } else {
            DoNotDprintf_opponent("ERROR - can't record dare - no opponent_spec for car_spec");
        }
        gChallenger_index__opponent = -1;
    }
    opponents_left = NumberOfOpponentsStillRunning_Impl();
    if (opponents_left != 0) {
        if (gCurrent_race.race_spec->opponent_nastiness_level >= 10.f) {
            for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
                gProgram_state.AI_vehicles.opponents[i].field_0xb4 = 3;
            }
        } else {
            int r;
            int rstart;

            for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
                gProgram_state.AI_vehicles.opponents[i].field_0xb4 = 0;
            }
            count_type_2 = (int)(0.6 * opponents_left);
            count_type_1 = (int)(0.2 * opponents_left);
            for (i = 0; i < count_type_2; i++) {
                r = IRandomBetween(0, opponents_left - 1 - i);
                rstart = r;
                for (;;) {
                    if (gProgram_state.AI_vehicles.opponents[r].field_0xb4 == 0) {
                        gProgram_state.AI_vehicles.opponents[r].field_0xb4 = 2;
                        break;
                    }
                    r++;
                    if (r >= opponents_left) {
                        r = 0;
                    }
                    if (r == rstart) {
                        break;
                    }
                }
            }
            for (i = 0; i < count_type_1; i++) {
                r = IRandomBetween(0, opponents_left - count_type_2 - 1 - i);
                rstart = r;
                for (;;) {
                    if (gProgram_state.AI_vehicles.opponents[r].field_0xb4 == 0) {
                        gProgram_state.AI_vehicles.opponents[r].field_0xb4 = 1;
                        break;
                    }
                    r++;
                    if (r >= opponents_left) {
                        r = 0;
                    }
                    if (r == rstart) {
                        break;
                    }
                }
            }
        }
    }
    gActive_car_list_rebuild_required = 1;
    RebuildActiveCarList();
}

// MungeOpponents

// InitOpponents

// FUNCTION: CARMA2_HW 0x004ae5d0
// FUNCTION: CARMA2_SW 0x004aa740
void C2_HOOK_FASTCALL DisposeOpponents(void) {
    int i;

    if (gProgram_state.AI_vehicles.number_of_cops != 0) {
        for (i = 0; i < gProgram_state.AI_vehicles.number_of_cops; i++) {
            DisposeCar(gProgram_state.AI_vehicles.cops[i].car_spec, (i == gBIG_APC_index) ? 99 : 98);
            BrMemFree(gProgram_state.AI_vehicles.cops[i].car_spec);
        }
    }
}

extern int gStart_jumped;

// GLOBAL: CARMA2_HW 0x00691750
int gAcknowledged_start;

// FUNCTION: CARMA2_HW 0x004ae620
void C2_HOOK_FASTCALL WakeUpOpponentsToTheFactThatTheStartHasBeenJumped(int pWhat_the_countdown_was) {
    int i;
    int ms;
    tU32 stun_end;
    tOpponent_spec* oppo;

    for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
        oppo = &gProgram_state.AI_vehicles.opponents[i];
        oppo->stun_time_ends = 0;
        if (IRandomBetween(1000, 2500) < 1000 * pWhat_the_countdown_was) {
            ms = IRandomBetween(1000, 2500);
        } else {
            ms = 1000 * pWhat_the_countdown_was;
        }
        oppo->car_spec->acc_force = 0.f;
        oppo->car_spec->brake_force = 0.f;
        oppo->car_spec->curvature = 0.f;
        stun_end = gTime_stamp_for_this_munging + ms;
        if (oppo->stun_time_ends > stun_end) {
            stun_end = oppo->stun_time_ends;
        }
        oppo->stun_time_ends = stun_end;
    }
    for (i = 0; i < gProgram_state.AI_vehicles.number_of_cops; i++) {
        oppo = &gProgram_state.AI_vehicles.cops[i];
        oppo->stun_time_ends = 0;
        if (IRandomBetween(1000, 2500) < 1000 * pWhat_the_countdown_was) {
            ms = IRandomBetween(1000, 2500);
        } else {
            ms = 1000 * pWhat_the_countdown_was;
        }
        oppo->car_spec->acc_force = 0.f;
        oppo->car_spec->brake_force = 0.f;
        oppo->car_spec->curvature = 0.f;
        stun_end = gTime_stamp_for_this_munging + ms;
        if (oppo->stun_time_ends > stun_end) {
            stun_end = oppo->stun_time_ends;
        }
        oppo->stun_time_ends = stun_end;
    }
    gAcknowledged_start = 1;
    gStart_jumped = 1;
}

// FUNCTION: CARMA2_HW 0x004ae750
void C2_HOOK_FASTCALL ReportMurderToPoliceDepartment(tCar_spec* pCar_spec) {
    int i;

    if (pCar_spec == &gProgram_state.current_car) {
        for (i = 0; i < gProgram_state.AI_vehicles.number_of_cops; i++) {
            gProgram_state.AI_vehicles.cops[i].murder_reported = 1;
        }
    }
}

// FUNCTION: CARMA2_HW 0x004ae790
int C2_HOOK_FASTCALL GetCarCount(tVehicle_type pCategory) {
    switch (pCategory) {
    case eVehicle_self:
        return 1;
    case eVehicle_opponent:
        return gProgram_state.AI_vehicles.number_of_opponents;
    case eVehicle_net_player:
        if (gNet_mode != eNet_mode_none) {
            return gNumber_of_net_players - 1;
        } else {
            return 0;
        }
    case eVehicle_rozzer:
        return gNumber_of_cops_before_faffage;
    case eVehicle_drone:
        return 0;
    case eVehicle_not_really:
        return gNum_active_non_cars;
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004ae7e0
tCar_spec* C2_HOOK_FASTCALL GetCarSpec(tVehicle_type pCategory, int pIndex) {
    switch (pCategory) {
    case eVehicle_self:
        return &gProgram_state.current_car;
    case eVehicle_net_player:
        if (pIndex < gThis_net_player_index) {
            return gNet_players[pIndex].car;
        } else {
            return (gNet_players + pIndex + 1)->car;
        }
    case eVehicle_opponent:
        return gProgram_state.AI_vehicles.opponents[pIndex].car_spec;
    case eVehicle_rozzer:
        return gProgram_state.AI_vehicles.cops[pIndex].car_spec;
    case eVehicle_drone:
        PDEnterDebugger("OPPONENT.C: GetCarSpec() can't return drone car_specs");
        return NULL;
    case eVehicle_not_really:
        return (tCar_spec*)gActive_non_car_list[pIndex];
    default:
        return NULL;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x0065a3bc
char* gFaceless_cop_name = "Faceless Cop";

// GLOBAL: CARMA2_HW 0x0065a3c0
char* gInnocent_civilian_name = "Innocent Civilian";

// FUNCTION: CARMA2_HW 0x004ae880
const char* C2_HOOK_FASTCALL GetDriverName(tVehicle_type pCategory, int pIndex) {
    tCar_spec* c;
    char* name;

    switch (pCategory) {
    case eVehicle_self:
        return gProgram_state.player_name;
    case eVehicle_opponent:
        c = gProgram_state.AI_vehicles.opponents[pIndex].car_spec;
        if (c == NULL || (name = c->driver_name) == NULL) {
            return "???";
        }
        return name;
    case eVehicle_rozzer:
        return gFaceless_cop_name;
    case eVehicle_drone:
        return gInnocent_civilian_name;
    case eVehicle_not_really:
        return NULL;
#ifdef REC2_FIX_BUGS
    case eVehicle_net_player:
        break;
#endif
    }
    return NULL;
}
// FUNCTION: CARMA2_HW 0x004ae8e0
tOpponent_spec* C2_HOOK_FASTCALL GetOpponentSpecFromCarSpec(tCar_spec* pCar_spec) {
    int i;
    int type;

    type = (tU16)pCar_spec->car_ID & ~0xff;
    if (type == 0x200) {
        for (i = 0; i < GetCarCount(eVehicle_opponent); i++) {
            if (gProgram_state.AI_vehicles.opponents[i].car_spec == pCar_spec) {
                return &gProgram_state.AI_vehicles.opponents[i];
            }
        }
    } else if (type == 0x300) {
        for (i = 0; i < GetCarCount(eVehicle_rozzer); i++) {
            if (gProgram_state.AI_vehicles.cops[i].car_spec == pCar_spec) {
                return &gProgram_state.AI_vehicles.cops[i];
            }
        }
    }
    return NULL;
}
// FUNCTION: CARMA2_HW 0x004ae970
tCar_spec* C2_HOOK_FASTCALL GetCarSpecFromGlobalOppoIndex(int pIndex) {
    int i;

    for (i = 0; i < gProgram_state.AI_vehicles.number_of_opponents; i++) {
        if (gProgram_state.AI_vehicles.opponents[i].index == pIndex) {
            return gProgram_state.AI_vehicles.opponents[i].car_spec;
        }
    }
    return NULL;
}

// FUNCTION: CARMA2_HW 0x004ae9e0
int C2_HOOK_FASTCALL GetOpponentsRealSection(tOpponent_spec* pOpponent_spec, int pSection_no) {

    if (pSection_no >= 20000) {
        return pOpponent_spec->next_sections[pSection_no - 20000].section_no;
    } else if (pSection_no >= 15000) {
        return pSection_no - 15000;
    } else {
        return pSection_no;
    }
}

// FUNCTION: CARMA2_HW 0x004aea00
int C2_HOOK_FASTCALL GetOpponentsFirstSection(const tOpponent_spec* pOpponent_spec) {
    if (pOpponent_spec->current_objective == eOOT_pursue_and_twat) {
        if (pOpponent_spec->pursue_car_data.state == ePCS_following_trail) {
            return pOpponent_spec->follow_path_data.section_no;
        } else if (pOpponent_spec->pursue_car_data.state == ePCS_following_line_of_sight) {
            return 10000;
        }
    }
    return 20000;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004aea30
int C2_HOOK_FASTCALL GetOpponentsNextSection(const tOpponent_spec* pOpponent_spec, tS16 pSection) {
    if (pSection >= 20000) {
        if (pOpponent_spec->nnext_sections > pSection - 19999
                && (pOpponent_spec->cheating || gProgram_state.AI_vehicles.path_sections[pSection - 19999].type != ePST_cheat_only)) {
            return pSection + 1;
        }
        return -1;
    }
    if (pSection >= 15000) {
        int trail_section = pSection - 15000;

        if (trail_section >= pOpponent_spec->pursue_car_data.pursuee->my_trail.number_of_nodes - 2) {
            trail_section = -1;
        } else {
            trail_section += 15001;
        }
        return (tS16)trail_section;
    }
    return -1;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GetOpponentsNextSection

// FUNCTION: CARMA2_HW 0x004aeb90
const br_vector3* C2_HOOK_FASTCALL GetOpponentsSectionStartNodePoint(const tOpponent_spec* pOpponent_spec, tS16 pSection) {
    tS16 section_no;
    tS16 node_no;
    tU8 node_index_index;
    const tRoute_section* route;

    if (pSection >= 20000 && pOpponent_spec->nnext_sections > pSection - 20000) {
        route = &pOpponent_spec->next_sections[pSection - 20000];
        node_index_index = route->direction;
        section_no = route->section_no;
        node_no = gProgram_state.AI_vehicles.path_sections[section_no].node_indices[node_index_index == 0];
        return &gProgram_state.AI_vehicles.path_nodes[node_no].pos;
    }

    if (pSection >= 15000) {
        return &pOpponent_spec->pursue_car_data.pursuee->my_trail.trail_nodes[pSection - 15000];
    }
    if (pSection == 10000) {
        return &pOpponent_spec->pursue_car_data.direct_line_nodes[0].pos;
    }
    DoNotDprintf_opponent("BIG ERROR - GetOpponentsSectionStartNodePoint() - section not found in next_section array for opponent %s", pOpponent_spec->car_spec->driver_name);
    PDEnterDebugger("BIG ERROR - GetOpponentsSectionStartNodePoint()");
    return NULL;
}

// FUNCTION: CARMA2_HW 0x004aec40
const br_vector3* C2_HOOK_FASTCALL GetOpponentsSectionFinishNodePoint(const tOpponent_spec* pOpponent_spec, tS16 pSection) {
    tS16 section_no;
    tS16 node_no;
    tU8 node_index_index;
    const tRoute_section* route;

    if (pSection >= 20000 && pOpponent_spec->nnext_sections > pSection - 20000) {
        route = &pOpponent_spec->next_sections[pSection - 20000];
        node_index_index = route->direction;
        section_no = route->section_no;
        node_no = gProgram_state.AI_vehicles.path_sections[section_no].node_indices[node_index_index != 0];
        return &gProgram_state.AI_vehicles.path_nodes[node_no].pos;
    }

    if (pSection >= 15000) {
        return &pOpponent_spec->pursue_car_data.pursuee->my_trail.trail_nodes[pSection - 15000 + 1];
    }
    if (pSection == 10000) {
        return &pOpponent_spec->pursue_car_data.direct_line_nodes[1].pos;
    }
    DoNotDprintf_opponent("BIG ERROR - GetOpponentsSectionFinishNodePoint() - section not found in next_section array for opponent %s", pOpponent_spec->car_spec->driver_name);
    PDEnterDebugger("BIG ERROR - GetOpponentsSectionFinishNodePoint()");
    return NULL;
}

// FUNCTION: CARMA2_HW 0x004aece0
float C2_HOOK_FASTCALL GetOpponentsSectionWidth(const tOpponent_spec* pOpponent_spec, tS16 pSection) {
    if (pSection >= 20000) {
        int sections = pOpponent_spec->nnext_sections;
        int s = pSection - 20000;
        if (sections > s) {
            tS16 idx = pOpponent_spec->next_sections[pSection - 20000].section_no;
            return gProgram_state.AI_vehicles.path_sections[idx].width;
        }
    }
    if (pSection >= 15000) {
        return 0.5f;
    }
    if (pSection == 10000) {
        return pOpponent_spec->pursue_car_data.direct_line_section.width;
    }
    return gProgram_state.AI_vehicles.path_sections[(tS32)pSection].width;
}


// FUNCTION: CARMA2_HW 0x004aed50
int C2_HOOK_FASTCALL GetOpponentsSectionMinSpeed(tOpponent_spec* pOpponent_spec, tS16 pSection, int pTowards_finish) {
    if (pSection >= 20000) {
        int sections = pOpponent_spec->nnext_sections;
        int s = pSection - 20000;
        if (sections > s) {
            tU8 direction = pOpponent_spec->next_sections[pSection - 20000].direction;
            tS16 section_no = pOpponent_spec->next_sections[pSection - 20000].section_no;
            return gProgram_state.AI_vehicles.path_sections[section_no].min_speed[(direction ^ pTowards_finish) == 0];
        }
    }
    if (pSection >= 15000) {
        return 0;
    }
    if (pSection == 10000) {
        return pOpponent_spec->pursue_car_data.direct_line_section.min_speed[pTowards_finish];
    }
    DoNotDprintf_opponent("WARNING - GetOpponentsSectionMinSpeed() - section not found in next_section array for opponent %s", pOpponent_spec->car_spec->driver_name);
    PDEnterDebugger("WARNING - GetOpponentsSectionMinSpeed()");
    return 0;
}

// FUNCTION: CARMA2_HW 0x004aedf0
int C2_HOOK_FASTCALL GetOpponentsSectionMaxSpeed(tOpponent_spec* pOpponent_spec, tS16 pSection, int pTowards_finish) {
    if (pSection >= 20000) {
        int sections = pOpponent_spec->nnext_sections;
        int s = pSection - 20000;
        if (sections > s) {
            tU8 direction = pOpponent_spec->next_sections[pSection - 20000].direction;
            tS16 section_no = pOpponent_spec->next_sections[pSection - 20000].section_no;
            return gProgram_state.AI_vehicles.path_sections[section_no].max_speed[(direction ^ pTowards_finish) == 0];
        }
    }
    if (pSection < 15000) {
        if (pSection == 10000) {
            return pOpponent_spec->pursue_car_data.direct_line_section.max_speed[pTowards_finish];
        }
        DoNotDprintf_opponent("WARNING - GetOpponentsSectionMaxSpeed() - section not found in next_section array for opponent %s", pOpponent_spec->car_spec->driver_name);
        PDEnterDebugger("WARNING - GetOpponentsSectionMaxSpeed()");
    }
    return 0xff;
}

// FUNCTION: CARMA2_HW 0x004aee90
void C2_HOOK_FASTCALL InitOpponentPsyche(int pOpponent_index) {

    gOpponents[pOpponent_index].psyche.grudge_against_player = 0;
}

// ClearTwattageOccurrenceVariables

// FUNCTION: CARMA2_HW 0x004aeeb0
void C2_HOOK_FASTCALL TwoCarsHitEachOther(tCar_spec* pA_car, tCar_spec* pAnother_car) {

    if (pA_car != NULL && pA_car->driver == eDriver_local_human) {
        pAnother_car->last_time_we_touched_a_player = gTime_stamp_for_this_munging;
    }
    if (pAnother_car != NULL && pAnother_car->driver == eDriver_local_human) {
        pA_car->last_time_we_touched_a_player = gTime_stamp_for_this_munging;
    }
}

extern int gBig_bang;
extern tU32 gAcme_frame_count;


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004aeef0
void C2_HOOK_FASTCALL RecordOpponentTwattageOccurrence(tCar_spec* pTwatter, tCar_spec* pTwattee) {
    int bangness;
    int twatter_index;
    int twattee_index;
    int grudginess_caused_by_damage;
    int new_grudge_value;
    float damage;
    tOpponent_spec* twattee_opponent_spec;
    tOpponent_spec* twatter_opponent_spec;

    if ((pTwatter != NULL && pTwatter->driver == eDriver_oppo) || (pTwattee != NULL && pTwattee->driver == eDriver_oppo)) {
        damage = pTwattee->damage_magnitude_accumulator;
        bangness = (int)((100.0 < sqrt(damage * 300000.0)) ? 100.0 : sqrt(damage * 300000.0));
        grudginess_caused_by_damage = bangness / 10;
        grudginess_caused_by_damage += 50 * ((pTwattee->car_ID & 0xff00) == 0x300);
        DoNotDprintf_opponent("Frame %0.6d: %s hit %s, damage %f, bangness %d, gBig_bang %d, grudginess %d",
            gAcme_frame_count,
            pTwatter->driver_name,
            pTwattee->driver_name,
            damage,
            bangness,
            gBig_bang,
            grudginess_caused_by_damage);
        if (bangness < 5) {
            return;
        }
        pTwatter->last_person_we_hit = pTwattee;
        pTwatter->field_0x1544 = gTime_stamp_for_this_munging;
        pTwattee->field_0x1544 = gTime_stamp_for_this_munging;
        pTwattee->last_person_to_hit_us = pTwatter;
        pTwattee->grudge_raised_recently = 1;
        if (bangness >= gBig_bang || (((pTwattee->car_ID & 0xff00) == 0x300) != 0)) {
            pTwattee->big_bang = 1;
        }
        if (bangness >= 80) {
            pTwattee->scary_bang = 1;
        }
        if (pTwatter->driver == eDriver_local_human) {
            twattee_opponent_spec = NULL;
            if ((pTwattee->car_ID & 0xff00) == 0x200) {
                for (twattee_index = 0; twattee_index < gProgram_state.AI_vehicles.number_of_opponents; twattee_index++) {
                    if (gProgram_state.AI_vehicles.opponents[twattee_index].car_spec == pTwattee) {
                        twattee_opponent_spec = &gProgram_state.AI_vehicles.opponents[twattee_index];
                        break;
                    }
                }
            } else if ((pTwattee->car_ID & 0xff00) == 0x300) {
                for (twattee_index = 0; twattee_index < gNumber_of_cops_before_faffage; twattee_index++) {
                    if (gProgram_state.AI_vehicles.cops[twattee_index].car_spec == pTwattee) {
                        twattee_opponent_spec = &gProgram_state.AI_vehicles.cops[twattee_index];
                        break;
                    }
                }
            }
            if (twattee_opponent_spec == NULL) {
                /* not in the opponent or cop lists: nothing to update (the original would fault here) */
                return;
            }
            if (pTwattee->scary_bang) {
                if (gOpponents[twattee_opponent_spec->index].strength_rating < 5) {
                    twattee_opponent_spec->car_spec->acc_force = 0.f;
                    twattee_opponent_spec->car_spec->brake_force = 0.f;
                    twattee_opponent_spec->car_spec->curvature = 0.f;
                    twattee_opponent_spec->stun_time_ends = MAX(twattee_opponent_spec->stun_time_ends, gTime_stamp_for_this_munging + 30 * MIN(bangness, 100) + 1000);
                }
            }
            twattee_index = twattee_opponent_spec->index;
            new_grudge_value = grudginess_caused_by_damage + gOpponents[twattee_index].psyche.grudge_against_player;
            if (new_grudge_value > 100) {
                new_grudge_value = 100;
            }
            gOpponents[twattee_index].psyche.grudge_against_player = new_grudge_value;
        } else if (pTwattee->driver == eDriver_local_human) {
            twatter_opponent_spec = NULL;
            if ((pTwatter->car_ID & 0xff00) == 0x200) {
                for (twatter_index = 0; twatter_index < gProgram_state.AI_vehicles.number_of_opponents; twatter_index++) {
                    if (gProgram_state.AI_vehicles.opponents[twatter_index].car_spec == pTwatter) {
                        twatter_opponent_spec = &gProgram_state.AI_vehicles.opponents[twatter_index];
                        break;
                    }
                }
            } else if ((pTwatter->car_ID & 0xff00) == 0x300) {
                for (twatter_index = 0; twatter_index < gNumber_of_cops_before_faffage; twatter_index++) {
                    if (gProgram_state.AI_vehicles.cops[twatter_index].car_spec == pTwatter) {
                        twatter_opponent_spec = &gProgram_state.AI_vehicles.cops[twatter_index];
                        break;
                    }
                }
            }
            if (twatter_opponent_spec == NULL) {
                return;
            }
            twatter_index = twatter_opponent_spec->index;
            if (twatter_opponent_spec->current_objective == eOOT_pursue_and_twat && twatter_opponent_spec->pursue_car_data.pursuee == pTwattee) {
                twatter_opponent_spec->pursue_car_data.time_last_twatted_em = gTime_stamp_for_this_munging;
            }
            new_grudge_value = gOpponents[twatter_index].psyche.grudge_against_player - (twatter_opponent_spec->current_objective == eOOT_pursue_and_twat ? 0 : 2 * grudginess_caused_by_damage);
            if (new_grudge_value < 0) {
                new_grudge_value = 0;
            }
            gOpponents[twatter_index].psyche.grudge_against_player = new_grudge_value;
        } else {
            twatter_opponent_spec = NULL;
            if ((pTwatter->car_ID & 0xff00) == 0x200) {
                for (twatter_index = 0; twatter_index < gProgram_state.AI_vehicles.number_of_opponents; twatter_index++) {
                    if (gProgram_state.AI_vehicles.opponents[twatter_index].car_spec == pTwatter) {
                        twatter_opponent_spec = &gProgram_state.AI_vehicles.opponents[twatter_index];
                        break;
                    }
                }
            } else if ((pTwatter->car_ID & 0xff00) == 0x300) {
                for (twatter_index = 0; twatter_index < gNumber_of_cops_before_faffage; twatter_index++) {
                    if (gProgram_state.AI_vehicles.cops[twatter_index].car_spec == pTwatter) {
                        twatter_opponent_spec = &gProgram_state.AI_vehicles.cops[twatter_index];
                        break;
                    }
                }
            }
            twattee_opponent_spec = NULL;
            if ((pTwattee->car_ID & 0xff00) == 0x200) {
                for (twattee_index = 0; twattee_index < gProgram_state.AI_vehicles.number_of_opponents; twattee_index++) {
                    if (gProgram_state.AI_vehicles.opponents[twattee_index].car_spec == pTwattee) {
                        twattee_opponent_spec = &gProgram_state.AI_vehicles.opponents[twattee_index];
                        break;
                    }
                }
            } else if ((pTwattee->car_ID & 0xff00) == 0x300) {
                for (twattee_index = 0; twattee_index < gNumber_of_cops_before_faffage; twattee_index++) {
                    if (gProgram_state.AI_vehicles.cops[twattee_index].car_spec == pTwattee) {
                        twattee_opponent_spec = &gProgram_state.AI_vehicles.cops[twattee_index];
                        break;
                    }
                }
            }
            if (twattee_opponent_spec == NULL || twatter_opponent_spec == NULL) {
                return;
            }
            if (pTwattee->scary_bang) {
                if (gOpponents[twattee_opponent_spec->index].strength_rating < 5) {
                    twattee_opponent_spec->car_spec->acc_force = 0.f;
                    twattee_opponent_spec->car_spec->brake_force = 0.f;
                    twattee_opponent_spec->car_spec->curvature = 0.f;
                    twattee_opponent_spec->stun_time_ends = MAX(twattee_opponent_spec->stun_time_ends, gTime_stamp_for_this_munging + 30 * bangness + 1000);
                }
            }
            if (twatter_opponent_spec->current_objective == eOOT_pursue_and_twat && twatter_opponent_spec->pursue_car_data.pursuee == pTwattee) {
                twatter_opponent_spec->pursue_car_data.time_last_twatted_em = gTime_stamp_for_this_munging;
            }
            if (VEHICLE_TYPE_FROM_ID(pTwatter->car_ID) == eVehicle_opponent && (((pTwattee->car_ID & 0xff00) == 0x300) != 0)) {
                twattee_index = twattee_opponent_spec->index;
                new_grudge_value = grudginess_caused_by_damage + gOpponents[twattee_index].psyche.grudge_against_player;
                if (new_grudge_value > 100) {
                    new_grudge_value = 100;
                }
                gOpponents[twattee_index].psyche.grudge_against_player = new_grudge_value;
            }
        }
    }
}
