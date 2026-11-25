/*
 * Portable subset of the DirectDraw / Direct3D 5 declarations used by the D3D BRender driver.
 *
 * On Windows the driver uses the real <ddraw.h> and <d3d.h>. Elsewhere this header declares just the types,
 * constants and COM method names the driver needs, and d3dgl.c implements those methods over OpenGL and SDL.
 * Both sides of this interface are in this tree, so only field names and semantics matter here, not the exact
 * binary layout of the DirectX 5 SDK structures. Constant values follow the SDK.
 */
#ifndef D3D_D3DPORT_H
#define D3D_D3DPORT_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define FAR
#define CALLBACK
#define PASCAL
#define WINAPI
#define INVALID_HANDLE_VALUE ((void*)(intptr_t)-1)

typedef uint32_t DWORD;
typedef uint16_t WORD;
typedef uint8_t BYTE;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef uint32_t UINT;
typedef int32_t HRESULT;
typedef int32_t BOOL;
typedef void* LPVOID;
typedef char* LPSTR;
typedef BYTE* LPBYTE;
typedef WORD* LPWORD;
typedef void* HWND;
typedef void* HMODULE;
typedef void* HANDLE;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef uintptr_t DWORD_PTR;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);

#define TRUE 1
#define FALSE 0
#define SUCCEEDED(hr) ((HRESULT)(hr) >= 0)
#define FAILED(hr) ((HRESULT)(hr) < 0)

#define DD_OK 0
#define D3D_OK 0
#define DDERR_GENERIC ((HRESULT)0x80004005)
#define DDERR_UNSUPPORTED ((HRESULT)0x80004001)
#define D3DERR_GENERIC ((HRESULT)0x80004005)

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID IID;
typedef GUID CLSID;
typedef const GUID* REFIID;
typedef const GUID* REFCLSID;
typedef void IUnknown;

/* Interface and device identifiers; defined in d3dgl.c */
extern const GUID IID_IDirectDraw2;
extern const GUID IID_IDirect3D;
extern const GUID IID_IDirect3D2;
extern const GUID IID_IDirect3DTexture2;
extern const GUID IID_IDirect3DRampDevice;
extern const GUID IID_IDirect3DMMXDevice;
extern const GUID IID_IDirect3DHALDevice;

