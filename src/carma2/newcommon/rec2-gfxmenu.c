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

extern int gFrontend_scrollbars_updated;
extern tConnected_items* gConnected_items;
extern tStruct_00686508* gPTR_00686508;
extern tFrontend_slider* gCurrent_frontend_scrollbars;
extern tFrontend_spec gFrontend_GRAPHICS;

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
    kItem_filter_label,
    kItem_filter_first, /* 2 choices */
    kItem_filter_last = kItem_filter_first + 1,
    kItem_note,
    kItem_note2,
    kItem_note3,
    kItem_count
};

static const int kMsaa_values[] = { 0, 2, 4, 8 };
static const float kYon_values[] = { 1.0f, 2.0f, 3.0f, 4.0f, 6.0f };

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
    8,
    0,
    0,
    {
        LABEL,
        { 7, temp, (void*)1, 0, 0, 0, 0, 0, 0, 0, 1, 1, },
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE, CHOICE, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, CHOICE, CHOICE,
        LABEL, LABEL, LABEL,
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
    fprintf(f, "VERSION 3\n\nCustom Graphics\n\n%d\n4\ngraph.tif\n\n", kItem_count);
    WriteElement(f, "X", 60, 60, 256, 32, 5, 5, 0, 0);
    WriteElement(f, "OK", 540, 393, 128, 32, 6, 7, 1, 0);
    WriteLabel(f, 100);
    WriteChoices(f, 4, 100, 250, 80, 1);
    WriteLabel(f, 120);
    WriteChoices(f, 5, 120, 250, 60, 2);
    WriteLabel(f, 140);
    WriteChoices(f, 2, 140, 250, 80, 3);
    WriteLabel(f, 160);
    WriteChoices(f, 2, 160, 250, 80, 4);
    WriteElement(f, "X", 60, 200, 460, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 216, 460, 16, 3, 3, 0, 0);
    WriteElement(f, "X", 60, 248, 460, 16, 3, 3, 0, 0);
    fputs("\n//Scrolling list specs\n0\n\n//Radio Button specs\n4\n\n", f);
    WriteRadio(f, 1, kItem_msaa_first, 4);
    WriteRadio(f, 2, kItem_yon_first, 5);
    WriteRadio(f, 3, kItem_fog_first, 2);
    WriteRadio(f, 4, kItem_filter_first, 2);
    fputs("\n//Level Bar specs\n0\n", f);
    fclose(f);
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

    Rec2CustomGfx_SetText(pFrontend, kItem_title, "CUSTOM");
    Rec2CustomGfx_SetText(pFrontend, kItem_msaa_label, "ANTI-ALIASING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_yon_label, "DRAW DISTANCE:");
    Rec2CustomGfx_SetText(pFrontend, kItem_fog_label, "FOG:");
    Rec2CustomGfx_SetText(pFrontend, kItem_filter_label, "SMOOTH SCALING:");
    Rec2CustomGfx_SetText(pFrontend, kItem_note, "OPTIONAL CUSTOM SETTINGS THAT DIFFER");
    Rec2CustomGfx_SetText(pFrontend, kItem_note2, "FROM THE ORIGINAL GAME.");
    Rec2CustomGfx_SetText(pFrontend, kItem_note3, "ANTI-ALIASING NEEDS A RESTART OF THE GAME");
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
    FuckWithWidths(pFrontend);
    SelectThisItemIn(pFrontend, 1, kItem_msaa_first + msaa);
    SelectThisItemIn(pFrontend, 2, kItem_yon_first + Rec2CustomGfx_YonIndex(gRec2_gfx.yon_scale));
    SelectThisItemIn(pFrontend, 3, gRec2_gfx.fog ? kItem_fog_first : kItem_fog_first + 1);
    SelectThisItemIn(pFrontend, 4, gRec2_gfx.filter ? kItem_filter_first : kItem_filter_first + 1);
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
    if (sel >= kItem_filter_first && sel <= kItem_filter_last) {
        gRec2_gfx.filter = sel == kItem_filter_first;
        gRec2_filter = gRec2_gfx.filter;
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
