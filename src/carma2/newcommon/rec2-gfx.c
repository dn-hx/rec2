#include "rec2-gfx.h"

#ifndef REC2_MATCHING

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "globvars.h"
#include "platform.h"
#include "00-car.h"
#include "19-font.h"
#include "globvrpb.h"
#include "18-graphics2.h"
#include "32-spark.h"

tRec2_gfx gRec2_gfx = { -1, 1.0f, 0, 0, 1.0f, 0, 0, 3 };
int gRec2_filter;
void (*gRec2_prewarm_hook)(void);
void (*gRec2_prewarm_report_hook)(void); /* TEST-AID: prewarm usage report, set by the OpenGL driver */

/* Called at the end of the race loading, while the loading screen is still shown: the OpenGL driver uploads all
 * textures of the race now instead of on first sight. On the Switch each upload costs about 2 ms, so the textures
 * that came into view while the start camera swings down made 70-120 ms frames. */
void C2_HOOK_FASTCALL Rec2GfxPrewarmTextures(void) {
    if (gRec2_prewarm_hook != NULL) {
        gRec2_prewarm_hook();
    }
}

/* read by the OpenGL driver: multisampling only while a race runs */
int Rec2GfxRacing(void) {
    return gProgram_state.racing;
}
int gRec2_hud_overlay_window;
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
    gRec2_gfx.mipmap = Rec2GfxEnvFloat("REC2_MIPMAP", 0.0f) != 0.0f;
    gRec2_gfx.aniso = (int)Rec2GfxEnvFloat("REC2_ANISO", 0.0f);
    gRec2_gfx.tex_linear = Rec2GfxEnvFloat("REC2_TEX_LINEAR", 0.0f) != 0.0f;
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
    fprintf(f, "# MIPMAP: 1 = mipmaps for the textures, less shimmer on distant textures (0 = off). Takes effect at the next start.\n");
    fprintf(f, "MIPMAP %d\n", gRec2_gfx.mipmap);
    fprintf(f, "# ANISO: anisotropic filtering, 2 to 16, sharper textures at flat angles (0 = off, needs MIPMAP). Takes effect at the next start.\n");
    fprintf(f, "ANISO %d\n", gRec2_gfx.aniso);
    fprintf(f, "# TEX_LINEAR: 1 = bilinear filtering also for the textures the game draws point-sampled (0 = as the game asks). Takes effect at the next start.\n");
    fprintf(f, "TEX_LINEAR %d\n", gRec2_gfx.tex_linear);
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

/* ---- measurement aid, see rec2-gfx.h ---- */

extern int gRec2_cnt[8];
/* filled by the OpenGL driver (d3dgl.c) where it is used; stay 0 elsewhere */
int gRec2_gl_cnt[12];
unsigned long long gRec2_gl_t[11];
unsigned long long gRec2_gl_tick_hz;
static int gPerf_enabled = -1;

static FILE* gPerf_file;
static unsigned int gPerf_section_start[kRec2Perf_count];
static unsigned int gPerf_section_sum[kRec2Perf_count];
static unsigned int gPerf_last_frame;
static unsigned int gPerf_window_start;
static unsigned int gPerf_first_frame;
static unsigned int gPerf_frames;
static unsigned int gPerf_frame_sum;
static unsigned int gPerf_frame_max;
static unsigned int gPerf_elapsed_s;

static int Rec2PerfOn(void) {

    if (gPerf_enabled < 0) {
        const char* file = getenv("REC2_PERF_FILE");

        gPerf_enabled = getenv("REC2_PERF") != NULL;
        if (gPerf_enabled && getenv("REC2_LOG_HOST") != NULL) {
            /* TEST-AID: network log (platform/sdl3/main.c): no file on the SD card */
            gPerf_file = stderr;
        } else if (gPerf_enabled) {
            gPerf_file = fopen(file != NULL ? file : "perf-log.txt", "w");
            if (gPerf_file == NULL) {
                gPerf_enabled = 0;
            }
        }
    }
    return gPerf_enabled;
}

