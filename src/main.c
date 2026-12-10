#include "bus.h"
#include "cpu.h"
#include "display.h"
#include "ppu.h"
#include "audio.h"
#include "apu.h"
#include <stdio.h>

int main(int argc, char **argv){
    if(argc < 2){
        printf("Correct Use: gb <rom.gb> [t]\n");
        return 1;
    }

    static Bus bus;
    bus_init(&bus);

    if(cart_load(&bus.cart, argv[1])) return 1;

    static uint32_t fb[SCREEN_W * SCREEN_H];

    CPU cpu;
    cpu_init(&cpu);

    PPU ppu;
    ppu_init(&ppu, fb);

    static APU apu;
    apu_init(&apu);

    int trace = (argc > 2);

    Display d;
    if(display_init(&d, 4)){
        cart_free(&bus.cart);
        return 1;
    }

    Audio au;
    if(audio_init(&au)){
        display_close(&d);
        cart_free(&bus.cart);
        return 1;
    }

    int running = 1;
    while(running){
        uint16_t pc = cpu.pc;
        uint8_t opcode = read_bus(&bus, pc);
        uint8_t cycles = step(&cpu, &bus);
        if(cycles == 0){
            printf("PC %04X | OP %02X | MissOp!\n", pc, opcode);
            break;
        }
        if(trace) printf("PC %04X | OP %02X\n", pc, opcode);

        if(bus.serial_flag){
            printf("%c", bus.serial_byte);
            fflush(stdout);
            bus.serial_flag = 0;
        }

        timer_tick(&bus, cycles);
        ppu_step(&ppu, &bus, cycles);
        apu_step(&apu, &bus, cycles);

        if(ppu.frame_ready){
            ppu.frame_ready = 0;
            display_present(&d, fb);
            running = display_poll(&d);

            uint8_t dpad;
            uint8_t buttons;
            display_keys(&dpad, &buttons);
            bus_set_joypad(&bus, dpad, buttons);

            if(apu.n > 0){
                audio_push(&au, apu.buf, apu.n);
                apu.n = 0;
            }

            uint32_t wait_start = SDL_GetTicks();
            while(audio_queued(&au) > 11760){
                if(SDL_GetTicks() - wait_start > 100){
                    SDL_ClearQueuedAudio(au.dev);
                    break;
                }
                SDL_Delay(1);
            }
        }
    }

    audio_close(&au);
    display_close(&d);
    cart_save(&bus.cart);
    cart_free(&bus.cart);
    return 0;
}
