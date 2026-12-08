#include "rec2-gfx.h"

#ifndef REC2_MATCHING

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "globvars.h"
#include "19-font.h"
#include "globvrpb.h"
#include "18-graphics2.h"

tRec2_gfx gRec2_gfx = { -1, 1.0f, 0, 0, 1.0f, 0, 0, 3 };
int gRec2_filter;
float gRec2_distance_fog[10];

static float gRec2_sky_horizon = 0.8f;

static float Rec2GfxEnvFloat(const char* pName, float pDefault) {
    const char* text = getenv(pName);

    return (text != NULL && text[0] != '\0') ? (float)atof(text) : pDefault;
}

void C2_HOOK_FASTCALL Rec2GfxInit(void) {

    if (gRec2_gfx.msaa >= 0) {
        return;
    }
    gRec2_gfx.msaa = (int)Rec2GfxEnvFloat("REC2_MSAA", 0.0f);
    gRec2_gfx.yon_scale = Rec2GfxEnvFloat("REC2_YON_SCALE", 1.0f);
    if (gRec2_gfx.yon_scale < 0.1f) {
        gRec2_gfx.yon_scale = 1.0f;
    }
    gRec2_gfx.fog = Rec2GfxEnvFloat("REC2_FOG", 0.0f) != 0.0f;
    gRec2_gfx.filter = Rec2GfxEnvFloat("REC2_FILTER", 0.0f) != 0.0f;
    gRec2_gfx.fog_distance = Rec2GfxEnvFloat("REC2_FOG_DISTANCE", 1.0f);
    if (gRec2_gfx.fog_distance < 0.1f) {
        gRec2_gfx.fog_distance = 1.0f;
    }
    gRec2_gfx.fps = Rec2GfxEnvFloat("REC2_FPS", 0.0f) != 0.0f;
    gRec2_gfx.sky_fog = Rec2GfxEnvFloat("REC2_SKY_FOG", 0.0f) != 0.0f;
    {
        const char* level = getenv("REC2_SKY_LEVEL");

        gRec2_gfx.sky_level = 3;
        if (level != NULL && level[0] >= '0' && level[0] <= '9') {
            /* percent, 20 to 100 in steps of 20 */
            int percent = atoi(level);

            gRec2_gfx.sky_level = percent <= 20 ? 0 : percent >= 100 ? 4 : (percent + 10) / 20 - 1;
        } else if (level != NULL && level[0] >= 'A' && level[0] <= 'E') {
            /* the letters A to E of earlier versions */
            gRec2_gfx.sky_level = level[0] - 'A';
        } else if (level != NULL && level[0] >= 'a' && level[0] <= 'e') {
            gRec2_gfx.sky_level = level[0] - 'a';
        }
    }
    gRec2_filter = gRec2_gfx.filter;
}

void C2_HOOK_FASTCALL Rec2GfxSave(void) {
    FILE* f = fopen("custom-graphics.txt", "w");

    if (f == NULL) {
        return;
    }
    fprintf(f, "# Graphics enhancements of rec2, written by the Custom graphics menu.\n");
    fprintf(f, "# MSAA: multisampling of the 3D view (0 = off, 2, 4, 8). Takes effect at the next start.\n");
    fprintf(f, "MSAA %d\n", gRec2_gfx.msaa);
    fprintf(f, "# YON_SCALE: draw distance multiplier (1 = original). The game's own fog is not scaled.\n");
    fprintf(f, "YON_SCALE %g\n", gRec2_gfx.yon_scale);
    fprintf(f, "# FOG: 1 = fog on every track (and ignore \"depth cueing off\"), 0 = as the original\n");
    fprintf(f, "FOG %d\n", gRec2_gfx.fog);
    fprintf(f, "# FOG_DISTANCE: multiplies the distances of the fog while FOG is 1 (0.5 = denser, 2 = thinner)\n");
    fprintf(f, "FOG_DISTANCE %g\n", gRec2_gfx.fog_distance);
    fprintf(f, "# FILTER: 1 = bilinear scaling of the 640x480 frame to the screen, 0 = nearest\n");
    fprintf(f, "FILTER %d\n", gRec2_gfx.filter);
    fprintf(f, "# FPS: 1 = show the frame rate during a race\n");
    fprintf(f, "FPS %d\n", gRec2_gfx.fps);
    fprintf(f, "# SKY_FOG: 1 = the sky texture is veiled by the fog that is active in the race (needs sky texture and a fog/darkness effect)\n");
    fprintf(f, "SKY_FOG %d\n", gRec2_gfx.sky_fog);
    fprintf(f, "# SKY_LEVEL: strength of the sky fog in percent, 20 (thin strip at the horizon) to 100 (almost fully fogged)\n");
    fprintf(f, "SKY_LEVEL %d\n", 20 * (gRec2_gfx.sky_level + 1));
    fclose(f);
}

float C2_HOOK_FASTCALL Rec2GfxYonScale(void) {

    Rec2GfxInit();
    return gRec2_gfx.yon_scale;
}

int C2_HOOK_FASTCALL Rec2GfxFogOn(void) {

    Rec2GfxInit();
    return gRec2_gfx.fog;
}

/* Average colour of the sky image just above the uniform "underground" rows at its bottom: the haze colour distant
 * objects fade into. Also notes the horizon row. Cached for the last sky image. */
