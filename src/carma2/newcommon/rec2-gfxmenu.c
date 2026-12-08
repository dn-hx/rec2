#include "rec2-gfx.h"

#ifndef REC2_MATCHING

/*
 * "Custom graphics" menu: a button on the Graphics settings screen opens a screen with the port's graphics options
 * (see rec2-gfx.h). The screen is an ordinary front-end screen; its layout file DATA/INTRFACE/CustomGraphics.TXT is
 * written on first use when it does not exist, so nothing has to be shipped with the game data.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "35-intrface.h"
#include "42-input.h"
#include "72-interface.h"
#include "globvars.h"
#include "globvrkm.h"

extern int gFrontend_scrollbars_updated;
extern tConnected_items* gConnected_items;
extern tStruct_00686508* gPTR_00686508;
extern tFrontend_slider* gCurrent_frontend_scrollbars;
extern tFrontend_spec gFrontend_GRAPHICS;
extern br_actor* gFrontend_actor;

/* Layout like the Graphics screen: a red label per setting, the choices as a radio group next to it. */
enum {
    kItem_title,
    kItem_ok,
    kItem_msaa_label,
    kItem_msaa_first, /* 4 choices */
    kItem_msaa_last = kItem_msaa_first + 3,
    kItem_yon_label,
    kItem_yon_first, /* 5 choices */
    kItem_yon_last = kItem_yon_first + 4,
    kItem_fog_label,
    kItem_fog_first, /* 2 choices */
    kItem_fog_last = kItem_fog_first + 1,
    kItem_fogdist_label,
    kItem_fogdist_first, /* 6 choices */
    kItem_fogdist_last = kItem_fogdist_first + 5,
    kItem_sky_label,
    kItem_sky_first, /* 2 choices */
    kItem_sky_last = kItem_sky_first + 1,
    kItem_skylevel_label,
    kItem_skylevel_first, /* 5 choices */
    kItem_skylevel_last = kItem_skylevel_first + 4,
    kItem_filter_label,
    kItem_filter_first, /* 2 choices */
    kItem_filter_last = kItem_filter_first + 1,
    kItem_fps_label,
    kItem_fps_first, /* 2 choices */
    kItem_fps_last = kItem_fps_first + 1,
    kItem_note,
    kItem_note2,
    kItem_note3,
    kItem_note4,
    kItem_note5,
    kItem_count
};

static const int kMsaa_values[] = { 0, 2, 4, 8 };
static const float kYon_values[] = { 1.0f, 2.0f, 3.0f, 4.0f, 6.0f };
static const float kFogDist_values[] = { 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f };

static int C2_HOOK_FASTCALL Rec2CustomGfx_Infunc(tFrontend_spec* pFrontend);
static int C2_HOOK_FASTCALL Rec2CustomGfx_Outfunc(tFrontend_spec* pFrontend);

#define LABEL { 0x404, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 1, }
#define CHOICE { 0x404, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 1, 1, }

tFrontend_spec gFrontend_CUSTOM_GRAPHICS = {
    "CustomGraphics",
    0,
    kItem_count,
    Rec2CustomGfx_Infunc,
    Rec2CustomGfx_Outfunc,
    Generic_MenuHandler,
    &gFrontend_GRAPHICS,
    1,
    0,
    0,
    0,
    0,
    0,
    {
        LABEL,
        { 7, temp, (void*)1, 0, 0, 0, 0, 0, 0, 0, 1, 1, },
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, LABEL, LABEL, LABEL, LABEL,
    }
};

static void WriteElement(FILE* f, const char* pName, int pX, int pY, int pW, int pH, int pFont, int pHigh, int pSelectable, int pGroup) {

    fprintf(f, "%s\n%d,%d\n%d,%d\n%d,%d\n0\n0\n%d\n%d\n0\n0\n0\n\n", pName, pX, pY, pW, pH, pFont, pHigh, pSelectable, pGroup);
}

static void WriteLabel(FILE* f, int pY) {

    WriteElement(f, "X", 60, pY, 128, 16, 3, 3, 0, 0);
}

