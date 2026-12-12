/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef BRDRUM_SYNTH_CONTROL_H
#define BRDRUM_SYNTH_CONTROL_H

#include <stdint.h>

typedef struct {
    uint32_t attack_samples;
    uint32_t decay_samples;
    uint32_t sustain_level;
    uint32_t release_samples;
} adsr_t;

static inline int32_t adsr_envelope(uint32_t phase, const adsr_t *env)
{
    if (phase < env->attack_samples)
        return (int32_t)((phase * 32767u) / env->attack_samples);
    if (phase < env->attack_samples + env->decay_samples) {
        uint32_t decay_phase = phase - env->attack_samples;
        int32_t start = 32767;
        int32_t end = env->sustain_level;
        return start + ((end - start) * (int32_t)decay_phase) / (int32_t)env->decay_samples;
    }
    if (phase < env->attack_samples + env->decay_samples + env->release_samples) {
        uint32_t release_phase = phase - env->attack_samples - env->decay_samples;
        return (int32_t)((env->sustain_level * (env->release_samples - release_phase)) / env->release_samples);
    }
    return 0;
}

/* Bound interpolation to 32 samples and never interpolate across an ADSR corner. */
static inline uint32_t synth_adsr_ramp(uint32_t phase, const adsr_t *env,
                                       int32_t *value, int32_t *step)
{
    uint32_t end = (phase | 31u) + 1u;
    uint32_t boundary = env->attack_samples;
    if (phase >= boundary)
        boundary += env->decay_samples;
    if (phase >= boundary)
        boundary += env->release_samples;
    if (boundary > phase && boundary < end)
        end = boundary;
    *value = adsr_envelope(phase, env) * 256;
    *step = end - phase > 1
        ? ((adsr_envelope(end - 1, env) * 256) - *value) / (int32_t)(end - phase - 1)
        : 0;
    return end;
}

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
