#include "16-graphics1.h"

#include "02-init.h"
#include "15-displays.h"
#include "19-font.h"
#include "41-utility.h"
#include "52-errors.h"
#include "63-loading3.h"
#include "brender/brender.h"
#include "globvars.h"
#include "platform.h"
#include "rec2_types.h"
#include "rec2_macros.h"
#include "00-car.h"
#include "18-graphics2.h"
#include "33-depth.h"
#include "34-finteray.h"
#include "39-oil.h"
#include "49-physics.h"
#include "67-lighting.h"
#include "62-graphics3.h"

#define SHADOW_D_IGNORE_FLAG 10000.f


#include <string.h>
#include <time.h>
#include <math.h>
#include "06-apo.h"
#include "07-structur.h"
#include "25-grafdata.h"
#include "27-powerup.h"
#include "28-world3.h"
#include "30-opponent.h"
#include "32-spark.h"
#include "53-controls.h"
#include "59-camera.h"
#include "61-pedestrn.h"
#include "64-movie.h"
#include "66-tintedpoly.h"
#include "globvrpb.h"
#include "22-replay.h"
#include "23-piping.h"

// GLOBAL: CARMA2_HW 0x00703e24
int gWidth;

// GLOBAL: CARMA2_HW 0x00703e20
int gHeight;

// GLOBAL: CARMA2_HW 0x00705060
int gX_offset;

// GLOBAL: CARMA2_HW 0x006baa2c
int gY_offset;

// GLOBAL: CARMA2_HW 0x0068be30
int gBrZb_initialized;

// GLOBAL: CARMA2_HW 0x006a22bc
br_pixelmap* gRear_pixelmap;

// GLOBAL: CARMA2_HW 0x006a22b8
br_pixelmap* gEvalu;

/* explicit initializers keep both blocks adjacent and in address order (InitWobbleStuff loop-end compares) */
// GLOBAL: CARMA2_HW 0x006a22f8
tWobble_spec gWobble_array[5] = { 0 };

/* UNCERTAIN: unreferenced dword */
// GLOBAL: CARMA2_HW 0x006a2348
int gUNK_006a2348 = 0;

// GLOBAL: CARMA2_HW 0x006a234c
float gPrevious_rear_yon = 0.f;

/* UNCERTAIN: unreferenced dwords (0x006a2354 is only seen as gWobble_array loop end) */
// GLOBAL: CARMA2_HW 0x006a2350
int gUNK_006a2350 = 0;

// GLOBAL: CARMA2_HW 0x006a2354
int gUNK_006a2354 = 0;

// GLOBAL: CARMA2_HW 0x006a2358
int gAR_fudge_headups;

/* 65 entries: InitWobbleStuff fills 0..64 inclusive (loop ends at 0x00705184 = gScreen_wobble_y) */
// GLOBAL: CARMA2_HW 0x00705080
float gCosine_array[65] = { 0 };

// GLOBAL: CARMA2_HW 0x00705184
int gScreen_wobble_y = 0;

// GLOBAL: CARMA2_HW 0x00705188
int gScreen_wobble_x = 0;

// GLOBAL: CARMA2_HW 0x0065fdc8
tShadow_level gShadow_level = eShadow_us_only;

// GLOBAL: CARMA2_HW 0x0068be38
int gRender_indent;

// GLOBAL: CARMA2_HW 0x006baa40
tU8 gTemporary_physics_render_buffer[300000];

// GLOBAL: CARMA2_HW 0x006a2448
tClip_details gShadow_clip_planes[8];

// GLOBAL: CARMA2_HW 0x006a23d8
int gFancy_shadow;

// GLOBAL: CARMA2_HW 0x006a27e0
br_material* gShadow_material;

// GLOBAL: CARMA2_HW 0x006a27d0
br_vector3 gShadow_light_ray;

// GLOBAL: CARMA2_HW 0x006a27c0
br_vector3 gShadow_light_z;

// GLOBAL: CARMA2_HW 0x006a27b0
br_vector3 gShadow_light_x;

// GLOBAL: CARMA2_HW 0x006a27e4
br_model* gShadow_model;

// GLOBAL: CARMA2_HW 0x006a2444
br_actor* gShadow_actor;


// GLOBAL: CARMA2_HW 0x006a2488
tSaved_table gSaved_shade_tables[100];

// GLOBAL: CARMA2_HW 0x006a27a8
int gSaved_table_count;

// GLOBAL: CARMA2_HW 0x00703e28
int gHud_actor_storage_size;

// GLOBAL: CARMA2_HW 0x00704e60
br_actor* gHud_actor_storage[128];

// GLOBAL: CARMA2_HW 0x006a22c4
int gNumber_of_lollipops;


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
// FUNCTION: CARMA2_HW 0x004d5d60
void C2_HOOK_FASTCALL RenderElectroBastardRays(br_pixelmap* pRender_screen, br_pixelmap* pDepth_buffer, br_actor* pCamera, br_matrix34* pCamera_to_world, tU32 pTime) {
    extern tProximity_ray gProximity_rays[20];
    extern br_pixelmap* gProx_ray_shade_table;
    extern void C2_HOOK_FASTCALL ARStartPipingSession(tPipe_chunk_type pType);
    extern void C2_HOOK_FASTCALL AREndPipingSession(void);
    extern void C2_HOOK_FASTCALL AddProxRayToPipingSession(int pRay_index, tCar_spec* pCar, tU16 pPed_index, tU32 pTime);
    tU32 the_time;
    int i;
    float seed;
    br_vector3 car_pos;
    br_vector3 ped_pos;
    br_vector3 car_pos_cam;
    br_vector3 ped_pos_cam;
    br_vector3 car_add;
    br_vector3 car_add_c;
    br_vector3 ray;
    br_vector3 r1;
    br_vector3 from_pos;
    br_vector3 to_pos;
    br_model* car_model;
    br_scalar distance;
    br_scalar t;
    int model_updated = 0;
    br_uint_8 b = 0xff;

    the_time = GetTotalTime();
    ARStartPipingSession(0x15);
    for (i = 0; i < (int)REC2_ASIZE(gProximity_rays); i++) {

        if (gProximity_rays[i].start_time == 0) {
            continue;
        }
        if (the_time - gProximity_rays[i].start_time >= 500) {
            gProximity_rays[i].start_time = 0;
            continue;
        }
        if (gNo_2d_effects && !model_updated) {
            BrActorRemove(gLine_actor);
            BrActorAdd(gCamera, gLine_actor);
            gLine_model->vertices[0].red = 0x80;
            gLine_model->vertices[0].grn = 0x80;
            gLine_model->vertices[0].blu = b;
            gLine_model->vertices[1].red = b;
            gLine_model->vertices[1].grn = b;
            gLine_model->vertices[1].blu = b;
            BrModelUpdate(gLine_model, BR_MODU_ALL);
            model_updated = 1;
        }
        AddProxRayToPipingSession(i, gProximity_rays[i].car, gProximity_rays[i].ped - gPedestrian_array, gProximity_rays[i].start_time);
        car_model = gProximity_rays[i].car->car_actor->model;

        BrVector3Set(&car_add_c, 0.f, (car_model->bounds.max.v[1] - car_model->bounds.min.v[1]) / -5.f, 0.f);
        BrMatrix34ApplyV(&car_add, &car_add_c, &gProximity_rays[i].car->car_master_actor->t.t.mat);
        BrVector3Add(&car_pos, &gProximity_rays[i].car->pos, &car_add);
        BrVector3Copy(&ped_pos, &gProximity_rays[i].ped->pos);
        DRMatrix34TApplyP(&car_pos_cam, &car_pos, &gCamera_to_world);
        DRMatrix34TApplyP(&ped_pos_cam, &ped_pos, &gCamera_to_world);

        BrVector3Sub(&r1, &ped_pos_cam, &car_pos_cam);
        distance = BrVector3Length(&r1);
        BrVector3Normalise(&r1, &r1);

        from_pos = car_pos_cam;

        seed = ped_pos.v[0] + ped_pos.v[1] + ped_pos.v[2] + car_pos.v[0] + car_pos.v[1] + car_pos.v[2];
        srand(*(int*)&seed + the_time);

        for (t = 0.f; t < distance; t = t - -0.05f) {
            BrVector3Scale(&ray, &r1, t);
            BrVector3Add(&to_pos, &ray, &car_pos_cam);
            to_pos.v[0] += SRandomPosNeg(.1f);
            to_pos.v[1] += SRandomPosNeg(.1f);
            to_pos.v[2] += SRandomPosNeg(.1f);
            DrawLine3D(&to_pos, &from_pos, pRender_screen, pDepth_buffer, gProx_ray_shade_table);
            t = t - -0.05f;
            from_pos = to_pos;
        }
        DrawLine3D(&ped_pos_cam, &from_pos, pRender_screen, pDepth_buffer, gProx_ray_shade_table);
    }
    AREndPipingSession();
    if (gNo_2d_effects && model_updated) {
        BrActorRemove(gLine_actor);
        BrActorAdd(gDont_render_actor, gLine_actor);
    }
}
#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
// LollipopizeActor

