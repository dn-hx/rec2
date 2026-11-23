#ifndef D3D_OBJECT_H
#define D3D_OBJECT_H

#include "types.h"

#include "c2_hooks.h"

const char* C2_HOOK_CDECL _M_br_object_d3d_identifier(br_object* pSelf);

br_device* C2_HOOK_CDECL _M_br_object_d3d_device(br_object* pSelf);

#endif /* D3D_OBJECT_H */