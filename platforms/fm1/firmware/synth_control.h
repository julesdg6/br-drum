/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BRDRUM_SYNTH_CONTROL_H
#define BRDRUM_SYNTH_CONTROL_H

#include <stdint.h>

/* 2^32 / 44100 = 97391 + 24196 / 44100. Frequencies are below 1000 Hz. */
static inline uint32_t synth_phase_increment(uint32_t freq)
{
    return freq * 97391u + (freq * 24196u) / 44100u;
}

static inline uint32_t synth_sweep_frequency(uint32_t phase, uint32_t duration,
                                             uint32_t start, uint32_t end)
{
    if (phase >= duration)
        return end;
    uint32_t progress = (phase * 32767u) / duration;
    return start - (((start - end) * progress + 32767u) >> 15);
}

static inline int32_t synth_kick_envelope(uint32_t phase)
{
    const uint32_t attack = 44100u / 1000u;
    const uint32_t decay = 44100u / 2u;
    if (phase < attack)
        return (int32_t)((phase * 32767u) / attack);
    if (phase < attack + decay) {
        int32_t remaining = (int32_t)(((attack + decay - phase) * 32767u) / decay);
        int32_t squared = (remaining * remaining) / 32767;
        return (squared * remaining) / 32767;
    }
    return 0;
}

#endif