// FUNCTION: CARMA2_HW 0x004e4900
void C2_HOOK_FASTCALL ResetLollipopQueue(void) {
    gNumber_of_lollipops = 0;
}

// GLOBAL: CARMA2_HW 0x006a23e0
br_vector3 gShadow_points[8] = { { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } },
                                 { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } }, { { 0.f, 0.f, 0.f } } };

// GLOBAL: CARMA2_HW 0x00655e00
br_matrix34 gIdentity34 = {
    {
        { 1.0, 0.0, 0.0 },
        { 0.0, 1.0, 0.0 },
        { 0.0, 0.0, 1.0 },
        { 0.0, 0.0, 0.0 },
    }
};

// GLOBAL: CARMA2_HW 0x006a2440
int gShadow_dim_amount;

/* Initialised on purpose: as a COMMON symbol this 0x190-byte array was sorted by size straight
   after gShadow_clip_planes (0x40) and became the symbol reccmp resolves for InitShadow's folded
   loop-end operand (0x4e9a0f), where the original names gSaved_shade_tables. In .data it stops
   taking that .bss slot. */
// GLOBAL: CARMA2_HW 0x006a2128
void* gLollipop_queue[100] = { 0 };

// FUNCTION: CARMA2_HW 0x004e4910
int C2_HOOK_FASTCALL AddToLollipopQueue(void* pItem, int pIndex) {
    extern void* gLollipop_queue[100];

    if (pIndex < 0) {
        if (gNumber_of_lollipops < 100) {
            gLollipop_queue[gNumber_of_lollipops] = pItem;
            gNumber_of_lollipops++;
            return gNumber_of_lollipops - 1;
        }
        return -1;
    }
    gLollipop_queue[pIndex] = pItem;
    return pIndex;
}

// FUNCTION: CARMA2_HW 0x004e4940
void C2_HOOK_FASTCALL SetupDepthBuffer(void) {

    if (gDepth_buffer != NULL) {
        BrPixelmapFree(gDepth_buffer);
        gDepth_buffer = NULL;
    }
    gDepth_buffer = BrPixelmapMatch(gBack_screen, BR_PMMATCH_DEPTH_16);
    if (gDepth_buffer == NULL) {
        FatalError(kFatalError_AllocateZBuffer);
    }
}

// FUNCTION: CARMA2_HW 0x004e4980
void C2_HOOK_FASTCALL SetBRenderScreenAndBuffers(int pX_offset, int pY_offset, int pWidth, int pHeight) {

    PDAllocateScreenAndBack();
    if (pWidth == 0) {
        pWidth = gBack_screen->width;
    }
    if (pHeight == 0) {
        pHeight = gBack_screen->height;
    }
    gRender_screen = DRPixelmapAllocateSub(gBack_screen, (br_uint_16)pX_offset, (br_uint_16)pY_offset, (br_uint_16)pWidth, (br_uint_16)pHeight);
    gWidth = pWidth;
    gX_offset = pX_offset;
    gY_offset = pY_offset;
    gHeight = pHeight;
    if (gGraf_specs[gGraf_spec_index].doubled) {
        gScreen->base_x = (gGraf_specs[gGraf_spec_index].phys_width - 2 * gGraf_specs[gGraf_spec_index].total_width) / 2;
        gScreen->base_y = (gGraf_specs[gGraf_spec_index].phys_height - 2 * gGraf_specs[gGraf_spec_index].total_height) / 2;
    } else {
        gScreen->base_x = (gGraf_specs[gGraf_spec_index].phys_width - gGraf_specs[gGraf_spec_index].total_width) / 2;
        gScreen->base_y = (gGraf_specs[gGraf_spec_index].phys_height - gGraf_specs[gGraf_spec_index].total_height) / 2;
    }

    gScreen->origin_x = 0;
    gScreen->origin_y = 0;
    if (gBack_screen == NULL) {
        FatalError(kFatalError_AllocateOffScreenBuffer);
    }

    SetupDepthBuffer();

    BrZbsBegin(gRender_screen->type, gDepth_buffer->type, gTemporary_physics_render_buffer, sizeof(gTemporary_physics_render_buffer));
    gBrZb_initialized = 1;
    gRear_pixelmap = DRPixelmapAllocate(gScreen->type, 64, 64, NULL, 0);
    BrMapAdd(gRear_pixelmap);
}


extern int gHud_tinted4;

// FUNCTION: CARMA2_HW 0x004e4b40
// FUNCTION: CARMA2_SW 0x004e0ed0
void C2_HOOK_FASTCALL AdjustRenderScreenSize(void) {

    ReinitialiseRenderStuff();
    if (gMap_view == 2) {
        gRender_screen->base_x = gMap_render_x_i;
        gRender_screen->base_y = gMap_render_y_i;
        gRender_screen->width = gMap_render_width_i;
        gRender_screen->height = gMap_render_height_i;
    } else {
        gRender_screen->base_x = gProgram_state.current_render_left;
        gRender_screen->base_y = gProgram_state.current_render_top;
        gRender_screen->height = gProgram_state.current_render_bottom - gProgram_state.current_render_top;
        gRender_screen->width = gProgram_state.current_render_right - gProgram_state.current_render_left;
    }
    if (gRender_screen->width != gRender_screen->row_bytes) {
        gRender_screen->flags &= ~BR_PMF_ROW_WHOLEPIXELS;
    } else {
        gRender_screen->flags |= BR_PMF_ROW_WHOLEPIXELS;
    }
    gRender_screen->origin_x = gRender_screen->width / 2;
    gRender_screen->origin_y = gRender_screen->height / 2;
    gWidth = gRender_screen->width;
    gHeight = gRender_screen->height;
    ReinitialiseForwardCamera();
    SetTintedPolySize(gHud_tinted1, gRender_screen->base_x, gRender_screen->base_y, gRender_screen->width, gRender_screen->height);
    SetTintedPolySize(gHud_tinted2, gRender_screen->base_x, gRender_screen->base_y, gRender_screen->width, gRender_screen->height);
    SetTintedPolySize(gHud_tinted4, gRender_screen->base_x, gRender_screen->base_y, gRender_screen->width, gRender_screen->height);
}


// FUNCTION: CARMA2_HW 0x004e4cd0
void C2_HOOK_FASTCALL ScreenSmaller(void) {

    if (gMap_view != 2) {
        gRender_indent++;
        if (gRender_indent > 8) {
            gRender_indent = 8;
        }
        AdjustRenderScreenSize();
    }
}

// FUNCTION: CARMA2_HW 0x004e4d00
void C2_HOOK_FASTCALL ScreenLarger(void) {

    if (gMap_view != 2) {
        gRender_indent--;
        if (gRender_indent < 0) {
            gRender_indent = 0;
        }
        AdjustRenderScreenSize();
    }
}

// FUNCTION: CARMA2_HW 0x004e4d30
void C2_HOOK_FASTCALL ClearWobbles(void) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(gWobble_array); ++i) {
        gWobble_array[i].time_started = 0;
    }
}

// FUNCTION: CARMA2_HW 0x004e4d50
void C2_HOOK_FASTCALL InitWobbleStuff(void) {
    int i;

    ClearWobbles();
    for (i = 0; i < (int)REC2_ASIZE(gCosine_array); i++) {
        gCosine_array[i] = (float)cos((double)i / 64.0 * 3.141592653589793 / 2.0);
    }

    gEvalu = LoadPixelmap("Evalu01.PIX");
}

// FUNCTION: CARMA2_HW 0x004e4db0
void C2_HOOK_STDCALL NewScreenWobble(double pAmplitude_x, double pAmplitude_y, double pPeriod) {
    int i;
    int index = -1;
    int oldest_time = 0x7fffffff;

    for (i = 0; i < (int)REC2_ASIZE(gWobble_array); ++i) {
        if (gWobble_array[i].time_started == 0) {
            index = i;
            break;
        }
        if (gWobble_array[i].time_started < oldest_time) {
            oldest_time = gWobble_array[i].time_started;
            index = i;
        }
    }
    gWobble_array[index].time_started = (int)GetTotalTime();
    gWobble_array[index].amplitude_x = (float)pAmplitude_x;
    gWobble_array[index].amplitude_y = (float)pAmplitude_y;
    gWobble_array[index].period = (float)pPeriod;
}

// FUNCTION: CARMA2_HW 0x004e4e20
void C2_HOOK_FASTCALL SetScreenWobble(int pX, int pY) {
    gScreen_wobble_x = pX;
    gScreen_wobble_y = pY;
}

// FUNCTION: CARMA2_HW 0x004e4e30
void C2_HOOK_FASTCALL ResetScreenWobble(void) {
    gScreen_wobble_x = 0;
    gScreen_wobble_y = 0;
}

extern int gMirror_on__graphics;
extern br_matrix34 gSheer_mat;
extern tU32 gPalette_fade_time;
extern int gBack_original_origin_x;
extern int gBack_original_origin_y;
extern int gBack_original_base_x;
extern int gBack_original_base_y;

