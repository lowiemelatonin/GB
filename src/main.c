#include "bus.h"
#include "cpu.h"
#include <string.h>
#include <stdio.h>

int main(int argc, char **argv){
    if(argc < 2){
        printf("Correct Use: gb <rom.gb> [t]\n");
        return 1;
    }

    static Bus bus;
    memset(&bus, 0, sizeof(bus));

    CPU cpu;
    cpu_init(&cpu);

    FILE *file = fopen(argv[1], "rb");
    if(file == NULL){
        return 1;
    }

    size_t content = fread(bus.rom, 1, sizeof(bus.rom), file);
    if(content == 0 || ferror(file)){
        fclose(file);
        return 1;
    }

    fclose(file);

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
    return 0;
}
