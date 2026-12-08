#ifndef CART_H
#define CART_H
#include <stdint.h>
#include <stddef.h>
#include <time.h>

typedef enum {
    MBC_NONE,
    MBC_1,
    MBC_2,
    MBC_3,
    MBC_5
} MbcType;

typedef struct {
    uint8_t *rom;
    size_t rom_size;

    uint8_t *ram;
    size_t ram_size;

    MbcType mbc;
    uint8_t has_battery;
    uint8_t ram_enable;
    uint16_t rom_bank;
    uint8_t ram_bank;
    uint8_t bank_2;
    uint8_t mode;

    char save_path[512];

    uint8_t has_rtc;
    time_t rtc_base;
    uint8_t rtc_halt;
    uint64_t rtc_halt_secs;
    uint8_t rtc_carry;
    uint8_t rtc_latch_prev;
    uint8_t rtc_reg[5];
} Cart;

int cart_load(Cart *c, const char *path);
void cart_free(Cart *c);
uint8_t cart_read_rom(const Cart *c, uint16_t addr);
void cart_write_rom(Cart *c, uint16_t addr, uint8_t val);
uint8_t cart_read_ram(const Cart *c, uint16_t addr);
void cart_write_ram(Cart *c, uint16_t addr, uint8_t val);
void cart_save(const Cart *c);
#endif
