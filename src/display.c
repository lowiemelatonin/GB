#include "display.h"
#include <stdio.h>

int display_init(Display *d, int scale){
    if(SDL_Init(SDL_INIT_VIDEO) != 0){
        fprintf(stderr, "SDL Init: %s\n", SDL_GetError());
        return 1;
    }

    d->window = SDL_CreateWindow(
        "GB",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_W * scale,
        SCREEN_H * scale,
        SDL_WINDOW_SHOWN
    );
    if(d->window == NULL){
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    d->renderer = SDL_CreateRenderer(d->window, -1, 0);
    if(d->renderer == NULL){
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(d->window);
        SDL_Quit();
        return 1;
    }

    d->texture = SDL_CreateTexture(
        d->renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        SCREEN_W, SCREEN_H
    );
    if(d->texture == NULL){
        fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(d->renderer);
        SDL_DestroyWindow(d->window);
        SDL_Quit();
        return 1;
    }
    return 0;
}

void display_present(Display *d, const uint32_t *fb){
    SDL_UpdateTexture(d->texture, NULL, fb, SCREEN_W * (int)sizeof(uint32_t));
    SDL_RenderClear(d->renderer);
    SDL_RenderCopy(d->renderer, d->texture, NULL, NULL);
    SDL_RenderPresent(d->renderer);
}

void display_keys(uint8_t *dpad, uint8_t *buttons){
    const uint8_t *k = SDL_GetKeyboardState(NULL);

    *dpad = 0;
    if(k[SDL_SCANCODE_RIGHT]) *dpad |= 0x01;
    if(k[SDL_SCANCODE_LEFT]) *dpad |= 0x02;
    if(k[SDL_SCANCODE_UP]) *dpad |= 0x04;
    if(k[SDL_SCANCODE_DOWN]) *dpad |= 0x08;

    *buttons = 0;
    if(k[SDL_SCANCODE_Z]) *buttons |= 0x01;
    if(k[SDL_SCANCODE_X]) *buttons |= 0x02;
    if(k[SDL_SCANCODE_BACKSPACE]) *buttons |= 0x04;
    if(k[SDL_SCANCODE_RETURN]) *buttons |= 0x08;
}
int display_poll(Display *d){
    (void)d;
    SDL_Event e;
    int running = 1;
    while(SDL_PollEvent(&e)){
        if(e.type == SDL_QUIT){
            running = 0;
        }
    }
    return running;
}

void display_close(Display *d){
    SDL_DestroyTexture(d->texture);
    SDL_DestroyRenderer(d->renderer);
    SDL_DestroyWindow(d->window);
    SDL_Quit();
}
