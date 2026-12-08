#include "cart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RTC_WRAP (512ULL * 86400ULL)

static uint64_t rtc_seconds(Cart *c){
    if(c->rtc_halt) return c->rtc_halt_secs;

    int64_t t = (int64_t)(time(NULL) - c->rtc_base);
    if(t < 0) t = 0;

    if((uint64_t)t >= RTC_WRAP){
        uint64_t laps = (uint64_t)t / RTC_WRAP;
        c->rtc_carry = 1;
        c->rtc_base += (time_t)(laps * RTC_WRAP);
        t -= (int64_t)(laps * RTC_WRAP);
    }
    return (uint64_t)t;
}

static void rtc_latch(Cart *c){
    uint64_t t = rtc_seconds(c);
    uint32_t days = (uint32_t)(t / 86400);

    c->rtc_reg[0] = t % 60;
    c->rtc_reg[1] = (t / 60) % 60;
    c->rtc_reg[2] = (t / 3600) % 24;
    c->rtc_reg[3] = days & 0xFF;
    c->rtc_reg[4] = ((days >> 8) & 1) | (c->rtc_halt ? 0x40 : 0) | (c->rtc_carry ? 0x80 : 0);
}

static void rtc_write(Cart *c, uint8_t sel, uint8_t val){
    uint64_t t = rtc_seconds(c);
    uint32_t days = (uint32_t)(t / 86400);
    uint32_t h = (t / 3600) % 24;
    uint32_t m = (t / 60) % 60;
    uint32_t s = t % 60;
    uint8_t halt = c->rtc_halt;

    switch(sel){
        case 0x08: s = val % 60; break;
        case 0x09: m = val % 60; break;
        case 0x0A: h = val % 24; break;
        case 0x0B: days = (days & 0x100) | val; break;
        case 0x0C:
            days = (days & 0xFF) | ((uint32_t)(val & 1) << 8);
            halt = (val >> 6) & 1;
            c->rtc_carry = (val >> 7) & 1;
            break;
    }

    uint64_t neu = (uint64_t)days * 86400 + h * 3600 + m * 60 + s;
    c->rtc_halt = halt;
    if(halt) c->rtc_halt_secs = neu;
    else c->rtc_base = time(NULL) - (time_t)neu;
}