tU32 C2_HOOK_FASTCALL Rec2SkyHorizonColour(br_pixelmap* pSky) {
    static br_pixelmap* cached_sky;
    static tU32 cached_colour;
    int row;
    int x;
    int first;
    long r = 0;
    long g = 0;
    long b = 0;
    long n = 0;

    if (pSky == NULL) {
        return 0;
    }
    if (pSky == cached_sky) {
        return cached_colour;
    }
    cached_sky = pSky;
    first = pSky->height - 1;
    {
        tU8 ground = ((tU8*)pSky->pixels)[pSky->row_bytes * first];

        while (first > 0 && ((tU8*)pSky->pixels)[pSky->row_bytes * first] == ground) {
            first--;
        }
    }
    gRec2_sky_horizon = (float)(first + 1) / (float)pSky->height;
    for (row = first; row > first - 12 && row >= 0; row--) {
        tU8* line = (tU8*)pSky->pixels + pSky->row_bytes * row;

        for (x = 0; x < pSky->width; x++) {
            tU32 c = ((tU32*)gRender_palette->pixels)[line[x]];

            r += (c >> 16) & 0xff;
            g += (c >> 8) & 0xff;
            b += c & 0xff;
            n++;
        }
    }
    cached_colour = (n != 0) ? (((tU32)(r / n) << 16) | ((tU32)(g / n) << 8) | (tU32)(b / n)) : 0;
    return cached_colour;
}

float C2_HOOK_FASTCALL Rec2SkyHorizon(void) {

    return gRec2_sky_horizon;
}

static tU32 Rec2GreyFog(tU32 pColour) {
    float r = (float)((pColour >> 16) & 0xff);
    float g = (float)((pColour >> 8) & 0xff);
    float b = (float)(pColour & 0xff);
    float grey = 0.3f * r + 0.59f * g + 0.11f * b;
    float k = Rec2GfxEnvFloat("REC2_FOG_GREY", 0.6f);

    return ((tU32)(r + (grey - r) * k) << 16) | ((tU32)(g + (grey - g) * k) << 8) | (tU32)(b + (grey - b) * k);
}

/* Colour the game's fog of this depth effect blends to (see FogAccordingToGPSCDE) */
tU32 C2_HOOK_FASTCALL Rec2GfxEffectColour(tDepth_effect* pEffect) {

    switch (pEffect->type) {
    case eDepth_effect_fog:
        return 0xf8f8f8;
    case eDepth_effect_colour:
        return ((tU32)pEffect->colour.red << 16) | ((tU32)pEffect->colour.green << 8) | (tU32)pEffect->colour.blue;
    default:
        return 0;
    }
}

/* Tracks without fog or darkness get one like Beaver City's (colour fog from 40% of the distance to the end), through
 * the game's own fog, with the end at the scaled draw distance. The colour is the greyed haze of the sky image, or
 * darkness without a sky. */
void C2_HOOK_FASTCALL Rec2GfxAdjustTrackFog(tDepth_effect* pEffect) {
    int end;

    if (!Rec2GfxFogOn() || pEffect->type != eDepth_effect_none) {
        return;
    }
    end = (int)floor(10.0 * log10((double)gRec2_gfx.yon_scale) + 0.5);
    if (end < 0) {
        end = 0;
    }
    pEffect->start = 4 - end;
    pEffect->end = end;
    if (pEffect->sky_texture != NULL) {
        tU32 colour = Rec2GreyFog(Rec2SkyHorizonColour(pEffect->sky_texture));

        pEffect->type = eDepth_effect_colour;
        pEffect->colour.red = (int)((colour >> 16) & 0xff);
        pEffect->colour.green = (int)((colour >> 8) & 0xff);
        pEffect->colour.blue = (int)(colour & 0xff);
    } else {
        pEffect->type = eDepth_effect_darkness;
        pEffect->colour.red = 0;
        pEffect->colour.green = 0;
        pEffect->colour.blue = 0;
    }
}

void C2_HOOK_FASTCALL Rec2SkyFogOn(tU32 pColour, float pHorizon) {

    gRec2_distance_fog[2] = (float)((pColour >> 16) & 0xff) / 255.0f;
    gRec2_distance_fog[3] = (float)((pColour >> 8) & 0xff) / 255.0f;
    gRec2_distance_fog[4] = (float)(pColour & 0xff) / 255.0f;
    gRec2_distance_fog[6] = 1.0f;
    gRec2_distance_fog[7] = pHorizon;
    /* [8]: how far above the horizon (fraction of the sky image) the fog reaches, [9]: how much of the fog colour
     * the top of the visible sky still gets */
    {
        static const float kSpread[5] = { 0.035f, 0.15f, 0.25f, 0.30f, 0.35f };
        static const float kVeil[5] = { 0.0f, 0.25f, 0.45f, 0.65f, 0.85f };
        int level = gRec2_gfx.sky_level;

        if (level < 0 || level > 4) {
            level = 3;
        }
        gRec2_distance_fog[8] = kSpread[level];
        gRec2_distance_fog[9] = kVeil[level];
    }
}

/* Applies the custom fog distance to a material the game has just set up for the current depth effect */
void C2_HOOK_FASTCALL Rec2ScaleFogMaterial(br_material* pMaterial) {

    if (!Rec2GfxFogOn() || !(pMaterial->flags & BR_MATF_FOG_LOCAL) || gRec2_gfx.fog_distance == 1.0f) {
        return;
    }
    pMaterial->fog_min *= gRec2_gfx.fog_distance;
    pMaterial->fog_max *= gRec2_gfx.fog_distance;
}

/* Frame rate (tenths of frames per second, averaged by the main loop) at the left of the screen during a race */
void C2_HOOK_FASTCALL Rec2DrawFps(void) {
    char text[32];

    if (!gRec2_gfx.fps) {
        return;
    }
    snprintf(text, sizeof(text), "%d.%d FPS", gFrame_rate / 10, gFrame_rate % 10);
    DRPixelmapText(gRender_screen, 8, 112, &gFonts[4], text, 200);
}

void C2_HOOK_FASTCALL Rec2SkyFogOff(void) {

    gRec2_distance_fog[6] = 0.0f;
}

#endif