// FUNCTION: CARMA2_HW 0x004e4e40
void C2_HOOK_FASTCALL RenderAFrame(int pDepth_mask_on) {
    int i;
    int x_shift;
    int y_shift;
    int cockpit_on;
    char* old_pixels;
    br_matrix34 old_camera_matrix;
    br_matrix34 old_mirror_cam_matrix;
    tU32 the_time;
    tU32 time_going;
    double angle;
    double mod_angle;
    double cosine_over_angle;

    gRender_screen->pixels = gBack_screen->pixels;
    the_time = GetTotalTime();
    old_pixels = gRender_screen->pixels;
    cockpit_on = gProgram_state.cockpit_on && gProgram_state.cockpit_image_index >= 0 && gMap_view != 2;
    gMirror_on__graphics = gProgram_state.mirror_on && cockpit_on && gProgram_state.which_view == eView_forward;

    StartRenderingHeadups();
    MapStuffBeforeRender();
    if (!gAction_replay_mode) {
        if (gProgram_state.new_view == eView_undefined) {
        gScreen_wobble_x = 0;
        gScreen_wobble_y = 0;
        for (i = 0; i < REC2_ASIZE(gWobble_array); i++) {
            if (gWobble_array[i].time_started != 0) {
                time_going = the_time - gWobble_array[i].time_started;
                if (time_going > 1000) {
                    gWobble_array[i].time_started = 0;
                } else {
                    mod_angle = fmodf(time_going / gWobble_array[i].period, TAU_F);
                    if (mod_angle > 1.5f * PI_F) {
                        cosine_over_angle = gCosine_array[(unsigned int)((TAU_F - mod_angle) / PI_F * 128.f)];
                    } else if (mod_angle > PI_F) {
                        cosine_over_angle = -gCosine_array[(unsigned int)((mod_angle - PI_F) / PI_F * 128.f)];
                    } else if (mod_angle > .5f * PI_F) {
                        cosine_over_angle = -gCosine_array[(unsigned int)((PI_F - mod_angle) / PI_F * 128.f)];
                    } else {
                        cosine_over_angle = gCosine_array[(unsigned int)(mod_angle / PI_F * 128.f)];
                    }
                    angle = cosine_over_angle / (1.f + time_going * .0035f);
                    gScreen_wobble_x += (int)(gWobble_array[i].amplitude_x * angle);
                    gScreen_wobble_y += (int)(gWobble_array[i].amplitude_y * angle);
                }
            }
        }
        if (gScreen_wobble_x > gCurrent_graf_data->cock_margin_x) {
            gScreen_wobble_x = gCurrent_graf_data->cock_margin_x;
        } else if (gScreen_wobble_x < -gCurrent_graf_data->cock_margin_x) {
            gScreen_wobble_x = -gCurrent_graf_data->cock_margin_x;
        }
        if (gScreen_wobble_y > gCurrent_graf_data->cock_margin_y) {
            gScreen_wobble_y = gCurrent_graf_data->cock_margin_y;
        } else if (gScreen_wobble_y < -gCurrent_graf_data->cock_margin_y) {
            gScreen_wobble_y = -gCurrent_graf_data->cock_margin_y;
        }
        PipeSingleScreenWobble(gScreen_wobble_x, gScreen_wobble_y);
        }
    }
    if (cockpit_on) {
        if (-gScreen_wobble_x > gX_offset) {
            x_shift = -gX_offset;
        } else if (gScreen_wobble_x + gX_offset + gRender_screen->width > gBack_screen->width) {
            x_shift = gBack_screen->width - gRender_screen->width - gX_offset;
        } else {
            x_shift = gScreen_wobble_x;
        }
        if (-gScreen_wobble_y > gY_offset) {
            y_shift = -gY_offset;
        } else if (gScreen_wobble_y + gY_offset + gRender_screen->height > gBack_screen->height) {
            y_shift = gBack_screen->height - gRender_screen->height - gY_offset;
        } else {
            y_shift = gScreen_wobble_y;
        }
    } else {
        x_shift = 0;
        y_shift = 0;
    }
    BrMatrix34Copy(&old_camera_matrix, &gCamera->t.t.mat);
    if (gMirror_on__graphics) {
        BrMatrix34Copy(&old_mirror_cam_matrix, &gRearview_camera->t.t.mat);
    }
    if (cockpit_on) {
        gSheer_mat.m[2][1] = y_shift / (float)gRender_screen->height;
        gSheer_mat.m[2][0] = -x_shift / (float)gRender_screen->width;
        BrMatrix34Pre(&gCamera->t.t.mat, &gSheer_mat);
        gCamera->t.t.translate.t.v[0] -= gScreen_wobble_x * 1.5f / gRender_screen->width / WORLD_SCALE;
        gCamera->t.t.translate.t.v[1] += gScreen_wobble_y * 1.5f / gRender_screen->width / WORLD_SCALE;
    }
    gRender_screen->pixels = (char*)gRender_screen->pixels + x_shift + y_shift * gRender_screen->row_bytes;
    if (gRender_indent && gMap_view != 2) {
        BrPixelmapRectangleFill(
                gBack_screen,
                0,
                0,
                gGraf_specs[gGraf_spec_index].total_width,
                gProgram_state.current_render_top,
                0);
        BrPixelmapRectangleFill(
                gBack_screen,
                0,
                gProgram_state.current_render_bottom,
                gGraf_specs[gGraf_spec_index].total_width,
                gGraf_specs[gGraf_spec_index].total_height - gProgram_state.current_render_bottom,
                0);
        BrPixelmapRectangleFill(
                gBack_screen,
                0,
                gProgram_state.current_render_top,
                gProgram_state.current_render_left,
                gProgram_state.current_render_bottom - gProgram_state.current_render_top,
                0);
        BrPixelmapRectangleFill(
                gBack_screen,
                gProgram_state.current_render_right,
                gProgram_state.current_render_top,
                gGraf_specs[gGraf_spec_index].total_width - gProgram_state.current_render_right,
                gProgram_state.current_render_bottom - gProgram_state.current_render_top,
                0);
    }
    gRendering_mirror = 0;
    for (i = 0; i < 1; i++) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        DoACompleteRenderPass(0, &gCamera_to_world, gCamera, gRender_screen, gDepth_buffer);
    }
    gCamera->t.t.mat = old_camera_matrix;
    if (gMirror_on__graphics) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        DoACompleteRenderPass(1, &gRearview_camera_to_world, gRearview_camera, gRearview_screen, gRearview_depth_buffer);
        gRearview_camera->t.t.mat = old_mirror_cam_matrix;
    }
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    RenderTintedPolys();
    Rec2HudOverlayWindow(!gAction_replay_mode);
    if (gMap_view != 2) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        DimAFewBits();
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        DoDamageScreen(the_time);
        if (!gAction_replay_mode || gAR_fudge_headups) {
            DoHeadups(the_time);
        }
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        DoInstruments(the_time);
        if (!gAction_replay_mode || gAR_fudge_headups) {
            DrawPowerups(the_time);
        }
    }
    if (gMap_view != 2 && (!gAction_replay_mode || gAR_fudge_headups)) {
        DoTestHeadup();
        DoPSPowerupHeadups();
    }
    Rec2DrawFps();
    Rec2DrawAutopilot(); /* TEST-AID */
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    MapStuffAfterRender();
    if (gNet_mode != eNet_mode_none) {
        DisplayUserMessage();
    }
    Rec2HudOverlayWindow(0);
    if (gAction_replay_mode) {
        MovieRecordFrame(gBack_screen, gFrame_period);
    }
    if (gAction_replay_mode && !gAR_fudge_headups) {
        DoActionReplayHeadups();
    }
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    StopRenderingHeadups();
    if (gAction_replay_mode) {
        SynchronizeActionReplay();
    } else {
        PipeSingleFrameFinish();
    }
    gRender_screen->pixels = old_pixels;
    if (!gPalette_fade_time || GetRaceTime() > gPalette_fade_time + 500u) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        PDScreenBufferSwap(0);
    }
    if (gAction_replay_mode) {
        DoActionReplayPostSwap();
    }
}

extern int gCount_extra_renders;
extern tExtra_render gExtra_renders[6];