int cart_load(Cart *c, const char *path){
    FILE *file = fopen(path, "rb");
    if(file == NULL){
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if(size < 0x150){
        fclose(file);
        return 1;
    }

    size_t alloc = (((size_t)size + 0x3FFF) / 0x4000) * 0x4000;
    if(alloc < 0x8000) alloc = 0x8000;

    uint8_t *rom = calloc(alloc, 1);
    if(rom == NULL){
        fclose(file);
        return 1;
    }

    size_t n = fread(rom, 1, (size_t)size, file);
    fclose(file);
    if(n != (size_t)size){
        free(rom);
        return 1;
    }

    uint8_t has_battery = 0;
    uint8_t has_rtc = 0;
    MbcType mbc;
    switch(rom[0x147]){
        case 0x00:
            mbc = MBC_NONE;
            break;
        case 0x01: case 0x02:
            mbc = MBC_1;
            break;
        case 0x03:
            mbc = MBC_1;
            has_battery = 1;
            break;
        case 0x011: case 0x012:
            mbc = MBC_3;
            break;
        case 0x13:
            mbc = MBC_3;
            has_battery = 1;
            break;
        case 0x0F: case 0x10:
            mbc = MBC_3;
            has_battery = 1;
            has_rtc = 1;
            break;
        case 0x19: case 0x1A: case 0x1C: case 0x1D:
            mbc = MBC_5;
            break;
        case 0x1B: case 0x1E:
            mbc = MBC_5;
            has_battery = 1;
            break;
        case 0x05:
            mbc = MBC_2;
            break;
        case 0x06:
            mbc = MBC_2;
            has_battery = 1;
            break;
        default:
            free(rom);
            return 1;
    }

    size_t ram_size;
    switch(rom[0x149]){
        case 2: ram_size = 0x2000; break;
        case 3: ram_size = 0x8000; break;
        case 4: ram_size = 0x20000; break;
        case 5: ram_size = 0x10000; break;
        default: ram_size = 0; break;
    }

    if(mbc == MBC_2) ram_size = 0x200;
    uint8_t *ram = NULL;
    if(ram_size > 0){
        ram = calloc(ram_size, 1);
        if(ram == NULL){
            free(rom);
            return 1;
        }
    }

    time_t rtc_base = time(NULL);
    uint8_t rtc_halt = 0;
    uint8_t rtc_carry = 0;
    uint64_t rtc_halt_secs = 0;

    char save_path[512] = "";
    if(has_battery){
        snprintf(save_path, sizeof(save_path), "%s", path);
        char *dot = strrchr(save_path, '.');
        char *slash = strrchr(save_path, '/');
        if(dot != NULL && (slash == NULL || dot > slash)){
            *dot = '\0';
        }
        strncat(save_path, ".sav", sizeof(save_path) - strlen(save_path) - 1);

        FILE *s = fopen(save_path, "rb");
        if(s != NULL){
            int ram_ok = 1;
            if(ram != NULL){
                size_t got = fread(ram, 1, ram_size, s);
                if(got != ram_size){
                    fprintf(stderr, "Save with %zu bytes, expected %zu.\n", got, ram_size);
                    ram_ok = 0;
                }
            }
            if(has_rtc && ram_ok){
                int64_t base;
                uint64_t hs;
                uint8_t hl;
                uint8_t cr;
                if(fread(&base, 8, 1, s) == 1 && fread(&hs, 8, 1, s) == 1 &&
                    fread(&hl, 1, 1, s) == 1 && fread(&cr, 1, 1, s) == 1){
                    rtc_base = (time_t)base;
                    rtc_halt_secs = hs;
                    rtc_halt = hl;
                    rtc_carry = cr;
                }
            }
            fclose(s);
        }
    }

    c->rom = rom;
    c->rom_size = alloc;
    c->ram = ram;
    c->ram_size = ram_size;
    c->mbc = mbc;
    c->has_battery = has_battery;
    snprintf(c->save_path, sizeof(c->save_path), "%s", save_path);
    c->ram_enable = 0;
    c->rom_bank = 1;
    c->ram_bank = 0;
    c->bank_2 = 0;
    c->mode = 0;
    c->has_rtc = has_rtc;
    c->rtc_base = rtc_base;
    c->rtc_halt = rtc_halt;
    c->rtc_halt_secs = rtc_halt_secs;
    c->rtc_carry = rtc_carry;
    c->rtc_latch_prev = 0;
    memset(c->rtc_reg, 0, sizeof(c->rtc_reg));
    return 0;
}

void cart_free(Cart *c){
    free(c->rom);
    c->rom = NULL;
    c->rom_size = 0;
    free(c->ram);
    c->ram = NULL;
    c->ram_size = 0;
    c->ram_enable = 0;
}

uint8_t cart_read_rom(const Cart *c, uint16_t addr){
    uint32_t bank = 0;
    switch(c->mbc){
        case MBC_1:
            if(addr < 0x4000){
                bank = c->mode ? ((uint32_t)c->bank_2 << 5) : 0;
            } else {
                bank = ((uint32_t)c->bank_2 << 5) | c->rom_bank;
            }
            break;
        case MBC_2:
            bank = (addr < 0x4000) ? 0 : c->rom_bank;
            break;
        case MBC_3:
            bank = (addr < 0x4000) ? 0 : c->rom_bank;
            break;
        case MBC_5:
            bank = (addr < 0x4000) ? 0 : c->rom_bank;
            break;
        default:
            return c->rom[addr];
    }

    bank %= (c->rom_size / 0x4000);
    return c->rom[bank * 0x4000 + (addr & 0x3FFF)];
}

void cart_write_rom(Cart *c, uint16_t addr, uint8_t val){
    switch(c->mbc){
        case MBC_1:
            if(addr <= 0x1FFF){
                c->ram_enable = ((val & 0x0F) == 0x0A);
            }
            else if(addr <= 0x3FFF){
                c->rom_bank = val & 0x1F;
                if(c->rom_bank == 0) c->rom_bank = 1;
            } else if(addr <= 0x5FFF){
                c->bank_2 = val & 0x03;
            }
            else {
                c->mode = val & 0x01;
            }
            break;
        case MBC_2:
            if(addr <= 0x3FFF){
                if(addr & 0x0100){
                    c->rom_bank = val & 0x0F;
                    if(c->rom_bank == 0) c->rom_bank = 1;
                } else {
                    c->ram_enable = ((val & 0x0F) == 0x0A);
                }
            }
            break;
        case MBC_3:
            if(addr <= 0x1FFF){
                c->ram_enable = ((val & 0x0F) == 0x0A);
            }
            else if(addr <= 0x3FFF){
                c->rom_bank = val & 0x7F;
                if(c->rom_bank == 0) c->rom_bank = 1;
            }
            else if(addr <= 0x5FFF){
                c->ram_bank = val & 0x0F;
            } else {
                if(c->has_rtc && c->rtc_latch_prev == 0 && val == 1) rtc_latch(c);
                c->rtc_latch_prev = val;
            }
            break;
        case MBC_5:
            if(addr <= 0x1FFF){
                c->ram_enable = ((val & 0x0F) == 0x0A);
            }
            else if(addr <= 0x2FFF){
                c->rom_bank = (c->rom_bank & 0x100) | val;
            }
            else if(addr <= 0x3FFF){
                c->rom_bank = (c->rom_bank & 0x0FF) | ((uint16_t)(val & 1) << 8);
            }
            else if(addr <= 0x5FFF){
                c->ram_bank = val & 0x0F;
            }
            break;
        default:
            break;
    }
}

static size_t ram_index(const Cart *c, uint16_t addr){
    uint32_t bank = 0;
    switch(c->mbc){
        case MBC_1: bank = c->mode ? c->bank_2 : 0; break;
        case MBC_2: return addr & 0x1FF;
        case MBC_3: bank = c->ram_bank; break;
        case MBC_5: bank = c->ram_bank; break;
        default: break;
    }
    return ((size_t)bank * 0x2000 + (addr - 0xA000)) % c->ram_size;
}

uint8_t cart_read_ram(const Cart *c, uint16_t addr){
    if(!c->ram_enable) return 0xFF;

    if(c->mbc == MBC_3 && c->ram_bank >= 0x08){
        if(!c->has_rtc || c->ram_bank > 0x0C) return 0xFF;
        return c->rtc_reg[c->ram_bank - 0x08];
    }

    if(c->ram == NULL) return 0xFF;
    uint8_t v = c->ram[ram_index(c, addr)];
    if(c->mbc == MBC_2) v |= 0xF0;
    return v;
}

void cart_write_ram(Cart *c, uint16_t addr, uint8_t val){
    if(!c->ram_enable) return;

    if(c->mbc == MBC_3 && c->ram_bank >= 0x08){
        if(c->has_rtc && c->ram_bank <= 0x0C) rtc_write(c, c->ram_bank, val);
        return;
    }

    if(c->ram == NULL) return;
    uint8_t v = val;
    if(c->mbc == MBC_2) v &= 0x0F;
    c->ram[ram_index(c, addr)] = v;
}

void cart_save(const Cart *c){
    if(!c->has_battery) return;
    if(c->ram == NULL && !c->has_rtc) return;

    FILE *f = fopen(c->save_path, "wb");
    if(f == NULL) return;

    if(c->ram != NULL) fwrite(c->ram, 1, c->ram_size, f);

    if(c->has_rtc){
        int64_t base = (int64_t)c->rtc_base;
        fwrite(&base, 8, 1, f);
        fwrite(&c->rtc_halt_secs, 8, 1, f);
        fwrite(&c->rtc_halt, 1, 1, f);
        fwrite(&c->rtc_carry, 1, 1, f);
    }
    fclose(f);
}
