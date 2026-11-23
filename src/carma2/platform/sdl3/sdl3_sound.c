/*
 * SDL3 sound backend for the S3 layer: a small software mixer.
 *
 * The Windows platform layer (win32_sound.c) gives every sound descriptor a DirectSound buffer and sets volume,
 * pan and frequency on it. Here a descriptor owns decoded 16-bit mono samples (the handle returned by
 * PDS3CreateSoundBuffer) and every playing channel owns a voice in a fixed table. One SDL audio stream pulls
 * from a mixing callback that sums the voices into stereo float.
 *
 * Volume and pan follow DirectSound: both are attenuations in hundredths of a decibel.
 */
#include "sdl3_sound.h"

#include "platform.h"
#include "s3/internal/audio.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SOUND_MAX_VOICES 64
#define SOUND_DEVICE_RATE 44100
#define SOUND_MIN_RATE 100
#define SOUND_MAX_RATE 100000

typedef struct {
    Sint16* frames;
    int frame_count;
    int rate;
} tSound_sample;

typedef struct {
    tS3_channel* channel;
    tSound_sample* sample;
    double position;
    double step;
    float gain_left;
    float gain_right;
    int loop;
    int playing;
} tSound_voice;

tPD_S3_config gPD_S3_config;

static SDL_AudioStream* gSound_stream;
static SDL_Mutex* gSound_mutex;
static tSound_voice gSound_voices[SOUND_MAX_VOICES];
static int gSound_device_rate = SOUND_DEVICE_RATE;
static int gSound_initialized;
static int gSound_debug = -1;

static int SoundDebug(void) {
    if (gSound_debug < 0) {
        gSound_debug = SDL_getenv("REC2_SOUND_DEBUG") != NULL;
    }
    return gSound_debug;
}

static float DecibelGain(int pCenti_decibel) {
    return (float)pow(10.0, (double)pCenti_decibel / 2000.0);
}

static tSound_voice* FindVoice(tS3_channel* pChannel) {
    int i;

    for (i = 0; i < SOUND_MAX_VOICES; i++) {
        if (gSound_voices[i].channel == pChannel) {
            return &gSound_voices[i];
        }
    }
    return NULL;
}

static tSound_voice* AllocateVoice(tS3_channel* pChannel) {
    tSound_voice* voice;
    int i;

    voice = FindVoice(pChannel);
    if (voice != NULL) {
        return voice;
    }
    for (i = 0; i < SOUND_MAX_VOICES; i++) {
        if (gSound_voices[i].channel == NULL) {
            memset(&gSound_voices[i], 0, sizeof(gSound_voices[i]));
            gSound_voices[i].channel = pChannel;
            gSound_voices[i].gain_left = 1.0f;
            gSound_voices[i].gain_right = 1.0f;
            return &gSound_voices[i];
        }
    }
    /* Out of voices: steal one that has finished */
    for (i = 0; i < SOUND_MAX_VOICES; i++) {
        if (!gSound_voices[i].playing) {
            memset(&gSound_voices[i], 0, sizeof(gSound_voices[i]));
            gSound_voices[i].channel = pChannel;
            gSound_voices[i].gain_left = 1.0f;
            gSound_voices[i].gain_right = 1.0f;
            return &gSound_voices[i];
        }
    }
    return NULL;
}

static void MixVoices(float* pOut, int pFrame_count) {
    int v;
    int i;

    for (v = 0; v < SOUND_MAX_VOICES; v++) {
        tSound_voice* voice = &gSound_voices[v];
        tSound_sample* sample = voice->sample;
        float* out;

        if (!voice->playing || sample == NULL || sample->frame_count <= 0) {
            continue;
        }
        out = pOut;
        for (i = 0; i < pFrame_count; i++) {
            int index = (int)voice->position;
            float fraction;
            float s0;
            float s1;
            float value;

            if (index >= sample->frame_count) {
                if (!voice->loop) {
                    voice->playing = 0;
                    break;
                }
                voice->position -= (double)sample->frame_count;
                index = (int)voice->position;
                if (index >= sample->frame_count) {
                    index = 0;
                    voice->position = 0.0;
                }
            }
            fraction = (float)(voice->position - (double)index);
            s0 = (float)sample->frames[index] * (1.0f / 32768.0f);
            if (index + 1 < sample->frame_count) {
                s1 = (float)sample->frames[index + 1] * (1.0f / 32768.0f);
            } else if (voice->loop) {
                s1 = (float)sample->frames[0] * (1.0f / 32768.0f);
            } else {
                s1 = s0;
            }
            value = s0 + (s1 - s0) * fraction;
            out[0] += value * voice->gain_left;
            out[1] += value * voice->gain_right;
            out += 2;
            voice->position += voice->step;
        }
    }
}

