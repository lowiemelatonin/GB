#include "cpu.h"
#include "bus.h"

static const uint8_t cycle_table[256] = {
     4, 12,  8,  8,  4,  4,  8,  4, 20,  8,  8,  8,  4,  4,  8,  4,
     4, 12,  8,  8,  4,  4,  8,  4, 12,  8,  8,  8,  4,  4,  8,  4,
     8, 12,  8,  8,  4,  4,  8,  4,  8,  8,  8,  8,  4,  4,  8,  4,
     8, 12,  8,  8, 12, 12, 12,  4,  8,  8,  8,  8,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     8,  8,  8,  8,  8,  8,  4,  8,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     4,  4,  4,  4,  4,  4,  8,  4,  4,  4,  4,  4,  4,  4,  8,  4,
     8, 12, 12, 16, 12, 16,  8, 16,  8, 16, 12,  4, 12, 24,  8, 16,
     8, 12, 12,  0, 12, 16,  8, 16,  8, 16, 12,  0, 12,  0,  8, 16,
    12, 12,  8,  0,  0, 16,  8, 16, 16,  4, 16,  0,  0,  0,  8, 16,
    12, 12,  8,  4,  0, 16,  8, 16, 12,  8, 16,  4,  0,  0,  8, 16
};

uint8_t low(uint16_t val){
    return val & 0xFF;
}

uint8_t high(uint16_t val){
    return (val >> 8) & 0xFF;
}

uint8_t fetch8(CPU *cpu, Bus *bus){
    uint8_t val = read_bus(bus, cpu->pc);
    cpu->pc++;
    return val;
}

uint16_t fetch16(CPU *cpu, Bus *bus){
    uint8_t lo = fetch8(cpu, bus);
    uint8_t hi = fetch8(cpu, bus);

    return ((uint16_t)hi << 8) | lo;
}

uint8_t get_flag(const CPU *cpu, FLAGS flag){
    return (cpu->f & flag) != 0;
}

void set_flag(CPU *cpu, FLAGS flag, uint8_t val){
    if(val) cpu->f |= flag;
    else cpu->f &= ~flag;
}

uint16_t get_af(const CPU *cpu){
    return ((uint16_t)cpu->a << 8) | cpu->f;
}

uint16_t get_bc(const CPU *cpu){
    return ((uint16_t)cpu->b << 8) | cpu->c;
}

uint16_t get_de(const CPU *cpu){
    return ((uint16_t)cpu->d << 8) | cpu->e;
}

uint16_t get_hl(const CPU *cpu){
    return ((uint16_t)cpu->h << 8) | cpu->l;
}

void set_af(CPU *cpu, uint16_t val){
    cpu->a = high(val);
    cpu->f = low(val) & 0xF0;
}

void set_bc(CPU *cpu, uint16_t val){
    cpu->b = high(val);
    cpu->c = low(val);
}

void set_de(CPU *cpu, uint16_t val){
    cpu->d = high(val);
    cpu->e = low(val);
}

void set_hl(CPU *cpu, uint16_t val){
    cpu->h = high(val);
    cpu->l = low(val);
}

uint8_t get_r8(CPU *cpu, Bus *bus, uint8_t index){
    switch(index & 7){
        case 0: return cpu->b;
        case 1: return cpu->c;
        case 2: return cpu->d;
        case 3: return cpu->e;
        case 4: return cpu->h;
        case 5: return cpu->l;
        case 6: return read_bus(bus, get_hl(cpu));
        case 7: return cpu->a;
        default: return 0xFF;
    }
}

void set_r8(CPU *cpu, Bus *bus, uint8_t index, uint8_t value){
    switch(index & 7){
        case 0: cpu->b = value; break;
        case 1: cpu->c = value; break;
        case 2: cpu->d = value; break;
        case 3: cpu->e = value; break;
        case 4: cpu->h = value; break;
        case 5: cpu->l = value; break;
        case 6: write_bus(bus, get_hl(cpu), value); break;
        case 7: cpu->a = value; break;
    }
}

uint16_t get_r16(CPU *cpu, uint8_t index){
    switch(index & 3){
        case 0: return get_bc(cpu);
        case 1: return get_de(cpu);
        case 2: return get_hl(cpu);
        case 3: return cpu->sp;
    }
    return 0;
}

void set_r16(CPU *cpu, uint8_t index, uint16_t value){
    switch(index & 3){
        case 0: set_bc(cpu, value); break;
        case 1: set_de(cpu, value); break;
        case 2: set_hl(cpu, value); break;
        case 3: cpu->sp = value; break;
    }
}

