#ifndef GUARD_33_DEPTH_H
#define GUARD_33_DEPTH_H

#include "c2_hooks.h"
#include "brender/brender.h"
#include "rec2_types.h"

extern int gHas_sky_texture;
extern br_pixelmap* gDepth_shade_table;

// Log2

// CalculateWrappingMultiplier

extern br_scalar C2_HOOK_FASTCALL DepthCueingShiftToDistance(int pDistance);

extern void C2_HOOK_FASTCALL FogAccordingToGPSCDE(br_material* pMaterial);

extern void C2_HOOK_FASTCALL FogCars(void);

// extern void C2_HOOK_FASTCALL FrobFog(void);

extern void C2_HOOK_FASTCALL MungeSkyVs(br_model* pModel, br_material* pMaterial);

extern void C2_HOOK_FASTCALL InstantDepthChange(tDepth_effect_type pType, br_pixelmap* pSky_texture, int pStart, int pEnd, int pRed, int pGreen, int pBlue, int pParam_8);

// Tan

// EdgeU

extern void C2_HOOK_FASTCALL MungeSkyModel(br_actor* pCamera, br_model* pModel);

// CreateHorizonModel

extern void C2_HOOK_FASTCALL LoadDepthTable(char* pName, br_pixelmap** pTable, int* pPower);

extern void C2_HOOK_FASTCALL InitDepthEffects(void);

extern void C2_HOOK_FASTCALL DoHorizon(br_pixelmap* pRender_buffer, br_pixelmap* pDepth_buffer, br_actor* pCamera, br_matrix34* pCamera_to_world);
// DoDepthCue

// DoFog

// DepthEffect

extern void C2_HOOK_FASTCALL RenderLollipops(br_pixelmap* pRender_buffer, br_pixelmap* pDepth_buffer, br_actor* pCamera, br_matrix34* pCamera_to_world);

extern void C2_HOOK_FASTCALL DepthEffectSky(br_pixelmap* pRender_buffer, br_pixelmap* pDepth_buffer, br_actor* pCamera, br_matrix34* pCamera_to_world);

extern void C2_HOOK_FASTCALL DoWobbleCamera(br_actor* pCamera);
// DoDrugWobbleCamera

// DoSubaquaCam

extern void C2_HOOK_FASTCALL DoSpecialCameraEffect(br_actor* pCamera, br_matrix34* pCamera_to_world);

extern void C2_HOOK_FASTCALL ReduceDepthStart(void);

extern void C2_HOOK_FASTCALL AssertYons(void);

extern void C2_HOOK_FASTCALL IncreaseYon(void);
extern void C2_HOOK_FASTCALL DecreaseYon(void);
extern void C2_HOOK_STDCALL SetYon(br_scalar pYon);

extern br_scalar C2_HOOK_STDCALL GetYon(void);

extern void C2_HOOK_STDCALL IncreaseAngle(void);

extern int C2_HOOK_FASTCALL GetSkyTextureOn(void);

#include "rec2-gfx.h"

extern void C2_HOOK_FASTCALL SetSkyTextureOn(int skyTextureOn);

extern void C2_HOOK_FASTCALL ToggleSkyQuietly(void);

extern void C2_HOOK_FASTCALL ToggleSky(void);
extern int C2_HOOK_FASTCALL GetDepthCueingOn(void);

extern void C2_HOOK_FASTCALL SetDepthCueingOn(int pOn);

extern void C2_HOOK_FASTCALL ToggleDepthCueingQuietly(void);

extern void C2_HOOK_FASTCALL ToggleDepthCueing(void);
extern void C2_HOOK_FASTCALL ChangeDepthEffect(void);

extern void C2_HOOK_FASTCALL MungeForwardSky(void);

extern void C2_HOOK_FASTCALL MungeRearviewSky(void);

extern void C2_HOOK_FASTCALL SkyTextureChanged(void);

extern void C2_HOOK_FASTCALL SetSkyColour(br_colour c);

extern tDepth_effect_type gSwap_depth_effect_type;

extern br_pixelmap* gSwap_sky_texture;


#endif // GUARD_33_DEPTH_H