// PARTIAL 97.44%: only the width/row_bytes compare load order (xor/movsx/mov cx) differs
// FUNCTION: CARMA2_HW 0x004e54f0
void C2_HOOK_FASTCALL DoACompleteRenderPass(int pMirror, br_matrix34* pCamera_to_world, br_actor* pCamera, br_pixelmap* pScreen, br_pixelmap* pDepth) {

    int i;
    tExtra_render* pExtra;
    br_matrix34 mat;

    gRendering_mirror = pMirror;
    if (pMirror != 0 && gPrevious_rear_yon != ((br_camera*)pCamera->type_data)->yon_z) {
        gPrevious_rear_yon = ((br_camera*)pCamera->type_data)->yon_z;
        MungeRearviewSky();
    }
    if (gRendering_mirror == 0) {
        gRear_pixelmap->base_x = 0;
        gRear_pixelmap->base_y = 0;
        i = 0;
        if (gCount_extra_renders > 0) {
            pExtra = gExtra_renders;
            do {
                gRear_pixelmap->origin_x = pExtra->material->colour_map->width / 2;
                gRear_pixelmap->origin_y = pExtra->material->colour_map->height / 2;
                gRear_pixelmap->width = pExtra->material->colour_map->width;
                gRear_pixelmap->height = pExtra->material->colour_map->height;
                if (gRear_pixelmap->row_bytes != gRear_pixelmap->width) {
                    gRear_pixelmap->flags &= ~BR_PMF_ROW_WHOLEPIXELS;
                } else {
                    gRear_pixelmap->flags |= BR_PMF_ROW_WHOLEPIXELS;
                }
                BrActorToActorMatrix34_2(&mat, pExtra->actor, gUniverse_actor);
                DoARenderPass(&mat, pExtra->actor, gRear_pixelmap, gDepth_buffer, 1.f, 0, 0, 0);
                DRPixelmapCopyMapBlack(pExtra->material->colour_map, gRear_pixelmap);
                BrMaterialUpdate(pExtra->material, 8);
                i++;
                pExtra++;
            } while (i < gCount_extra_renders);
        }
    }
    DoARenderPass(pCamera_to_world, pCamera, pScreen, pDepth, 1.f, pMirror == 0, pMirror == 0, pMirror == 0);
    gRendering_mirror = 0;
}

// CalculateWobblitude

// ProcessNonTrackActors

// ConditionallyFillWithSky

// FoxyStuff

extern tSpecial_volume* gLast_camera_special_volume;

#ifndef REC2_MATCHING
extern br_actor* gRec2_tracked_actors[128];
extern int gRec2_tracked_hits[128];
extern int gRec2_tracked_count;
extern int gRec2_tracked_tris[128];
extern int gRec2_tracked_bad[128];
extern float gRec2_track_mm[128][6];
static int gRec2_track_player_first;
static int gRec2_track_player_count;

static int Rec2TraceWheels(void) {
    static int mode = -1;

    if (mode < 0) {
        const char* text = getenv("REC2_TRACE_WHEELS");

        mode = (text != NULL) ? atoi(text) : 0;
    }
    return mode;
}

static void Rec2TraceWheelsBegin(void) {
    int i;
    int j;

    gRec2_tracked_count = 0;
    if (!Rec2TraceWheels()) {
        return;
    }
    for (i = 0; i < 128; i++) {
        gRec2_track_mm[i][0] = 1.f;
        gRec2_track_mm[i][1] = 0.f;
    }
    for (i = 0; i < gNum_active_cars && gRec2_tracked_count < 120; i++) {
        tCar_spec* car = gActive_car_list[i];

        if (car == NULL) {
            continue;
        }
        for (j = 0; j < 6 && gRec2_tracked_count < 128; j++) {
            if (car->wheel_actors[j] != NULL) {
                gRec2_tracked_actors[gRec2_tracked_count] = car->wheel_actors[j];
                gRec2_tracked_hits[gRec2_tracked_count] = 0;
                gRec2_tracked_tris[gRec2_tracked_count] = 0;
                gRec2_tracked_bad[gRec2_tracked_count] = 0;
                gRec2_tracked_count += 1;
            }
        }
    }
    if (Rec2TraceWheels() >= 4) {
        br_actor* stack[64];
        int sp = 0;

        gRec2_track_player_first = gRec2_tracked_count;
        stack[sp++] = gProgram_state.current_car.car_master_actor;
        while (sp > 0 && gRec2_tracked_count < 128) {
            br_actor* a = stack[--sp];
            br_actor* c;
            int dup = 0;

            for (j = 0; j < gRec2_tracked_count; j++) {
                dup |= (gRec2_tracked_actors[j] == a);
            }
            if (!dup) {
                gRec2_tracked_actors[gRec2_tracked_count] = a;
                gRec2_tracked_hits[gRec2_tracked_count] = 0;
                gRec2_tracked_tris[gRec2_tracked_count] = 0;
                gRec2_tracked_bad[gRec2_tracked_count] = 0;
                gRec2_tracked_count += 1;
            }
            for (c = a->children; c != NULL && sp < 64; c = c->next) {
                stack[sp++] = c;
            }
        }
        gRec2_track_player_count = gRec2_tracked_count - gRec2_track_player_first;
    }
}

static void Rec2TraceWheelsEnd(void) {
    static int pass = 0;
    int i;
    int j;
    int n = 0;
    int k = 0;

    if (!Rec2TraceWheels()) {
        return;
    }
    pass += 1;
    for (i = 0; i < gNum_active_cars; i++) {
        tCar_spec* car = gActive_car_list[i];
        int hits[6];
        int tris[6];
        int bad[6];
        int shown = 0;

        if (car == NULL) {
            continue;
        }
        for (j = 0; j < 6; j++) {
            hits[j] = -1;
            tris[j] = -1;
            bad[j] = 0;
            if (car->wheel_actors[j] != NULL) {
                tris[j] = gRec2_tracked_tris[k];
                bad[j] = gRec2_tracked_bad[k];
                if (bad[j] != 0) { shown = 1; }
                hits[j] = gRec2_tracked_hits[k++];
                if ((hits[j] == 0 || tris[j] == 0) && car->car_master_actor->render_style != BR_RSTYLE_NONE && car->wheel_actors[j]->render_style != BR_RSTYLE_NONE) {
                    shown = 1;
                }
            }
        }
        n += 1;
        if (car == &gProgram_state.current_car && Rec2TraceWheels() >= 3) {
            struct timespec ts = { 0, 0 };

#ifndef _WIN32
            clock_gettime(CLOCK_MONOTONIC, &ts);
#endif
            fprintf(stderr, "PLAYERWHEELS t=%ld.%03ld pass=%d", (long)ts.tv_sec, ts.tv_nsec / 1000000, pass);
            for (j = 0; j < 4; j++) {
                if (car->wheel_actors[j] != NULL) {
                    br_matrix34* m = &car->wheel_actors[j]->t.t.mat;

                    fprintf(stderr, " w%d[hit=%d tri=%d pos=%.2f,%.2f,%.2f r0=%.2f,%.2f,%.2f]", j, hits[j], tris[j], m->m[3][0], m->m[3][1], m->m[3][2], m->m[0][0], m->m[0][1], m->m[0][2]);
                }
            }
            fprintf(stderr, "\n");
        }
        if (shown || Rec2TraceWheels() >= 2) {
            fprintf(stderr, "WHEELS pass=%d car=%d%s master_style=%d hits=%d,%d,%d,%d tris=%d,%d,%d,%d bad=%d,%d,%d,%d wstyle=%d,%d,%d,%d%s\n", pass, i,
                car == &gProgram_state.current_car ? "(player)" : "", (int)car->car_master_actor->render_style,
                hits[0], hits[1], hits[2], hits[3], tris[0], tris[1], tris[2], tris[3], bad[0], bad[1], bad[2], bad[3],
                car->wheel_actors[0] ? (int)car->wheel_actors[0]->render_style : -1, car->wheel_actors[1] ? (int)car->wheel_actors[1]->render_style : -1,
                car->wheel_actors[2] ? (int)car->wheel_actors[2]->render_style : -1, car->wheel_actors[3] ? (int)car->wheel_actors[3]->render_style : -1,
                shown ? " MISSING" : "");
        }
    }
    if (Rec2TraceWheels() >= 4 && pass % 20 == 0) {
        struct timespec ts = { 0, 0 };

#ifndef _WIN32
        clock_gettime(CLOCK_MONOTONIC, &ts);
#endif
        for (i = 0; i < gRec2_tracked_count; i++) {
            br_actor* a = gRec2_tracked_actors[i];
            int w = -1;

            for (j = 0; j < 4; j++) {
                if (gProgram_state.current_car.wheel_actors[j] == a) {
                    w = j;
                }
            }
            if (w >= 0 || (i >= gRec2_track_player_first && i < gRec2_track_player_first + gRec2_track_player_count && gRec2_tracked_tris[i] > 0)) {
                {
                br_matrix34* wm = &a->t.t.mat;
                fprintf(stderr, "MAT type=%d rows=%.4f,%.4f,%.4f ", (int)a->t.type,
                    sqrtf(wm->m[0][0] * wm->m[0][0] + wm->m[0][1] * wm->m[0][1] + wm->m[0][2] * wm->m[0][2]),
                    sqrtf(wm->m[1][0] * wm->m[1][0] + wm->m[1][1] * wm->m[1][1] + wm->m[1][2] * wm->m[1][2]),
                    sqrtf(wm->m[2][0] * wm->m[2][0] + wm->m[2][1] * wm->m[2][1] + wm->m[2][2] * wm->m[2][2]));
            }
            fprintf(stderr, "PTREE t=%ld.%03ld pass=%d model=%s/%d/%p %s%s hits=%d tris=%d x[%.0f..%.0f] y[%.0f..%.0f] z[%.5f..%.5f]\n", (long)ts.tv_sec, ts.tv_nsec / 1000000, pass,
                    a->model && a->model->identifier ? a->model->identifier : "-", a->model ? (int)a->model->nfaces : -1, (void*)a->model,
                    a->identifier ? a->identifier : "?", w >= 0 ? " (wheel)" : "", gRec2_tracked_hits[i], gRec2_tracked_tris[i],
                    gRec2_track_mm[i][0], gRec2_track_mm[i][1], gRec2_track_mm[i][2], gRec2_track_mm[i][3], gRec2_track_mm[i][4], gRec2_track_mm[i][5]);
            }
        }
    }
    gRec2_tracked_count = 0;
}
#else
#define Rec2TraceWheelsBegin() ((void)0)
#define Rec2TraceWheelsEnd() ((void)0)
#endif


