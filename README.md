# Carmageddon 2, revisited

[![Discord Carmageddon server](https://badgen.net/badge/icon/discord?icon=discord&label)](https://discord.gg/f5StsuP)

This project attempts to document 1998's Carmageddon 2 by writing equivalent C code.

When enough functions have been replaced, it should become possible to not need the retail binary anymore and let the game run on modern non-Windows systems.

## Status

<p align="center"><img width="40%" src="docs/status/CARMA2_HW.svg"></p>

Measured with `reccmp` on the matching MSVC build of this branch (2026-12-01, `CARMA2_HW.EXE`): 3536 functions match exactly.

## Native builds

**Playable on the native ports.** The native builds (64-bit Linux, macOS, Nintendo Switch) run the decompiled game
logic and have been ported to 64 bit. Besides the pointer size (pointers that were stored in 32-bit slots now use real
pointer types), this needed a few more changes: raw 32-bit byte offsets into structures were replaced by named members,
the action replay records keep their 32-bit layout and store pointers as handles, and BRender's variadic token values
are pointer-sized. These parts work fine:

- menu and race loading
- racing and car physics
- crashing, damage and smashing
- pedestrians
- action replay

Network play has not been worked on for the native ports. You need your own
copy of the Carmageddon 2 game data (for sale at [gog.com](https://www.gog.com/en/game/carmageddon_2_carpocalypse_now)
and [steam](https://store.steampowered.com/app/282030/Carmageddon_2_Carpocalypse_Now/)); the data is never part of this
repository.

### Screenshots

Taken on a Nintendo Switch with the `.nro` built from this branch.

<table>
<tr><td><img src="docs/screenshots/switch-01.jpg" width="100%"></td><td><img src="docs/screenshots/switch-02.jpg" width="100%"></td><td><img src="docs/screenshots/switch-03.jpg" width="100%"></td></tr>
<tr><td><img src="docs/screenshots/switch-04.jpg" width="100%"></td><td><img src="docs/screenshots/switch-05.jpg" width="100%"></td><td><img src="docs/screenshots/switch-06.jpg" width="100%"></td></tr>
<tr><td><img src="docs/screenshots/switch-07.jpg" width="100%"></td><td><img src="docs/screenshots/switch-08.jpg" width="100%"></td><td><img src="docs/screenshots/switch-09.jpg" width="100%"></td></tr>
</table>

The native builds are based on the matching port, but have gone through several rounds of debugging on the different
platforms. They also partly replace functions that do not match properly with port-only versions, which are compiled
only when the matching build is switched off (`REC2_MATCHING=OFF`). An example is the matrix solver of the collision
response: the partly reconstructed `RQMatrixSolveNoNegatives` returned wrong impulses for some systems, so the native
builds use a separate solver for the same linear complementarity problem.

## Building the native ports

The native builds are not matching builds, so reccmp percentages do not apply to them. They use SDL3 for window,
input and audio, and OpenGL for rendering. All three use the same CMake options:
`-DREC2_PLATFORM=SDL3 -DREC2_VENDORED=ON`. In every case, fetch the vendored libraries first:

```sh
git submodule update --init external/libtiff/libtiff external/zlib/zlib
```

### Linux x86-64 (64-bit)

You need a C compiler (GCC or Clang), CMake, Ninja, and the development files of [SDL3](https://github.com/libsdl-org/SDL)
(3.2 or newer, built from source if your distribution does not ship it) and OpenGL/EGL.

```sh
cmake -S . -B build -GNinja -DREC2_PLATFORM=SDL3 -DREC2_VENDORED=ON
# add -DSDL3_DIR=/path/to/sdl3/lib/cmake/SDL3 if SDL3 is not installed system-wide
cmake --build build
```

Run it from the folder that holds the game data (the one with `DATA/`, `CARMA2_HW.EXE` and `music/`):

```sh
cd /path/to/carma2gamedata
/path/to/rec2/build/rec2_hw
# if no OpenGL context can be created: SDL_VIDEO_FORCE_EGL=1 /path/to/rec2/build/rec2_hw
```

The CD audio tracks are played from `music/TrackNN.ogg` (as in the GOG release). The key bindings come from the
game's own `KEYMAP` files in the game data and can be changed on the controls screen.

### macOS

The build is the Linux one with the macOS toolchain: install the tools with Homebrew (`brew install cmake ninja sdl3`)
and run the same two CMake commands as above. The OpenGL context is a 3.2 core profile, which macOS provides. Apple
silicon builds compile with `-ffp-contract=off`, because the game compares floating point values exactly and relies on
x86-style rounding. The macOS build is less tested than the Linux and Switch ones.

### Nintendo Switch

The Switch build is a homebrew `.nro` for devkitA64 (aarch64). You need [devkitPro](https://devkitpro.org/) with the
Switch toolchain (the `devkitpro/devkita64` Docker image works) and devkitPro's SDL3 port
([devkitPro/SDL](https://github.com/devkitPro/SDL), branch `switch-sdl-3.4`), built and installed with the devkitPro
toolchain file.

```sh
cmake -S . -B build-switch -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake \
    -DCMAKE_BUILD_TYPE=Release -DREC2_PLATFORM=SDL3 -DREC2_VENDORED=ON \
    -DSDL3_DIR=/path/to/switch-sdl3-install/lib/cmake/SDL3
cmake --build build-switch --target rec2_hw_nro
```

The result is `build-switch/src/carma2/platform/rec2_hw.nro`. Copy it to `sdmc:/switch/` on the SD card and put the game
data (`DATA/`, `music/`, ...) in `sdmc:/switch/rec2/`. Create an empty file `sdmc:/switch/rec2/debug_log` to get
`rec2_log.txt` next to the data.

Switch specific adaptations:

- **Fullscreen 16:9**: the picture fills the whole screen. The 4:3 frame is stretched to 16:9 and the 3D camera aspect
  is widened to compensate, so the world is not distorted.
- **+ / -**: Enter / Escape. In the menus, A and B are Enter as well.
- **Right stick**: moves the mouse cursor in the menus.
- **L / R**: left / right mouse button.
- **Double button assignment**: L or R together with another button can be bound as one control (shown as `L+X`,
  `R+A`, ...). Plain buttons are bound as usual.
- **Camera control**: in a race the arrow keys that move the camera are L + D-pad. The D-pad alone is a bindable button.
- **Parental controls**: homebrew is not covered by the console's own rating check, and the game is rated 18+. When
  parental controls are on with an age limit below 18 (and not temporarily unlocked), the game runs without
  pedestrians and the loading screen says so.
- The left stick and the triggers steer and drive through the game's joystick support.

## Matching build (Windows, MSVC)

- 32-bit x86 compiler:
  - MSVC 11.0 (Visual Studio 97 SP3) compiler for matching build, or
  - a modern MinGW or MSVC toolchain
- DirectX SDK: we need `dinput` and `dxguid`.
  - MinGW provides these libraries out-of-the box
  - MSVC does not ship with a *DirectX SDK*: this [time-period correct version on archive.org](https://archive.org/details/MicrosoftDirectX7SDK) works perfect.
- [libtiff](http://www.libtiff.org/): this library is used to convert tiff images to BRender pixelmaps

## Goals

- Exact same behavior as the original
- Matching binary
- Every single commit should compile and work: this enables `git-bisect` to search for regressions

## License

rec2 is licensed under the [MPL-2.0 (Mozilla Public License 2.0)](https://www.mozilla.org/en-US/MPL/)

## Credits

- The [DethRace](https://github.com/dethrace-labs/dethrace/) project: Carmageddon 2 is a continuation of Carmageddon 1.
- [SDL3](https://github.com/libsdl-org/SDL): window, input, audio and OpenGL context of the native builds.
- [devkitPro](https://github.com/devkitPro) (the `devkita64` toolchain image and the [SDL port for the Switch](https://github.com/devkitPro/SDL)): the Nintendo Switch build.
- [foone/BRender-v1.3.2](https://github.com/foone/BRender-v1.3.2) (MIT, (c) 1998 Argonaut): readable reference for the BRender pixel-copy routines that were x86 assembly (`pm_mem_*` blitters), rewritten as C for the non-matching builds.
- [stb_vorbis](https://github.com/nothings/stb) by Sean Barrett (public domain / MIT): decodes the `music/TrackNN.ogg` files that replace the CD audio.
- [madebr/dxsdk](https://github.com/madebr/dxsdk), [libtiff](https://gitlab.com/libtiff/libtiff) and [zlib](https://github.com/madler/zlib): vendored build dependencies.
- The port-only matrix solver (`RqLcpSolve*` in `49-physics.c`) was implemented for this project, following the Cottle-Dantzig principal pivoting method for linear complementarity problems; no code was taken from another project.
- madebr's [status gist](https://gist.github.com/madebr/92b121cfd427c51b771fb614b4c893f4): the layout of the progress image above.
