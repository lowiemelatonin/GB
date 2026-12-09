#ifndef DISPLAY_H
#define DISPLAY_H

#include <SDL2/SDL.h>
#include <stdint.h>

#define SCREEN_W 160
#define SCREEN_H 144

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
} Display;

int display_init(Display *d, int scale);
void display_present(Display *d, const uint32_t *fb);
int display_poll(Display *d);
void display_keys(uint8_t *dpad, uint8_t *buttons);
void display_close(Display *d);
#endif
