# Carmageddon 2, revisited

[![Discord Carmageddon server](https://badgen.net/badge/icon/discord?icon=discord&label)](https://discord.gg/f5StsuP)

This project attempts to document 1998's Carmageddon 2 by writing equivalent C code.

When enough functions have been replaced, it should become possible to not need the retail binary anymore and let the game run on modern non-Windows systems.

## Status

<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_HW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_HW.svg">
</a>
<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.svg">
</a>
<a href="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_SW.html">
<img width="33%" src="https://gist.githubusercontent.com/madebr/92b121cfd427c51b771fb614b4c893f4/raw/CARMA2_CHEAT.svg">
</a>

## Native ports (64-bit, macOS, Nintendo Switch)

Besides the matching build, this tree can be built as a native 64-bit program that does not need the retail
executable: the game logic is the decompiled C, the platform layer is SDL3 and the renderer is OpenGL. It is not a
matching build, so reccmp percentages do not apply to it. You still need your own copy of the Carmageddon 2 game data.

- **64-bit (LP64)**: the decompiled code assumed 32-bit pointers and `int`. Pointers that were stored in 32-bit slots
  now use real pointer or handle types, raw byte offsets were replaced by named members, and the replay/network
  record layouts keep their original 32-bit format. The 32-bit matching build is unchanged by these edits.
- **macOS (and Linux)**: `-DREC2_PLATFORM=SDL3` selects the SDL3 platform layer (window, input, OpenGL, a software
  sound mixer with Ogg music). The BRender memory blitters, which were x86 assembly, are plain C on this path.
- **Nintendo Switch (aarch64)**: built with devkitA64 and the devkitPro SDL3 port into a homebrew `.nro`. Game data
  goes on the SD card in `sdmc:/switch/rec2/`. Controller buttons (including L/R chords) can be bound in the
  key-mapping screen, and A/B act as Enter in the menus.

```sh
# native build (macOS / Linux)
cmake -S . -B build -DREC2_PLATFORM=SDL3 -DREC2_VENDORED=ON
cmake --build build
# run from the folder that holds the game data
cd /path/to/carma2gamedata && /path/to/build/rec2_hw
```

The Switch build uses the toolchain file of the devkitPro image (`devkitpro/devkita64`):
`-DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake -DREC2_PLATFORM=SDL3 -DREC2_VENDORED=ON -DSDL3_DIR=<switch SDL3 install>/lib/cmake/SDL3`.

## Requirements

- Carmageddon 2: this project needs the original game data function
- MSVC 5 SP3

## Build requirements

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
- madebr's [status gist](https://gist.github.com/madebr/92b121cfd427c51b771fb614b4c893f4) provides the progress images above.