// FUNCTION: CARMA2_HW 0x004e5680
void C2_HOOK_FASTCALL DoARenderPass(br_matrix34* pMat34, br_actor* pCamera, br_pixelmap* pColour, br_pixelmap* pDepth, float pYon_factor, int pShadows, int pEffects, int pEffects_extra) {
    br_camera* camera_data = (br_camera*)pCamera->type_data;
    int bgnd_col;
    br_pixelmap* sky_pixelmap;
    tCar_spec* fox_car;
    int j;
    int i;
    int count;
    br_scalar original_yon = camera_data->yon_z;

    camera_data->yon_z *= pYon_factor;
    BrPixelmapFill(pDepth, 0xffffffff);
    Rec2TraceWheelsBegin();
    if (!gAFE) {
        count = 0;
        if (gNet_mode != eNet_mode_none && (gCurrent_net_game->type == eNet_game_type_6 || gCurrent_net_game->type == eNet_game_type_foxy)) {
            BrZbsSceneRenderBegin(gUniverse_actor, pCamera, pColour, pDepth);
            for (i = 0; i < gNumber_of_net_players; i++) {
                tNet_game_player_info* net_player = &gNet_players[i];
                if ((net_player->field_0x80 || i == gIt_or_fox) && !IsCarCloaked(net_player->car)) {
                    fox_car = net_player->car;
                    if (fox_car->car_master_actor->render_style != BR_RSTYLE_NONE) {
                        br_actor** wheel_actors;

                        count += 1;
                        wheel_actors = fox_car->wheel_actors;
                        for (j = 0; j < 6; j++) {
                            if (wheel_actors[j] != NULL) {
                                wheel_actors[j]->render_style = BR_RSTYLE_NONE;
                            }
                        }
                        BrZbsSceneRenderAdd(fox_car->car_master_actor);
                    }
                }
            }
            BrZbsSceneRenderEnd();
            if (count != 0) {
                if (gHud_tinted4 == -1) {
                    gHud_tinted4 = CreateTintedPoly(0, 0, 640, 480, 3, 2, 0, 0);
                }
                TurnTintedPolyOn(gHud_tinted4);
                ProcessTintedPoly(gHud_tinted4);
                RenderTintedPolys();
                TurnTintedPolyOff(gHud_tinted4);
                BrZbsSceneRenderBegin(gUniverse_actor, pCamera, pColour, pDepth);
                for (i = 0; i < gNumber_of_net_players; i++) {
                    tNet_game_player_info* net_player = &gNet_players[i];
                    if (net_player->field_0x80 || i == gIt_or_fox) {
                        fox_car = net_player->car;
                        if (fox_car->car_master_actor->render_style != BR_RSTYLE_NONE) {
                            br_actor** wheel_actors;

                            wheel_actors = fox_car->wheel_actors;
                            for (j = 0; j < 6; j++) {
                                if (wheel_actors[j] != NULL) {
                                    wheel_actors[j]->render_style = BR_RSTYLE_DEFAULT;
                                    BrZbsSceneRenderAdd(wheel_actors[j]);
                                }
                            }
                        }
                    }
                }
                BrZbsSceneRenderEnd();
                fox_car->car_master_actor->render_style = BR_RSTYLE_NONE;
            }
        }
    }
    sky_pixelmap = (pColour->width == gBack_screen->width) ? gBack_screen : pColour;
    if (gProgram_state.current_depth_effect.sky_texture != NULL && (gLast_camera_special_volume == NULL || gLast_camera_special_volume->sky_col <= -1)) {
        (void)Rec2SkyHorizonColour(gProgram_state.current_depth_effect.sky_texture);
        if (Rec2SkyFogWanted() && gProgram_state.current_depth_effect.type != eDepth_effect_none) {
            Rec2SkyFogOn(Rec2GfxEffectColour(&gProgram_state.current_depth_effect), Rec2SkyHorizon());
        }
        BrZbsSceneRenderBegin(gUniverse_actor, pCamera, pColour, pDepth);
        DepthEffectSky(pColour, pDepth, pCamera, pMat34);
        BrZbsSceneRenderEnd();
        Rec2SkyFogOff();
    } else {
        if (gProgram_state.current_depth_effect.type == eDepth_effect_fog || gSwap_depth_effect_type == eDepth_effect_fog) {
            bgnd_col = 0xff;
        } else if (gProgram_state.current_depth_effect.type == eDepth_effect_darkness || gSwap_depth_effect_type == eDepth_effect_darkness) {
            bgnd_col = 0x00;
        } else if (gLast_camera_special_volume != NULL && gLast_camera_special_volume->sky_col >= 0) {
            bgnd_col = gLast_camera_special_volume->sky_col;
        } else {
            bgnd_col = 0x00;
        }
        if (gNet_mode != eNet_mode_none && (gCurrent_net_game->type == eNet_game_type_6 || gCurrent_net_game->type == eNet_game_type_foxy)) {
            SetSkyColour(((tU32*)gRender_palette->pixels)[bgnd_col]);
            BrZbsSceneRenderBegin(gUniverse_actor, pCamera, pColour, pDepth);
            DepthEffectSky(pColour, pDepth, pCamera, pMat34);
            BrZbsSceneRenderEnd();
        } else {
            if (sky_pixelmap->type != BR_PMT_INDEX_8) {
                bgnd_col = PaletteEntry16Bit(gRender_palette, bgnd_col);
                bgnd_col = (bgnd_col << 16) | bgnd_col;
            }
            BrPixelmapFill(sky_pixelmap, bgnd_col);
        }
    }
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    DoSpecialCameraEffect(pCamera, pMat34);
    if (pShadows) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        RenderShadows(gUniverse_actor, &gProgram_state.track_spec, pCamera, pMat34);
    }
    BrZbsSceneRenderBegin(gUniverse_actor, pCamera, pColour, pDepth);
    for (i = 4; i > 0; i--) {
        if (i != 2) {
            BrSetScreenZOffset(i);
            BrZbsSceneRenderAdd(gOther_selfs[i - 1]);
        }
    }
    BrSetScreenZOffset(0);
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    ProcessTrack(gUniverse_actor, &gProgram_state.track_spec, pCamera, pMat34);
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    BrZbsSceneRenderAdd(gNon_track_actor);
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    RenderLimbs();
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    RenderLollipops(pColour, pDepth, pCamera, pMat34);
    if (pEffects) {
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        RenderSparks(pColour, pDepth, pCamera, pMat34, gFrame_period);
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        RenderSmoke(pColour, pDepth, pCamera, pMat34, gFrame_period);
        Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
        RenderElectroBastardRays(pColour, pDepth, pCamera, pMat34, gFrame_period);
    }
    BrZbsSceneRenderEnd();
    Rec2PerfMark(kRec2PerfMark_gfx + __LINE__); /* TEST-AID */
    Rec2TraceWheelsEnd();
    camera_data->yon_z = original_yon;
}

// FUNCTION: CARMA2_HW 0x004e5a70
void C2_HOOK_FASTCALL StartRenderingHeadups(void) {
    CleanPolyFontDanglers();
    gHud_actor_storage_size = 0;
    gRender_poly_text = 0;
}

// FUNCTION: CARMA2_HW 0x004e5ad0
void C2_HOOK_FASTCALL RenderThisHeadup(br_actor* pActor) {
    if (gHud_actor_storage_size >= (int)REC2_ASIZE(gHud_actor_storage)) {
        BrFailure("Not enough HUD actor storage");
    }
    gHud_actor_storage[gHud_actor_storage_size] = pActor;
    gHud_actor_storage_size += 1;
}

