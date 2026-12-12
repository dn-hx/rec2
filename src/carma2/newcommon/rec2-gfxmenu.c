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

/*
 * Layout like the Graphics screen: a red label per setting. Settings with several steps are sliders like the effects
 * volume on the Options screen (backdrop pieces 15/16/17, slider pieces 11/14/12) with the value shown to the right;
 * on/off settings are radio groups.
 */
#define SLIDER_X 250
#define SLIDER_WIDTH 150

enum {
    kSlider_msaa,
    kSlider_mip,
    kSlider_yon,
    kSlider_fogdist,
    kSlider_skylevel,
    kSlider_count
};

/* items of one slider row: label, 3 backdrop pieces, 3 slider pieces, value text */
#define SLIDER_ITEMS(pName) pName##_label, pName##_backdrop, pName##_backdrop2, pName##_backdrop3, pName##_slider, pName##_slider2, pName##_slider3, pName##_value

enum {
    kItem_title,
    kItem_ok,
    SLIDER_ITEMS(kItem_msaa),
    SLIDER_ITEMS(kItem_mip),
    SLIDER_ITEMS(kItem_yon),
    kItem_fog_label,
    kItem_fog_first, /* 2 choices */
    kItem_fog_last = kItem_fog_first + 1,
    SLIDER_ITEMS(kItem_fogdist),
    kItem_sky_label,
    kItem_sky_first, /* 2 choices */
    kItem_sky_last = kItem_sky_first + 1,
    SLIDER_ITEMS(kItem_skylevel),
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
static const int kAniso_values[] = { 0, 2, 4, 8 }; /* mipmaps on for every step but OFF */
static const float kYon_values[] = { 1.0f, 1.25f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f };
static const float kFogDist_values[] = { 0.5f, 1.0f, 1.25f, 1.5f, 2.0f, 3.0f, 4.0f };
static const char* const kMsaa_text[] = { "OFF", "2X", "4X", "8X" };
static const char* const kMip_text[] = { "OFF", "ON + 2X", "ON + 4X", "ON + 8X" };
static const char* const kYon_text[] = { "1X", "1.25X", "1.5X", "2X", "3X", "4X", "6X" };
static const char* const kFogDist_text[] = { "0.5X", "1X", "1.25X", "1.5X", "2X", "3X", "4X" };
static const char* const kLevel_text[] = { "20%", "40%", "60%", "80%", "100%" };

/* Draw distance and fog distance share one scale (0.5X 1X 1.25X 1.5X 2X 3X 4X 6X), so that the same factor fills the
 * same part of both sliders; draw distance has no 0.5X and fog distance no 6X. */
static const float kYon_positions[] = { 1.0f / 7, 2.0f / 7, 3.0f / 7, 4.0f / 7, 5.0f / 7, 6.0f / 7, 1.0f };
static const float kFogDist_positions[] = { 0.0f, 1.0f / 7, 2.0f / 7, 3.0f / 7, 4.0f / 7, 5.0f / 7, 6.0f / 7 };

/* tFrontend_slider first, so that the slider callback can find the rest */
typedef struct {
    tFrontend_slider slider;
    int steps;
    int index;
    int first_item;          /* the label of the row */
    const char* const* texts;
    const float* positions;  /* place of each step on the slider, 0..1; NULL = evenly spaced */
} tRec2_step_slider;

static tRec2_step_slider gStep_sliders[kSlider_count] = {
    { { 0 }, 4, 0, kItem_msaa_label, kMsaa_text, NULL },
    { { 0 }, 4, 0, kItem_mip_label, kMip_text, NULL },
    { { 0 }, 7, 0, kItem_yon_label, kYon_text, kYon_positions },
    { { 0 }, 7, 1, kItem_fogdist_label, kFogDist_text, kFogDist_positions },
    { { 0 }, 5, 3, kItem_skylevel_label, kLevel_text, NULL },
};

static int C2_HOOK_FASTCALL Rec2CustomGfx_Infunc(tFrontend_spec* pFrontend);
static int C2_HOOK_FASTCALL Rec2CustomGfx_Outfunc(tFrontend_spec* pFrontend);

#define LABEL { 0x404, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 1, }
#define CHOICE { 0x404, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 1, 1, }
#define PIECE { 0x402, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 1, }
#define SLIDER_PIECE { 0x402, temp, NULL, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1, }
#define SLIDER_ROW LABEL, PIECE, PIECE, PIECE, SLIDER_PIECE, SLIDER_PIECE, SLIDER_PIECE, LABEL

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
        SLIDER_ROW,
        SLIDER_ROW,
        SLIDER_ROW,
        LABEL, CHOICE, CHOICE,
        SLIDER_ROW,
        LABEL, CHOICE, CHOICE,
        SLIDER_ROW,
        LABEL, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, LABEL, LABEL, LABEL, LABEL,
    }
};

