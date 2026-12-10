#include "apu.h"
#include <string.h>

#define CH1 0x10
#define CH2 0x15
#define CH3 0x1A
#define CH4 0x1F

static const uint8_t duty_table[4][8] = {
    {0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1},
    {0,1,1,1,1,1,1,0}
};

void apu_init(APU *a){
    memset(a, 0, sizeof(*a));
}

static int get_freq(const Bus *bus, uint8_t base){
    return ((bus->io[base + 4] & 7) << 8) | bus->io[base + 3];
}

static uint32_t noise_period(const Bus *bus){
    static const uint8_t divisor[8] = {8, 16, 32, 48, 64, 80, 96, 112};
    uint8_t nr43 = bus->io[CH4 + 3];
    return (uint32_t)divisor[nr43 & 7] << (nr43 >> 4);
}

static int write_nrx4(APU *a, Channel *c, Bus *bus, uint8_t base, int dac_on, uint16_t max_len){
    uint8_t val = bus->io[base + 4];
    uint8_t trigger = val & 0x80;
    uint8_t len_en = (val >> 6) & 1;
    int first_half = a->fs_step & 1;

    if(!c->len_en && len_en && first_half && c->len > 0){
        if(--c->len == 0 && !trigger) c->on = 0;
    }
    c->len_en = len_en;

    if(!trigger) return 0;
    bus->io[base + 4] &= 0x7F;

    if(c->len == 0){
        c->len = max_len;
        if(len_en && first_half) c->len--;
    }
    c->on = dac_on;
    return 1;
}

static void start_envelope(Channel *c, const Bus *bus, uint8_t base){
    uint8_t nrx2 = bus->io[base + 2];
    c->vol = nrx2 >> 4;
    c->env_timer = (nrx2 & 7) ? (nrx2 & 7) : 8;
}

static void clock_length(Channel *c){
    if(c->len_en && c->len > 0){
        if(--c->len == 0) c->on = 0;
    }
}

static void clock_envelope(Channel *c, const Bus *bus, uint8_t base){
    uint8_t nrx2 = bus->io[base + 2];
    uint8_t env_period = nrx2 & 7;
    if(!c->on || env_period == 0) return;

    if(--c->env_timer == 0){
        c->env_timer = env_period;
        if((nrx2 & 0x08) && c->vol < 15) c->vol++;
        else if(!(nrx2 & 0x08) && c->vol > 0) c->vol--;
    }
}

static int sweep_calc(APU *a, const Bus *bus){
    uint8_t nr10 = bus->io[CH1];
    int delta = a->sweep_freq >> (nr10 & 7);
    int freq = (nr10 & 0x08) ? a->sweep_freq - delta : a->sweep_freq + delta;
    if(nr10 & 0x08) a->sweep_neg = 1;
    if(freq > 2047) a->ch1.on = 0;
    return freq;
}

static void clock_sweep(APU *a, Bus *bus){
    uint8_t nr10 = bus->io[CH1];
    uint8_t period = (nr10 >> 4) & 7;

    if(a->sweep_timer == 0 || --a->sweep_timer > 0) return;
    a->sweep_timer = period ? period : 8;

    if(!a->sweep_on || period == 0) return;

    int freq = sweep_calc(a, bus);
    if(freq <= 2047 && (nr10 & 7)){
        a->sweep_freq = freq;
        bus->io[CH1 + 3] = freq & 0xFF;
        bus->io[CH1 + 4] = (bus->io[CH1 + 4] & 0xF8) | (freq >> 8);
        sweep_calc(a, bus);
    }
}

static void power(APU *a, int apu_on){
    if(apu_on && !a->powered){
        a->fs_step = 0;
    }
    if(!apu_on){
        a->ch1.len_en = a->ch2.len_en = a->ch3.len_en = a->ch4.len_en = 0;
        a->ch1.pos = a->ch2.pos = 0;
    }
    a->powered = apu_on;
}

static void handle_writes(APU *a, Bus *bus, int apu_on){
    power(a, apu_on);

    if(bus->len_written & 1) a->ch1.len = 64 - (bus->io[CH1 + 1] & 0x3F);
    if(bus->len_written & 2) a->ch2.len = 64 - (bus->io[CH2 + 1] & 0x3F);
    if(bus->len_written & 4) a->ch3.len = 256 - bus->io[CH3 + 1];
    if(bus->len_written & 8) a->ch4.len = 64 - (bus->io[CH4 + 1] & 0x3F);
    bus->len_written = 0;

    int dac1 = apu_on && (bus->io[CH1 + 2] & 0xF8);
    int dac2 = apu_on && (bus->io[CH2 + 2] & 0xF8);
    int dac3 = apu_on && (bus->io[CH3] & 0x80);
    int dac4 = apu_on && (bus->io[CH4 + 2] & 0xF8);

    if(a->sweep_neg && !(bus->io[CH1] & 0x08)){
        a->sweep_neg = 0;
        a->ch1.on = 0;
    }

    if(!dac1) a->ch1.on = 0;
    if(!dac2) a->ch2.on = 0;
    if(!dac3) a->ch3.on = 0;
    if(!dac4) a->ch4.on = 0;

    uint8_t w = bus->nrx4_written;
    bus->nrx4_written = 0;

    if((w & 1) && write_nrx4(a, &a->ch1, bus, CH1, dac1, 64)){
        a->ch1.timer = (2048 - get_freq(bus, CH1)) * 4;
        start_envelope(&a->ch1, bus, CH1);

        uint8_t nr10 = bus->io[CH1];
        uint8_t period = (nr10 >> 4) & 7;
        a->sweep_freq = get_freq(bus, CH1);
        a->sweep_neg = 0;
        a->sweep_timer = period ? period : 8;
        a->sweep_on = period || (nr10 & 7);
        if(nr10 & 7) sweep_calc(a, bus);
    }
    if((w & 2) && write_nrx4(a, &a->ch2, bus, CH2, dac2, 64)){
        a->ch2.timer = (2048 - get_freq(bus, CH2)) * 4;
        start_envelope(&a->ch2, bus, CH2);
    }
    if((w & 4) && write_nrx4(a, &a->ch3, bus, CH3, dac3, 256)){
        a->ch3.pos = 0;
        a->ch3.timer = (2048 - get_freq(bus, CH3)) * 2;
    }
    if((w & 8) && write_nrx4(a, &a->ch4, bus, CH4, dac4, 64)){
        a->ch4.timer = noise_period(bus);
        start_envelope(&a->ch4, bus, CH4);
        a->lfsr = 0x7FFF;
    }
}

