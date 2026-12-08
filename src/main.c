#include "bus.h"
#include "cpu.h"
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

    while(1){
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
            if(bus.io[0x44] == 144) bus.io[0x0F] |= 0x01;
        }
    }

    cart_save(&bus.cart);
    cart_free(&bus.cart);
    return 0;
}
