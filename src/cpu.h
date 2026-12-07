#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include "bus.h"



typedef enum {
    Z = 1 << 7,
    N = 1 << 6,
    H = 1 << 5,
    C = 1 << 4
} FLAGS;

typedef struct {
    uint8_t a, f;
    uint8_t b, c;
    uint8_t d, e;
    uint8_t h, l;

    uint16_t pc;
    uint16_t sp;

    uint8_t ime;
    uint8_t halted;
    uint8_t extra;
    uint8_t ime_delay;
} CPU;

void cpu_init(CPU *cpu);
uint8_t step(CPU *cpu, Bus *bus);
#endif