typedef struct {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT;
typedef RECT* LPRECT;

/* ---- DirectDraw ---- */

typedef struct {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwFourCC;
    DWORD dwRGBBitCount;
    DWORD dwRBitMask;
    DWORD dwGBitMask;
    DWORD dwBBitMask;
    union {
        DWORD dwAlphaBitDepth;
        DWORD dwRGBAlphaBitMask;
    };
} DDPIXELFORMAT;
typedef DDPIXELFORMAT* LPDDPIXELFORMAT;

typedef struct {
    DWORD dwCaps;
} DDSCAPS;
typedef DDSCAPS* LPDDSCAPS;

typedef struct {
    DWORD dwColorSpaceLowValue;
    DWORD dwColorSpaceHighValue;
} DDCOLORKEY;
typedef DDCOLORKEY* LPDDCOLORKEY;

typedef struct {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    LONG lPitch;
    DWORD dwBackBufferCount;
    DWORD dwZBufferBitDepth;
    DWORD dwAlphaBitDepth;
    LPVOID lpSurface;
    DDPIXELFORMAT ddpfPixelFormat;
    DDSCAPS ddsCaps;
} DDSURFACEDESC;
typedef DDSURFACEDESC* LPDDSURFACEDESC;

typedef struct {
    DWORD dwSize;
    DWORD dwFillColor;
} DDBLTFX;
typedef DDBLTFX* LPDDBLTFX;

typedef struct {
    DWORD dwSize;
    DWORD dwCaps;
    DWORD dwCaps2;
} DDCAPS_DX5;
typedef DDCAPS_DX5* LPDDCAPS;

#define DDSD_CAPS 0x00000001
#define DDSD_HEIGHT 0x00000002
#define DDSD_WIDTH 0x00000004
#define DDSD_PITCH 0x00000008
#define DDSD_BACKBUFFERCOUNT 0x00000020
#define DDSD_ZBUFFERBITDEPTH 0x00000040
#define DDSD_ALPHABITDEPTH 0x00000080
#define DDSD_LPSURFACE 0x00000800
#define DDSD_PIXELFORMAT 0x00001000

#define DDSCAPS_BACKBUFFER 0x00000004
#define DDSCAPS_COMPLEX 0x00000008
#define DDSCAPS_FLIP 0x00000010
#define DDSCAPS_PRIMARYSURFACE 0x00000200
#define DDSCAPS_SYSTEMMEMORY 0x00000800
#define DDSCAPS_TEXTURE 0x00001000
#define DDSCAPS_3DDEVICE 0x00002000
#define DDSCAPS_VIDEOMEMORY 0x00004000
#define DDSCAPS_ZBUFFER 0x00020000
#define DDSCAPS_ALLOCONLOAD 0x04000000
#define DDSCAPS_LOCALVIDMEM 0x10000000

#define DDPF_ALPHAPIXELS 0x00000001
#define DDPF_PALETTEINDEXED8 0x00000020
#define DDPF_RGB 0x00000040

#define DDLOCK_WAIT 0x00000001
#define DDBLT_COLORFILL 0x00000400
#define DDBLT_WAIT 0x01000000
#define DDFLIP_WAIT 0x00000001
#define DDCKEY_SRCBLT 0x00000008
#define DDSCL_FULLSCREEN 0x00000001
#define DDSCL_NORMAL 0x00000008
#define DDSCL_EXCLUSIVE 0x00000010
#define DDCAPS2_NO2DDURING3DSCENE 0x00000002

#define DDBD_8 0x00000800
#define DDBD_16 0x00000400
#define DDBD_24 0x00000200
#define DDBD_32 0x00000100

/* ---- Direct3D ---- */

typedef struct d3dgl_object d3dgl_object;
typedef d3dgl_object* LPDIRECTDRAW;
typedef d3dgl_object* LPDIRECTDRAW2;
typedef d3dgl_object* LPDIRECTDRAWSURFACE;
typedef d3dgl_object* LPDIRECT3D;
typedef d3dgl_object* LPDIRECT3D2;
typedef d3dgl_object* LPDIRECT3DDEVICE2;
typedef d3dgl_object* LPDIRECT3DVIEWPORT2;
typedef d3dgl_object* LPDIRECT3DMATERIAL2;
typedef d3dgl_object* LPDIRECT3DTEXTURE2;

typedef DWORD D3DTEXTUREHANDLE;
typedef DWORD D3DMATERIALHANDLE;
typedef DWORD D3DRENDERSTATETYPE;
typedef DWORD D3DPRIMITIVETYPE;
typedef DWORD D3DVERTEXTYPE;

typedef struct {
    float sx;
    float sy;
    float sz;
    float rhw;
    DWORD color;
    DWORD specular;
    float tu;
    float tv;
} D3DTLVERTEX;

typedef struct {
    float r;
    float g;
    float b;
    float a;
} D3DCOLORVALUE;

typedef struct {
    DWORD dwSize;
    D3DCOLORVALUE diffuse;
    D3DCOLORVALUE ambient;
    D3DCOLORVALUE specular;
    D3DCOLORVALUE emissive;
    float power;
    D3DTEXTUREHANDLE hTexture;
    DWORD dwRampSize;
} D3DMATERIAL;
typedef D3DMATERIAL* LPD3DMATERIAL;
typedef D3DMATERIALHANDLE* LPD3DMATERIALHANDLE;
typedef D3DTEXTUREHANDLE* LPD3DTEXTUREHANDLE;

typedef struct {
    LONG x1;
    LONG y1;
    LONG x2;
    LONG y2;
} D3DRECT;
typedef D3DRECT* LPD3DRECT;

typedef struct {
    DWORD dwSize;
    DWORD dwX;
    DWORD dwY;
    DWORD dwWidth;
    DWORD dwHeight;
    float dvClipX;
    float dvClipY;
    float dvClipWidth;
    float dvClipHeight;
    float dvMinZ;
    float dvMaxZ;
} D3DVIEWPORT2;
typedef D3DVIEWPORT2* LPD3DVIEWPORT2;
typedef D3DVIEWPORT2 D3DVIEWPORT;
typedef D3DVIEWPORT* LPD3DVIEWPORT;

typedef struct {
    DWORD dwSize;
    DWORD dwMiscCaps;
    DWORD dwRasterCaps;
    DWORD dwZCmpCaps;
    DWORD dwSrcBlendCaps;
    DWORD dwDestBlendCaps;
    DWORD dwAlphaCmpCaps;
    DWORD dwShadeCaps;
    DWORD dwTextureCaps;
    DWORD dwTextureFilterCaps;
    DWORD dwTextureBlendCaps;
    DWORD dwTextureAddressCaps;
} D3DPRIMCAPS;

typedef struct {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dcmColorModel;
    DWORD dwDevCaps;
    D3DPRIMCAPS dpcLineCaps;
    D3DPRIMCAPS dpcTriCaps;
    DWORD dwDeviceRenderBitDepth;
    DWORD dwDeviceZBufferBitDepth;
    DWORD dwMaxBufferSize;
    DWORD dwMaxVertexCount;
    DWORD dwMinTextureWidth;
    DWORD dwMinTextureHeight;
    DWORD dwMaxTextureWidth;
    DWORD dwMaxTextureHeight;
} D3DDEVICEDESC;
typedef D3DDEVICEDESC* LPD3DDEVICEDESC;

typedef HRESULT (*LPDDENUMMODESCALLBACK)(LPDDSURFACEDESC, LPVOID);
typedef HRESULT (*LPD3DENUMDEVICESCALLBACK)(GUID*, LPSTR, LPSTR, LPD3DDEVICEDESC, LPD3DDEVICEDESC, LPVOID);
typedef HRESULT (*LPD3DENUMTEXTUREFORMATSCALLBACK)(LPDDSURFACEDESC, LPVOID);
typedef BOOL (*LPDDENUMCALLBACKA)(GUID*, LPSTR, LPSTR, LPVOID);

#define D3DDD_COLORMODEL 0x00000001
#define D3DDD_DEVCAPS 0x00000002
#define D3DDD_TRICAPS 0x00000040
#define D3DDD_DEVICEZBUFFERBITDEPTH 0x00000100
#define D3DPTEXTURECAPS_PERSPECTIVE 0x00000001
#define D3DPTEXTURECAPS_POW2 0x00000002
#define D3DPTEXTURECAPS_ALPHA 0x00000004
#define D3DPTEXTURECAPS_TRANSPARENCY 0x00000008
#define D3DPTEXTURECAPS_SQUAREONLY 0x00000020

#define D3DCLEAR_TARGET 0x00000001
#define D3DCLEAR_ZBUFFER 0x00000002
#define D3DDP_DONOTCLIP 0x00000004
#define D3DDP_DONOTUPDATEEXTENTS 0x00000008

#define D3DVT_TLVERTEX 3

#define D3DPT_POINTLIST 1
#define D3DPT_LINELIST 2
#define D3DPT_LINESTRIP 3
#define D3DPT_TRIANGLELIST 4
#define D3DPT_TRIANGLESTRIP 5
#define D3DPT_TRIANGLEFAN 6

#define D3DRENDERSTATE_TEXTUREHANDLE 1
#define D3DRENDERSTATE_ANTIALIAS 2
#define D3DRENDERSTATE_TEXTUREADDRESS 3
#define D3DRENDERSTATE_TEXTUREPERSPECTIVE 4
#define D3DRENDERSTATE_ZENABLE 7
#define D3DRENDERSTATE_SHADEMODE 9
#define D3DRENDERSTATE_ZWRITEENABLE 14
#define D3DRENDERSTATE_ALPHATESTENABLE 15
#define D3DRENDERSTATE_TEXTUREMAG 17
#define D3DRENDERSTATE_TEXTUREMIN 18
#define D3DRENDERSTATE_SRCBLEND 19
#define D3DRENDERSTATE_DESTBLEND 20
#define D3DRENDERSTATE_TEXTUREMAPBLEND 21
#define D3DRENDERSTATE_CULLMODE 22
#define D3DRENDERSTATE_ZFUNC 23
#define D3DRENDERSTATE_ALPHAREF 24
#define D3DRENDERSTATE_ALPHAFUNC 25
#define D3DRENDERSTATE_DITHERENABLE 26
#define D3DRENDERSTATE_ALPHABLENDENABLE 27
#define D3DRENDERSTATE_FOGENABLE 28
#define D3DRENDERSTATE_FOGCOLOR 34
#define D3DRENDERSTATE_FOGTABLESTART 36
#define D3DRENDERSTATE_FOGTABLEEND 37
#define D3DRENDERSTATE_FLUSHBATCH 50

#define D3DSHADE_FLAT 1
#define D3DSHADE_GOURAUD 2
#define D3DCULL_NONE 1
#define D3DCULL_CW 2
#define D3DCULL_CCW 3
#define D3DCMP_NEVER 1
#define D3DCMP_LESS 2
#define D3DCMP_EQUAL 3
#define D3DCMP_LESSEQUAL 4
#define D3DCMP_GREATER 5
#define D3DCMP_NOTEQUAL 6
#define D3DCMP_GREATEREQUAL 7
#define D3DCMP_ALWAYS 8

/*
 * COM methods. The objects are plain structures (see d3dgl.c); each method name the driver calls maps to one
 * function of the emulation layer, with the object as its first argument as in the COM vtable calls.
 */
HWND d3dgl_get_window(void);
HRESULT d3dgl_DirectDrawCreate(GUID* pGuid, LPDIRECTDRAW* ppDD, IUnknown* pUnkOuter);
HRESULT d3dgl_DirectDrawEnumerateA(LPDDENUMCALLBACKA pCallback, LPVOID pContext);
ULONG d3dgl_Release(d3dgl_object* pObject);
HRESULT d3dgl_QueryInterface(d3dgl_object* pObject, REFIID pIid, LPVOID* ppOut);

HRESULT d3dgl_dd_GetCaps(d3dgl_object* p, LPDDCAPS pDriverCaps, LPDDCAPS pHelCaps);
HRESULT d3dgl_dd_CreateSurface(d3dgl_object* p, LPDDSURFACEDESC pDesc, LPDIRECTDRAWSURFACE* ppSurface, IUnknown* pUnkOuter);
HRESULT d3dgl_dd_SetCooperativeLevel(d3dgl_object* p, HWND hWnd, DWORD flags);
HRESULT d3dgl_dd_EnumDisplayModes(d3dgl_object* p, DWORD flags, LPDDSURFACEDESC pDesc, LPVOID pContext, LPDDENUMMODESCALLBACK pCallback);
HRESULT d3dgl_dd_SetDisplayMode(d3dgl_object* p, DWORD width, DWORD height, DWORD bpp, DWORD refresh, DWORD flags);
HRESULT d3dgl_dd_FlipToGDISurface(d3dgl_object* p);

HRESULT d3dgl_surf_Lock(d3dgl_object* p, LPRECT pRect, LPDDSURFACEDESC pDesc, DWORD flags, HANDLE hEvent);
HRESULT d3dgl_surf_Unlock(d3dgl_object* p, LPVOID pRect);
HRESULT d3dgl_surf_Blt(d3dgl_object* p, LPRECT pDstRect, LPDIRECTDRAWSURFACE pSrc, LPRECT pSrcRect, DWORD flags, LPDDBLTFX pFx);
HRESULT d3dgl_surf_SetColorKey(d3dgl_object* p, DWORD flags, LPDDCOLORKEY pKey);
HRESULT d3dgl_surf_Restore(d3dgl_object* p);
HRESULT d3dgl_surf_GetPixelFormat(d3dgl_object* p, LPDDPIXELFORMAT pFormat);
HRESULT d3dgl_surf_GetAttachedSurface(d3dgl_object* p, LPDDSCAPS pCaps, LPDIRECTDRAWSURFACE* ppSurface);
HRESULT d3dgl_surf_AddAttachedSurface(d3dgl_object* p, LPDIRECTDRAWSURFACE pSurface);
HRESULT d3dgl_surf_Flip(d3dgl_object* p, LPDIRECTDRAWSURFACE pOverride, DWORD flags);

HRESULT d3dgl_d3d_EnumDevices(d3dgl_object* p, LPD3DENUMDEVICESCALLBACK pCallback, LPVOID pContext);
HRESULT d3dgl_d3d_CreateDevice(d3dgl_object* p, REFCLSID pGuid, LPDIRECTDRAWSURFACE pSurface, LPDIRECT3DDEVICE2* ppDevice);
HRESULT d3dgl_d3d_CreateViewport(d3dgl_object* p, LPDIRECT3DVIEWPORT2* ppViewport, IUnknown* pUnkOuter);
HRESULT d3dgl_d3d_CreateMaterial(d3dgl_object* p, LPDIRECT3DMATERIAL2* ppMaterial, IUnknown* pUnkOuter);

HRESULT d3dgl_dev_BeginScene(d3dgl_object* p);
HRESULT d3dgl_dev_EndScene(d3dgl_object* p);
HRESULT d3dgl_dev_SetRenderState(d3dgl_object* p, D3DRENDERSTATETYPE type, DWORD value);
HRESULT d3dgl_dev_DrawIndexedPrimitive(d3dgl_object* p, D3DPRIMITIVETYPE primType, D3DVERTEXTYPE vertexType, LPVOID pVertices, DWORD vertexCount, LPWORD pIndices, DWORD indexCount, DWORD flags);
HRESULT d3dgl_dev_SetCurrentViewport(d3dgl_object* p, LPDIRECT3DVIEWPORT2 pViewport);
HRESULT d3dgl_dev_AddViewport(d3dgl_object* p, LPDIRECT3DVIEWPORT2 pViewport);
HRESULT d3dgl_dev_EnumTextureFormats(d3dgl_object* p, LPD3DENUMTEXTUREFORMATSCALLBACK pCallback, LPVOID pContext);

HRESULT d3dgl_vp_SetViewport(d3dgl_object* p, LPD3DVIEWPORT pViewport);
HRESULT d3dgl_vp_Clear(d3dgl_object* p, DWORD count, LPD3DRECT pRects, DWORD flags);
HRESULT d3dgl_vp_SetBackground(d3dgl_object* p, D3DMATERIALHANDLE hMaterial);

HRESULT d3dgl_mat_SetMaterial(d3dgl_object* p, LPD3DMATERIAL pMaterial);
HRESULT d3dgl_mat_GetHandle(d3dgl_object* p, LPDIRECT3DDEVICE2 pDevice, LPD3DMATERIALHANDLE pHandle);

HRESULT d3dgl_tex_GetHandle(d3dgl_object* p, LPDIRECT3DDEVICE2 pDevice, LPD3DTEXTUREHANDLE pHandle);
HRESULT d3dgl_tex_Load(d3dgl_object* p, LPDIRECT3DTEXTURE2 pSource);

#define IDirectDraw_Release(p) d3dgl_Release(p)
#define IDirectDraw2_Release(p) d3dgl_Release(p)
#define IDirectDraw_QueryInterface(p, iid, out) d3dgl_QueryInterface((p), (iid), (out))
#define IDirectDraw_GetCaps(p, a, b) d3dgl_dd_GetCaps((p), (a), (b))
#define IDirectDraw_CreateSurface(p, a, b, c) d3dgl_dd_CreateSurface((p), (a), (b), (c))
#define IDirectDraw2_SetCooperativeLevel(p, a, b) d3dgl_dd_SetCooperativeLevel((p), (a), (b))
#define IDirectDraw2_EnumDisplayModes(p, a, b, c, d) d3dgl_dd_EnumDisplayModes((p), (a), (b), (c), (d))
#define IDirectDraw2_SetDisplayMode(p, a, b, c, d, e) d3dgl_dd_SetDisplayMode((p), (a), (b), (c), (d), (e))
#define IDirectDraw2_FlipToGDISurface(p) d3dgl_dd_FlipToGDISurface(p)

#define IDirectDrawSurface_Release(p) d3dgl_Release(p)
#define IDirectDrawSurface_QueryInterface(p, iid, out) d3dgl_QueryInterface((p), (iid), (out))
#define IDirectDrawSurface_Lock(p, a, b, c, d) d3dgl_surf_Lock((p), (a), (b), (c), (d))
#define IDirectDrawSurface_Unlock(p, a) d3dgl_surf_Unlock((p), (a))
#define IDirectDrawSurface_Blt(p, a, b, c, d, e) d3dgl_surf_Blt((p), (a), (b), (c), (d), (e))
#define IDirectDrawSurface_SetColorKey(p, a, b) d3dgl_surf_SetColorKey((p), (a), (b))
#define IDirectDrawSurface_Restore(p) d3dgl_surf_Restore(p)
#define IDirectDrawSurface_GetPixelFormat(p, a) d3dgl_surf_GetPixelFormat((p), (a))
#define IDirectDrawSurface_GetAttachedSurface(p, a, b) d3dgl_surf_GetAttachedSurface((p), (a), (b))
#define IDirectDrawSurface_AddAttachedSurface(p, a) d3dgl_surf_AddAttachedSurface((p), (a))
#define IDirectDrawSurface_Flip(p, a, b) d3dgl_surf_Flip((p), (a), (b))

#define IDirect3D_Release(p) d3dgl_Release(p)
#define IDirect3D2_Release(p) d3dgl_Release(p)
#define IDirect3D2_EnumDevices(p, a, b) d3dgl_d3d_EnumDevices((p), (a), (b))
#define IDirect3D2_CreateDevice(p, a, b, c) d3dgl_d3d_CreateDevice((p), (a), (b), (c))
#define IDirect3D2_CreateViewport(p, a, b) d3dgl_d3d_CreateViewport((p), (a), (b))
#define IDirect3D2_CreateMaterial(p, a, b) d3dgl_d3d_CreateMaterial((p), (a), (b))

#define IDirect3DDevice2_Release(p) d3dgl_Release(p)
#define IDirect3DDevice2_BeginScene(p) d3dgl_dev_BeginScene(p)
#define IDirect3DDevice2_EndScene(p) d3dgl_dev_EndScene(p)
#define IDirect3DDevice2_SetRenderState(p, a, b) d3dgl_dev_SetRenderState((p), (a), (b))
#define IDirect3DDevice2_DrawIndexedPrimitive(p, a, b, c, d, e, f, g) d3dgl_dev_DrawIndexedPrimitive((p), (a), (b), (c), (d), (e), (f), (g))
#define IDirect3DDevice2_SetCurrentViewport(p, a) d3dgl_dev_SetCurrentViewport((p), (a))
#define IDirect3DDevice2_AddViewport(p, a) d3dgl_dev_AddViewport((p), (a))
#define IDirect3DDevice2_EnumTextureFormats(p, a, b) d3dgl_dev_EnumTextureFormats((p), (a), (b))

#define IDirect3DViewport2_Release(p) d3dgl_Release(p)
#define IDirect3DViewport2_SetViewport(p, a) d3dgl_vp_SetViewport((p), (a))
#define IDirect3DViewport2_SetViewport2(p, a) d3dgl_vp_SetViewport((p), (a))
#define IDirect3DViewport2_Clear(p, a, b, c) d3dgl_vp_Clear((p), (a), (b), (c))
#define IDirect3DViewport2_SetBackground(p, a) d3dgl_vp_SetBackground((p), (a))

#define IDirect3DMaterial2_Release(p) d3dgl_Release(p)
#define IDirect3DMaterial2_SetMaterial(p, a) d3dgl_mat_SetMaterial((p), (a))
#define IDirect3DMaterial2_GetHandle(p, a, b) d3dgl_mat_GetHandle((p), (a), (b))

#define IDirect3DTexture2_Release(p) d3dgl_Release(p)
#define IDirect3DTexture2_GetHandle(p, a, b) d3dgl_tex_GetHandle((p), (a), (b))
#define IDirect3DTexture2_Load(p, a) d3dgl_tex_Load((p), (a))

#endif
