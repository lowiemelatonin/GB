#include "audio.h"

int audio_init(Audio *a){
    if(SDL_InitSubSystem(SDL_INIT_AUDIO) != 0){
        fprintf(stderr, "SDL Audio: %s\n", SDL_GetError());
        return 1;
    }

    SDL_AudioSpec want = {0};
    SDL_AudioSpec have;
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = NULL;

    a->dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if(a->dev == 0){
        fprintf(stderr, "SDL Audio: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 1;
    }
    SDL_PauseAudioDevice(a->dev, 0);
    return 0;
}

void audio_push(Audio *a, const int16_t *s, int n){
    SDL_QueueAudio(a->dev, s, n * 2 * sizeof(int16_t));
}

uint32_t audio_queued(Audio *a){
    return SDL_GetQueuedAudioSize(a->dev);
}

void audio_close(Audio *a){
    SDL_CloseAudioDevice(a->dev);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
