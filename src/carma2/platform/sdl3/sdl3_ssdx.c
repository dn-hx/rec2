#include "sdl3_ssdx.h"

tPD_S3_config gPD_S3_config;

int PDS3Init(void) {
    return 0;
}

void PDS3Stop(void) {
}

int SSDXStart(void *p_hWnd, int p_DirectDraw, int p_EnumerateDDX, int p_flags) {

    return 0;
}

void SSDXStop(void) {
}

const char *C2_HOOK_FASTCALL PDS3GetWorkingDirectory(void) {
    return ".";
}

int PDS3StopSampleChannel(tS3_channel *pChannel) {
    return 0;
}

void SSDXRelease(void) {
}

int PDS3UpdateChannelVolume(tS3_channel *pChannel) {
    return 0;
}

int PDS3UpdateChannelFrequency(tS3_channel *pChannel) {
    return 0;
}

int PDS3IsCDAPlaying(void) {
    return 0;
}

/* No audio backend yet: the DirectSound/MCI platform hooks of win32_sound.c do nothing. */
void C2_HOOK_FASTCALL PDS3UpdateCDAVolume(tS3_channel* pChannel, int pVolume) {
    (void) pChannel;
    (void) pVolume;
}

int C2_HOOK_FASTCALL PDS3StopMidiChannel2(tS3_channel* pChannel, int pArg2, int pArg3, int pArg4, int pArg5, int pArg6) {
    (void) pChannel;
    (void) pArg2;
    (void) pArg3;
    (void) pArg4;
    (void) pArg5;
    (void) pArg6;
    return 0;
}

int C2_HOOK_FASTCALL PDS3Return0_C(tS3_channel* pChannel) {
    (void) pChannel;
    return 0;
}

int C2_HOOK_FASTCALL PDS3Return0_B(void) {
    return 0;
}

int C2_HOOK_FASTCALL PDS3ResumeMidiChannel(tS3_channel* pChannel) {
    (void) pChannel;
    return 0;
}

int C2_HOOK_FASTCALL PDS3ResumeCDA(tS3_channel* pChannel) {
    (void) pChannel;
    return 0;
}

int C2_HOOK_FASTCALL PDS3PauseMidiChannel(tS3_channel* pChannel) {
    (void) pChannel;
    return 0;
}

int C2_HOOK_FASTCALL PDS3PauseCDA(volatile undefined4 pUnused_arg) {
    (void) pUnused_arg;
    return 0;
}

int C2_HOOK_FASTCALL PDReverseAudio(tS3_channel* pChannel) {
    (void) pChannel;
    return 0;
}
