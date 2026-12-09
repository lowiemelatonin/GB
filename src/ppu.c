#include "ppu.h"
#include "display.h"

void ppu_init(PPU *p, uint32_t *fb){
    p->dots = 0;
    p->mode = 0;
    p->frame_ready = 0;
    p->fb = fb;
}


static void render_bg_line(PPU *p, Bus *bus){
    uint8_t ly = bus->io[0x44];
    uint8_t lcdc = bus->io[0x40];
    uint8_t scx = bus->io[0x43];
    uint8_t scy = bus->io[0x42];
    uint8_t bgp = bus->io[0x47];

    if(!(lcdc & 0x01)){
        for(int x = 0; x < SCREEN_W; x++) p->fb[ly * SCREEN_W + x] = shades[0];
        return;
    }

    uint16_t map_base = (lcdc & 0x08) ? 0x9C00 : 0x9800;

    for(int x = 0; x < SCREEN_W; x++){
        uint8_t px = x + scx;
        uint8_t py = ly + scy;

        uint8_t tile = bus->vram[map_base - 0x8000 + (py / 8) * 32 + (px / 8)];
        uint16_t tile_addr = (lcdc & 0x10) ? tile * 16 : 0x1000 + (int8_t)tile * 16;

        uint8_t lo = bus->vram[tile_addr + (py % 8) * 2];
        uint8_t hi = bus->vram[tile_addr + (py % 8) * 2 + 1];

        int bit = 7 - (px % 8);
        uint8_t id = (((hi >> bit) & 1) << 1) | ((lo >> bit) & 1);

        uint8_t shade = (bgp >> (id * 2)) & 3;
        p->fb[ly * SCREEN_W + x] = shades[shade];
    }
}

void ppu_step(PPU *p, Bus *bus, uint8_t cycles){
    for(uint8_t i = 0; i < cycles; i++){
        if(!(bus->io[0x40] & 0x80)){
            p->dots = 0;
            p->mode = 0;
            bus->io[0x44] = 0;
            bus->io[0x41] &= 0xFC;
            continue;
        }
        p->dots++;

        if(p->dots == 456){
            p->dots = 0;
            bus->io[0x44] = (bus->io[0x44] + 1) % 154;

            if(bus->io[0x44] == 144){
                bus->io[0x0F] |= 0x01;
                p->frame_ready = 1;
            }
        }

        uint8_t ly = bus->io[0x44];
        if(p->dots == 252 && ly < 144){
            render_bg_line(p, bus);
        }

        if(ly >= 144)           p->mode = 1;
        else if(p->dots < 80)   p->mode = 2;
        else if(p->dots < 252)  p->mode = 3;
        else                    p->mode = 0;

        bus->io[0x41] = (bus->io[0x41] & 0xFC) | p->mode;
    }
}
