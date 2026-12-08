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
 */

#ifdef REC2_MATCHING

#define Rec2GfxYonScale() 1.0f
#define Rec2ScaleYon(pYon) (pYon)
#define Rec2GfxFogOn() 0
#define Rec2GfxAdjustTrackFog(pEffect) ((void)0)
#define Rec2SkyFogOn(pColour, pHorizon) ((void)0)
#define Rec2SkyFogOff() ((void)0)
#define Rec2SkyHorizon() 0.0f
#define Rec2GfxAddMenuButton(pFrontend) ((void)0)
#define Rec2SkyHorizonColour(pSky) 0u
#define Rec2GfxEffectColour(pEffect) 0u

#else

#include "rec2_types.h"

typedef struct {
    int msaa;
    float yon_scale;
    int fog;
    int filter;
} tRec2_gfx;

extern tRec2_gfx gRec2_gfx;
extern int gRec2_filter;             /* read by the OpenGL driver every frame */
extern float gRec2_distance_fog[10]; /* read by the OpenGL driver: [2..4] colour, [6] sky fade on, [7] horizon row, [8] ramp */

extern void C2_HOOK_FASTCALL Rec2GfxInit(void);
extern void C2_HOOK_FASTCALL Rec2GfxSave(void);
extern float C2_HOOK_FASTCALL Rec2GfxYonScale(void);
#define Rec2ScaleYon(pYon) ((pYon) * Rec2GfxYonScale())
extern int C2_HOOK_FASTCALL Rec2GfxFogOn(void);
extern void C2_HOOK_FASTCALL Rec2GfxAdjustTrackFog(tDepth_effect* pEffect);
extern void C2_HOOK_FASTCALL Rec2SkyFogOn(tU32 pColour, float pHorizon);
extern void C2_HOOK_FASTCALL Rec2SkyFogOff(void);
extern float C2_HOOK_FASTCALL Rec2SkyHorizon(void);
extern void C2_HOOK_FASTCALL Rec2GfxAddMenuButton(tFrontend_spec* pFrontend);
extern tU32 C2_HOOK_FASTCALL Rec2SkyHorizonColour(br_pixelmap* pSky);
extern tU32 C2_HOOK_FASTCALL Rec2GfxEffectColour(tDepth_effect* pEffect);

#endif

#endif
