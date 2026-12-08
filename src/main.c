#include "bus.h"
#include "cpu.h"
#include "display.h"
#include <stdio.h>

int main(int argc, char **argv){
    if(argc < 2){
        printf("Correct Use: gb <rom.gb> [t]\n");
        return 1;
    }

    static Bus bus;
    bus_init(&bus);

    if(cart_load(&bus.cart, argv[1])) return 1;

    CPU cpu;
    cpu_init(&cpu);

    uint32_t line_cycles = 0;
    int trace = (argc > 2);

    static uint32_t fb[SCREEN_W * SCREEN_H];
    Display d;
    if(display_init(&d, 4)){
        cart_free(&bus.cart);
        return 1;
    }

    for(int y = 0; y < SCREEN_H; y++){
        for(int x = 0; x < SCREEN_W; x++){
            uint32_t r = x * 255 / (SCREEN_W - 1);
            uint32_t g = y * 255 / (SCREEN_H - 1);
            fb[y * SCREEN_W + x] = 0xFF000000 | (r << 16) | (g << 8) | 0x80;
        }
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
        line_cycles += cycles;
        if(line_cycles >= 456){
            line_cycles -= 456;
            bus.io[0x44] = (bus.io[0x44] + 1) % 154;
            if(bus.io[0x44] == 144){
                bus.io[0x0F] |= 0x01;
                display_present(&d, fb);
                running = display_poll(&d);
            }
        }
    }

    display_close(&d);
    cart_save(&bus.cart);
    cart_free(&bus.cart);
    return 0;
}
