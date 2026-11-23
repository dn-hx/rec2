# stb_vorbis

Single-file Ogg Vorbis decoder by Sean Barrett, **v1.25**, public domain (dual-licensed MIT / Unlicense; see the end
of `stb_vorbis.c`).

- Source: https://github.com/nothings/stb/blob/master/stb_vorbis.c (downloaded 2026-11-23, unmodified)
- Used by: `src/carma2/platform/sdl3/sdl3_sound.c` to play the `music/TrackNN.ogg` files that replace the CD audio
  tracks in the GOG release of Carmageddon 2.
- It is compiled as its own translation unit with warnings disabled (see `src/carma2/platform/CMakeLists.txt`).
