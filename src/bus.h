#ifndef BUS_H
#define BUS_H
#include <stdint.h>

typedef struct {
    uint8_t rom[0x8000];
    uint8_t vram[0x2000];
    uint8_t wram[0x2000];
    uint8_t eram[0x2000];
    uint8_t oam[0xA0];
    uint8_t io[0x80];
    uint8_t hram[0x7F];

    uint8_t ie;
    uint8_t serial_byte;
    uint8_t serial_flag;

    uint16_t div_counter;
} Bus;

uint8_t read_bus(Bus *bus, uint16_t addr);
void write_bus(Bus *bus, uint16_t addr, uint8_t val);
void timer_tick(Bus *bus, uint8_t cycles);
#endif