static void WriteChoices(FILE* f, int pCount, int pY, int pFirstX, int pStep, int pGroup) {
    int i;

    for (i = 0; i < pCount; i++) {
        WriteElement(f, "X", pFirstX + i * pStep, pY, pStep - 6, 16, 0, 1, 1, pGroup);
    }
}

static void WriteRadio(FILE* f, int pGroup, int pFirst, int pCount) {

    fprintf(f, "%d,%d\n%d,%d\n0,0\n0,0\n0,0\n\n", pGroup, pCount, pFirst, pFirst + pCount - 1);
}

/* The layout is generated, so it is always rewritten (nothing has to be shipped with the game data) */
static void Rec2CustomGfx_WriteLayoutFile(void) {
    char path[512];
    FILE* f;

    snprintf(path, sizeof(path), "%s/INTRFACE/CustomGraphics.TXT", gApplication_path);
    f = fopen(path, "w");
    if (f == NULL) {
        return;
    }
    fprintf(f, "VERSION 3\n\nCustom Graphics\n\n%d\n8\ngraph.tif\n\n", kItem_count);
    WriteElement(f, "X", 60, 60, 256, 32, 5, 5, 0, 0);
    WriteElement(f, "OK", 540, 337, 128, 32, 6, 7, 1, 0);
    WriteLabel(f, 138);
    WriteChoices(f, 4, 138, 250, 50, 1);
    WriteLabel(f, 158);
    WriteChoices(f, 5, 158, 250, 40, 2);
    WriteLabel(f, 178);
    WriteChoices(f, 2, 178, 250, 50, 3);
    WriteLabel(f, 198);
    WriteChoices(f, 6, 198, 250, 50, 4);
    WriteLabel(f, 218);
    WriteChoices(f, 2, 218, 250, 50, 5);
    WriteLabel(f, 238);
    WriteChoices(f, 5, 238, 250, 40, 6);
    WriteLabel(f, 258);
    WriteChoices(f, 2, 258, 250, 50, 7);
    WriteLabel(f, 278);
    WriteChoices(f, 2, 278, 250, 50, 8);
    WriteElement(f, "X", 60, 96, 490, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 112, 490, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 306, 480, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 322, 440, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 338, 470, 16, 3, 3, 0, 0);
    fputs("\n//Scrolling list specs\n0\n\n//Radio Button specs\n8\n\n", f);
    WriteRadio(f, 1, kItem_msaa_first, 4);
    WriteRadio(f, 2, kItem_yon_first, 5);
    WriteRadio(f, 3, kItem_fog_first, 2);
    WriteRadio(f, 4, kItem_fogdist_first, 6);
    WriteRadio(f, 5, kItem_sky_first, 2);
    WriteRadio(f, 6, kItem_skylevel_first, 5);
    WriteRadio(f, 7, kItem_filter_first, 2);
    WriteRadio(f, 8, kItem_fps_first, 2);
    fputs("\n//Level Bar specs\n0\n", f);
    fclose(f);
}

/*
 * The dark panel behind the screen. The stock screens use morphing blob models (A/B/C-n.dat) whose size is fixed, so
 * this screen draws its own panel in the same style (rounded corners) as one more actor of the
 * front-end scene, with the same translucent black material. It is only visible while this screen is active.
 */
typedef struct {
    float x;
    float y;
} tPanel_pt;

static tPanel_pt gPanel_pts[160];
static int gPanel_count;
static br_actor* gPanel_actor;
static br_token_value gPanel_prims[3];

static void Panel_Pt(float pX, float pY) {

    gPanel_pts[gPanel_count].x = pX;
    gPanel_pts[gPanel_count].y = pY;
    gPanel_count++;
}

static void Panel_Arc(float pCx, float pCy, float pR, int pA0, int pA1) {
    int i;
    float a;

    for (i = 0; i <= 5; i++) {
        a = (float)(pA0 + (pA1 - pA0) * i / 5.0f) * 3.14159265f / 180.0f;
        Panel_Pt(pCx + pR * cosf(a), pCy + pR * sinf(a));
    }
}

