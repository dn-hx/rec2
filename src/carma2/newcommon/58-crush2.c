#include "58-crush2.h"

#include "01-network.h"
#include "07-structur.h"
#include "09-funks.h"
#include "15-displays.h"
#include "21-mainloop.h"
#include "30-opponent.h"
#include "39-oil.h"
#include "41-utility.h"
#include "43-pratcam.h"
#include "globvars.h"
#include "globvrpb.h"

#include "rec2_macros.h"
#include "00-car.h"
#include "13-crush1.h"
#include "17-world2.h"
#include "23-piping.h"
#include "32-spark.h"
#include "51-smash.h"
#include "69-sound.h"
#include "platform.h"


/* Moved out of 00-car.c: keeping this body in that TU perturbed the x87 scheduling of
   DoJointSnapping 0x431310 (97.69). Must stay immediately after DoPratcamHit here: at
   the end of this file the same body scores 85.42% (tail emits fld [edx]; fadd st(1); fstp). */
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
/* tCrush_displacement_context_local is declared in 58-crush2.h so the
   prototypes of AddTotalDeflection/RepairObject can name it. */
// AddTotalDeflection - body (GPL-3.0). It was kept
// here as a PARTIAL at 85.42% (the remaining diff then was the x87 tail idiom); the final tree, with
// the block-scope `delta` temp in the axis accumulation and the tail statement
// `*total_displacement = displacement + *total_displacement;`, verifies at 100% (re-checked after the
// DamageSystems work). The original is at 0x0043b2e0.
// PARTIAL 85.42%: AddTotalDeflection 0x0043b2e0 [x87 tail: fld [edx]; fadd st(1); fstp vs original fadd [edx]]
// FUNCTION: CARMA2_HW 0x0043b2e0
intptr_t C2_HOOK_CDECL AddTotalDeflection(br_actor* pActor, tCrush_displacement_context_local* pContext) {
    tUser_crush_data* user;
    br_vector3 original_position;
    float displacement;
    int model_index;
    int vertex_index;
    int axis;
    br_model** model_cursor;

    user = pActor->user;
    if (user == NULL || user->crush_data == NULL || user->crush_data->field_0x2c == 0) {
        return 0;
    }
    model_index = 0;
    if (model_index < pContext->car->count_detail_levels) {
        model_cursor = user->models;
        do {
            br_model* model;
            float* total_displacement;

            total_displacement = pContext->total_displacement;
            model = *model_cursor;
            if (model != NULL && model->user != NULL
                    && ((tUser_detail_level_model*)model->user)->field_0x4 != NULL) {
                tModel_detail_vertex_data* original_vertices;

                original_vertices = ((tUser_detail_level_model*)model->user)->field_0x4;
                displacement = gCrushZero;
                for (vertex_index = 0; vertex_index < model->nvertices; vertex_index++) {
                    ExpandVector3(&original_position, &original_vertices[vertex_index].p, -10.f, 10.f);
                    for (axis = 0; axis < 3; axis++) {
                        float delta;
                        delta = original_position.v[axis] - model->vertices[vertex_index].p.v[axis];
                        delta = fabs(delta);
                        displacement = displacement + delta;
                    }
                }
                *total_displacement = displacement + *total_displacement;
            }
            model_index++;
            model_cursor++;
        } while (model_index < pContext->car->count_detail_levels);
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x0043b400
int C2_HOOK_FASTCALL RepairObject(tPhysics_object* pObject, tCrush_displacement_context_local* pContext) {
    tCrush_displacement_context_local* context;
    tModel_mash_context_local model_context;

    context = pContext;
    model_context.car = context->car;
    model_context.step = context->step;
    model_context.displacement = 0.0f;
    model_context.total_displacement = context->total_displacement;

    ARStartPipingSession(0x18);
    DRActorEnumRecurse(pObject->actor, (br_actor_enum_cbfn*)RepairModels_2, &model_context);
    AREndPipingSession();
    DRActorEnumRecurse(pObject->actor, (br_actor_enum_cbfn*)CheckFlapAngles, NULL);

    context->displacement += model_context.displacement;
    return 0;
}

// FUNCTION: CARMA2_HW 0x0043b470
intptr_t C2_HOOK_CDECL RepairModels_2(br_actor* pActor, tModel_mash_context_local* pContext) {
    tUser_crush_data* user;
    tCar_crush_buffer_entry* crush_data;
    int model_index;
    br_model** model_cursor;

    user = pActor->user;
    if (user == NULL || user->crush_data == NULL) {
        return 0;
    }
    crush_data = user->crush_data;
    if (RepairModel(user->models[0], pContext) != 0) {
        RepairSmash(pContext->car, user->crush_data);
        crush_data->field_0x2c = 0;
        if (crush_data->flap_data != NULL && crush_data->flap_data->kev_o_flap == 0) {
            crush_data->flap_data->field_0x15 = 0;
            crush_data->flap_data->field_0x14 = 1;
            crush_data->flap_data->field_0x18 = 0.f;
        }
        if (crush_data->detach_data != NULL) {
            crush_data->detach_data->field_0x0 = 0.f;
        }
        return 0;
    }
    model_index = 1;
    if (model_index < pContext->car->count_detail_levels) {
        model_cursor = &user->models[1];
        do {
            RepairModel(*model_cursor, pContext);
            model_index++;
            model_cursor++;
        } while (model_index < pContext->car->count_detail_levels);
    }
    return 0;
}

// GLOBAL: CARMA2_HW 0x00590068
unsigned char gSmoke_part_table[12] = {
    0x14, 0x14, 0x00, 0x0a, 0x0a, 0x0a, 0x0a, 0x0a, 0x0a, 0x0a, 0x0a, 0x0a
};


/* Moved here from 00-car.c (2026-11-02): the same two blocks at the end of 00-car.c cost
   DoJointSnapping 0x00431310 its 100 (97.69, two fld operands swapped) as soon as
   RepairObject had any stack frame at all; no placement inside that TU avoided it. Like
   AddTotalDeflection above, they live in this TU instead. Bodies are unchanged.
   The context typedef is declared in 58-crush2.h (identical definition to the copy in 00-car.c). */

/* Relaxes every vertex of one detail-level model back towards its uncrushed position by at most
   `step` per pass, accumulating the applied movement into the context and piping the per-vertex
   displacement as a model mash. Returns 1 when nothing moved, 0 otherwise.
   PARTIAL 54.65% (6 attempts): frame (0x3030), stack slots, both step branches, the mash zero-store
   block, the total_displacement accumulation and the final displacement store now match exactly
   (condition is `delta > gCrushZero` with the zero store as the else, which is what the original's
   block order and `jne` polarity prove). Residual: MSVC 11 homes pModel in ebx, the vertex pointer
   in edi and -vertex_data in ebp where the original uses esi/ebx/edi (callee-saved rotation) plus
   the x87 shape of one registered delta (fld/fadd st(1) vs fadd [mem]). Best copy:
   state/partials/FUN_0043b510.c */
#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x0043b510
int C2_HOOK_FASTCALL RepairModel(br_model* pModel, tModel_mash_context_local* pContext) {
    br_vector3 mash[1024];
    tUser_detail_level_model* detail_model;
    tModel_detail_vertex_data* vertex_data;
    br_vector3 original_position;
    br_vector3 vertex_position;
    br_vertex* vertex;
    int i;
    int j;
    float displacement;

    if (pModel == NULL) {
        return 0;
    }
    detail_model = pModel->user;
    if (detail_model == NULL) {
        return 0;
    }
    vertex_data = detail_model->field_0x4;
    if (vertex_data == NULL) {
        return 0;
    }
    if (pModel->nvertices > REC2_ASIZE(mash)) {
        PDFatalError("Dog gone it, there's a lot of vertices on that model.");
    }
    displacement = gCrushZero;
    vertex = pModel->vertices;
    for (i = 0; i < pModel->nvertices; i++) {
        ExpandVector3(&original_position, &vertex_data[i].p, -10.f, 10.f);
        vertex_position = vertex->p;
        for (j = 0; j < 3; j++) {
            float delta;

            delta = original_position.v[j] - vertex_position.v[j];
            delta = fabs(delta);
            if (delta > gCrushZero) {
                *pContext->total_displacement = *pContext->total_displacement + delta;
                if (original_position.v[j] < vertex_position.v[j]) {
                    vertex->p.v[j] = vertex->p.v[j] - pContext->step;
                    if (vertex->p.v[j] < original_position.v[j]) {
                        vertex->p.v[j] = original_position.v[j];
                    }
                    delta = vertex->p.v[j] - vertex_position.v[j];
                    displacement = displacement - delta;
                    mash[i].v[j] = delta;
                } else {
                    vertex->p.v[j] = pContext->step + vertex->p.v[j];
                    if (vertex->p.v[j] > original_position.v[j]) {
                        vertex->p.v[j] = original_position.v[j];
                    }
                    delta = vertex->p.v[j] - vertex_position.v[j];
                    displacement = displacement + delta;
                    mash[i].v[j] = delta;
                }
                vertex_data[i].flags &= 0xfb;
            } else {
                mash[i].v[j] = 0.f;
            }
        }
        vertex++;
    }
    if (displacement == gCrushZero) {
        return 1;
    }
    if ((pModel->flags & BR_MODF_CUSTOM) != 0 && pModel->user != NULL) {
        ((tUser_detail_level_model*)pModel->user)->field_0x0 = 1;
    } else {
        pModel->custom = JitModelUpdate;
        pModel->flags |= BR_MODF_CUSTOM;
    }
    AddModelMashToPipingSession(pModel, mash);
    {
        float previous_displacement;

        previous_displacement = pContext->displacement;
        pContext->displacement = previous_displacement + displacement;
    }
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
extern tS3_outlet* gCar_outlet;


// GLOBAL: CARMA2_HW 0x0067c3b4
tU32 gLast_credit_award_time;

// GLOBAL: CARMA2_HW 0x0074d3b0
int gCredits_wasting_car[3];

// GLOBAL: CARMA2_HW 0x0075b930
float gCredits_per_unit_car_damage[3];

// GLOBAL: CARMA2_HW 0x0075b9b0
int gTime_rolling_car[3];

// GLOBAL: CARMA2_HW 0x00761a50
int gCredits_rolling_car[3];

// GLOBAL: CARMA2_HW 0x00761ed0
float gSeconds_per_unit_car_damage[3];

// GLOBAL: CARMA2_HW 0x00763520
int gTime_wasting_car[3];

// GLOBAL: CARMA2_HW 0x00763530
int gTime_per_ped_kill[3];

// CheckLastCar

// FUNCTION: CARMA2_HW 0x0043f5f0
// FUNCTION: CARMA2_SW 0x0043f6d0
void C2_HOOK_FASTCALL KnackerThisCar(tCar_spec* pCar) {

    if (pCar->invulnerable_no_wastage) {
        return;
    }
    if (gNet_mode == eNet_mode_client) {
        return;
    }
    if (gNet_mode == eNet_mode_none && pCar != NULL && pCar->driver == eDriver_local_human) {
        RaceCompleted(eRace_over_6);
    }
    pCar->knackered = 1;
    QueueWastedMassage(pCar->index);
    if (gNet_mode == eNet_mode_none && GetCarCount(eVehicle_opponent) != 0 && NumberOfOpponentsLeft() == 0) {
        if (gCurrent_race.race_spec->race_type == kRaceType_Carma1 || gCurrent_race.race_spec->race_type == kRaceType_Cars) {
            if (gCurrent_race.race_spec->race_type == kRaceType_Carma1) {
                NewTextHeadupSlot(4, 0, 5000, -4, GetMiscString(10));
            }
            RaceCompleted(eRace_over_2);
        }
    }
    QueueOilSpill(pCar);
    if (gNet_mode == eNet_mode_none) {
        KillGroovadelic(pCar->index);
        KillFunkotronic(pCar->index);
    }
}

// ChristmasLights


// (reference only)
// FUNCTION: CARMA2_HW 0x0043f6c0
void C2_HOOK_FASTCALL ExplodeMeCarUpMeOldMatey(tCar_spec* pCar) {

    Explode(&gExplosion_pix_animation_groups, pCar->car_master_actor, &pCar->car_actor->model->bounds, NULL);
    if (pCar != NULL && pCar->driver == eDriver_local_human) {
        DRS3StartSound(gCar_outlet, gExplosion_sound_id);
    } else {
        DRS3StartSound3D(gCar_outlet, gExplosion_sound_id, &pCar->pos, &gZero_v__car, 1, 255, 0x10000, 0x10000);
    }
}


// (reference only)
// FUNCTION: CARMA2_HW 0x0043f730
int C2_HOOK_FASTCALL SetKnackeredFlag(tCar_spec* pCar) {

    if (gNet_mode == eNet_mode_client || pCar->knackered
        || (pCar->damage_units[0].damage_level < 99 && pCar->damage_units[1].damage_level < 99 && pCar->damage_units[2].damage_level < 99
            && (pCar->damage_units[8].damage_level < 99 || pCar->damage_units[9].damage_level < 99 || pCar->damage_units[10].damage_level < 99 || pCar->damage_units[11].damage_level < 99))) {
        return 0;
    }
    ExplodeMeCarUpMeOldMatey(pCar);
    if (!pCar->invulnerable_no_wastage && gNet_mode != eNet_mode_client) {
        if (gNet_mode == eNet_mode_none && pCar != NULL && pCar->driver == eDriver_local_human) {
            RaceCompleted(eRace_over_6);
        }
        pCar->knackered = 1;
        QueueWastedMassage(pCar->index);
        if (gNet_mode == eNet_mode_none && GetCarCount(eVehicle_opponent) != 0 && NumberOfOpponentsLeft() == 0) {
            if (gCurrent_race.race_spec->race_type == kRaceType_Carma1 || gCurrent_race.race_spec->race_type == kRaceType_Cars) {
                if (gCurrent_race.race_spec->race_type == kRaceType_Carma1) {
                    NewTextHeadupSlot(4, 0, 5000, -4, GetMiscString(10));
                }
                RaceCompleted(eRace_over_2);
            }
        }
        QueueOilSpill(pCar);
        if (gNet_mode == eNet_mode_none) {
            KillGroovadelic(pCar->index);
            KillFunkotronic(pCar->index);
        }
    }
    if (gNet_mode == eNet_mode_none) {
        if (IRandomBetween(0, 1) && gNet_mode == eNet_mode_none) {
            StopCarSmoking(pCar);
            CreateSmokeColumn(pCar, 0, IRandomBetween(0, 11), 20000);
        }
        CreateSmokeColumn(pCar, 0, IRandomBetween(0, 11), 180000);
    }
    return 1;
}

// DamageUnit2

// RecordLastDamage

// DamageUnit2

// FUNCTION: CARMA2_HW 0x0043f9f0
void C2_HOOK_FASTCALL RecordLastDamage(tCar_spec* pCar) {
    int i;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_spec, last_impact_location, 0x6f4);

    for (i = 0; i < (int)REC2_ASIZE(pCar->damage_units); i++) {
        pCar->damage_units[i].last_level = pCar->damage_units[i].damage_level;
    }
    pCar->damage_magnitude_accumulator = 0.0f;
    pCar->last_impact_location = eImpact_unknown;
    pCar->pre_car_col_mat = pCar->car_master_actor->t.t.mat;
    pCar->pre_car_col_speed = pCar->speed;
    pCar->pre_car_col_knackered = pCar->knackered;
    pCar->pre_car_col_direction = pCar->direction;
    pCar->pre_car_col_velocity = pCar->collision_info->v;
    pCar->pre_car_col_velocity_car_space = pCar->collision_info->velocity_car_space;
}

// FUNCTION: CARMA2_HW 0x0043faa0
// FUNCTION: CARMA2_SW 0x0043fb80
void C2_HOOK_FASTCALL DoPratcamHit(br_vector3* pVelocity) {
    extern br_scalar gFloat_00589b64;
    br_scalar magnitude_squared;
    br_scalar abs_x;
    br_scalar abs_z;
    int offset;

    magnitude_squared = BrVector3LengthSquared(pVelocity);
    offset = 0;
    if (magnitude_squared > 0.2f) {
        offset = 8;
    } else if (magnitude_squared > 0.015f) {
        offset = 4;
    } else if (magnitude_squared < 0.001f) {
        return;
    }

    abs_x = (br_scalar)fabs(pVelocity->v[0]);
    abs_z = (br_scalar)fabs(pVelocity->v[2]);
    if (abs_x > abs_z) {
        if (pVelocity->v[0] < gFloat_00589b64) {
            PratcamEvent(offset + 16);
        } else {
            PratcamEvent(offset + 15);
        }
    } else {
        if (pVelocity->v[2] < gFloat_00589b64) {
            PratcamEvent(offset + 13);
        } else {
            PratcamEvent(offset + 14);
        }
    }
}

// DamageSystems

// GetDirection

// FUNCTION: CARMA2_HW 0x00440210
void C2_HOOK_FASTCALL SetSmokeLastDamageLevel(tCar_spec* pCar) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(pCar->damage_units); i++) {
        pCar->damage_units[i].smoke_last_level = pCar->damage_units[i].damage_level;
    }
}


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
extern unsigned char gSmoke_part_table[12];

