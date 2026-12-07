#include "bus.h"

static uint8_t timer_signal(const Bus *bus){
    static const uint8_t bits[4] = {9, 3, 5, 7};
    uint8_t tac = bus->io[0x07];
    if(!(tac & 0x04)) return 0;
    return (bus->div_counter >> bits[tac & 3]) & 1;
}

static void tima_increment(Bus *bus){
    bus->io[0x05]++;
    if(bus->io[0x05] == 0){
        bus->io[0x05] = bus->io[0x06];
        bus->io[0x0F] |= 0x04;
    }
}

void timer_tick(Bus *bus, uint8_t cycles){
    for(uint8_t i = 0; i < cycles; i++){
        uint8_t before = timer_signal(bus);
        bus->div_counter++;
        uint8_t after = timer_signal(bus);
        if(before && !after) tima_increment(bus);
    }
    bus->io[0x04] = bus->div_counter >> 8;
}

uint8_t read_bus(Bus *bus, uint16_t addr){
    if(addr <= 0x7FFF){
        return bus->rom[addr];
    }
    else if(addr >= 0x8000 && addr <= 0x9FFF){
        return bus->vram[addr - 0x8000];
    }
    else if(addr >= 0xA000 && addr <= 0xBFFF){
        return bus->eram[addr - 0xA000];
    }
    else if(addr >= 0xC000 && addr <= 0xDFFF){
        return bus->wram[addr - 0xC000];
    }
    else if(addr >= 0xFE00 && addr <= 0xFE9F){
        return bus->oam[addr - 0xFE00];
    }
    else if(addr >= 0xFF00 && addr <= 0xFF7F){
        uint8_t v = bus->io[addr - 0xFF00];
        if(addr == 0xFF0F) return v | 0xE0;
        if(addr == 0xFF07) return v | 0xF8;
        return v;
    }
    else if(addr >= 0xFF80 && addr <= 0xFFFE){
        return bus->hram[addr - 0xFF80];
    }
    else if(addr == 0xFFFF) return bus->ie;
    else if(addr >= 0xE000 && addr <= 0xFDFF){
        return read_bus(bus, addr - 0x2000);
    }
    return 0xFF;
}

void write_bus(Bus *bus, uint16_t addr, uint8_t val){
    if(addr <= 0x7FFF){
        return;
    }
    else if(addr >= 0x8000 && addr <= 0x9FFF){
        bus->vram[addr - 0x8000] = val;
    }
    else if(addr >= 0xA000 && addr <= 0xBFFF){
        bus->eram[addr - 0xA000] = val;
    }
    else if(addr >= 0xC000 && addr <= 0xDFFF){
        bus->wram[addr - 0xC000] = val;
    }
    else if(addr >= 0xFE00 && addr <= 0xFE9F){
        bus->oam[addr - 0xFE00] = val;
    }
    else if(addr >= 0xFF00 && addr <= 0xFF7F){
        switch(addr){
            case 0xFF02:
                bus->io[0x02] = val;
                if(val == 0x81){
                    bus->serial_byte = bus->io[0x01];
                    bus->serial_flag = 1;
                    bus->io[0x02] &= 0x7F;
                }
                break;
            case 0xFF04:
                if(timer_signal(bus)) tima_increment(bus);
                bus->div_counter = 0;
                bus->io[0x04] = 0;
                break;
            case 0xFF07: {
                uint8_t before = timer_signal(bus);
                bus->io[0x07] = val;
                if(before && !timer_signal(bus)) tima_increment(bus);
                break;
            }
            default:
                bus->io[addr - 0xFF00] = val;
                break;
        }
    }
    else if(addr >= 0xFF80 && addr <= 0xFFFE){
        bus->hram[addr - 0xFF80] = val;
    }
    else if(addr == 0xFFFF) bus->ie = val;
    else if(addr >= 0xE000 && addr <= 0xFDFF){
        write_bus(bus, addr - 0x2000, val);
    }
}