static float Panel_Cross(const tPanel_pt* a, const tPanel_pt* b, const tPanel_pt* c) {

    return (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
}

/* Outline of the panel, clockwise on the screen (y down); coordinates are screen pixels of the 640x480 menu */
static void Panel_Outline(void) {
    const float L = 50.0f;     /* left edge */
    const float T = 52.0f;     /* top of the title tab */
    const float TR = 225.0f;   /* right end of the title tab */
    const float BT = 84.0f;    /* top of the body */
    const float R = 570.0f;    /* right edge of the body */
    const float R2 = 595.0f;   /* right edge of the OK plate */
    const float B = 376.0f;    /* bottom */
    const float PT = B - 47.0f; /* top of the OK plate */
    const float NX = 98.0f;    /* the notch at the bottom left */
    const float Yl = B - 20.0f;
    const float r = 8.0f;

    gPanel_count = 0;
    Panel_Arc(L + r, T + r, r, 180, 270);
    Panel_Arc(TR - r, T + r, r, 270, 360);
    Panel_Arc(TR + r, BT - r, r, 180, 90);
    Panel_Arc(R - r, BT + r, r, 270, 360);
    Panel_Arc(R + r, PT - r, r, 180, 90);
    Panel_Arc(R2 - r, PT + r, r, 270, 360);
    Panel_Arc(R2 - r, B - r, r, 0, 90);
    Panel_Arc(NX + r, B - r, r, 90, 180);
    Panel_Arc(NX - r, Yl + r, r, 0, -90);
    Panel_Arc(L + r, Yl - r, r, 90, 180);
}

/* Ear clipping; the triangles come out clockwise on the screen like the stock tinted polys */
static int Panel_Triangulate(br_uint_16* pTris) {
    int idx[160];
    int n = gPanel_count;
    int ntris = 0;
    int i;
    int guard = 0;
    float area = 0.0f;
    float sign;

    for (i = 0; i < n; i++) {
        const tPanel_pt* a = &gPanel_pts[i];
        const tPanel_pt* b = &gPanel_pts[(i + 1) % n];

        idx[i] = i;
        area += a->x * b->y - b->x * a->y;
    }
    sign = area > 0.0f ? 1.0f : -1.0f;
    while (n > 3 && guard++ < 1000) {
        int found = 0;

        for (i = 0; i < n; i++) {
            int i0 = idx[(i + n - 1) % n];
            int i1 = idx[i];
            int i2 = idx[(i + 1) % n];
            int j;
            int inside = 0;

            if (Panel_Cross(&gPanel_pts[i0], &gPanel_pts[i1], &gPanel_pts[i2]) * sign <= 0.0f) {
                continue;
            }
            for (j = 0; j < n && !inside; j++) {
                int k = idx[j];

                if (k == i0 || k == i1 || k == i2) {
                    continue;
                }
                if (Panel_Cross(&gPanel_pts[i0], &gPanel_pts[i1], &gPanel_pts[k]) * sign >= 0.0f
                        && Panel_Cross(&gPanel_pts[i1], &gPanel_pts[i2], &gPanel_pts[k]) * sign >= 0.0f
                        && Panel_Cross(&gPanel_pts[i2], &gPanel_pts[i0], &gPanel_pts[k]) * sign >= 0.0f) {
                    inside = 1;
                }
            }
            if (inside) {
                continue;
            }
            pTris[ntris * 3 + 0] = (br_uint_16)i0;
            pTris[ntris * 3 + 1] = (br_uint_16)(sign > 0.0f ? i1 : i2);
            pTris[ntris * 3 + 2] = (br_uint_16)(sign > 0.0f ? i2 : i1);
            ntris++;
            for (j = i; j < n - 1; j++) {
                idx[j] = idx[j + 1];
            }
            n--;
            found = 1;
            break;
        }
        if (!found) {
            break;
        }
    }
    if (n == 3) {
        pTris[ntris * 3 + 0] = (br_uint_16)idx[0];
        pTris[ntris * 3 + 1] = (br_uint_16)(sign > 0.0f ? idx[1] : idx[2]);
        pTris[ntris * 3 + 2] = (br_uint_16)(sign > 0.0f ? idx[2] : idx[1]);
        ntris++;
    }
    return ntris;
}

static void Rec2CustomGfx_ShowPanel(int pShow) {

    if (pShow && gPanel_actor == NULL && gFrontend_actor != NULL) {
        br_uint_16 tris[160 * 3];
        int ntris;
        int i;
        br_model* model;
        br_material* material;

        Panel_Outline();
        ntris = Panel_Triangulate(tris);
        model = BrModelAllocate("Rec2 panel", gPanel_count, ntris);
        if (model == NULL) {
            return;
        }
        for (i = 0; i < gPanel_count; i++) {
            model->vertices[i].p.v[0] = gPanel_pts[i].x;
            model->vertices[i].p.v[1] = -gPanel_pts[i].y;
            model->vertices[i].p.v[2] = 0.0f;
            model->vertices[i].map.v[0] = 0.0f;
            model->vertices[i].map.v[1] = 0.0f;
        }
        for (i = 0; i < ntris; i++) {
            model->faces[i].vertices[0] = tris[i * 3 + 0];
            model->faces[i].vertices[1] = tris[i * 3 + 1];
            model->faces[i].vertices[2] = tris[i * 3 + 2];
        }
        model->flags |= BR_MODF_DONT_WELD | BR_MODF_KEEP_ORIGINAL;
        BrModelAdd(model);

        gPanel_prims[0].t = BRT_BLEND_B;
        gPanel_prims[0].v.b = 1;
        gPanel_prims[1].t = BRT_OPACITY_X;
        gPanel_prims[1].v.x = BR_FIXED_INT(176);
        gPanel_prims[2].t = BR_NULL_TOKEN;
        gPanel_prims[2].v.u32 = 0;
        material = BrMaterialAllocate("Rec2_panel");
        material->colour = 0;
        material->index_base = 0;
        material->index_range = 1;
        material->flags |= BR_MATF_TWO_SIDED;
        material->extra_prim = gPanel_prims;
        BrMaterialAdd(material);
        BrMaterialUpdate(material, BR_MATU_ALL);

        gPanel_actor = BrActorAllocate(BR_ACTOR_MODEL, NULL);
        gPanel_actor->model = model;
        gPanel_actor->material = material;
        gPanel_actor->render_style = BR_RSTYLE_FACES;
        BrMatrix34Translate(&gPanel_actor->t.t.mat, 0.0f, 0.0f, -2.5f);
        /* FRONTEND_DestroyMenu looks at the identifiers of the scene's actors */
        gPanel_actor->identifier = BrResStrDup(gPanel_actor, "Rec2Panel");
    }
    if (gPanel_actor != NULL) {
        /* FRONTEND_DestroyMenu removes every actor in front of the backdrops, so add it again on each entry */
        if (pShow && gPanel_actor->parent == NULL && gFrontend_actor != NULL) {
            BrActorAdd(gFrontend_actor, gPanel_actor);
        }
        gPanel_actor->render_style = pShow ? BR_RSTYLE_FACES : BR_RSTYLE_NONE;
    }
}

static void Rec2CustomGfx_SetText(tFrontend_spec* pFrontend, int pItem, const char* pText) {

    strcpy(pFrontend->items[pItem].text, pText);
}

static int Rec2CustomGfx_YonIndex(float pCurrent) {
    int i;
    int best = 0;

    for (i = 1; i < 5; i++) {
        if (fabsf(kYon_values[i] - pCurrent) < fabsf(kYon_values[best] - pCurrent)) {
            best = i;
        }
    }
    return best;
}

static void Rec2CustomGfx_Fill(tFrontend_spec* pFrontend) {
    static const char* const kMsaa_text[] = { "OFF", "2X", "4X", "8X" };
    static const char* const kYon_text[] = { "1X", "2X", "3X", "4X", "6X" };
    int i;
    int msaa = 0;
    int fogdist_index = 1;

    Rec2CustomGfx_SetText(pFrontend, kItem_title, "CUSTOM");
    Rec2CustomGfx_SetText(pFrontend, kItem_msaa_label, "ANTI-ALIASING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_yon_label, "DRAW DISTANCE:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_label, "FOG:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fogdist_label, "FOG DISTANCE:");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_label, "SKY FOG:");
    Rec2CustomGfx_SetText(pFrontend, kItem_skylevel_label, "SKY FOG INTENSITY:");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_label, "BILINEAR SCALING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_label, "FPS COUNTER:");
    Rec2CustomGfx_SetText(pFrontend, kItem_note, "OPTIONAL CUSTOM GRAPHICS SETTINGS THAT ARE NOT");
    Rec2CustomGfx_SetText(pFrontend, kItem_note2, "AVAILABLE IN THE ORIGINAL GAME.");
    Rec2CustomGfx_SetText(pFrontend, kItem_note3, "ANTI-ALIASING NEEDS A RESTART OF THE GAME");
    Rec2CustomGfx_SetText(pFrontend, kItem_note4, "FOG ON/OFF APPLIES FROM THE NEXT RACE");
    Rec2CustomGfx_SetText(pFrontend, kItem_note5, "SKY FOG NEEDS SKY TEXTURE AND ACTIVE FOG");
    for (i = 0; i < 4; i++) {
        Rec2CustomGfx_SetText(pFrontend, kItem_msaa_first + i, kMsaa_text[i]);
        if (kMsaa_values[i] == gRec2_gfx.msaa) {
            msaa = i;
        }
    }
    for (i = 0; i < 5; i++) {
        Rec2CustomGfx_SetText(pFrontend, kItem_yon_first + i, kYon_text[i]);
    }
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_first + 1, "OFF");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_first + 1, "OFF");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_first + 1, "OFF");
    for (i = 0; i < 5; i++) {
        static const char* const kLevel_text[] = { "A", "B", "C", "D", "E" };

        Rec2CustomGfx_SetText(pFrontend, kItem_skylevel_first + i, kLevel_text[i]);
    }
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_first + 1, "OFF");
    {
        static const char* const kFogDist_text[] = { "0.5X", "1X", "1.5X", "2X", "3X", "4X" };
        int best = 1;

        for (i = 0; i < 6; i++) {
            Rec2CustomGfx_SetText(pFrontend, kItem_fogdist_first + i, kFogDist_text[i]);
            if (fabsf(kFogDist_values[i] - gRec2_gfx.fog_distance) < fabsf(kFogDist_values[best] - gRec2_gfx.fog_distance)) {
                best = i;
            }
        }
        fogdist_index = best;
    }
    FuckWithWidths(pFrontend);
    SelectThisItemIn(pFrontend, 1, kItem_msaa_first + msaa);
    SelectThisItemIn(pFrontend, 2, kItem_yon_first + Rec2CustomGfx_YonIndex(gRec2_gfx.yon_scale));
    SelectThisItemIn(pFrontend, 3, gRec2_gfx.fog ? kItem_fog_first : kItem_fog_first + 1);
    SelectThisItemIn(pFrontend, 4, kItem_fogdist_first + fogdist_index);
    SelectThisItemIn(pFrontend, 5, gRec2_gfx.sky_fog ? kItem_sky_first : kItem_sky_first + 1);
    SelectThisItemIn(pFrontend, 6, kItem_skylevel_first + gRec2_gfx.sky_level);
    SelectThisItemIn(pFrontend, 7, gRec2_gfx.filter ? kItem_filter_first : kItem_filter_first + 1);
    SelectThisItemIn(pFrontend, 8, gRec2_gfx.fps ? kItem_fps_first : kItem_fps_first + 1);
}