// FUNCTION: CARMA2_HW 0x00440230
void C2_HOOK_FASTCALL SortOutSmoke(tCar_spec* pCar) {
    int iVar8;
    unsigned int uVar6;
    tDamage_unit* piVar7;
    tDamage_unit* piVar5;
    int iVar4;
    int bVar3;
    int iVar2;
    int iVar1;

    iVar8 = 0;
    bVar3 = 0;
    if (pCar != NULL && pCar->driver > 5) {
        piVar5 = &pCar->damage_units[0];
        piVar7 = piVar5;
        do {
            uVar6 = gSmoke_part_table[iVar8];
            if (uVar6 != 0) {
                iVar1 = piVar7->damage_level;
                iVar4 = (99 - iVar1) / (int)uVar6;
                if (iVar4 < 3) {
                    bVar3 = 1;
                }
                iVar2 = piVar7->smoke_last_level;
                if (iVar1 != iVar2 && uVar6 != 0 && iVar2 < iVar1 && uVar6 != 0 && iVar4 != (99 - iVar2) / (int)uVar6 && iVar4 < 3) {
                    ConditionalSmokeColumn(pCar, iVar8, iVar4);
                }
            }
            iVar8 = iVar8 + 1;
            piVar7 = piVar7 + 1;
        } while (iVar8 < 0xc);
        if (!bVar3 && (iVar8 = IsCarSmoking(pCar), iVar8 != 0)) {
            StopCarSmoking(pCar);
        }
        iVar8 = 0xc;
        do {
            piVar5->smoke_last_level = piVar5->damage_level;
            piVar5 = piVar5 + 1;
            iVar8 = iVar8 - 1;
        } while (iVar8 != 0);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// GLOBAL: CARMA2_HW 0x00590020
float gWobble_spam_y[8] = { 0.f, -0.15f, 0.4f, 0.15f, -0.4f, 0.25f, 0.f, -0.25f };

// GLOBAL: CARMA2_HW 0x00590040
float gWobble_spam_z[8] = { 0.4f, -0.25f, 0.f, 0.25f, 0.f, 0.15f, -0.4f, -0.15f };

// GLOBAL: CARMA2_HW 0x00590060
float gWheel_circ_to_width = 0.16f;

// FUNCTION: CARMA2_HW 0x00440350
void C2_HOOK_FASTCALL DoWheelDamage(void) {
    extern tCar_spec* gActive_car_list[139];
    extern br_scalar gFloat_00589b64;
    int i;

    if (gAction_replay_mode && ARReplayIsReallyPaused()) {
        return;
    }

    for (i = 0; i < gNum_active_cars; i++) {
        tCar_spec* car;

        car = gActive_car_list[i];
        if ((car != NULL && car->driver > 5) && !(car->car_crush_spec != NULL && car->car_crush_spec->field_0x144)) {
            int j;

            for (j = 0; j < 4; j++) {
                int damage;
                br_scalar wheel_circum;
                br_scalar z_amount;
                br_scalar y_amount;

                if (car->wheel_actors[j] == NULL) {
                    continue;
                }
                damage = car->damage_units[8 + j].damage_level;
                if (damage <= 30 || gRace_finished) {
                    car->wheel_dam_offset[j] = 0.f;
                    continue;
                }
                if (PointOutOfSight(&car->pos, 32.f)) {
                    break;
                }
                y_amount = (damage - 30) * gWobble_spam_y[damage & 7];
                z_amount = (damage - 30) * gWobble_spam_z[damage & 7];
                BrMatrix34PreRotateY(&car->wheel_actors[j]->t.t.mat, BrDegreeToAngle(y_amount < gFloat_00589b64 ? y_amount + 360.f : y_amount));
                BrMatrix34PreRotateZ(&car->wheel_actors[j]->t.t.mat, BrDegreeToAngle(z_amount < gFloat_00589b64 ? z_amount + 360.f : z_amount));
                if (j < 2 && car->wheel_actors[4 + j] != NULL) {
                    BrMatrix34PreRotateY(&car->wheel_actors[4 + j]->t.t.mat, BrDegreeToAngle(y_amount < gFloat_00589b64 ? y_amount + 360.f : y_amount));
                    BrMatrix34PreRotateZ(&car->wheel_actors[4 + j]->t.t.mat, BrDegreeToAngle(z_amount < gFloat_00589b64 ? z_amount + 360.f : z_amount));
                }
                switch (j) {
                case 0:
                    if (car->driven_wheels_spin_ref_1 >= 0) {
                        wheel_circum = car->driven_wheels_circum;
                    } else {
                        wheel_circum = car->non_driven_wheels_circum;
                    }
                    break;
                case 1:
                    if (car->driven_wheels_spin_ref_2 >= 0) {
                        wheel_circum = car->driven_wheels_circum;
                    } else {
                        wheel_circum = car->non_driven_wheels_circum;
                    }
                    break;
                case 2:
                    if (car->driven_wheels_spin_ref_3 >= 0) {
                        wheel_circum = car->driven_wheels_circum;
                    } else {
                        wheel_circum = car->non_driven_wheels_circum;
                    }
                    break;
                case 3:
                    if (car->driven_wheels_spin_ref_4 >= 0) {
                        wheel_circum = car->driven_wheels_circum;
                    } else {
                        wheel_circum = car->non_driven_wheels_circum;
                    }
                    break;
                }
                if (gNet_mode == eNet_mode_none || car->driver == eDriver_local_human) {
                    br_vector3 temp_vector;
                    br_vector3 wonky_vector;

                    temp_vector.v[1] = 0.f;
                    temp_vector.v[2] = 0.f;
                    temp_vector.v[0] = wheel_circum * gWheel_circ_to_width;
                    BrMatrix34ApplyV(&wonky_vector, &temp_vector, &car->wheel_actors[j]->t.t.mat);
                    car->wheel_dam_offset[j] = fabs(wonky_vector.v[1]);
                }
            }
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
#undef DCE_I
#undef DCE_U
#undef DCE_F
#undef DCE_P


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// FUNCTION: CARMA2_HW 0x00440640
// FUNCTION: CARMA2_SW 0x00440720
void C2_HOOK_FASTCALL CrashEarnings(tCar_spec* pCar1, tCar_spec* pCar2) {

    if (DoCrashEarnings(pCar1, pCar2)) {
        SortOutSmoke(pCar1);
        SortOutSmoke(pCar2);
    }
}



#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
static inline tImpact_location C2_HOOK_FASTCALL CalcModifiedLocation(tCar_spec* pCar) {

    if (pCar->last_impact_location == eImpact_left
        || pCar->last_impact_location == eImpact_right
        || pCar->last_impact_location == eImpact_top
        || pCar->last_impact_location == eImpact_bottom) {
        if (pCar->last_col_prop_z < 0.25) {
            return eImpact_front;
        }
        if (pCar->last_col_prop_z > 0.75) {
            return eImpact_back;
        }
    }
    return pCar->last_impact_location;
}

static inline tImpact_location C2_HOOK_FASTCALL GetDirection(const br_vector3* pVelocity) {
    br_scalar mx;
    br_scalar my;
    br_scalar mz;

    mx = (br_scalar)fabs(pVelocity->v[0]);
    my = (br_scalar)fabs(pVelocity->v[1]);
    mz = (br_scalar)fabs(pVelocity->v[2]);
    if (mx > my && mx > mz) {
        if (pVelocity->v[0] < 0.0f) {
            return eImpact_left;
        } else {
            return eImpact_right;
        }
    } else if (my > mx && my > mz) {
        if (pVelocity->v[1] < 0.0f) {
            return eImpact_bottom;
        } else {
            return eImpact_top;
        }
    } else {
        if (pVelocity->v[2] < 0.0f) {
            return eImpact_front;
        } else {
            return eImpact_back;
        }
    }
}

// FUNCTION: CARMA2_HW 0x00440660
// FUNCTION: CARMA2_SW 0x00440740
// FUNCTION: CARMA2_CHEAT 0x00440910
int C2_HOOK_FASTCALL DoCrashEarnings(tCar_spec* pCar1, tCar_spec* pCar2) {
    tCar_spec* culprit;
    tCar_spec* victim;
    int i;
    int net_loop;
    int head_on;
    int bonus_level;
    int credits;
    int impact_in_moving_direction_1;
    int impact_in_moving_direction_2;
    int total_units_of_damage;
    int inherited_damage;
    int dam_acc_1;
    int dam_acc_2;
    int car_1_culpable;
    int car_2_culpable;
    int mutual_culpability;
    int the_time;
    int time;
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#endif
    // GLOBAL: CARMA2_HW 0x0067c3b4
    // GLOBAL: CARMA2_SW 0x00676b28
    // GLOBAL: CARMA2_CHEAT 0x00683c64
    static int last_earn_time;
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
    tImpact_location modified_location_1;
    tImpact_location modified_location_2;
    tImpact_location car_direction_1;
    tImpact_location car_direction_2;
    br_scalar dp;
    br_vector3 car_1_pos;
    br_vector3 car_2_pos;
    tNet_message* message;

#define CAR_IS_DRIVING_INTO_IMPACT(C) ((C) == NULL || (C)->driver < eDriver_net_human \
    || ((C)->pre_car_col_velocity_car_space.v[2] != 0.0f                             \
        && ((C)->pre_car_col_velocity_car_space.v[2] > 0.0f) ^ ((C)->gear > 0)      \
        && ((C)->keys.acc || (C)->joystick.acc > 0x8000)))
#define IS_DETACHED_PART(C) ((C)->driver != eDriver_non_car_unused_slot \
    && ((C)->driver == eDriver_4 || (C)->driver == eDriver_detached_bit || (C)->driver == eDriver_split_car))

    culprit = NULL;
    victim = NULL;
    head_on = 0;
    bonus_level = 1;
    car_1_culpable = 0;
    car_2_culpable = 0;
    mutual_culpability = 0;
    the_time = PDGetTotalTime();
    inherited_damage = 0;
    dam_acc_1 = (int)(pCar1 != NULL && pCar1->driver > eDriver_5 ? pCar1->damage_magnitude_accumulator : 0.0f);
    if (pCar2 != NULL && (pCar2->driver > eDriver_5 ? pCar2->damage_magnitude_accumulator : 0.0f) != 0.0f) {
        dam_acc_2 = 1;
    } else {
        dam_acc_2 = 0;
    }
    if (pCar1 == NULL || pCar1->driver <= eDriver_5) {
        if (pCar2 == NULL || pCar2->driver <= eDriver_5) {
            return 0;
        }
        if (pCar1 != NULL && IS_DETACHED_PART(pCar1)
            && pCar1->field_0xc8 != NULL && pCar1->field_0xc8->driver > eDriver_5 && pCar1->field_0xc8 != pCar2) {
            pCar2->time_last_hit = the_time;
            pCar2->last_hit_by = pCar1->field_0xc8;
        }
        pCar1 = pCar2;
        pCar2 = NULL;
    }
    if (pCar2 != NULL && pCar2->driver <= eDriver_5) {
        if (IS_DETACHED_PART(pCar2)
            && pCar2->field_0xc8 != NULL && pCar1 != NULL && pCar1->driver > eDriver_5
            && pCar2->field_0xc8->driver > eDriver_5 && pCar2->field_0xc8 != pCar1) {
            pCar1->time_last_hit = the_time;
            pCar1->last_hit_by = pCar2->field_0xc8;
        }
        pCar2 = NULL;
    }
    if (!pCar1->pre_car_col_knackered
        && !(pCar2 != NULL && pCar2->pre_car_col_knackered)
        && !(pCar2 != NULL && pCar2->damage_magnitude_accumulator <= 0.00005f && pCar1->damage_magnitude_accumulator <= 0.00005f)) {

        modified_location_1 = CalcModifiedLocation(pCar1);
        car_direction_1 = GetDirection(&pCar1->pre_car_col_velocity_car_space);
        impact_in_moving_direction_1 = modified_location_1 == car_direction_1;
        if (pCar2 != NULL) {
            modified_location_2 = CalcModifiedLocation(pCar2);
            car_direction_2 = GetDirection(&pCar2->pre_car_col_velocity_car_space);
            impact_in_moving_direction_2 = modified_location_2 == car_direction_2;
        }
        if (pCar1 != NULL && pCar1->driver >= eDriver_net_human) {
            if (pCar2 != NULL && impact_in_moving_direction_1 && CAR_IS_DRIVING_INTO_IMPACT(pCar1)) {
                pCar2->time_last_hit = the_time;
                pCar2->last_hit_by = pCar1;
            }
        } else if (pCar2 != NULL && pCar2->driver >= eDriver_net_human && impact_in_moving_direction_2 && CAR_IS_DRIVING_INTO_IMPACT(pCar2)) {
            pCar1->time_last_hit = the_time;
            pCar1->last_hit_by = pCar2;
        }
        if (pCar2 == NULL) {
            if (the_time - pCar1->time_last_hit < 5000) {
                culprit = pCar1->last_hit_by;
                victim = pCar1;
                bonus_level = 1;
                inherited_damage = 1;
            } else {
                return 1;
            }
        } else {
            if (impact_in_moving_direction_1
                && pCar1->pre_car_col_speed * 5.0f > pCar2->pre_car_col_speed
                && pCar1->pre_car_col_speed > 0.0005f
                && CAR_IS_DRIVING_INTO_IMPACT(pCar1)) {
                car_1_culpable = 1;
            }
            if (impact_in_moving_direction_2
                && pCar2->pre_car_col_speed * 5.0f > pCar1->pre_car_col_speed
                && pCar2->pre_car_col_speed > 0.0005f
                && CAR_IS_DRIVING_INTO_IMPACT(pCar2)) {
                car_2_culpable = 1;
            }
            if (gNet_mode != eNet_mode_none && car_1_culpable && car_2_culpable) {
                mutual_culpability = 1;
            } else {
                if (car_2_culpable && pCar2->driver == eDriver_local_human) {
                    car_1_culpable = 0;
                }
                if (car_1_culpable) {
                    culprit = pCar1;
                    victim = pCar2;
                    dp = BrVector3Dot(&pCar2->pre_car_col_direction, &pCar1->pre_car_col_direction);
                    if (modified_location_1 == eImpact_front && modified_location_2 == eImpact_front
                        && pCar1->pre_car_col_speed > 0.001f && pCar2->pre_car_col_speed > 0.001f && dp < -0.7f) {
                        head_on = 1;
                        bonus_level = 2;
                    } else {
                        bonus_level = 1;
                    }
                } else if (car_2_culpable) {
                    culprit = pCar2;
                    victim = pCar1;
                    dp = BrVector3Dot(&pCar2->pre_car_col_direction, &pCar1->pre_car_col_direction);
                    if (modified_location_1 == eImpact_front && modified_location_2 == eImpact_front
                        && pCar1->pre_car_col_speed > 0.001f && pCar2->pre_car_col_speed > 0.001f && dp < -0.7f) {
                        head_on = 1;
                        bonus_level = 2;
                    } else {
                        bonus_level = 1;
                    }
                }
            }
        }
        if (!mutual_culpability && (victim == NULL || culprit == NULL || culprit->driver < eDriver_net_human)) {
            if (pCar2 != NULL && pCar2->last_culprit == pCar1 && the_time - pCar2->time_last_victim < 750) {
                inherited_damage = 1;
                culprit = pCar1;
                victim = pCar2;
            } else if (pCar2 != NULL && pCar1->last_culprit == pCar2 && the_time - pCar1->time_last_victim < 750) {
                inherited_damage = 1;
                culprit = pCar2;
                victim = pCar1;
            } else if (pCar2 == NULL && the_time - pCar1->time_last_victim < 750) {
                inherited_damage = 1;
                culprit = pCar1->last_culprit;
                victim = pCar1;
            }
        }
        if (culprit != NULL && victim != NULL) {
            RecordOpponentTwattageOccurrence(culprit, victim);
            total_units_of_damage = 0;
            for (i = 0; i < (int)REC2_ASIZE(victim->damage_units); i++) {
                if (victim->damage_units[i].last_level < victim->damage_units[i].damage_level) {
                    victim->damage_units[i].damage_level = (int)((victim->damage_units[i].damage_level - victim->damage_units[i].last_level) * 2.0 + victim->damage_units[i].last_level);
                    if (victim->damage_units[i].damage_level >= 99) {
                        victim->damage_units[i].damage_level = 99;
                    }
                    total_units_of_damage += victim->damage_units[i].damage_level - victim->damage_units[i].last_level;
                }
                if (culprit->damage_units[i].last_level < culprit->damage_units[i].damage_level) {
                    culprit->damage_units[i].damage_level = (int)((culprit->damage_units[i].damage_level - culprit->damage_units[i].last_level) * 0.1 + culprit->damage_units[i].last_level);
                    if (culprit->damage_units[i].damage_level < 0) {
                        culprit->damage_units[i].damage_level = 0;
                    }
                }
            }
        }
        for (net_loop = 0; net_loop < (mutual_culpability ? 2 : 1); net_loop++) {
            if (mutual_culpability) {
                if (net_loop) {
                    culprit = pCar1;
                    victim = pCar2;
                } else {
                    culprit = pCar2;
                    victim = pCar1;
                }
            }
            if (culprit != NULL && (culprit->driver == eDriver_local_human || gNet_mode != eNet_mode_none) && victim != NULL) {
                SetKnackeredFlag(victim);
                if (victim->knackered && !victim->pre_car_col_knackered) {
                    victim->pre_car_col_knackered = 1;
                    if (gNet_mode != eNet_mode_none) {
                        message = NetBuildGuaranteedMessage(eNet_message_chunk_type_wasted, 0);
                        message->contents.wasted.victim = NetPlayerFromCar(victim)->ID;
                        if (NetPlayerFromCar(culprit) != NULL) {
                            message->contents.wasted.culprit = NetPlayerFromCar(culprit)->ID;
                        } else {
                            message->contents.wasted.culprit = (tPlayer_ID)-2;
                        }
                        NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, NULL);
                    } else {
                        PratcamEvent(32);
                        DoFancyHeadup(20);
                        credits = 100 * (int)((sqr(0.7 / victim->softness_factor) * gCredits_wasting_car[gProgram_state.skill_level] + 50.0) / 100.0);
                        EarnCredits(credits);
                        AwardTime(gTime_wasting_car[gProgram_state.skill_level]);
                    }
                }
                victim->time_last_hit = the_time;
                victim->last_hit_by = culprit;
                if (!inherited_damage) {
                    victim->time_last_victim = the_time;
                    victim->last_culprit = culprit;
                }
                if ((float)fabs(victim->collision_info->omega.v[0]) > 4.0f
                    || (float)fabs(victim->collision_info->omega.v[1]) > 6.0f
                    || (float)fabs(victim->collision_info->omega.v[2]) > 4.0f) {
                    bonus_level *= 2;
                }
                if (pCar1->number_of_wheels_on_ground == 0) {
                    BrMatrix34ApplyP(&car_1_pos, &pCar1->collision_info->cmpos, &pCar1->collision_info->transform_matrix);
                    car_1_pos.v[1] += 0.15f;
                }
                if (pCar2 != NULL && pCar2->number_of_wheels_on_ground == 0) {
                    BrMatrix34ApplyP(&car_2_pos, &pCar2->collision_info->cmpos, &pCar2->collision_info->transform_matrix);
                    car_2_pos.v[1] += 0.15f;
                }
                total_units_of_damage = (int)(0.7 / victim->softness_factor * total_units_of_damage);
                if (!victim->has_been_stolen && gNet_mode == eNet_mode_none) {
                    credits = 100 * (int)((gCredits_per_unit_car_damage[gProgram_state.skill_level] * (float)total_units_of_damage * MIN(bonus_level, 8) + 50.0f) / 100.0f);
                    if (credits != 0 || victim->knackered) {
                        if (!victim->knackered) {
                            EarnCredits(MIN(credits, 2000));
                            last_earn_time = the_time;
                            time = 5 * (int)((gSeconds_per_unit_car_damage[gProgram_state.skill_level] * (float)total_units_of_damage + 2.5) / 5.0);
                            AwardTime(MIN(time, 90));
                            if (pCar2 != NULL) {
                                if (head_on) {
                                    DoFancyHeadup(19);
                                } else if (bonus_level > 2) {
                                    DoFancyHeadup(3);
                                } else if (bonus_level > 1) {
                                    DoFancyHeadup(2);
                                }
                            }
                        }
                        for (i = 0; i < (int)REC2_ASIZE(victim->damage_units); i++) {
                            victim->damage_units[i].last_level = victim->damage_units[i].damage_level;
                        }
                    }
                }
            }
        }
        pCar1->damage_magnitude_accumulator = 0.0f;
        if (pCar2 != NULL) {
            pCar2->damage_magnitude_accumulator = 0.0f;
        }
    }
#undef CAR_IS_DRIVING_INTO_IMPACT
#undef IS_DETACHED_PART
    if (dam_acc_1 || (pCar2 != NULL && dam_acc_2)) {
        return 1;
    } else {
        return 0;
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// PARTIAL 95.35%: PercentageCarHealth 0x00441350 [regalloc: the 4-term int sum is scheduled D,C,A,B instead of A,B,C,D; body identical]
// FUNCTION: CARMA2_HW 0x00441350
int C2_HOOK_FASTCALL PercentageCarHealth(tCar_spec* pCar) {
    int engine;
    int transmission;
    int driver;
    int wheels;
    int health;

    if (pCar->knackered) {
        return 0;
    }

    wheels = pCar->damage_units[eDamage_lr_wheel].damage_level;
    wheels += pCar->damage_units[eDamage_rr_wheel].damage_level;
    wheels += pCar->damage_units[eDamage_lf_wheel].damage_level;
    wheels += pCar->damage_units[eDamage_rf_wheel].damage_level;
    engine = pCar->damage_units[eDamage_engine].damage_level;
    transmission = pCar->damage_units[eDamage_transmission].damage_level;
    driver = pCar->damage_units[eDamage_driver].damage_level;
    wheels /= 4;

    if (engine <= 75 && transmission <= 75 && driver <= 75 && wheels <= 75) {
        health = 100 - (wheels + driver + transmission + engine) / 4;
        if (health < 25) {
            health = 25;
        }
        return health;
    }
    if (engine > transmission && engine > driver && engine > wheels) {
        return 100 - engine;
    }
    if (transmission > driver && transmission > wheels) {
        return 100 - transmission;
    }
    if (driver > wheels) {
        return 100 - driver;
    }
    return 100 - wheels;
}