void C2_HOOK_FASTCALL Rec2PerfBegin(int pSection) {

    if (Rec2PerfOn()) {
        gPerf_section_start[pSection] = (unsigned int)PDGetMicroseconds();
    }
}

void C2_HOOK_FASTCALL Rec2PerfEnd(int pSection) {

    if (gPerf_enabled > 0) {
        gPerf_section_sum[pSection] += (unsigned int)PDGetMicroseconds() - gPerf_section_start[pSection];
    }
}

/* TEST-AID (REC2_SPARK_TEST=1): a burst of sparks at the player's car every 100 ms of a race, to compare how sparks
 * are drawn by different builds and settings */
static void Rec2SparkTest(void) {
    static int on = -1;
    static unsigned int last;
    unsigned int now;
    br_actor* car;
    br_vector3 pos;
    br_vector3 v;
    br_vector3 force;

    if (on < 0) {
        on = getenv("REC2_SPARK_TEST") != NULL;
    }
    car = gProgram_state.current_car.car_master_actor;
    if (!on || !gProgram_state.racing || car == NULL) {
        return;
    }
    now = (unsigned int)PDGetMicroseconds();
    if (now - last < 100000u) {
        return;
    }
    last = now;
    /* half a car length ahead, a little above the ground: in front of the camera, seen from behind */
    pos.v[0] = car->t.t.mat.m[3][0] - car->t.t.mat.m[2][0] * 0.6f + car->t.t.mat.m[1][0] * 0.1f;
    pos.v[1] = car->t.t.mat.m[3][1] - car->t.t.mat.m[2][1] * 0.6f + car->t.t.mat.m[1][1] * 0.1f;
    pos.v[2] = car->t.t.mat.m[3][2] - car->t.t.mat.m[2][2] * 0.6f + car->t.t.mat.m[1][2] * 0.1f;
    v.v[0] = car->t.t.mat.m[0][0] * 2.0f;
    v.v[1] = car->t.t.mat.m[0][1] * 2.0f + 1.0f;
    v.v[2] = car->t.t.mat.m[0][2] * 2.0f;
    force.v[0] = car->t.t.mat.m[0][0] * 4.0f;
    force.v[1] = 1.0f;
    force.v[2] = car->t.t.mat.m[0][2] * 4.0f;
    CreateSparks(&pos, &v, &force, 3.0f, &gProgram_state.current_car);
}

/* TEST-AID: LONGFRAME log (with REC2_PERF): the main loop marks source lines; a frame over 60 ms (LONGFRAME_MS <ms> in
 * test-config.txt) logs every stretch between two marks that took 5 ms or more (2 ms below a 60 ms limit), so a stall
 * can be pinned to a few calls */
static int gPerf_mark_line[256];
static unsigned int gPerf_mark_us[256];
static int gPerf_mark_count;

/* TEST-AID: mark ids: a plain line number is 21-mainloop.c; kRec2PerfMark_car + line is 00-car.c, kRec2PerfMark_phil +
 * line is 60-phil.c, kRec2PerfMark_gfx + line is 16-graphics1.c, kRec2PerfMark_ctl + line is 53-controls.c (written as
 * car:<line> / phil:<line> / gfx:<line> / ctl:<line>) */
static const char* Rec2PerfMarkName(int pId, char* pBuf, size_t pSize) {
    if (pId >= kRec2PerfMark_phil) {
        snprintf(pBuf, pSize, "phil:%d", pId - kRec2PerfMark_phil);
    } else if (pId >= kRec2PerfMark_ctl) {
        snprintf(pBuf, pSize, "ctl:%d", pId - kRec2PerfMark_ctl);
    } else if (pId >= kRec2PerfMark_gfx) {
        snprintf(pBuf, pSize, "gfx:%d", pId - kRec2PerfMark_gfx);
    } else if (pId >= kRec2PerfMark_car) {
        snprintf(pBuf, pSize, "car:%d", pId - kRec2PerfMark_car);
    } else {
        snprintf(pBuf, pSize, "%d", pId);
    }
    return pBuf;
}