void push16(CPU *cpu, Bus *bus, uint16_t value){
    cpu->sp--;
    write_bus(bus, cpu->sp, high(value));
    cpu->sp--;
    write_bus(bus, cpu->sp, low(value));
}

uint16_t pop16(CPU *cpu, Bus *bus){
    uint8_t lo = read_bus(bus, cpu->sp);
    cpu->sp++;
    uint8_t hi = read_bus(bus, cpu->sp);
    cpu->sp++;
    return ((uint16_t)hi << 8) | lo;
}

uint8_t check_cond(CPU *cpu, uint8_t cond){
    switch(cond & 3){
        case 0: return !get_flag(cpu, Z);
        case 1: return get_flag(cpu, Z);
        case 2: return !get_flag(cpu, C);
        case 3: return get_flag(cpu, C);
    }
    return 0;
}

void xor8(CPU *cpu, uint8_t val){
    cpu->a = cpu->a ^ val;
    set_flag(cpu, Z, cpu->a == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, 0);
    set_flag(cpu, C, 0);
}

void or8(CPU *cpu, uint8_t val){
    cpu->a = cpu->a | val;
    set_flag(cpu, Z, cpu->a == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, 0);
    set_flag(cpu, C, 0);
}

void and8(CPU *cpu, uint8_t val){
    cpu->a = cpu->a & val;
    set_flag(cpu, Z, cpu->a == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, 1);
    set_flag(cpu, C, 0);
}

uint8_t inc8(CPU *cpu, uint8_t val){
    uint8_t result = val + 1;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, (val & 0xF) == 0xF);
    return result;
}

uint8_t dec8(CPU *cpu, uint8_t val){
    uint8_t result = val - 1;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 1);
    set_flag(cpu, H, (val & 0xF) == 0x0);
    return result;
}

void add8(CPU *cpu, uint8_t val){
    uint16_t sum = cpu->a + val;
    uint8_t result = sum & 0xFF;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, (cpu->a & 0xF) + (val & 0xF) > 0xF);
    set_flag(cpu, C, sum > 0xFF);
    cpu->a = result;
}

void adc8(CPU *cpu, uint8_t val){
    uint8_t carry = get_flag(cpu, C);
    uint16_t sum = cpu->a + val + carry;
    uint8_t result = sum & 0xFF;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, (cpu->a & 0xF) + (val & 0xF) + carry > 0xF);
    set_flag(cpu, C, sum > 0xFF);
    cpu->a = result;
}

void sub8(CPU *cpu, uint8_t val){
    uint8_t result = cpu->a - val;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 1);
    set_flag(cpu, H, (cpu->a & 0xF) < (val & 0xF));
    set_flag(cpu, C, cpu->a < val);
    cpu->a = result;
}

void sbc8(CPU *cpu, uint8_t val){
    uint8_t carry = get_flag(cpu, C);
    uint8_t result = cpu->a - val - carry;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 1);
    set_flag(cpu, H, (cpu->a & 0xF) < (val & 0xF) + carry);
    set_flag(cpu, C, cpu->a < val + carry);
    cpu->a = result;
}

void cp8(CPU *cpu, uint8_t val){
    uint8_t result = cpu->a - val;
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 1);
    set_flag(cpu, H, (cpu->a & 0xF) < (val & 0xF));
    set_flag(cpu, C, cpu->a < val);
}

uint8_t alu(CPU *cpu, uint8_t op, uint8_t val){
    switch(op){
        case 0: add8(cpu, val); return 1;
        case 1: adc8(cpu, val); return 1;
        case 2: sub8(cpu, val); return 1;
        case 3: sbc8(cpu, val); return 1;
        case 4: and8(cpu, val); return 1;
        case 5: xor8(cpu, val); return 1;
        case 6: or8(cpu, val); return 1;
        case 7: cp8(cpu, val); return 1;
    }
    return 0;
}

uint8_t cb_rot(CPU *cpu, uint8_t op, uint8_t val){
    uint8_t carry = get_flag(cpu, C);
    uint8_t out = 0;
    uint8_t result = 0;
    switch(op){
        case 0:     // RLC
            out = (val >> 7) & 1;
            result = (val << 1) | out;
            break;
        case 1:     // RRC
            out = val & 1;
            result = (val >> 1) | (out << 7);
            break;
        case 2:     // RL
            out = (val >> 7) & 1;
            result = (val << 1) | carry;
            break;
        case 3:     // RR
            out = val & 1;
            result = (val >> 1) | (carry << 7);
            break;
        case 4:     // SLA
            out = (val >> 7) & 1;
            result = val << 1;
            break;
        case 5:     // SRA
            out = val & 1;
            result = (val >> 1) | (val & 0x80);
            break;
        case 6:     // SWAP
            out = 0;
            result = (val << 4) | (val >> 4);
            break;
        case 7:     // SRL
            out = val & 1;
            result = val >> 1;
            break;
    }
    set_flag(cpu, Z, result == 0);
    set_flag(cpu, N, 0);
    set_flag(cpu, H, 0);
    set_flag(cpu, C, out);
    return result;
}