static void WriteItem(FILE* f, const char* pName, int pX, int pY, int pW, int pH, int pFont, int pHigh, int pMap, int pSelectable, int pGroup, int pLevel_bar, int pNo_glow) {

    fprintf(f, "%s\n%d,%d\n%d,%d\n%d,%d\n%d\n0\n%d\n%d\n%d\n0\n%d\n\n", pName, pX, pY, pW, pH, pFont, pHigh, pMap, pSelectable, pGroup, pLevel_bar, pNo_glow);
}

static void WriteElement(FILE* f, const char* pName, int pX, int pY, int pW, int pH, int pFont, int pHigh, int pSelectable, int pGroup) {

    WriteItem(f, pName, pX, pY, pW, pH, pFont, pHigh, 0, pSelectable, pGroup, 0, 0);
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

/* Same pieces as the effects volume slider of Options.TXT; PrepareSliders places them from the left piece */
static void WriteSlider(FILE* f, int pY, int pGroup) {

    WriteLabel(f, pY);
    WriteItem(f, "XXX", SLIDER_X, pY, 8, 16, 0, 1, 15, 0, 0, 0, 0);
    WriteItem(f, "XXX", SLIDER_X + 8, pY, SLIDER_WIDTH, 16, 0, 1, 16, 0, 0, 0, 0);
    WriteItem(f, "XXX", SLIDER_X + 8 + SLIDER_WIDTH, pY, 8, 16, 0, 1, 17, 0, 0, 0, 0);
    /* the last field (glowDisabled) is really a glow group: every item sharing the selected item's non-zero value
     * throbs with it, so each slider needs its own value or selecting one makes all of them blink */
    WriteItem(f, "XXX", SLIDER_X, pY, 8, 16, 0, 1, 11, 1, pGroup, 1, pGroup);
    WriteItem(f, "XXX", SLIDER_X + 8, pY, 4, 16, 0, 1, 14, 1, pGroup, 1, pGroup);
    WriteItem(f, "XXX", SLIDER_X + 12, pY, 8, 16, 0, 1, 12, 1, pGroup, 1, pGroup);
    WriteElement(f, "X", SLIDER_X + SLIDER_WIDTH + 28, pY, 96, 16, 0, 0, 0, 0);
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
    WriteSlider(f, 138, 11);
    WriteSlider(f, 158, 15);
    WriteSlider(f, 178, 12);
    WriteLabel(f, 198);
    WriteChoices(f, 2, 198, SLIDER_X, 50, 1);
    WriteSlider(f, 218, 13);
    WriteLabel(f, 238);
    WriteChoices(f, 2, 238, SLIDER_X, 50, 2);
    WriteSlider(f, 258, 14);
    WriteLabel(f, 278);
    WriteChoices(f, 2, 278, SLIDER_X, 50, 3);
    WriteLabel(f, 298);
    WriteChoices(f, 2, 298, SLIDER_X, 50, 4);
    WriteElement(f, "X", 60, 96, 490, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 112, 490, 16, 3, 3, 0, 0);
    /* the hints sit low in the panel, clear of the notch at its bottom left */
    WriteElement(f, "X", 108, 318, 440, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 108, 334, 440, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 108, 350, 440, 16, 3, 3, 0, 0);
    fputs("\n//Scrolling list specs\n0\n\n//Radio Button specs\n4\n\n", f);
    WriteRadio(f, 1, kItem_fog_first, 2);
    WriteRadio(f, 2, kItem_sky_first, 2);
    WriteRadio(f, 3, kItem_filter_first, 2);
    WriteRadio(f, 4, kItem_fps_first, 2);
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

static int Rec2CustomGfx_Nearest(const float* pValues, int pCount, float pCurrent) {
    int i;
    int best = 0;

    for (i = 1; i < pCount; i++) {
        if (fabsf(pValues[i] - pCurrent) < fabsf(pValues[best] - pCurrent)) {
            best = i;
        }
    }
    return best;
}

static float Rec2CustomGfx_StepPosition(const tRec2_step_slider* pStep, int pIndex) {

    return pStep->positions != NULL ? pStep->positions[pIndex] : (float)pIndex / (float)(pStep->steps - 1);
}

static int Rec2CustomGfx_NearestStep(const tRec2_step_slider* pStep, float pValue) {
    int i;
    int best = 0;

    for (i = 1; i < pStep->steps; i++) {
        if (fabsf(Rec2CustomGfx_StepPosition(pStep, i) - pValue) < fabsf(Rec2CustomGfx_StepPosition(pStep, best) - pValue)) {
            best = i;
        }
    }
    return best;
}

/* Puts the slider's bar and knob at its value (as Generic_MenuHandler does) and its value text next to it */
static void Rec2CustomGfx_ShowStep(tRec2_step_slider* pStep) {
    tFrontend_slider* slider = &pStep->slider;
    br_model* model;
    int v;

    slider->value = Rec2CustomGfx_StepPosition(pStep, pStep->index);
    Rec2CustomGfx_SetText(gCurrent_frontend_spec, pStep->first_item + 7, pStep->texts[pStep->index]);
    FuckWithWidths(gCurrent_frontend_spec); /* the text is measured again, else a wider value wraps */
    model = gFrontend_brender_items[slider->itemid_left_reference + 1].model;
    if (model == NULL || gFrontend_brender_items[slider->itemid_left_reference + 2].model == NULL) {
        return;
    }
    v = (int)(model->vertices[1].p.v[0] + slider->value * slider->width);
    model->vertices[2].p.v[0] = model->vertices[3].p.v[0] = v;
    BrModelUpdate(model, BR_MODU_VERTEX_POSITIONS);
    model = gFrontend_brender_items[slider->itemid_left_reference + 2].model;
    model->vertices[0].p.v[0] = model->vertices[1].p.v[0] = v;
    model->vertices[2].p.v[0] = model->vertices[3].p.v[0] = v + 8;
    BrModelUpdate(model, BR_MODU_VERTEX_POSITIONS);
}

/* Slider callback: snaps to the steps. A key press moves the slider by a tenth of its width, which can be less than a
 * step, so without a pointer it goes at least one step in the direction it was moved. */
static void C2_HOOK_FASTCALL Rec2CustomGfx_SliderProc(tFrontend_slider* pSlider) {
    tRec2_step_slider* step = (tRec2_step_slider*)pSlider;
    float old_value = Rec2CustomGfx_StepPosition(step, step->index);
    int index = Rec2CustomGfx_NearestStep(step, pSlider->value);

    if (index == step->index && !EitherMouseButtonDown()) {
        if (pSlider->value < old_value - 0.001f && index > 0) {
            index--;
        } else if (pSlider->value > old_value + 0.001f && index < step->steps - 1) {
            index++;
        }
    }
    step->index = index;
    Rec2CustomGfx_ShowStep(step);
}

static void Rec2CustomGfx_Fill(tFrontend_spec* pFrontend) {
    int i;

    Rec2CustomGfx_SetText(pFrontend, kItem_title, "CUSTOM");
    Rec2CustomGfx_SetText(pFrontend, kItem_msaa_label, "ANTI-ALIASING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_mip_label, "MIPMAP + ANISO:");
    Rec2CustomGfx_SetText(pFrontend, kItem_yon_label, "DRAW DISTANCE:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_label, "FOG:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fogdist_label, "FOG DISTANCE:");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_label, "SKY FOG:");
    Rec2CustomGfx_SetText(pFrontend, kItem_skylevel_label, "SKY FOG INTENSITY:");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_label, "BILINEAR SCALING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_label, "FPS COUNTER:");
    Rec2CustomGfx_SetText(pFrontend, kItem_note, "OPTIONAL CUSTOM GRAPHICS SETTINGS THAT ARE NOT");
    Rec2CustomGfx_SetText(pFrontend, kItem_note2, "AVAILABLE IN THE ORIGINAL GAME.");
    Rec2CustomGfx_SetText(pFrontend, kItem_note3, "ANTI-ALIASING + MIPMAP NEED A GAME RESTART");
    Rec2CustomGfx_SetText(pFrontend, kItem_note4, "FOG ON/OFF APPLIES FROM THE NEXT RACE");
    Rec2CustomGfx_SetText(pFrontend, kItem_note5, "SKY FOG NEEDS SKY TEXTURE AND ACTIVE FOG");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_first + 1, "OFF");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_first + 1, "OFF");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_sky_first + 1, "OFF");
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_first, "ON");
    Rec2CustomGfx_SetText(pFrontend, kItem_fps_first + 1, "OFF");

    gStep_sliders[kSlider_msaa].index = 0;
    for (i = 0; i < 4; i++) {
        if (kMsaa_values[i] == gRec2_gfx.msaa) {
            gStep_sliders[kSlider_msaa].index = i;
        }
    }
    /* mipmaps without anisotropic filtering is not a step of the slider: shown as ON + 2X */
    gStep_sliders[kSlider_mip].index = !gRec2_gfx.mipmap ? 0 : gRec2_gfx.aniso < 3 ? 1 : gRec2_gfx.aniso < 6 ? 2 : 3;
    gStep_sliders[kSlider_yon].index = Rec2CustomGfx_Nearest(kYon_values, 7, gRec2_gfx.yon_scale);
    gStep_sliders[kSlider_fogdist].index = Rec2CustomGfx_Nearest(kFogDist_values, 7, gRec2_gfx.fog_distance);
    gStep_sliders[kSlider_skylevel].index = gRec2_gfx.sky_level;
    for (i = 0; i < kSlider_count; i++) {
        tFrontend_slider* slider = &gStep_sliders[i].slider;

        slider->flags = 0;
        slider->itemid_left_reference = gStep_sliders[i].first_item + 4;
        slider->itemid_start = gStep_sliders[i].first_item + 1;
        slider->width = SLIDER_WIDTH;
        slider->value = Rec2CustomGfx_StepPosition(&gStep_sliders[i], gStep_sliders[i].index);
        slider->callback = Rec2CustomGfx_SliderProc;
        slider->field_0x14 = 0.0f;
        slider->field_0x18 = 1.0f;
        slider->next = i + 1 < kSlider_count ? &gStep_sliders[i + 1].slider : NULL;
        Rec2CustomGfx_SetText(pFrontend, gStep_sliders[i].first_item + 7, gStep_sliders[i].texts[gStep_sliders[i].index]);
    }
    FuckWithWidths(pFrontend);
    SelectThisItemIn(pFrontend, 1, gRec2_gfx.fog ? kItem_fog_first : kItem_fog_first + 1);
    SelectThisItemIn(pFrontend, 2, gRec2_gfx.sky_fog ? kItem_sky_first : kItem_sky_first + 1);
    SelectThisItemIn(pFrontend, 3, gRec2_gfx.filter ? kItem_filter_first : kItem_filter_first + 1);
    SelectThisItemIn(pFrontend, 4, gRec2_gfx.fps ? kItem_fps_first : kItem_fps_first + 1);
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
    gCurrent_frontend_scrollbars = &gStep_sliders[0].slider;
    gConnected_items = NULL;
    gPTR_00686508 = NULL;
    return 1;
}