// FUNCTION: CARMA2_HW 0x004e5b00
void C2_HOOK_FASTCALL StopRenderingHeadups(void) {
    int original_origin_x;
    int original_origin_y;
    int original_base_x;
    int original_base_y;
    br_actor* actor;
    int i;

    if (gCount_polyfont_glyph_actors != 0) {
        BrActorAdd(gHUD_root, gString_root_actor);
    }
    for (i = 0; i < gHud_actor_storage_size; i++) {
        actor = gHud_actor_storage[i];
        if (actor != NULL && actor->prev == NULL) {
            BrActorAdd(gHUD_root, actor);
        }
    }
    original_origin_x = gRender_screen->origin_x;
    original_origin_y = gRender_screen->origin_y;
    original_base_x = gRender_screen->base_x;
    original_base_y = gRender_screen->base_y;
    gRender_screen->origin_x = 0;
    gRender_screen->origin_y = 0;
    gRender_screen->base_x = 0;
    gRender_screen->base_y = 0;
    BrZbSceneRender(gHUD_root, gHUD_camera, gRender_screen, gDepth_buffer);
    gRender_screen->origin_x = original_origin_x;
    gRender_screen->origin_y = original_origin_y;
    gRender_screen->base_x = original_base_x;
    gRender_screen->base_y = original_base_y;
    if (gString_root_actor->parent != NULL) {
        BrActorRemove(gString_root_actor);
    }
    for (i = 0; i < gHud_actor_storage_size; i++) {
        actor = gHud_actor_storage[i];
        if (actor != NULL && actor->parent != NULL) {
            BrActorRemove(actor);
        }
    }
    gHud_actor_storage_size = 0;
    CleanPolyFontDanglers();
    gRender_poly_text = 1;
}

// FUNCTION: CARMA2_HW 0x004e5c70
void C2_HOOK_FASTCALL CleanPolyFontDanglers(void) {
    int i;

    for (i = 0; i < gCount_polyfont_glyph_actors; i++) {
        br_actor* actor = gPolyfont_glyph_actors[i];
        if (actor->parent != NULL) {
            BrActorRemove(actor);
        }
    }
    gCount_polyfont_glyph_actors = 0;
}

// GLOBAL: CARMA2_HW 0x0065fb20
br_matrix34 gSheer_mat = {
    { { 1.0, 0.0, 0.0 },
      { 0.0, 1.0, 0.0 },
      { 0.0, 0.0, 1.0 },
      { 0.0, 0.0, 0.0 } }
};

// GLOBAL: CARMA2_HW 0x0065fb54
int gHud_tinted4 = -1;

// GLOBAL: CARMA2_HW 0x006a27dc
int gShadow_clip_plane_count;

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif
extern br_actor* gRearview_sky_actor;
extern br_actor* gForward_sky_actor;
extern br_model* gForward_sky_model;
extern br_material* gHorizon_material;
extern br_angle gOld_fov;
extern br_scalar gOld_yon;
extern br_angle gSky_image_width;