static uint8_t cb_cycles(uint8_t op){
    if((op & 7) != 6) return 8;
    return ((op >> 6) == 1) ? 12 : 16;
}

uint8_t cb_execute(CPU *cpu, Bus *bus, uint8_t opcode){
    uint8_t group = (opcode >> 6) & 3;
    uint8_t bit = (opcode >> 3) & 7;
    uint8_t reg = opcode & 7;
    uint8_t val = get_r8(cpu, bus, reg);
    switch(group){
        case 0:
            set_r8(cpu, bus, reg, cb_rot(cpu, bit, val));
            return 1;
        case 1:     // BIT
            set_flag(cpu, Z, ((val >> bit) & 1) == 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 1);
            return 1;
        case 2:     // RES
            set_r8(cpu, bus, reg, val & ~(1 << bit));
            return 1;
        case 3:     // SET
            set_r8(cpu, bus, reg, val | (1 << bit));
            return 1;
    }
    return 0;
}

uint8_t execute(CPU *cpu, Bus *bus, uint8_t opcode){
    uint8_t handled = 1;
    switch(opcode){
        case 0x00: // NOP
            break;
        case 0xC3: // JP nn
            cpu->pc = fetch16(cpu, bus);
            break;
        case 0x18: { // JR e
            int8_t off = (int8_t)fetch8(cpu, bus);
            cpu->pc += off;
            break;
        }
        case 0xE9:  // JP HL
            cpu->pc = get_hl(cpu);
            break;
        case 0xCD: { // CALL nn
            uint16_t nn = fetch16(cpu, bus);
            push16(cpu, bus, cpu->pc);
            cpu->pc = nn;
            break;
        }
        case 0xC9:   // RET
            cpu->pc = pop16(cpu, bus);
            break;
        case 0xE0: { // LDH (n), A
            uint8_t n = fetch8(cpu, bus);
            write_bus(bus, 0xFF00 + n, cpu->a);
            break;
        }
        case 0xF0: { // LDH A, (n)
            uint8_t n = fetch8(cpu, bus);
            cpu->a = read_bus(bus, 0xFF00 + n);
            break;
        }
        case 0xE2: { // LD (C), A
            write_bus(bus, 0xFF00 + cpu->c, cpu->a);
            break;
        }
        case 0xF2: { // LD A, (C)
            cpu->a = read_bus(bus, 0xFF00 + cpu->c);
            break;
        }
        case 0xEA: { // LD (nn), A
            uint16_t nn = fetch16(cpu, bus);
            write_bus(bus, nn, cpu->a);
            break;
        }
        case 0xFA: { // LD A, (nn)
            uint16_t nn = fetch16(cpu, bus);
            cpu->a = read_bus(bus, nn);
            break;
        }
        case 0x08: { // LD (nn), SP
            uint16_t nn = fetch16(cpu, bus);
            write_bus(bus, nn, low(cpu->sp));
            write_bus(bus, nn + 1, high(cpu->sp));
            break;
        }
        case 0xF9:   // LD SP, HL
            cpu->sp = get_hl(cpu);
            break;
        case 0x2F:   // CPL
            cpu->a = ~cpu->a;
            set_flag(cpu, N, 1);
            set_flag(cpu, H, 1);
            break;
        case 0x37:   // SCF
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, 1);
            break;
        case 0x3F:   // CCF
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, !get_flag(cpu, C));
            break;
        case 0xF3:   // DI
            cpu->ime = 0;
            cpu->ime_delay = 0;
            break;
        case 0xFB:   // EI
            if(!cpu->ime && !cpu->ime_delay) cpu->ime_delay = 2;
            break;
        case 0xD9:   // RETI
            cpu->pc = pop16(cpu, bus);
            cpu->ime = 1;
            break;
        case 0x76:   // HALT
            cpu->halted = 1;
            break;
        case 0x10:   // STOP
            fetch8(cpu, bus);
            break;
        case 0x07: { // RLCA
            uint8_t bit = (cpu->a >> 7) & 1;
            cpu->a = (cpu->a << 1) | bit;
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, bit);
            break;
        }
        case 0x0F: { // RRCA
            uint8_t bit = cpu->a & 1;
            cpu->a = (cpu->a >> 1) | (bit << 7);
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, bit);
            break;
        }
        case 0x17: { // RLA
            uint8_t carry = get_flag(cpu, C);
            uint8_t bit = (cpu->a >> 7) & 1;
            cpu->a = (cpu->a << 1) | carry;
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, bit);
            break;
        }
        case 0x1F: { // RRA
            uint8_t carry = get_flag(cpu, C);
            uint8_t bit = cpu->a & 1;
            cpu->a = (cpu->a >> 1) | (carry << 7);
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, bit);
            break;
        }
        case 0xE8: { // ADD SP, e
            uint8_t e = fetch8(cpu, bus);
            uint16_t sp = cpu->sp;
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, (sp & 0xF) + (e & 0xF) > 0xF);
            set_flag(cpu, C, (sp & 0xFF) + e > 0xFF);
            cpu->sp = sp + (int8_t)e;
            break;
        }
        case 0xF8: { // LD HL, SP+e
            uint8_t e = fetch8(cpu, bus);
            uint16_t sp = cpu->sp;
            set_flag(cpu, Z, 0);
            set_flag(cpu, N, 0);
            set_flag(cpu, H, (sp & 0xF) + (e & 0xF) > 0xF);
            set_flag(cpu, C, (sp & 0xFF) + e > 0xFF);
            set_hl(cpu, sp + (int8_t)e);
            break;
        }
        case 0x27: { // DAA
            uint8_t adjust = 0;
            uint8_t carry = get_flag(cpu, C);
            if(get_flag(cpu, H) || (!get_flag(cpu, N) && (cpu->a & 0xF) > 9)){
                adjust |= 0x06;
            }
            if(get_flag(cpu, C) || (!get_flag(cpu, N) && cpu->a > 0x99)){
                adjust |= 0x60;
                carry = 1;
            }
            if(get_flag(cpu, N)){
                cpu->a -= adjust;
            } else {
                cpu->a += adjust;
            }
            set_flag(cpu, Z, cpu->a == 0);
            set_flag(cpu, H, 0);
            set_flag(cpu, C, carry);
            break;
        }
        case 0xCB: { // CB
            uint8_t cb = fetch8(cpu, bus);
            handled = cb_execute(cpu, bus, cb);
            break;
        }
        default:
            if((opcode & 0xC0) == 0x40 && opcode != 0x76){  // LD r, r
                uint8_t src = opcode & 7;
                uint8_t des = (opcode >> 3) & 7;
                uint8_t val = get_r8(cpu, bus, src);
                set_r8(cpu, bus, des, val);
            }
            else if((opcode & 0xC7) == 0x06){               // LD r, n
                uint8_t des = (opcode >> 3) & 7;
                uint8_t val = fetch8(cpu, bus);
                set_r8(cpu, bus, des, val);
            } else if((opcode & 0xCF) == 0x01){             // LD rr, nn
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t val = fetch16(cpu, bus);
                set_r16(cpu, pair, val);
            } else if((opcode & 0xE7) == 0xC2){             // JP cc, nn
                uint8_t cond = (opcode >> 3) & 3;
                uint16_t nn = fetch16(cpu, bus);
                if(check_cond(cpu, cond)){
                    cpu->pc = nn;
                    cpu->extra = 4;
                }
            } else if((opcode & 0xE7) == 0x20){             // JR cc, e
                uint8_t cond = (opcode >> 3) & 3;
                int8_t off = (int8_t)fetch8(cpu, bus);
                if(check_cond(cpu, cond)){
                    cpu->pc += off;
                    cpu->extra = 4;
                }
            } else if((opcode & 0xC7) == 0x02){             // LD (rr), A / LD A, (rr)
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t addr;
                if(pair == 3){
                    addr = get_r16(cpu, 2);
                } else {
                    addr = get_r16(cpu, pair);
                }
                if(opcode & 0x08){
                    cpu->a = read_bus(bus, addr);
                } else {
                    write_bus(bus, addr, cpu->a);
                }
                if(pair == 2){
                    set_hl(cpu, addr + 1);
                } else if(pair == 3){
                    set_hl(cpu, addr - 1);
                }
            } else if((opcode & 0xE7) == 0xC0){             // RET cc
                uint8_t cond = (opcode >> 3) & 3;
                if(check_cond(cpu, cond)){
                    cpu->pc = pop16(cpu, bus);
                    cpu->extra = 12;
                }
            } else if((opcode & 0xE7) == 0xC4){             // CALL cc, nn
                uint8_t cond = (opcode >> 3) & 3;
                uint16_t nn = fetch16(cpu, bus);
                if(check_cond(cpu, cond)){
                    push16(cpu, bus, cpu->pc);
                    cpu->pc = nn;
                    cpu->extra = 12;
                }
            } else if((opcode & 0xCF) == 0xC1){             // POP rr
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t val = pop16(cpu, bus);
                if(pair == 3){
                    set_af(cpu, val);
                } else {
                    set_r16(cpu, pair, val);
                }
            } else if((opcode & 0xCF) == 0xC5){             // PUSH rr
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t val;
                if(pair == 3){
                    val = get_af(cpu);
                } else {
                    val = get_r16(cpu, pair);
                }
                push16(cpu, bus, val);
            } else if((opcode & 0xC7) == 0xC7){             // RST
                uint16_t target = opcode & 0x38;
                push16(cpu, bus, cpu->pc);
                cpu->pc = target;
            } else if((opcode & 0xC7) == 0x04){             // INC r
                uint8_t reg = (opcode >> 3) & 7;
                uint8_t val = get_r8(cpu, bus, reg);
                set_r8(cpu, bus, reg, inc8(cpu, val));
            } else if((opcode & 0xC7) == 0x05){             // DEC r
                uint8_t reg = (opcode >> 3) & 7;
                uint8_t val = get_r8(cpu, bus, reg);
                set_r8(cpu, bus, reg, dec8(cpu, val));
            } else if((opcode & 0xC7) == 0x03){             // INC rr / DEC rr
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t val = get_r16(cpu, pair);
                if(opcode & 0x08){
                    set_r16(cpu, pair, val - 1);
                } else {
                    set_r16(cpu, pair, val + 1);
                }
            } else if((opcode & 0xC0) == 0x80){             // ALU r
                uint8_t op = (opcode >> 3) & 7;
                uint8_t val = get_r8(cpu, bus, opcode & 7);
                handled = alu(cpu, op, val);
            } else if((opcode & 0xC7) == 0xC6){             // ALU n
                uint8_t op = (opcode >> 3) & 7;
                uint8_t val = fetch8(cpu, bus);
                handled = alu(cpu, op, val);
            } else if((opcode & 0xCF) == 0x09){             // ADD HL, rr
                uint8_t pair = (opcode >> 4) & 3;
                uint16_t hl = get_hl(cpu);
                uint16_t rr = get_r16(cpu, pair);
                uint32_t sum = hl + rr;
                set_flag(cpu, N, 0);
                set_flag(cpu, H, (hl & 0xFFF) + (rr & 0xFFF) > 0xFFF);
                set_flag(cpu, C, sum > 0xFFFF);
                set_hl(cpu, sum & 0xFFFF);
            }
            else {
                handled = 0;
            }
            break;
    }
    return handled;
}

