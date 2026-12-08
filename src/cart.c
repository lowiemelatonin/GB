#include "cart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        case 0x19: case 0x1A: case 0x1C: case 0x1D:
            mbc = MBC_5;
            break;
        case 0x1B: case 0x1E:
            mbc = MBC_5;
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

    uint8_t *ram = NULL;
    if(ram_size > 0){
        ram = calloc(ram_size, 1);
        if(ram == NULL){
            free(rom);
            return 1;
        }
    }

    char save_path[512] = "";
    if(has_battery && ram != NULL){
        snprintf(save_path, sizeof(save_path), "%s", path);

        char *dot = strrchr(save_path, '.');
        char *slash = strrchr(save_path, '/');
        if(dot != NULL && (slash == NULL || dot > slash)){
            *dot = '\0';
        }
        strncat(save_path, ".sav", sizeof(save_path) - strlen(save_path) - 1);
        FILE *s = fopen(save_path, "rb");
        if(s != NULL){
            size_t got = fread(ram, 1, ram_size, s);
            fclose(s);
            if(got != ram_size){
                fprintf(stderr, "Save with %zu bytes, expected %zu.\n", got, ram_size);
            }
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
        case MBC_5: bank = c->ram_bank; break;
        default: break;
    }
    return ((size_t)bank * 0x2000 + (addr - 0xA000)) % c->ram_size;
}

uint8_t cart_read_ram(const Cart *c, uint16_t addr){
    if(c->ram == NULL || !c->ram_enable) return 0xFF;
    return c->ram[ram_index(c, addr)];
}

void cart_write_ram(Cart *c, uint16_t addr, uint8_t val){
    if(c->ram == NULL || !c->ram_enable) return;
    c->ram[ram_index(c, addr)] = val;
}

void cart_save(const Cart *c){
    if(!c->has_battery || c->ram == NULL) return;

    FILE *f = fopen(c->save_path, "wb");
    if(f == NULL) return;

    fwrite(c->ram, 1, c->ram_size, f);
    fclose(f);
}
