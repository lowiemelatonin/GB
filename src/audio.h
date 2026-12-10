#ifndef AUDIO_H
#define AUDIO_H
#include <stdint.h>
#include <SDL2/SDL.h>

#define AUDIO_RATE 44100

typedef struct {
    SDL_AudioDeviceID dev;
} Audio;

int audio_init(Audio *a);
void audio_push(Audio *a, const int16_t *s, int n);
uint32_t audio_queued(Audio *a);
void audio_close(Audio *a);

#endif