static void clock_waves(APU *a, const Bus *bus){
    if(a->ch1.on && --a->ch1.timer == 0){
        a->ch1.timer = (2048 - get_freq(bus, CH1)) * 4;
        a->ch1.pos = (a->ch1.pos + 1) & 7;
    }
    if(a->ch2.on && --a->ch2.timer == 0){
        a->ch2.timer = (2048 - get_freq(bus, CH2)) * 4;
        a->ch2.pos = (a->ch2.pos + 1) & 7;
    }
    if(a->ch3.on && --a->ch3.timer == 0){
        a->ch3.timer = (2048 - get_freq(bus, CH3)) * 2;
        a->ch3.pos = (a->ch3.pos + 1) & 31;
    }
    if(a->ch4.on && --a->ch4.timer == 0){
        a->ch4.timer = noise_period(bus);
        if((bus->io[CH4 + 3] >> 4) < 14){
            uint16_t bit = (a->lfsr ^ (a->lfsr >> 1)) & 1;
            a->lfsr = (a->lfsr >> 1) | (bit << 14);
            if(bus->io[CH4 + 3] & 0x08){
                a->lfsr = (a->lfsr & ~0x40) | (bit << 6);
            }
        }
    }
}

static void clock_sequencer(APU *a, Bus *bus){
    uint8_t st = a->fs_step;
    a->fs_step = (st + 1) & 7;

    if(!(st & 1)){
        clock_length(&a->ch1);
        clock_length(&a->ch2);
        clock_length(&a->ch3);
        clock_length(&a->ch4);
    }
    if(st == 2 || st == 6) clock_sweep(a, bus);
    if(st == 7){
        clock_envelope(&a->ch1, bus, CH1);
        clock_envelope(&a->ch2, bus, CH2);
        clock_envelope(&a->ch4, bus, CH4);
    }
}

static int square_out(const Channel *c, const Bus *bus, uint8_t base){
    if(!c->on) return 0;
    return duty_table[bus->io[base + 1] >> 6][c->pos] ? c->vol : 0;
}

static int wave_out(const Channel *c, const Bus *bus){
    if(!c->on) return 0;
    uint8_t byte = bus->io[0x30 + c->pos / 2];
    uint8_t v = (c->pos & 1) ? (byte & 0x0F) : (byte >> 4);
    uint8_t level = (bus->io[CH3 + 2] >> 5) & 3;
    return level ? v >> (level - 1) : 0;
}

static int16_t high_pass(float *cap, int in){
    float out = in - *cap;
    *cap = in - out * 0.996f;
    if(out > 32767) out = 32767;
    if(out < -32768) out = -32768;
    return (int16_t)out;
}

static void push_sample(APU *a, const Bus *bus){
    int ch[4];
    ch[0] = square_out(&a->ch1, bus, CH1);
    ch[1] = square_out(&a->ch2, bus, CH2);
    ch[2] = wave_out(&a->ch3, bus);
    ch[3] = (a->ch4.on && !(a->lfsr & 1)) ? a->ch4.vol : 0;

    uint8_t nr50 = bus->io[0x24];
    uint8_t nr51 = bus->io[0x25];

    int left = 0;
    int right = 0;
    for(int i = 0; i < 4; i++){
        if(nr51 & (0x10 << i)) left += ch[i];
        if(nr51 & (0x01 << i)) right += ch[i];
    }
    left *= (((nr50 >> 4) & 7) + 1) * 60;
    right *= ((nr50 & 7) + 1) * 60;

    if(a->n < APU_BUF_PAIRS){
        a->buf[a->n * 2] = high_pass(&a->cap_l, left);
        a->buf[a->n * 2 + 1] = high_pass(&a->cap_r, right);
        a->n++;
    }
}

void apu_step(APU *a, Bus *bus, uint8_t cycles){
    int apu_on = (bus->io[0x26] & 0x80) != 0;
    handle_writes(a, bus, apu_on);

    uint16_t div = bus->div_counter - cycles;

    for(uint8_t i = 0; i < cycles; i++){
        clock_waves(a, bus);
        if((++div & 0x1FFF) == 0 && apu_on) clock_sequencer(a, bus);

        a->sample_acc += AUDIO_RATE;
        if(a->sample_acc >= APU_CLOCK){
            a->sample_acc -= APU_CLOCK;
            push_sample(a, bus);
        }
    }

    bus->io[0x26] = (bus->io[0x26] & 0x80) | 0x70 | a->ch1.on | (a->ch2.on << 1) | (a->ch3.on << 2) | (a->ch4.on << 3);
}