static int C2_HOOK_FASTCALL Rec2CustomGfx_Outfunc(tFrontend_spec* pFrontend) {
    int sel;

    Rec2CustomGfx_ShowPanel(0);
    gCurrent_frontend_scrollbars = NULL;
    gRec2_gfx.msaa = kMsaa_values[gStep_sliders[kSlider_msaa].index];
    gRec2_gfx.mipmap = gStep_sliders[kSlider_mip].index != 0;
    gRec2_gfx.aniso = kAniso_values[gStep_sliders[kSlider_mip].index];
    gRec2_gfx.yon_scale = kYon_values[gStep_sliders[kSlider_yon].index];
    gRec2_gfx.fog_distance = kFogDist_values[gStep_sliders[kSlider_fogdist].index];
    gRec2_gfx.sky_level = gStep_sliders[kSlider_skylevel].index;
    sel = WhichItemIsSelectedIn(pFrontend, 1);
    if (sel >= kItem_fog_first && sel <= kItem_fog_last) {
        gRec2_gfx.fog = sel == kItem_fog_first;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 2);
    if (sel >= kItem_sky_first && sel <= kItem_sky_last) {
        gRec2_gfx.sky_fog = sel == kItem_sky_first;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 3);
    if (sel >= kItem_filter_first && sel <= kItem_filter_last) {
        gRec2_gfx.filter = sel == kItem_filter_first;
        gRec2_filter = gRec2_gfx.filter;
    }
    sel = WhichItemIsSelectedIn(pFrontend, 4);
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
    item->unlitFont = 3; /* red like the labels of the screen */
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