/* TEST-AID: REC2_PERF is set (PHYSSTEP log in 60-phil.c) */
int C2_HOOK_FASTCALL Rec2PerfEnabled(void) {
    return Rec2PerfOn();
}

/* TEST-AID: LOADMARK <step>: ms since "DoGame entered" and since the previous mark (stderr). */
void C2_HOOK_FASTCALL Rec2LoadMark(const char* pName) {
    static unsigned int first_us;
    static unsigned int last_us;
    unsigned int now = (unsigned int)PDGetMicroseconds();

    if (strcmp(pName, "DoGame entered") == 0) {
        first_us = now;
        last_us = now;
    }
    fprintf(stderr, "LOADMARK %-34s %7.0f ms  (+%.0f ms)\n", pName, (double)(now - first_us) / 1000.0, (double)(now - last_us) / 1000.0);
    last_us = now;
}

void C2_HOOK_FASTCALL Rec2PerfMark(int pLine) {
    unsigned int now;
    int i;

    if (gPerf_enabled <= 0) {
        return;
    }
    now = (unsigned int)PDGetMicroseconds();
    if (gPerf_mark_count > 0 && pLine <= gPerf_mark_line[0]) {
        /* back at the top of the loop: the frame just finished */
        unsigned int total = now - gPerf_mark_us[0];
        static unsigned int limit_us;
        static unsigned int stretch_us;

        if (limit_us == 0) {
            const char* text = getenv("REC2_LONGFRAME_MS");

            limit_us = (text != NULL && atoi(text) > 0) ? (unsigned int)atoi(text) * 1000u : 60000u;
            stretch_us = limit_us < 60000u ? 2000u : 5000u;
        }
        if (total > limit_us && total < 5000000u) {
            char text[1024];
            char from[24];
            char to[24];
            int len;

            len = snprintf(text, sizeof(text), "LONGFRAME %.1f ms:", total / 1000.0f);
            for (i = 1; i <= gPerf_mark_count && len < (int)sizeof(text) - 40; i++) {
                unsigned int t = i < gPerf_mark_count ? gPerf_mark_us[i] : now;
                unsigned int d = t - gPerf_mark_us[i - 1];

                if (d >= stretch_us) {
                    len += snprintf(text + len, sizeof(text) - len, " %s-%s %.1f",
                        Rec2PerfMarkName(gPerf_mark_line[i - 1], from, sizeof(from)),
                        Rec2PerfMarkName(i < gPerf_mark_count ? gPerf_mark_line[i] : pLine, to, sizeof(to)), d / 1000.0f);
                }
            }
            fprintf(gPerf_file, "%s\n", text);
        }
        gPerf_mark_count = 0;
    }
    if (gPerf_mark_count < 256) {
        gPerf_mark_line[gPerf_mark_count] = pLine;
        gPerf_mark_us[gPerf_mark_count] = now;
        gPerf_mark_count += 1;
    }
}