uint8_t step(CPU *cpu, Bus *bus){
    uint8_t pending = read_bus(bus, 0xFFFF) & read_bus(bus, 0xFF0F) & 0x1F;

    if(cpu->halted){
        if(pending){
            cpu->halted = 0;
        } else {
            return 4;
        }
    }

    if(cpu->ime && pending){
        uint8_t n = 0;
        while(!(pending & (1 << n))) n++;
        write_bus(bus, 0xFF0F, read_bus(bus, 0xFF0F) & ~(1 << n));
        cpu->ime = 0;
        push16(cpu, bus, cpu->pc);
        cpu->pc = 0x40 + 8 * n;
        return 20;
    }
    cpu->extra = 0;
    uint8_t opcode = fetch8(cpu, bus);

    uint8_t cycles;
    if(opcode == 0xCB){
        cycles = cb_cycles(read_bus(bus, cpu->pc));
    } else {
        cycles = cycle_table[opcode];
    }

    if(!execute(cpu, bus, opcode)) return 0;

    if(cpu->ime_delay){
        cpu->ime_delay--;
        if(cpu->ime_delay == 0) cpu->ime = 1;
    }
    return cycles + cpu->extra;
}

void cpu_init(CPU *cpu){
    set_af(cpu, 0x01B0);
    set_bc(cpu, 0x0013);
    set_de(cpu, 0x00D8);
    set_hl(cpu, 0x014D);
    cpu->sp = 0xFFFE;
    cpu->pc = 0x0100;
    cpu->ime = 0;
    cpu->halted = 0;
    cpu->extra = 0;
    cpu->ime_delay = 0;
}
