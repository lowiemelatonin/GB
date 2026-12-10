#ifndef BUS_H
#define BUS_H
#include <stdint.h>
#include "cart.h"

typedef struct {
    Cart cart;
    uint8_t vram[0x2000];
    uint8_t wram[0x2000];
    uint8_t oam[0xA0];
    uint8_t io[0x80];
    uint8_t hram[0x7F];

    uint8_t ie;
    uint8_t serial_byte;
    uint8_t serial_flag;
    uint8_t len_written;

    uint8_t nrx4_written;

    uint16_t div_counter;

    uint8_t joy_dpad;
    uint8_t joy_buttons;
} Bus;

void bus_init(Bus *bus);
void bus_set_joypad(Bus *bus, uint8_t dpad, uint8_t buttons);
uint8_t read_bus(Bus *bus, uint16_t addr);
void write_bus(Bus *bus, uint16_t addr, uint8_t val);
void timer_tick(Bus *bus, uint8_t cycles);
#endif
