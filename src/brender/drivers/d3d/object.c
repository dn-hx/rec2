#include "object.h"

#include "device.h"

// FUNCTION: D3D 0x10001380
const char* C2_HOOK_CDECL _M_br_object_d3d_identifier(br_object* pSelf) {
    br_object_d3d* self = (br_object_d3d*)pSelf;

    return self->identifier;
}

// FUNCTION: D3D 0x10001390
br_device* C2_HOOK_CDECL _M_br_object_d3d_device(br_object* pSelf) {

    return (br_device*)&DriverDeviceD3D;
}