# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Copyright 2022-2026 rec2 developers

get_property(iforce2_shared_libs GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS)
if(iforce2_shared_libs)
    add_library(IForce2::IForce2 SHARED IMPORTED GLOBAL)
    set_property(TARGET IForce2::IForce2 PROPERTY IMPORTED_IMPLIB "${CMAKE_CURRENT_LIST_DIR}/lib/x86/iforce2.lib")
else()
    # No dynamic linking (e.g. Nintendo Switch): header-only stand-in, only the WIN32 platform uses the library
    add_library(IForce2::IForce2 INTERFACE IMPORTED GLOBAL)
endif()
set_property(TARGET IForce2::IForce2 PROPERTY INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}/include")
