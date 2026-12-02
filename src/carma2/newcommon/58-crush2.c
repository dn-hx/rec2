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
/* The original reads tCar_spec fields by 32-bit byte offset. The offsets are mapped to their members here, since
 * the offsets are different once tCar_spec contains 64-bit pointers. */
#define DCE_MEMBER_0x8(p) ((p)->collision_info)
#define DCE_MEMBER_0xc(p) ((p)->driver)
#define DCE_MEMBER_0xc8(p) ((p)->field_0xc8)
#define DCE_MEMBER_0x1cc(p) ((p)->has_been_stolen)
#define DCE_MEMBER_0x1d4(p) ((p)->knackered)
#define DCE_MEMBER_0x1d8(p) ((p)->pre_car_col_knackered)
#define DCE_MEMBER_0x6f4(p) ((p)->last_impact_location)
#define DCE_MEMBER_0x12d0(p) ((p)->keys)
#define DCE_MEMBER_0x12dc(p) ((p)->joystick.acc)
#define DCE_MEMBER_0x12e8(p) ((p)->number_of_wheels_on_ground)
#define DCE_MEMBER_0x133c(p) ((p)->damage_magnitude_accumulator)
#define DCE_MEMBER_0x135c(p) ((p)->gear)
#define DCE_MEMBER_0x13a4(p) ((p)->pre_car_col_speed)
#define DCE_MEMBER_0x13a8(p) ((p)->pre_car_col_direction.v[0])
#define DCE_MEMBER_0x13ac(p) ((p)->pre_car_col_direction.v[1])
#define DCE_MEMBER_0x13b0(p) ((p)->pre_car_col_direction.v[2])
#define DCE_MEMBER_0x13c0(p) ((p)->pre_car_col_velocity_car_space.v[0])
#define DCE_MEMBER_0x13c4(p) ((p)->pre_car_col_velocity_car_space.v[1])
#define DCE_MEMBER_0x13c8(p) ((p)->pre_car_col_velocity_car_space.v[2])
#define DCE_MEMBER_0x13e0(p) ((p)->field_0x13e0)
#define DCE_MEMBER_0x13e4(p) ((p)->time_last_hit)
#define DCE_MEMBER_0x13e8(p) ((p)->time_last_victim)
#define DCE_MEMBER_0x13ec(p) ((p)->last_hit_by)
#define DCE_MEMBER_0x13f0(p) ((p)->field_0x13f0)
#define DCE_I(p, o) (*(int*)&DCE_MEMBER_##o(p))
#define DCE_U(p, o) (*(tU32*)&DCE_MEMBER_##o(p))
#define DCE_F(p, o) (*(float*)&DCE_MEMBER_##o(p))
#define DCE_P(p, o) (*(tCar_spec**)&DCE_MEMBER_##o(p))