// FUNCTION: CARMA2_HW 0x004e74d0
void C2_HOOK_FASTCALL RenderShadows(br_actor* pWorld, tTrack_spec* pTrack_spec, br_actor* pCamera, br_matrix34* pCamera_to_world_transform) {
    int i;
    int cat;
    int car_count;
    tCar_spec* the_car;
    br_scalar distance_factor;
    br_vector3 camera_to_car;

    if (gShadow_level != eShadow_none) {
        for (cat = eVehicle_self; cat <= (gShadow_level == eShadow_everyone ? eVehicle_drone : gShadow_level == eShadow_us_and_opponents ? eVehicle_rozzer : eVehicle_self); cat++) {
            if (cat == eVehicle_self) {
                car_count = 1;
            } else {
                car_count = GetCarCount(cat);
            }
            for (i = 0; i < car_count; i++) {
                if (cat == eVehicle_self) {
                    the_car = &gProgram_state.current_car;
                } else {
                    the_car = GetCarSpec(cat, i);
                }
                if (!the_car->active) {
                    continue;
                }
                if (IsCarCloaked(the_car)) {
                    continue;
                }
                if (!gAction_replay_mode) {
                    BrVector3Sub(&camera_to_car, (br_vector3*)gCamera_to_world.m[3], &the_car->car_master_actor->t.t.translate.t);
                    distance_factor = BrVector3LengthSquared(&camera_to_car);
                    if (distance_factor > 36.0f) {
                        continue;
                    }
                }
                ProcessShadow(the_car, gUniverse_actor, &gProgram_state.track_spec, gCamera, &gCamera_to_world, distance_factor);
            }
        }
        if (gFancy_shadow) {
            for (i = 0; i < gSaved_table_count; i++) {
                gSaved_shade_tables[i].original->height = gSaved_shade_tables[i].copy->height;
                gSaved_shade_tables[i].original->pixels = gSaved_shade_tables[i].copy->pixels;
                BrTableUpdate(gSaved_shade_tables[i].original, BR_TABU_ALL);
            }
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif
void C2_HOOK_FASTCALL TryThisEdge(tCar_spec* pCar, br_vector3* pLight, int pIndex_1, br_scalar pSign_1, int pIndex_2, br_scalar pSign_2, int pPoint_index_1, int pPoint_index_2, br_vector3* pOffset) {
    extern int gShadow_clip_plane_count;
    extern br_vector3 gShadow_points[8];
    br_scalar dot_1;
    br_scalar dot_2;
    br_scalar mult;

    dot_1 = pSign_1 * pLight->v[pIndex_1];
    dot_2 = pSign_2 * pLight->v[pIndex_2];
    mult = dot_1 * dot_2;
    if (mult < 0 || (mult == 0 && (dot_1 > 0 || dot_2 > 0))) {
        if (gShadow_clip_plane_count < 6) {
            MungeClipPlane(pLight, pCar, &gShadow_points[pPoint_index_1], &gShadow_points[pPoint_index_2], pOffset);
        }
    }
}

// FUNCTION: CARMA2_HW 0x004e7650
void C2_HOOK_FASTCALL ProcessShadow(tCar_spec* pCar, br_actor* pWorld, tTrack_spec* pTrack_spec, br_actor* pCamera, br_matrix34* pCamera_to_world_transform, br_scalar pDistance_factor) {
    int i;
    int face_count;
    int oily_count;
    int f_num;
    br_vector3 pos;
    br_vector3 light_ray_car;
    br_vector3 shadow_points_world[8];
    br_vector3 poly_centre;
    br_vector3 car_to_poly;
    br_vector3 ray;
    br_vector3 ray_pos;
    br_vector3 normal;
    br_vector4* clip_normal;
    br_bounds3 bounds;
    br_vector3 center;
    br_scalar oily_size;
    br_scalar highest_underneath;
    br_scalar shadow_scaling_factor;
    br_scalar first_poly_below;
    br_scalar distance;
    br_scalar ray_length;
    tBounds kev_bounds;
    tFace_ref the_list[100];
    tFace_ref* face_ref;
    tFace_ref* list_ptr;
    br_actor* oily_actor;
    br_material* material;
    br_vertex verts[48];
    br_face faces[16];
    tUser_crush_data* user_crush_data;
    br_model* car_crush_model;
    extern br_matrix34 gIdentity34;
    extern int gShadow_dim_amount;
    extern br_vector3 gShadow_points[8];
    extern int gShadow_clip_plane_count;

#if defined(REC2_FIX_BUGS)
    ray_length = 0.f;
#endif

    f_num = 0;
    user_crush_data = pCar->car_model_actor->user;
    car_crush_model = user_crush_data->models[0];
    BrVector3Copy(&bounds.min, &car_crush_model->bounds.min);
    BrVector3Copy(&bounds.max, &car_crush_model->bounds.max);
    BrVector3Set(&gShadow_points[0], bounds.max.v[0], bounds.max.v[1], bounds.max.v[2]);
    BrVector3Set(&gShadow_points[1], bounds.max.v[0], bounds.max.v[1], bounds.min.v[2]);
    BrVector3Set(&gShadow_points[2], bounds.min.v[0], bounds.max.v[1], bounds.min.v[2]);
    BrVector3Set(&gShadow_points[3], bounds.min.v[0], bounds.max.v[1], bounds.max.v[2]);
    BrVector3Set(&gShadow_points[4], bounds.max.v[0], bounds.min.v[1], bounds.max.v[2]);
    BrVector3Set(&gShadow_points[5], bounds.max.v[0], bounds.min.v[1], bounds.min.v[2]);
    BrVector3Set(&gShadow_points[6], bounds.min.v[0], bounds.min.v[1], bounds.min.v[2]);
    BrVector3Set(&gShadow_points[7], bounds.min.v[0], bounds.min.v[1], bounds.max.v[2]);
    gShadow_clip_plane_count = 0;
    BrMatrix34TApplyV(&light_ray_car, &gShadow_light_ray, &pCar->car_master_actor->t.t.mat);
    Vector3Average(&center, &bounds.max, &bounds.min);
    TryThisEdge(pCar, &light_ray_car, 2,  1.f, 1,  1.f, 0, 3, &center);
    TryThisEdge(pCar, &light_ray_car, 2, -1.f, 1,  1.f, 1, 2, &center);
    TryThisEdge(pCar, &light_ray_car, 2, -1.f, 1, -1.f, 6, 5, &center);
    TryThisEdge(pCar, &light_ray_car, 2,  1.f, 1, -1.f, 7, 4, &center);
    TryThisEdge(pCar, &light_ray_car, 0,  1.f, 1,  1.f, 1, 0, &center);
    TryThisEdge(pCar, &light_ray_car, 0, -1.f, 1,  1.f, 2, 3, &center);
    TryThisEdge(pCar, &light_ray_car, 0, -1.f, 1, -1.f, 7, 6, &center);
    TryThisEdge(pCar, &light_ray_car, 0,  1.f, 1, -1.f, 4, 5, &center);
    TryThisEdge(pCar, &light_ray_car, 0,  1.f, 2,  1.f, 4, 0, &center);
    TryThisEdge(pCar, &light_ray_car, 0, -1.f, 2,  1.f, 3, 7, &center);
    TryThisEdge(pCar, &light_ray_car, 0, -1.f, 2, -1.f, 2, 6, &center);
    TryThisEdge(pCar, &light_ray_car, 0,  1.f, 2, -1.f, 5, 1, &center);

    for (i = 0; i < gShadow_clip_plane_count; ++i) {
        BrClipPlaneEnable(gShadow_clip_planes[i].clip);
    }

    face_count = 0;
    if (!gAction_replay_mode && pCar->number_of_wheels_on_ground > 2) {
        face_count = GetPrecalculatedFacesUnderCar(pCar, &face_ref);
    }
    if (face_count != 0) {
        highest_underneath = 0.0;
    } else {
        BrVector3Set(&kev_bounds.original_bounds.min,  1000.f,  1000.f,  1000.f);
        BrVector3Set(&kev_bounds.original_bounds.max, -1000.f, -1000.f, -1000.f);
        for (i = 0; i < REC2_ASIZE(shadow_points_world); i++) {
            BrMatrix34ApplyP(&shadow_points_world[i], &gShadow_points[i], &pCar->car_master_actor->t.t.mat);
            if (shadow_points_world[i].v[0] < kev_bounds.original_bounds.min.v[0]) {
                kev_bounds.original_bounds.min.v[0] = shadow_points_world[i].v[0];
            } else if (shadow_points_world[i].v[0] > kev_bounds.original_bounds.max.v[0]) {
                kev_bounds.original_bounds.max.v[0] = shadow_points_world[i].v[0];
            }
            if (shadow_points_world[i].v[1] < kev_bounds.original_bounds.min.v[1]) {
                kev_bounds.original_bounds.min.v[1] = shadow_points_world[i].v[1];
            } else if (shadow_points_world[i].v[1] > kev_bounds.original_bounds.max.v[1]) {
                kev_bounds.original_bounds.max.v[1] = shadow_points_world[i].v[1];
            }
            if (shadow_points_world[i].v[2] < kev_bounds.original_bounds.min.v[2]) {
                kev_bounds.original_bounds.min.v[2] = shadow_points_world[i].v[2];
            } else if (shadow_points_world[i].v[2] > kev_bounds.original_bounds.max.v[2]) {
                kev_bounds.original_bounds.max.v[2] = shadow_points_world[i].v[2];
            }
        }
        kev_bounds.original_bounds.min.v[1] -= 4.4f;
        kev_bounds.mat = &gIdentity34;
        face_count = FindFacesInBox(&kev_bounds, the_list, REC2_ASIZE(the_list), NULL);
        face_ref = the_list;
        highest_underneath = 1000.f;
        ray_length = kev_bounds.original_bounds.max.v[1] - kev_bounds.original_bounds.min.v[1];
        BrVector3Set(&ray, 0.f, -ray_length, 0.f);
        BrVector3Copy(&ray_pos, &pCar->car_master_actor->t.t.translate.t);
        ray_pos.v[1] = kev_bounds.original_bounds.max.v[1];
    }
    if (face_count != 0) {
        first_poly_below = -1000.0;
        for (i = 0; i < face_count; i++) {
            list_ptr = &face_ref[i];

            if (list_ptr->normal.v[1] >= -0.1 || (list_ptr->material != NULL && (list_ptr->material->flags & BR_MATF_TWO_SIDED))) {
                if (list_ptr->normal.v[1] < 0.0
                        || (list_ptr->material != NULL && list_ptr->material->identifier != NULL && (list_ptr->material->identifier[0] == '!' || list_ptr->material->identifier[0] == '>'))
                        || ((list_ptr->v[0].v[1] > pCar->pos.v[1] || list_ptr->v[1].v[1] > pCar->pos.v[1] || list_ptr->v[2].v[1] > pCar->pos.v[1]) && list_ptr->normal.v[1] < 0.1f)) {
                    list_ptr->d += SHADOW_D_IGNORE_FLAG;
                }
            } else {
                BrVector3Add(&poly_centre, &list_ptr->v[0], &list_ptr->v[1]);
                BrVector3Add(&poly_centre, &poly_centre, &list_ptr->v[2]);
                BrVector3InvScale(&poly_centre, &poly_centre, 3.f);
                if (poly_centre.v[1] > first_poly_below) {
                    BrVector3Sub(&car_to_poly, &poly_centre, &pCar->car_master_actor->t.t.translate.t);

                    if (BrVector3Dot(&list_ptr->normal, &car_to_poly) > 0.0) {
                        first_poly_below = poly_centre.v[1];
                    }
                }
                list_ptr->d += SHADOW_D_IGNORE_FLAG;
            }
        }
        for (i = 0; i < face_count; i++) {
            list_ptr = &face_ref[i];

            if (list_ptr->d < SHADOW_D_IGNORE_FLAG / 2.f) {
                if (list_ptr->v[0].v[1] >= first_poly_below || list_ptr->v[1].v[1] >= first_poly_below || list_ptr->v[2].v[1] >= first_poly_below) {
                    if (gFancy_shadow) {
                        faces[f_num].material = list_ptr->material;
                        if (gShadow_workaround) {
                            list_ptr->material->ka = 0.75f * gLighting_data.ambient_else;
                            BrMaterialUpdate(list_ptr->material, BR_MATU_LIGHTING);
                        } else if (list_ptr->material != NULL && list_ptr->material->colour_map != NULL && (!(list_ptr->material->flags & BR_MATF_LIGHT))) {
                            list_ptr->material->flags |= BR_MATF_LIGHT | BR_MATF_SMOOTH;
                            BrMaterialUpdate(list_ptr->material, BR_MATU_RENDERING);
                        }
                    } else {
                        faces[f_num].material = gShadow_material;
                    }

                    BrVector3Copy(&verts[3 * f_num + 0].p, &list_ptr->v[0]);
                    BrVector2Copy(&verts[3 * f_num + 0].map, list_ptr->map[0]);
                    BrVector3Copy(&verts[3 * f_num + 1].p, &list_ptr->v[1]);
                    BrVector2Copy(&verts[3 * f_num + 1].map, list_ptr->map[1]);
                    BrVector3Copy(&verts[3 * f_num + 2].p, &list_ptr->v[2]);
                    BrVector2Copy(&verts[3 * f_num + 2].map, list_ptr->map[2]);
                    faces[f_num].vertices[0] = 3 * f_num + 0;
                    faces[f_num].vertices[1] = 3 * f_num + 1;
                    faces[f_num].vertices[2] = 3 * f_num + 2;
                    f_num += 1;
                    if (highest_underneath > 0.0) {
                        CheckSingleFace(list_ptr, &ray_pos, &ray, &normal, &distance, &pos);
                        if (distance < 1.f && ray_length * distance < highest_underneath) {
                            highest_underneath = ray_length * distance;
                        }
                    }
                    if (f_num >= REC2_ASIZE(faces)) {
                        break;
                    }
                }
            } else {
                list_ptr->d -= SHADOW_D_IGNORE_FLAG;
            }
        }
        highest_underneath -= (bounds.max.v[1] - bounds.min.v[1]);
        if (highest_underneath > 2.2f) {
            highest_underneath = 2.2f;
        } else if (highest_underneath < 0.f) {
            highest_underneath = 0.0;
        }
        if (gFancy_shadow) {
            gShadow_dim_amount = (int)(2.5f + (2.2f - highest_underneath) * 5.0f / 2.2f);
            for (i = 0; i < gSaved_table_count; i++) {
                gSaved_shade_tables[i].original->height = 1;
                gSaved_shade_tables[i].original->pixels = (tU8*)gDepth_shade_table->pixels + gShadow_dim_amount * gDepth_shade_table->row_bytes;
                BrTableUpdate(gSaved_shade_tables[i].original, BR_TABU_ALL);
            }
        }
        shadow_scaling_factor = 0.4f + (2.2f - highest_underneath) * 0.52f / 2.2f;
        for (i = 0; i < gShadow_clip_plane_count; i++) {
            clip_normal = gShadow_clip_planes[i].clip->type_data;
            distance = DistanceFromPlane(&pCar->car_master_actor->t.t.translate.t, clip_normal->v[0], clip_normal->v[1], clip_normal->v[2], clip_normal->v[3]);
            BrVector3Set(&gShadow_clip_planes[i].clip->t.t.translate.t,
                (1.f - shadow_scaling_factor) * distance * clip_normal->v[0],
                (1.f - shadow_scaling_factor) * distance * clip_normal->v[1],
                (1.f - shadow_scaling_factor) * distance * clip_normal->v[2]);
        }
        if (f_num != 0) {
            DisableLights();
            BrZbsSceneRenderBegin(gUniverse_actor, gCamera, gRender_screen, gDepth_buffer);
            EnableLights();
            BrSetScreenZOffset(2);
            gShadow_model->vertices = verts;
            gShadow_model->faces = faces;
            gShadow_model->nfaces = f_num;
            gShadow_model->nvertices = 3 * f_num;
            gShadow_actor->render_style = BR_RSTYLE_FACES;
            BrModelAdd(gShadow_model);
            BrZbsSceneRenderAdd(gShadow_actor);
            BrModelRemove(gShadow_model);
            if (pCar->shadow_intersection_flags != 0) {
                oily_count = GetOilSpillCount();
                for (i = 0; i < oily_count; ++i) {
                    if (pCar->shadow_intersection_flags & (1 << i)) {
                        GetOilSpillDetails(i, &oily_actor, &oily_size);
                        if (oily_actor) {
                            MungeIndexedOilsHeightAboveGround(i);
                            BrZbSceneRenderAdd(oily_actor);
                        }
                    }
                }
            }
            BrSetScreenZOffset(0);
            BrZbSceneRenderEnd();

            for (i = 0; i < f_num; i++) {
                if (gFancy_shadow) {
                    material = gShadow_model->faces[i].material;
                    if (gShadow_workaround) {
                        SmoothificateWorldMaterial(material);
                    } else {
                        if (material != NULL && material->colour_map != NULL && (material->flags & BR_MATF_LIGHT)) {
                            material->flags &= ~(BR_MATF_LIGHT | BR_MATF_PRELIT | BR_MATF_SMOOTH);
                            BrMaterialUpdate(material, BR_MATU_RENDERING);
                        }
                    }
                }
            }
        }
    }
    gShadow_actor->render_style = BR_RSTYLE_NONE;
    for (i = 0; i < gShadow_clip_plane_count; i++) {
        BrClipPlaneDisable(gShadow_clip_planes[i].clip);
    }
}
// FUNCTION: CARMA2_HW 0x004e9680
void C2_HOOK_FASTCALL MungeClipPlane(br_vector3* pLight, tCar_spec* pCar, br_vector3* p1, br_vector3* p2, br_vector3* pOffset) {
    extern int gShadow_clip_plane_count;
    br_vector3 v4;
    br_vector3 v3;
    br_vector3 v1;
    br_vector3 v2;

    BrMatrix34ApplyP(&v1, p1, &pCar->car_master_actor->t.t.mat);
    BrMatrix34ApplyP(&v2, p2, &pCar->car_master_actor->t.t.mat);
    BrVector3Sub(&v3, p2, p1);
    v4.v[0] = pLight->v[2] * v3.v[1] - pLight->v[1] * v3.v[2];
    v4.v[1] = pLight->v[0] * v3.v[2] - pLight->v[2] * v3.v[0];
    v4.v[2] = pLight->v[1] * v3.v[0] - pLight->v[0] * v3.v[1];
    if (fabs(v4.v[0]) >= 0.01 || fabs(v4.v[1]) >= 0.01 || fabs(v4.v[2]) >= 0.01) {
        BrVector3Sub(&v3, p1, pOffset);
        if (BrVector3Dot(&v3, &v4) > 0.f) {
            BrVector3Negate(&v4, &v4);
        }
        BrVector3Normalise(&v3, &v4);
        BrMatrix34ApplyV(&v4, &v3, &pCar->car_master_actor->t.t.mat);
        ((br_vector4*)gShadow_clip_planes[gShadow_clip_plane_count].clip->type_data)->v[0] = v4.v[0];
        ((br_vector4*)gShadow_clip_planes[gShadow_clip_plane_count].clip->type_data)->v[1] = v4.v[1];
        ((br_vector4*)gShadow_clip_planes[gShadow_clip_plane_count].clip->type_data)->v[2] = v4.v[2];
        ((br_vector4*)gShadow_clip_planes[gShadow_clip_plane_count].clip->type_data)->v[3] = -BrVector3Dot(&v4, &v1);
        gShadow_clip_planes[gShadow_clip_plane_count].length = (v1.v[2] - v2.v[2]) * (v1.v[2] - v2.v[2]) + (v1.v[0] - v2.v[0]) * (v1.v[0] - v2.v[0]);
        gShadow_clip_plane_count += 1;
    }
}

// RenderShadows

// FUNCTION: CARMA2_HW 0x004e9940
void C2_HOOK_FASTCALL SetShadowLevel(tShadow_level pLevel) {

    gShadow_level = pLevel;
}

// FUNCTION: CARMA2_HW 0x004e9950
tShadow_level C2_HOOK_FASTCALL GetShadowLevel(void) {

    return gShadow_level;
}

// FUNCTION: CARMA2_HW 0x004e9960
void C2_HOOK_FASTCALL ShadowMode(void) {

    if (gShadow_level++ == eShadow_everyone) {
        gShadow_level = eShadow_none;
    }
    switch (gShadow_level) {
    case eShadow_none:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(kMiscString_ShadowNone));
        break;
    case eShadow_us_only:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(kMiscString_ShadowUsOnly));
        break;
    case eShadow_us_and_opponents:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(kMiscString_ShadowUsAndOpponents));
        break;
    case eShadow_everyone:
        NewTextHeadupSlot(4, 0, 2000, -4, GetMiscString(kMiscString_ShadowEveryone));
        break;
    }
}

