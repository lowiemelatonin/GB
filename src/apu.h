#ifndef APU_H
#define APU_H
#include <stdint.h>
#include "bus.h"
#include "audio.h"

#define APU_CLOCK 4194304
#define APU_BUF_PAIRS 2048

typedef struct {
    uint8_t on;
    uint32_t timer;
    uint8_t pos;
    uint8_t vol;
    uint16_t len;
    uint8_t env_timer;
    uint8_t len_en;
} Channel;

typedef struct {
    uint32_t sample_acc;
    int16_t buf[APU_BUF_PAIRS * 2];
    int n;

    uint8_t fs_step;
    uint8_t powered;

    Channel ch1, ch2, ch3, ch4;

    uint16_t sweep_freq;
    uint8_t sweep_timer;
    uint8_t sweep_on;
    uint8_t sweep_neg;

    uint16_t lfsr;

    float cap_l, cap_r;
} APU;

void apu_init(APU *a);
void apu_step(APU *a, Bus *bus, uint8_t cycles);
#endif