// FUNCTION: CARMA2_HW 0x00440660
// STUB: CARMA2_SW 0x00440740
int C2_HOOK_FASTCALL DoCrashEarnings(tCar_spec* pCar1, tCar_spec* pCar2) {
    tCar_spec* local_5c;
    tCar_spec* local_58;
    tCar_spec* local_54;
    int local_4c;
    int local_34;
    float local_3c;
    int cls3c;
    int iVar11;
    tU32 uVar12;
    int iVar13;
    int iVar15;
    int iVar20;
    int bVar5;
    int bVar6;
    int bVar7;
    int bVar8;
    int bVar9;
    int bVar10;
    int uVar18;
    int iVar_k;
    int damage_dealt;
    int loop_n;
    float fVar1;
    float fVar2;
    float fVar3;
    float fVar4;
    float fVar14;
    br_vector3 local_18;
    br_vector3 local_c;
    tCar_spec* tmp_car;
    tCar_spec* car_ref;
    tPhysics_object* crash_object;

    local_5c = NULL;
    local_58 = NULL;
    bVar10 = 0;
    local_4c = 1;
    bVar8 = 0;
    iVar11 = (int)PDGetTotalTime();
    bVar9 = 0;
    uVar12 = (tU32)(pCar1 != NULL && DCE_I(pCar1, 0xc) > 5 ? DCE_F(pCar1, 0x133c) : 0.0f);
    bVar5 = 0;
    if (pCar2 != NULL) {
        if (DCE_I(pCar2, 0xc) < 6) {
            fVar14 = 0.0f;
        } else {
            fVar14 = DCE_F(pCar2, 0x133c);
        }
        if (fVar14 != 0.0f) {
            bVar5 = 1;
        }
    }
    local_54 = NULL;
    if (pCar1 != NULL) {
        local_54 = pCar2;
    }
    if (pCar1 == NULL || DCE_I(pCar1, 0xc) < 6) {
        if (pCar2 == NULL) {
            return 0;
        }
        if (DCE_I(pCar2, 0xc) < 6) {
            return 0;
        }
        if (pCar1 != NULL) {
            iVar13 = DCE_I(pCar1, 0xc);
            if (iVar13 != 0 && (iVar13 == 4 || iVar13 == 2 || iVar13 == 3)) {
                tmp_car = DCE_P(pCar1, 0xc8);
                if (tmp_car != NULL && DCE_I(tmp_car, 0xc) > 5 && tmp_car != pCar2) {
                    DCE_I(pCar2, 0x13e4) = iVar11;
                    DCE_P(pCar2, 0x13ec) = DCE_P(pCar1, 0xc8);
                }
            }
        }
        local_54 = NULL;
        pCar1 = pCar2;
    }
    if (local_54 != NULL && DCE_I(local_54, 0xc) < 6) {
        iVar13 = DCE_I(local_54, 0xc);
        if (iVar13 != 0 && (iVar13 == 4 || iVar13 == 2 || iVar13 == 3)) {
            tmp_car = DCE_P(local_54, 0xc8);
            if (tmp_car != NULL && pCar1 != NULL && DCE_I(pCar1, 0xc) > 5 && DCE_I(tmp_car, 0xc) > 5 && tmp_car != pCar1) {
                DCE_I(pCar1, 0x13e4) = iVar11;
                DCE_P(pCar1, 0x13ec) = DCE_P(local_54, 0xc8);
            }
        }
        local_54 = NULL;
    }
    if (DCE_I(pCar1, 0x1d8) != 0
        || (local_54 != NULL
            && (DCE_I(local_54, 0x1d8) != 0
                || (DCE_F(local_54, 0x133c) <= 5e-05f && DCE_F(pCar1, 0x133c) <= 5e-05f)))) {
        goto LAB_00441239;
    }
    iVar13 = DCE_I(pCar1, 0x6f4);
    if (iVar13 == 2 || iVar13 == 3 || iVar13 == 0 || iVar13 == 1) {
        if (0.25f <= DCE_F(pCar1, 0x13e0)) {
            iVar20 = 5;
            if (DCE_F(pCar1, 0x13e0) <= 0.75f) {
                iVar20 = iVar13;
            }
        } else {
            iVar20 = 4;
        }
    } else {
        iVar20 = iVar13;
    }
    fVar14 = (float)fabs(DCE_F(pCar1, 0x13c0));
    local_3c = (float)fabs(DCE_F(pCar1, 0x13c4));
    if (fVar14 <= local_3c || fVar14 <= (float)fabs(DCE_F(pCar1, 0x13c8))) {
        if (local_3c <= fVar14 || local_3c <= (float)fabs(DCE_F(pCar1, 0x13c8))) {
            iVar13 = 4;
            if (0.0f <= DCE_F(pCar1, 0x13c8)) {
                iVar13 = 5;
            }
        } else if (0.0f <= DCE_F(pCar1, 0x13c4)) {
            iVar13 = 0;
        } else {
            iVar13 = 1;
        }
    } else if (0.0f <= DCE_F(pCar1, 0x13c0)) {
        iVar13 = 3;
    } else {
        iVar13 = 2;
    }
    uVar18 = (int)uVar12;
    if (local_54 != NULL) {
        cls3c = DCE_I(local_54, 0x6f4);
        if (cls3c == 2 || cls3c == 3 || cls3c == 0 || cls3c == 1) {
            if (0.25f <= DCE_F(local_54, 0x13e0)) {
                if (DCE_F(local_54, 0x13e0) > 0.75f) {
                    cls3c = 5;
                }
            } else {
                cls3c = 4;
            }
        }
        fVar1 = (float)fabs(DCE_F(local_54, 0x13c0));
        fVar14 = (float)fabs(DCE_F(local_54, 0x13c4));
        if (fVar1 <= fVar14 || fVar1 <= (float)fabs(DCE_F(local_54, 0x13c8))) {
            if (fVar14 <= fVar1 || fVar14 <= (float)fabs(DCE_F(local_54, 0x13c8))) {
                iVar_k = 4;
                if (0.0f <= DCE_F(local_54, 0x13c8)) {
                    iVar_k = 5;
                }
                uVar18 = (cls3c == iVar_k);
            } else if (0.0f <= DCE_F(local_54, 0x13c4)) {
                uVar18 = (cls3c == 0);
            } else {
                uVar18 = (cls3c == 1);
            }
        } else if (0.0f <= DCE_F(local_54, 0x13c0)) {
            uVar18 = (cls3c == 3);
        } else {
            uVar18 = (cls3c == 2);
        }
        local_3c = (float)cls3c;
    }
    if (pCar1 == NULL || DCE_I(pCar1, 0xc) < 7) {
        if (local_54 != NULL) {
            if (DCE_I(local_54, 0xc) > 6 && uVar18 != 0 && DCE_F(local_54, 0x13c8) != 0.0f
                && (((0 < DCE_I(local_54, 0x135c)) != (0.0f < DCE_F(local_54, 0x13c8)))
                && ((DCE_U(local_54, 0x12d0) & 0x40000) != 0 || DCE_I(local_54, 0x12dc) > 0x8000))) {
                DCE_P(pCar1, 0x13ec) = local_54;
                DCE_I(pCar1, 0x13e4) = iVar11;
            }
            goto LAB_00440b7b;
        }
LAB_00440b7f:
        if (iVar11 - DCE_I(pCar1, 0x13e4) > 4999) {
            return 1;
        }
        local_5c = DCE_P(pCar1, 0x13ec);
        local_4c = 1;
        bVar9 = 1;
        local_58 = pCar1;
    } else {
        if (local_54 == NULL) {
            goto LAB_00440b7f;
        }
        if (iVar20 == iVar13 && DCE_F(pCar1, 0x13c8) != 0.0f
            && (((0 < DCE_I(pCar1, 0x135c)) != (0.0f < DCE_F(pCar1, 0x13c8)))
            && ((DCE_U(pCar1, 0x12d0) & 0x40000) != 0 || DCE_I(pCar1, 0x12dc) > 0x8000))) {
            DCE_P(local_54, 0x13ec) = pCar1;
            DCE_I(local_54, 0x13e4) = iVar11;
        }
LAB_00440b7b:
        if (local_54 == NULL) {
            goto LAB_00440b7f;
        }
        if (iVar20 != iVar13
            || DCE_F(pCar1, 0x13a4) * 5.0f <= DCE_F(local_54, 0x13a4)
            || DCE_F(pCar1, 0x13a4) <= 0.0005f
            || (pCar1 != NULL && DCE_I(pCar1, 0xc) > 6
                && (DCE_F(pCar1, 0x13c8) == 0.0f
                    || ((0 < DCE_I(pCar1, 0x135c)) == (0.0f < DCE_F(pCar1, 0x13c8)))
                    || ((DCE_U(pCar1, 0x12d0) & 0x40000) == 0 && DCE_I(pCar1, 0x12dc) < 0x8001)))) {
            bVar6 = 0;
        } else {
            bVar6 = 1;
        }
        if (uVar18 == 0
            || DCE_F(local_54, 0x13a4) * 5.0f <= DCE_F(pCar1, 0x13a4)
            || DCE_F(local_54, 0x13a4) <= 0.0005f
            || (DCE_I(local_54, 0xc) > 6
                && (DCE_F(local_54, 0x13c8) == 0.0f
                    || ((0 < DCE_I(local_54, 0x135c)) == (0.0f < DCE_F(local_54, 0x13c8)))
                    || ((DCE_U(local_54, 0x12d0) & 0x40000) == 0 && DCE_I(local_54, 0x12dc) < 0x8001)))) {
            bVar7 = 0;
        } else {
            bVar7 = 1;
        }
        if (gNet_mode == 0 || !bVar6) {
            if (bVar7 && DCE_I(local_54, 0xc) == 8) {
                bVar6 = 0;
            }
LAB_00441274:
            if (bVar6) {
                fVar14 = DCE_F(local_54, 0x13a8);
                fVar1 = DCE_F(pCar1, 0x13a8);
                fVar2 = DCE_F(local_54, 0x13ac);
                fVar3 = DCE_F(pCar1, 0x13ac);
                fVar4 = DCE_F(local_54, 0x13b0);
                local_58 = local_54;
                local_5c = pCar1;
            } else {
                if (!bVar7) {
                    goto LAB_00440d1a;
                }
                fVar14 = DCE_F(local_54, 0x13a8);
                fVar1 = DCE_F(pCar1, 0x13a8);
                fVar2 = DCE_F(local_54, 0x13ac);
                fVar3 = DCE_F(pCar1, 0x13ac);
                fVar4 = DCE_F(local_54, 0x13b0);
                local_5c = local_54;
                local_58 = pCar1;
            }
            if (iVar20 != 4 || cls3c != 4 || DCE_F(pCar1, 0x13a4) <= 0.001f
                || DCE_F(local_54, 0x13a4) <= 0.001f
                || -0.7f <= fVar4 * DCE_F(pCar1, 0x13b0) + fVar3 * fVar2 + fVar1 * fVar14) {
                local_4c = 1;
            } else {
                bVar10 = 1;
                local_4c = 2;
            }
        } else {
            if (!bVar7) {
                goto LAB_00441274;
            }
            bVar8 = 1;
        }
    }
LAB_00440d1a:
    if (!bVar8 && (local_58 == NULL || local_5c == NULL || DCE_I(local_5c, 0xc) < 7)) {
        if (local_54 == NULL || DCE_P(local_54, 0x13f0) != pCar1 || iVar11 - DCE_I(local_54, 0x13e8) > 0x2ed) {
            if (local_54 == NULL) {
                if (iVar11 - DCE_I(pCar1, 0x13e8) > 0x2ed) {
                    goto LAB_00440db7;
                }
                car_ref = DCE_P(pCar1, 0x13f0);
            } else if (DCE_P(pCar1, 0x13f0) != local_54 || iVar11 - DCE_I(pCar1, 0x13e8) > 0x2ed) {
                if (local_54 != NULL) {
                    goto LAB_00440db7;
                }
                if (iVar11 - DCE_I(pCar1, 0x13e8) > 0x2ed) {
                    goto LAB_00440db7;
                }
                car_ref = DCE_P(pCar1, 0x13f0);
            } else {
                car_ref = local_54;
            }
            bVar9 = 1;
            local_5c = car_ref;
            local_58 = pCar1;
        } else {
            bVar9 = 1;
            local_58 = local_54;
            local_5c = pCar1;
        }
    }
LAB_00440db7:
#ifndef REC2_MATCHING
    /* Native builds: a collision object with flags_0x238 == 1 can also be a non-car record (detached part), and last_hit_by can then point at one.
     * Its damage_units lie far past the end of a tNon_car_spec, so the damage loop below would read and write unrelated heap memory.
     * Real cars have a driver kind of 6 (opponent), 7 (net human) or 8 (local human). */
    if (local_5c != NULL && local_58 != NULL && (DCE_I(local_5c, 0xc) < 6 || DCE_I(local_58, 0xc) < 6)) {
        local_5c = NULL;
        local_58 = NULL;
    }
#endif
    if (local_5c != NULL && local_58 != NULL) {
        RecordOpponentTwattageOccurrence(local_5c, local_58);
        /* orig 0x440de0..0x440e78: the victim's new damage is doubled (max 99) and summed, the attacker's cut to 10% */
        damage_dealt = 0;
        for (loop_n = 0; loop_n < 0xc; loop_n++) {
            iVar15 = local_58->damage_units[loop_n].last_level;
            if (iVar15 < local_58->damage_units[loop_n].damage_level) {
                local_58->damage_units[loop_n].damage_level = (int)(iVar15 - (local_58->damage_units[loop_n].damage_level - iVar15) * -2.0);
                if (local_58->damage_units[loop_n].damage_level > 0x62) {
                    local_58->damage_units[loop_n].damage_level = 99;
                }
                damage_dealt += local_58->damage_units[loop_n].damage_level - local_58->damage_units[loop_n].last_level;
            }
            iVar15 = local_5c->damage_units[loop_n].last_level;
            if (iVar15 < local_5c->damage_units[loop_n].damage_level) {
                local_5c->damage_units[loop_n].damage_level = (int)(iVar15 - (local_5c->damage_units[loop_n].damage_level - iVar15) * -0.1);
                if (local_5c->damage_units[loop_n].damage_level < 0) {
                    local_5c->damage_units[loop_n].damage_level = 0;
                }
            }
        }
    }
    local_34 = 0;
    do {
        if (bVar8) {
            if (local_34 == 0) {
                local_5c = local_54;
                local_58 = pCar1;
            } else {
                local_58 = local_54;
                local_5c = pCar1;
            }
        }
#ifndef REC2_MATCHING
        if (local_5c != NULL && local_58 != NULL && (DCE_I(local_5c, 0xc) < 6 || DCE_I(local_58, 0xc) < 6)) {
            local_5c = NULL;
            local_58 = NULL;
        }
#endif
        if (local_5c != NULL && (DCE_I(local_5c, 0xc) == 8 || gNet_mode != 0) && local_58 != NULL) {
            SetKnackeredFlag(local_58);
            if (DCE_I(local_58, 0x1d4) != 0 && DCE_I(local_58, 0x1d8) == 0) {
                DCE_I(local_58, 0x1d8) = 1;
                if (gNet_mode == 0) {
                    /* orig 0x440f95: wasting a car */
                    PratcamEvent(0x20);
                    DoFancyHeadup(0x14);
                    EarnCredits(100 * (int)((sqr(0.7 / local_58->softness_factor) * gCredits_wasting_car[gProgram_state.skill_level] - 50.0) * 0.01));
                    AwardTime(gTime_wasting_car[gProgram_state.skill_level]);
                } else {
                    tNet_message* message;

                    message = NetBuildGuaranteedMessage(0x19, 0);
                    *(tPlayer_ID*)((tU8*)message + 0x1c) = NetPlayerFromCar(local_58)->ID;
                    if (NetPlayerFromCar(local_5c) == NULL) {
                        *(tPlayer_ID*)((tU8*)message + 0x20) = -2;
                    } else {
                        *(tPlayer_ID*)((tU8*)message + 0x20) = NetPlayerFromCar(local_5c)->ID;
                    }
                    NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, 0);
                }
            }
            DCE_I(local_58, 0x13e4) = iVar11;
            DCE_P(local_58, 0x13ec) = local_5c;
            if (!bVar9) {
                DCE_I(local_58, 0x13e8) = iVar11;
                DCE_P(local_58, 0x13f0) = local_5c;
            }
            crash_object = local_58->collision_info;
            if (4.0f < (float)fabs(crash_object->omega.v[0]) || 6.0f < (float)fabs(crash_object->omega.v[1])
                || 4.0f < (float)fabs(crash_object->omega.v[2])) {
                local_4c = local_4c * 2;
            }
            if (DCE_I(pCar1, 0x12e8) == 0) {
                BrMatrix34ApplyP(&local_18, &pCar1->collision_info->cmpos,
                                 &pCar1->collision_info->transform_matrix);
                local_18.v[1] = local_18.v[1] + 0.15f;
            }
            if (local_54 != NULL && DCE_I(local_54, 0x12e8) == 0) {
                BrMatrix34ApplyP(&local_c, &local_54->collision_info->cmpos,
                                 &local_54->collision_info->transform_matrix);
                local_c.v[1] = local_c.v[1] + 0.15f;
            }
            /* orig 0x4410e2..0x4411ef: credits and time for the damage dealt */
            damage_dealt = (int)(0.7 / local_58->softness_factor * damage_dealt);
            if (DCE_I(local_58, 0x1cc) == 0 && gNet_mode == 0) {
                int multiplier;
                float damage_f;

                multiplier = local_4c;
                if (multiplier > 8) {
                    multiplier = 8;
                }
                damage_f = (float)damage_dealt;
                iVar13 = 100 * (int)((gCredits_per_unit_car_damage[gProgram_state.skill_level] * damage_f * multiplier - 50.f) * 0.01f);
                if (iVar13 != 0 || DCE_I(local_58, 0x1d4) != 0) {
                    if (DCE_I(local_58, 0x1d4) == 0) {
                        if (iVar13 >= 2000) {
                            iVar13 = 2000;
                        }
                        EarnCredits(iVar13);
                        gLast_credit_award_time = iVar11;
                        iVar13 = 5 * (int)((gSeconds_per_unit_car_damage[gProgram_state.skill_level] * damage_f - 2.5) * 0.2);
                        if (iVar13 >= 90) {
                            iVar13 = 90;
                        }
                        AwardTime(iVar13);
                        if (local_54 != NULL) {
                            if (bVar10) {
                                DoFancyHeadup(0x13);
                            } else if (local_4c > 2) {
                                DoFancyHeadup(3);
                            } else if (local_4c > 1) {
                                DoFancyHeadup(2);
                            }
                        }
                    }
                    for (loop_n = 0; loop_n < 0xc; loop_n++) {
                        local_58->damage_units[loop_n].last_level = local_58->damage_units[loop_n].damage_level;
                    }
                }
            }
        }
        local_34 = local_34 + 1;
    } while (local_34 < bVar8 + 1);
#ifndef REC2_MATCHING
    /* the damage accumulator only exists in real cars; a non-car record is much smaller than the offset */
    if (pCar1 != NULL && DCE_I(pCar1, 0xc) >= 6) {
        DCE_I(pCar1, 0x133c) = 0;
    }
    if (local_54 != NULL && DCE_I(local_54, 0xc) >= 6) {
        DCE_I(local_54, 0x133c) = 0;
    }
#else
    DCE_I(pCar1, 0x133c) = 0;
    if (local_54 != NULL) {
        DCE_I(local_54, 0x133c) = 0;
    }
#endif
LAB_00441239:
    if (uVar12 == 0 && (local_54 == NULL || !bVar5)) {
        return 0;
    }
    return 1;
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