static int C2_HOOK_FASTCALL Rec2CustomGfx_Infunc(tFrontend_spec* pFrontend) {

    if (!pFrontend->loaded) {
        Rec2CustomGfx_WriteLayoutFile();
        LoadMenuSettings(pFrontend);
        if (pFrontend->previous != NULL) {
            pFrontend->previous->isPreviousSomeOtherMenu = 1;
        }
    }
    Rec2CustomGfx_Fill(pFrontend);
    Rec2CustomGfx_ShowPanel(1);
    gFrontend_scrollbars_updated = 0;
    EdgeTriggerModeOff();
    WaitForNoKeys();
    EdgeTriggerModeOn();
    gCurrent_frontend_scrollbars = NULL;
    gConnected_items = NULL;
    gPTR_00686508 = NULL;
    return 1;
}

static int C2_HOOK_FASTCALL Rec2CustomGfx_Outfunc(tFrontend_spec* pFrontend) {
    int sel;

    Rec2CustomGfx_ShowPanel(0);
    sel = WhichItemIsSelectedIn(pFrontend, 1);
    if (sel >= kItem_msaa_first && sel <= kItem_msaa_last) {
        gRec2_gfx.msaa = kMsaa_values[sel - kItem_msaa_first];
    }
    sel = WhichItemIsSelectedIn(pFrontend, 2);
    if (sel >= kItem_yon_first && sel <= kItem_yon_last) {
        gRec2_gfx.yon_scale = kYon_values[sel - kItem_yon_first];
    }
    sel = WhichItemIsSelectedIn(pFrontend, 3);
    if (sel >= kItem_fog_first && sel <= kItem_fog_last) {
        gRec2_gfx.fog = sel == kItem_fog_first;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 4);
    if (sel >= kItem_fogdist_first && sel <= kItem_fogdist_last) {
        gRec2_gfx.fog_distance = kFogDist_values[sel - kItem_fogdist_first];
    }
    sel = WhichItemIsSelectedIn(pFrontend, 5);
    if (sel >= kItem_sky_first && sel <= kItem_sky_last) {
        gRec2_gfx.sky_fog = sel == kItem_sky_first;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 6);
    if (sel >= kItem_skylevel_first && sel <= kItem_skylevel_last) {
        gRec2_gfx.sky_level = sel - kItem_skylevel_first;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 7);
    if (sel >= kItem_filter_first && sel <= kItem_filter_last) {
        gRec2_gfx.filter = sel == kItem_filter_first;
        gRec2_filter = gRec2_gfx.filter;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 8);
    if (sel >= kItem_fps_first && sel <= kItem_fps_last) {
        gRec2_gfx.fps = sel == kItem_fps_first;
    }
    /* apply the draw distance to the cameras of a running race right away */
    for (sel = 0; sel < 2; sel++) {
        if (gCamera_list[sel] != NULL) {
            ((br_camera*)gCamera_list[sel]->type_data)->yon_z = Rec2ScaleYon(gYon_multiplier * gCamera_yon);
        }
    }
    /* apply the fog distance to the materials of a running race right away */
    if (gProgram_state.racing) {
        Rec2ReapplyFog();
    }
    Rec2GfxSave();
    return 1;
}

/* Adds the "CUSTOM GRAPHICS" button to the Graphics settings screen (called once its layout file is loaded) */
void C2_HOOK_FASTCALL Rec2GfxAddMenuButton(tFrontend_spec* pFrontend) {
    tFrontend_item_spec* item;

    if (pFrontend->count_items != 53 || pFrontend->items[53].stringId == 0x404) {
        return;
    }
    item = &pFrontend->items[53];
    memset(item, 0, sizeof(*item));
    item->stringId = 0x404;
    item->action = temp;
    item->menuInfo = &gFrontend_CUSTOM_GRAPHICS;
    item->unlitFont = 0;
    item->highFont = 1;
    item->x = item->x2 = 110;
    item->y = item->y2 = 412;
    item->enabled = 1;
    item->visible = 1;
    strcpy(item->text, "CUSTOM GRAPHICS >");
    pFrontend->count_items = 54;
    FuckWithWidths(pFrontend);
}

#endif
