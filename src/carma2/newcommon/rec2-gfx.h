#ifndef REC2_GFX_H
#define REC2_GFX_H

/*
 * Optional graphics enhancements of the port. All are off by default and cannot appear in the reccmp build.
 * Settings come from custom-graphics.txt (loaded into REC2_* environment variables at start-up by the platform
 * code) and can be changed at run time by the "Custom graphics" menu, which saves the file again.
 *
 *   msaa        multisampling of the 3D view (0, 2, 4, 8); takes effect at the next start
 *   yon_scale   multiplies the camera's draw distance; the game's own fog distances stay untouched
 *   fog         1: the game's fog is always on (ignores "depth cueing off") and tracks without fog get one
 *   filter      1: bilinear scaling of the 640x480 frame to the screen
 *   fog_distance multiplies the distances of the fog (only while fog is on); 1 = as set by the track or the default
 *   fps         1: shows the frame rate during a race
 *   sky_fog     1: the sky texture is veiled with the colour of the fog that is active in the race
 *   sky_level   strength of the sky fog, 0..4 = 20% (thin strip at the horizon) .. 100% (almost completely fogged); 80% by default
 */

#ifdef REC2_MATCHING

#define Rec2GfxYonScale() 1.0f
#define Rec2ScaleYon(pYon) (pYon)
#define Rec2GfxFogOn() 0
#define Rec2SkyFogWanted() 0
#define Rec2GfxAdjustTrackFog(pEffect) ((void)0)
#define Rec2SkyFogOn(pColour, pHorizon) ((void)0)
#define Rec2SkyFogOff() ((void)0)
#define Rec2SkyHorizon() 0.0f
#define Rec2GfxAddMenuButton(pFrontend) ((void)0)
#define Rec2ScaleFogMaterial(pMaterial) ((void)0)
#define Rec2DrawFps() ((void)0)
#define Rec2DrawAutopilot() ((void)0) /* TEST-AID */
#define Rec2PerfBegin(pSection) ((void)0)
#define Rec2PerfEnd(pSection) ((void)0)
#define Rec2PerfFrame() ((void)0)
#define Rec2PerfMark(pLine) ((void)0)
#define Rec2LoadMark(pName) ((void)0) /* TEST-AID */
#define Rec2AutodriveApply() ((void)0)
#define Rec2SkyHorizonColour(pSky) 0u
#define Rec2GfxEffectColour(pEffect) 0u
#define Rec2HudOverlayWindow(pOn) ((void)0)

#else

#include "rec2_types.h"

typedef struct {
    int msaa;
    float yon_scale;
    int fog;
    int filter;
    float fog_distance;
    int fps;
    int sky_fog;
    int sky_level; /* 0..4 = 20%..100% */
    int mipmap;    /* read by the OpenGL driver at start; only carried through the file here */
    int aniso;
    int tex_linear;
} tRec2_gfx;

extern tRec2_gfx gRec2_gfx;
extern int gRec2_filter;             /* read by the OpenGL driver every frame */
extern void (*gRec2_prewarm_hook)(void); /* set by the OpenGL driver: uploads all stored textures once */
extern void (*gRec2_prewarm_report_hook)(void); /* TEST-AID: logs which prewarmed textures the race used */
extern float gRec2_distance_fog[10]; /* read by the OpenGL driver: [2..4] colour, [6] sky fade on, [7] horizon row, [8] ramp */

extern void C2_HOOK_FASTCALL Rec2GfxInit(void);
extern void C2_HOOK_FASTCALL Rec2GfxPrewarmTextures(void);
extern void C2_HOOK_FASTCALL Rec2GfxSave(void);
extern float C2_HOOK_FASTCALL Rec2GfxYonScale(void);
#define Rec2ScaleYon(pYon) ((pYon) * Rec2GfxYonScale())
extern int C2_HOOK_FASTCALL Rec2GfxFogOn(void);
#define Rec2SkyFogWanted() (gRec2_gfx.sky_fog)
extern void C2_HOOK_FASTCALL Rec2GfxAdjustTrackFog(tDepth_effect* pEffect);
extern void C2_HOOK_FASTCALL Rec2SkyFogOn(tU32 pColour, float pHorizon);
extern void C2_HOOK_FASTCALL Rec2SkyFogOff(void);
extern float C2_HOOK_FASTCALL Rec2SkyHorizon(void);
extern void C2_HOOK_FASTCALL Rec2GfxAddMenuButton(tFrontend_spec* pFrontend);
extern void C2_HOOK_FASTCALL Rec2ScaleFogMaterial(br_material* pMaterial);
extern void C2_HOOK_FASTCALL Rec2DrawFps(void);
/* TEST-AID: the autopilot's current goal under the frame rate (53-controls.c) */
extern void C2_HOOK_FASTCALL Rec2DrawAutopilot(void);

/*
 * TEST-AID: measurement aid (REC2_PERF=1, set from test-config.txt): once a second during a race a line with the average and the
 * longest frame time and the time spent in the main parts of a frame goes to perf-log.txt, or to the network log when
 * LOG_HOST is set.
 */
enum { kRec2Perf_render, kRec2Perf_swap, kRec2Perf_autopilot, kRec2Perf_count };
extern void C2_HOOK_FASTCALL Rec2PerfBegin(int pSection);
extern void C2_HOOK_FASTCALL Rec2PerfEnd(int pSection);
extern void C2_HOOK_FASTCALL Rec2PerfFrame(void);
/* TEST-AID: time stamp at a source line of the main loop; a frame over 60 ms logs the stretches between the marks (LONGFRAME) */
extern void C2_HOOK_FASTCALL Rec2PerfMark(int pLine);
extern void C2_HOOK_FASTCALL Rec2LoadMark(const char* pName); /* TEST-AID: LOADMARK lines, time of the race loading steps */
/* TEST-AID: mark id offsets for marks outside 21-mainloop.c (Rec2PerfMark(kRec2PerfMark_car + __LINE__)) */
enum { kRec2PerfMark_car = 100000, kRec2PerfMark_gfx = 300000, kRec2PerfMark_ctl = 400000, kRec2PerfMark_phil = 600000 };
/* TEST-AID: REC2_PERF is set */
extern int C2_HOOK_FASTCALL Rec2PerfEnabled(void);
/* REC2_AUTOPILOT=2: applies what the opponents' driving code asked of the player's car; call it after ControlOurCar */
extern void C2_HOOK_FASTCALL Rec2AutodriveApply(void);
extern void C2_HOOK_FASTCALL Rec2ReapplyFog(void);
extern tU32 C2_HOOK_FASTCALL Rec2SkyHorizonColour(br_pixelmap* pSky);
extern tU32 C2_HOOK_FASTCALL Rec2GfxEffectColour(tDepth_effect* pEffect);
/* 1 while RenderAFrame draws the race HUD: the OpenGL driver may then hand out a write-only overlay for back buffer locks */
extern int gRec2_hud_overlay_window;
#define Rec2HudOverlayWindow(pOn) (gRec2_hud_overlay_window = (pOn))

#endif

#endif