// FUNCTION: CARMA2_HW 0x004e99d0
void C2_HOOK_FASTCALL InitShadow(void) {
    int i;

    C2_HOOK_BUG_ON(sizeof(gShadow_clip_planes[0]) != 8);

    for (i = 0; i < (int)REC2_ASIZE(gShadow_clip_planes); i++) {
        gShadow_clip_planes[i].clip = BrActorAllocate(BR_ACTOR_CLIP_PLANE, NULL);
        BrActorAdd(gUniverse_actor, gShadow_clip_planes[i].clip);
        BrClipPlaneDisable(gShadow_clip_planes[i].clip);
        BrMatrix34Identity(&gShadow_clip_planes[i].clip->t.t.mat);
    }
    gFancy_shadow = 1;
    gShadow_material = BrMaterialFind("SHADOW.MAT");
    BrVector3Set(&gShadow_light_ray, 0.f, -1.f, 0.f);
    BrVector3Set(&gShadow_light_z, 0.f, 0.f, -1.f);
    BrVector3Set(&gShadow_light_x, 1.f, 0.f, 0.f);

    gShadow_model = BrModelAllocate("", 0, 0);
    gShadow_model->flags = BR_MODF_GENERATE_TAGS | BR_MODF_KEEP_ORIGINAL;
    gShadow_actor = BrActorAllocate(BR_ACTOR_MODEL, NULL);
    gShadow_actor->model = gShadow_model;
    BrActorAdd(gUniverse_actor, gShadow_actor);
}

// FUNCTION: CARMA2_HW 0x004e9ae0
void C2_HOOK_FASTCALL SaveShadeTables(void) {
    PossibleService();
    gSaved_table_count = 0;
    BrTableEnum("*", SaveShadeTable, NULL);
}

// FUNCTION: CARMA2_HW 0x004e9b10
br_uint_32 C2_HOOK_CDECL SaveShadeTable(br_pixelmap* pTable, void* pArg) {
    br_pixelmap* copy;

    (void)pArg;
    C2_HOOK_BUG_ON(REC2_ASIZE(gSaved_shade_tables) != 100);
    C2_HOOK_BUG_ON(sizeof(br_pixelmap) != 0x44);

    if (gSaved_table_count == (int)REC2_ASIZE(gSaved_shade_tables)) {
        return 1;
    } else {
        gSaved_shade_tables[gSaved_table_count].original = pTable;
        copy = BrMemAllocate(sizeof(br_pixelmap), kMem_misc);
        gSaved_shade_tables[gSaved_table_count].copy = copy;
        gSaved_table_count++;
        memcpy(copy, pTable, sizeof(br_pixelmap));
        return 0;
    }
}

// FUNCTION: CARMA2_HW 0x004e9b60
void C2_HOOK_FASTCALL DisposeSavedShadeTables(void) {
    int i;

    for (i = 0; i < gSaved_table_count; i++) {
        BrMemFree(gSaved_shade_tables[i].copy);
    }
}

// FUNCTION: CARMA2_HW 0x004e9b90
void C2_HOOK_FASTCALL ToggleShadowMode(void) {

    gFancy_shadow = !gFancy_shadow;
    if (gFancy_shadow) {
        NewTextHeadupSlot(4, 0, 2000, -4, "Translucent shadow");
    } else {
        NewTextHeadupSlot(4, 0, 2000, -4, "Solid shadow");
    }
}
