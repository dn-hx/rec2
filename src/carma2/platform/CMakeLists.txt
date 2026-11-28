# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Copyright 2022-2026 rec2 developers

foreach(edition ${REC2_EDITIONS})
    add_library(c2_platform${edition} STATIC
        platform.h
        rec2_logging.c
    )

    add_library(c2_platform_brender${edition} STATIC
        platform.h
    )

    if(REC2_PLATFORM_WIN32)
        target_sources(c2_platform_brender${edition} PRIVATE
            win32/win32_br_platform.c
        )
        target_sources(c2_platform${edition} PRIVATE
            win32/win32_ssdx.c
            win32/win32_ssdx.h
            win32/win32_sound.c
            win32/win32_sound.h
            win32/win32_dinput.c
            win32/win32_dinput.h
            win32/win32_windows.c
            win32/win32_windows.h
            win32/win32.c
            win32/win32.h
            win32/win32net.c
            win32/win32net.h
            win32/winmain.c
        )
        target_compile_definitions(c2_platform${edition}
            PUBLIC
                DIRECTINPUT_VERSION=0x0500
                DIRECTSOUND_VERSION=0x0500
        )
        find_library(DSOUND_LIBRARY NAMES dsound)
        find_library(WINMM_LIBRARY NAMES winmm)
        find_library(WS2_32_LIBRARY NAMES ws2_32)
        option(SOUND_ENABLED "Enable sound with DirectSound" ON)
        target_link_libraries(c2_platform${edition}
            PRIVATE
                DirectX::dinput
                DirectX::dxguid
                winmm
                # wsock32 (not ws2_32): the original imports WSOCK32.dll, so the import thunks
                # only match reccmp when the same DLL is linked (workv3 behaviour).
                wsock32
                IForce2::IForce2
        )
        if(SOUND_ENABLED)
            target_link_libraries(c2_platform${edition} PRIVATE dsound)
            target_compile_definitions(c2_platform${edition} PRIVATE DSOUND_ENABLED)
        endif()
        if(edition STREQUAL "_sw")
            target_link_libraries(c2_platform${edition} PRIVATE ddraw)
        endif()
    elseif(REC2_PLATFORM_SDL3)
        target_sources(c2_platform_brender${edition} PRIVATE
            sdl3/sdl3_br_platform.c
            sdl3/sdl3_br_platform.h
        )
        target_link_libraries(c2_platform_brender${edition} PRIVATE SDL3::SDL3)
        target_sources(c2_platform${edition} PRIVATE
            sdl3/main.c
            sdl3/sdl3.c
            sdl3/sdl3.h
            sdl3/sdl3_input.c
            sdl3/sdl3_input.h
            sdl3/sdl3_net.c
            sdl3/sdl3_net.h
            sdl3/sdl3_sound.c
            sdl3/sdl3_sound.h
            sdl3/sdl3_ssdx.c
            sdl3/sdl3_ssdx.h
        )
        target_link_libraries(c2_platform${edition} PRIVATE SDL3::SDL3)
        # Vendored Ogg Vorbis decoder (public domain), used for the music tracks
        target_sources(c2_platform${edition} PRIVATE ${CMAKE_SOURCE_DIR}/external/stb_vorbis/stb_vorbis.c)
        set_source_files_properties(${CMAKE_SOURCE_DIR}/external/stb_vorbis/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "-w")
        if(WIN32)
            target_link_libraries(c2_platform${edition} PRIVATE ws2_32)
        endif()
    else()
        message(FATAL_ERROR "Unsupported platform")
    endif()

    if(REC2_PLATFORM_SDL3)
        find_package(SDL3 REQUIRED CONFIG)
        target_link_libraries(c2_platform${edition} PRIVATE brender_driver_d3d_native${edition})
    endif()

    target_include_directories(c2_platform${edition}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    )
    target_link_libraries(c2_platform${edition}
        PUBLIC
            BRender::Headers
            c2_newcommon${edition}
            c2_hooks
    )
    target_include_directories(c2_platform_brender${edition}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../src/include>"
    )
    target_link_libraries(c2_platform_brender${edition}
        PUBLIC
            BRender::Headers
            c2_hooks
    )

    add_executable(rec2${edition} WIN32
        $<TARGET_OBJECTS:c2_newcommon${edition}>
        $<TARGET_OBJECTS:c2_platform${edition}>
    )
    target_link_libraries(rec2${edition} PRIVATE
        BRender::BRender${edition}
        c2_newcommon${edition}
        c2_platform${edition}
    )
    if(MSVC)
        target_link_options(rec2${edition} PRIVATE "-MAP:$<TARGET_FILE_DIR:rec2${edition}>/$<TARGET_FILE_BASE_NAME:rec2${edition}>.map")
    endif()

    if(REC2_MATCHING)
        add_dependencies(rec2_hw brender_driver_d3d)

        set(CMAKE_C_FLAGS "/W3 /GX /DWIN32 /D_WINDOWS")
        set(CMAKE_C_FLAGS_DEBUG "/Gm /Od /D_DEBUG /MLd")
        set(CMAKE_C_FLAGS_RELEASE "/O0 /DNDEBUG /ML")
        set(CMAKE_C_FLAGS_RELWITHDEBINFO "/DNDEBUG /ML")
        set(CMAKE_C_FLAGS_MINSIZEREL "/DNDEBUG /ML")

        # No optimizations for win32/win32_sound.c
        set_property(SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32_dinput.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32_ssdx.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32net.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/winmain.c"
            APPEND PROPERTY COMPILE_OPTIONS "-O2;-Ob2")
    endif()
endforeach()

register_hw_sw_target(c2_platform)
register_hw_sw_target(c2_platform_brender)
register_hw_sw_target(rec2)

if(CMAKE_SYSTEM_NAME STREQUAL "NintendoSwitch")
    # Homebrew package: rec2_hw.nro. Game data is read from the SD card (see sdl3/main.c).
    nx_generate_nacp(OUTPUT rec2_hw.nacp NAME "Carmageddon 2 (rec2)" AUTHOR "rec2 developers" VERSION "0.1.0")
    nx_create_nro(rec2_hw NACP rec2_hw.nacp ICON ${CMAKE_CURRENT_SOURCE_DIR}/switch/icon.jpg)
endif()