static void SDLCALL SoundStreamCallback(void* pUserdata, SDL_AudioStream* pStream, int pAdditional_amount, int pTotal_amount) {
    float buffer[1024 * 2];
    int frames_wanted;

    (void)pUserdata;
    (void)pTotal_amount;
    frames_wanted = pAdditional_amount / (int)(sizeof(float) * 2);
    while (frames_wanted > 0) {
        int frames = frames_wanted > 1024 ? 1024 : frames_wanted;
        int i;

        memset(buffer, 0, (size_t)frames * 2 * sizeof(float));
        SDL_LockMutex(gSound_mutex);
        MixVoices(buffer, frames);
        SDL_UnlockMutex(gSound_mutex);
        for (i = 0; i < frames * 2; i++) {
            if (buffer[i] > 1.0f) {
                buffer[i] = 1.0f;
            } else if (buffer[i] < -1.0f) {
                buffer[i] = -1.0f;
            }
        }
        SDL_PutAudioStreamData(pStream, buffer, frames * 2 * (int)sizeof(float));
        frames_wanted -= frames;
    }
}

int C2_HOOK_FASTCALL PDS3Init(void) {
    SDL_AudioSpec spec;

    if (gSound_initialized) {
        return 1;
    }
    strcpy(gS3_path_separator, "/");
    strcpy(gS3_sound_folder_name, "SOUND");
    memset(&gPD_S3_config, 0, sizeof(gPD_S3_config));
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "sound: SDL audio init failed: %s\n", SDL_GetError());
        return 0;
    }
    gSound_mutex = SDL_CreateMutex();
    if (gSound_mutex == NULL) {
        return 0;
    }
    memset(&spec, 0, sizeof(spec));
    spec.format = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq = SOUND_DEVICE_RATE;
    gSound_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, SoundStreamCallback, NULL);
    if (gSound_stream == NULL) {
        fprintf(stderr, "sound: cannot open audio device: %s\n", SDL_GetError());
        SDL_DestroyMutex(gSound_mutex);
        gSound_mutex = NULL;
        return 0;
    }
    gSound_device_rate = SOUND_DEVICE_RATE;
    memset(gSound_voices, 0, sizeof(gSound_voices));
    S3Enable();
    gPD_S3_config.free_direct_sound = 1;
    gPD_S3_config.independent_pitch = 0;
    gSound_initialized = 1;
    SDL_ResumeAudioStreamDevice(gSound_stream);
    if (SoundDebug()) {
        fprintf(stderr, "sound: mixer started at %d Hz\n", gSound_device_rate);
    }
    return 1;
}

void C2_HOOK_FASTCALL PDS3Stop(void) {
    if (!gSound_initialized) {
        return;
    }
    gSound_initialized = 0;
    SDL_DestroyAudioStream(gSound_stream);
    gSound_stream = NULL;
    SDL_DestroyMutex(gSound_mutex);
    gSound_mutex = NULL;
}