void C2_HOOK_FASTCALL Rec2PerfFrame(void) {
    unsigned int now;
    unsigned int dt;
    int i;

    Rec2SparkTest();
    if (!Rec2PerfOn()) {
        return;
    }
    now = (unsigned int)PDGetMicroseconds();
    if (gPerf_last_frame != 0 && now - gPerf_last_frame < 2000000u) {
        dt = now - gPerf_last_frame;
        gPerf_frame_sum += dt;
        if (dt > gPerf_frame_max) {
            gPerf_frame_max = dt;
        }
        gPerf_frames += 1;
    } else {
        /* first frame, or the race was paused: start a new window */
        gPerf_window_start = now;
        gPerf_frames = 0;
        gPerf_frame_sum = 0;
        gPerf_frame_max = 0;
        for (i = 0; i < kRec2Perf_count; i++) {
            gPerf_section_sum[i] = 0;
        }
        memset(gRec2_cnt, 0, sizeof(gRec2_cnt));
        memset(gRec2_gl_cnt, 0, sizeof(gRec2_gl_cnt));
        memset(gRec2_gl_t, 0, sizeof(gRec2_gl_t));
        if (gPerf_first_frame == 0) {
            gPerf_first_frame = now;
        }
    }
    gPerf_last_frame = now;
    if (gPerf_frames != 0 && now - gPerf_window_start >= 1000000u) {
        float n = (float)gPerf_frames;

        gPerf_elapsed_s = (now - gPerf_first_frame) / 1000000u;
        fprintf(gPerf_file, "t=%u fps=%.1f frame_ms=%.1f max_ms=%.1f render_ms=%.1f swap_ms=%.1f autopilot_ms=%.2f cars=%d\n",
            gPerf_elapsed_s, 1000000.0f * n / (float)gPerf_frame_sum, gPerf_frame_sum / n / 1000.0f, gPerf_frame_max / 1000.0f,
            gPerf_section_sum[kRec2Perf_render] / n / 1000.0f, gPerf_section_sum[kRec2Perf_swap] / n / 1000.0f,
            gPerf_section_sum[kRec2Perf_autopilot] / n / 1000.0f, gNum_active_cars);
        fprintf(gPerf_file, "  per frame: boxtests=%.0f rejected=%.0f accepted=%.0f clip=%.0f models=%.0f faces=%.0f drawcalls=%.0f verts=%.0f\n",
            gRec2_cnt[0] / n, gRec2_cnt[1] / n, gRec2_cnt[2] / n, gRec2_cnt[3] / n, gRec2_cnt[4] / n, gRec2_cnt[5] / n,
            gRec2_gl_cnt[0] / n, gRec2_gl_cnt[1] / n);
        fprintf(gPerf_file, "  gl per frame: dips=%.0f readbacks=%.2f uploads=%.2f hashes=%.1f hash_kb=%.0f texuploads=%.2f locks=%.2f fills=%.2f overlay_locks=%.2f overlay_rows=%.0f\n",
            gRec2_gl_cnt[9] / n, gRec2_gl_cnt[2] / n, gRec2_gl_cnt[3] / n, gRec2_gl_cnt[4] / n, gRec2_gl_cnt[8] / n, gRec2_gl_cnt[5] / n,
            gRec2_gl_cnt[6] / n, gRec2_gl_cnt[7] / n, gRec2_gl_cnt[10] / n, gRec2_gl_cnt[11] / n);
        if (gRec2_gl_tick_hz != 0) {
            float k = 1000.0f / (float)gRec2_gl_tick_hz / n;

            fprintf(gPerf_file, "  gl ms per frame: dip=%.2f vtx=%.2f bind=%.2f state=%.2f draw=%.2f shadowup=%.2f readback=%.2f hash=%.2f texup=%.2f flip=%.2f texgl=%.2f\n",
                gRec2_gl_t[0] * k, gRec2_gl_t[1] * k, gRec2_gl_t[2] * k, gRec2_gl_t[3] * k, gRec2_gl_t[4] * k,
                gRec2_gl_t[5] * k, gRec2_gl_t[6] * k, gRec2_gl_t[7] * k, gRec2_gl_t[8] * k, gRec2_gl_t[9] * k, gRec2_gl_t[10] * k);
        }
        memset(gRec2_gl_t, 0, sizeof(gRec2_gl_t));
        memset(gRec2_cnt, 0, sizeof(gRec2_cnt));
        memset(gRec2_gl_cnt, 0, sizeof(gRec2_gl_cnt));
        fflush(gPerf_file);
        gPerf_window_start = now;
        gPerf_frames = 0;
        gPerf_frame_sum = 0;
        gPerf_frame_max = 0;
        for (i = 0; i < kRec2Perf_count; i++) {
            gPerf_section_sum[i] = 0;
        }
    }
}

#endif