void* C2_HOOK_FASTCALL PDS3CreateSoundBuffer(tS3_wav_info* pWav_info, void* pWav_buffer) {
    tSound_sample* sample;
    const tS3_wav_chunk_info_header* header;
    int bytes_per_sample;
    int channels;
    int i;

    (void)pWav_buffer;
    header = pWav_info->wav_info_header;
    if (!gSound_initialized || header == NULL || pWav_info->samples == NULL || pWav_info->sample_size <= 0) {
        return NULL;
    }
    if (header->type_format != 1 || (header->bits_per_sample != 8 && header->bits_per_sample != 16)) {
        return NULL;
    }
    channels = header->number_of_channels >= 1 ? header->number_of_channels : 1;
    bytes_per_sample = header->bits_per_sample / 8;
    sample = SDL_calloc(1, sizeof(*sample));
    if (sample == NULL) {
        return NULL;
    }
    sample->frame_count = pWav_info->sample_size / (bytes_per_sample * channels);
    sample->rate = (int)header->sample_rate;
    sample->frames = SDL_malloc((size_t)(sample->frame_count > 0 ? sample->frame_count : 1) * sizeof(Sint16));
    if (sample->frames == NULL) {
        SDL_free(sample);
        return NULL;
    }
    for (i = 0; i < sample->frame_count; i++) {
        const Uint8* source = (const Uint8*)pWav_info->samples + (size_t)i * bytes_per_sample * channels;

        /* the first channel only: the game data is mono */
        if (bytes_per_sample == 1) {
            sample->frames[i] = (Sint16)(((int)source[0] - 128) * 256);
        } else {
            sample->frames[i] = (Sint16)(source[0] | (source[1] << 8));
        }
    }
    return sample;
}

void C2_HOOK_FASTCALL PDS3ReleaseSound(tS3_descriptor* pSound_descriptor) {
    tSound_sample* sample;
    int i;

    sample = pSound_descriptor->pd_handle;
    if (sample == NULL) {
        return;
    }
    if (gSound_mutex != NULL) {
        SDL_LockMutex(gSound_mutex);
    }
    for (i = 0; i < SOUND_MAX_VOICES; i++) {
        if (gSound_voices[i].sample == sample) {
            memset(&gSound_voices[i], 0, sizeof(gSound_voices[i]));
        }
    }
    if (gSound_mutex != NULL) {
        SDL_UnlockMutex(gSound_mutex);
    }
    SDL_free(sample->frames);
    SDL_free(sample);
    pSound_descriptor->pd_handle = NULL;
}

int C2_HOOK_FASTCALL PDReverseAudio(tS3_channel* pChannel) {
    tSound_sample* sample;
    int i;

    if (pChannel->descriptor == NULL || pChannel->descriptor->pd_handle == NULL) {
        return 1;
    }
    sample = pChannel->descriptor->pd_handle;
    SDL_LockMutex(gSound_mutex);
    for (i = 0; i < sample->frame_count / 2; i++) {
        Sint16 tmp = sample->frames[i];

        sample->frames[i] = sample->frames[sample->frame_count - 1 - i];
        sample->frames[sample->frame_count - 1 - i] = tmp;
    }
    SDL_UnlockMutex(gSound_mutex);
    return 0;
}

int C2_HOOK_FASTCALL PDS3UpdateChannelVolume(tS3_channel* pChannel) {
    if (pChannel->type == 0) {
        float mult = (float)pChannel->volume_multiplier;
        float out_volume = (float)pChannel->owner_outlet->volume;

        if (pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type && pChannel->descriptor->pd_handle != NULL) {
            int ds_volume = (int)(mult * (out_volume / 255.0) * 11.764705882352942);
            int pan = 0;
            int have_pan = 0;

            ds_volume = ds_volume - 3000;
            if (ds_volume < -9999) {
                ds_volume = -9999;
            }
            if (ds_volume > 0) {
                ds_volume = 0;
            }
            if (gS3_callbacks.on_sample_channel_set_volume != NULL) {
                gS3_callbacks.on_sample_channel_set_volume(pChannel, (int)mult);
            }
            if (ds_volume != 0 && pChannel->spatial_sound) {
                pan = (int)(pChannel->field_0x28 * 9999.0);
                if (pan < -9999) {
                    pan = -9999;
                }
                if (pan > 9999) {
                    pan = 9999;
                }
                if (gS3_callbacks.on_sample_channel_set_pan != NULL) {
                    gS3_callbacks.on_sample_channel_set_pan(pChannel, pChannel->field_0x28);
                }
                have_pan = 1;
            }
            SDL_LockMutex(gSound_mutex);
            {
                tSound_voice* voice = FindVoice(pChannel);

                if (voice != NULL) {
                    float gain = DecibelGain(ds_volume);

                    voice->gain_left = gain;
                    voice->gain_right = gain;
                    if (have_pan) {
                        if (pan > 0) {
                            voice->gain_left = gain * DecibelGain(-pan);
                        } else if (pan < 0) {
                            voice->gain_right = gain * DecibelGain(pan);
                        }
                    }
                }
            }
            SDL_UnlockMutex(gSound_mutex);
        }
    } else if (pChannel->type == 2) {
        PDS3UpdateCDAVolume(pChannel, pChannel->owner_outlet->volume);
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3UpdateChannelFrequency(tS3_channel* pChannel) {
    if (pChannel->type == 0 && pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type) {
        tSound_voice* voice;
        int rate;

        rate = pChannel->rate < SOUND_MAX_RATE ? pChannel->rate : SOUND_MAX_RATE;
        if (rate < SOUND_MIN_RATE) {
            rate = SOUND_MIN_RATE;
        }
        SDL_LockMutex(gSound_mutex);
        voice = FindVoice(pChannel);
        if (voice != NULL) {
            voice->step = (double)rate / (double)gSound_device_rate;
        }
        SDL_UnlockMutex(gSound_mutex);
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3PlaySample(tS3_channel* pChannel) {
    if (pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type && gSound_initialized) {
        tSound_sample* sample = pChannel->descriptor->pd_handle;

        if (sample != NULL) {
            tSound_voice* voice;

            if (SoundDebug()) {
                fprintf(stderr, "sound: play %s rate=%d vol=%d loop=%d\n", pChannel->descriptor->path != NULL ? pChannel->descriptor->path : "?", pChannel->rate, pChannel->volume_multiplier, pChannel->repetitions == 0);
            }
            SDL_LockMutex(gSound_mutex);
            voice = AllocateVoice(pChannel);
            if (voice != NULL) {
                voice->sample = sample;
                voice->position = 0.0;
                voice->step = (double)(sample->rate > 0 ? sample->rate : 22050) / (double)gSound_device_rate;
                voice->loop = pChannel->repetitions == 0;
                voice->playing = 1;
            }
            SDL_UnlockMutex(gSound_mutex);
        }
        PDS3UpdateChannelVolume(pChannel);
        PDS3UpdateChannelFrequency(pChannel);
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3StopSampleChannel(tS3_channel* pChannel) {
    if (pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type && pChannel->descriptor->pd_handle != NULL && gSound_initialized) {
        tSound_voice* voice;

        SDL_LockMutex(gSound_mutex);
        voice = FindVoice(pChannel);
        if (voice != NULL) {
            memset(voice, 0, sizeof(*voice));
        }
        SDL_UnlockMutex(gSound_mutex);
        if (gS3_callbacks.on_sample_channel_stop != NULL && pChannel->active) {
            gS3_callbacks.on_sample_channel_stop(pChannel);
        }
    }
    if (pChannel->active) {
        pChannel->needs_service = 1;
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3IsSamplePlaying(tS3_channel* pChannel) {
    if (pChannel->descriptor != NULL && pChannel->descriptor->type == pChannel->type && gSound_initialized) {
        tSound_voice* voice;
        int playing = 0;

        SDL_LockMutex(gSound_mutex);
        voice = FindVoice(pChannel);
        if (voice != NULL) {
            playing = voice->playing;
        }
        SDL_UnlockMutex(gSound_mutex);
        if (playing) {
            return 1;
        }
    }
    PDS3StopSampleChannel(pChannel);
    return 0;
}

void C2_HOOK_FASTCALL S3ServiceChannels(tS32 pDelta_time) {
    tS3_outlet* outlet;
    tS3_channel* channel;

    (void)pDelta_time;
    for (outlet = gS3_state.outlets; outlet != NULL; outlet = outlet->next) {
        for (channel = outlet->channel_list; channel != NULL; channel = channel->next) {
            S3ServiceChannel(channel);
        }
    }
}
