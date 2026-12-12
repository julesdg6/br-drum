/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include "../platforms/fm1/firmware/synth_control.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main(void)
{
    for (uint32_t hz = 0; hz <= 999; hz++)
        CHECK(synth_phase_increment(hz) == ((uint64_t)hz << 32) / 44100u);

    const uint32_t sweeps[][3] = {
        {4410, 60, 45}, {3675, 70, 50}, {5512, 60, 50},
        {8820, 100, 70}, {8820, 150, 105}, {8820, 200, 140}
    };
    for (unsigned i = 0; i < sizeof(sweeps) / sizeof(sweeps[0]); i++) {
        uint32_t duration = sweeps[i][0], start = sweeps[i][1], end = sweeps[i][2];
        uint32_t previous = start;
        CHECK(synth_sweep_frequency(0, duration, start, end) == start);
        for (uint32_t phase = 0; phase <= duration + 32; phase++) {
            uint32_t current = synth_sweep_frequency(phase, duration, start, end);
            uint32_t held = synth_sweep_frequency(phase & ~31u, duration, start, end);
            CHECK(current <= previous && current >= end);
            CHECK(held >= current && held - current <= 1);
            previous = current;
        }
        CHECK(synth_sweep_frequency(duration, duration, start, end) == end);
    }

    CHECK(synth_kick_envelope(0) == 0);
    CHECK(synth_kick_envelope(44) == 32767);
    CHECK(synth_kick_envelope(44 + 22050 / 4) < 15000);
    CHECK(synth_kick_envelope(44 + 22050 / 2) < 5000);
    CHECK(synth_kick_envelope(44 + 3 * 22050 / 4) < 1000);
    for (uint32_t phase = 44; phase < 22050; phase++) {
        uint32_t control_phase = phase < 64 ? 44 : phase & ~31u;
        int32_t error = synth_kick_envelope(control_phase) - synth_kick_envelope(phase);
        CHECK(error >= 0 && error < 150);
    }
    CHECK(synth_kick_envelope(22094) == 0);

    const adsr_t envelopes[] = {
        {22, 882, 0, 441}, {88, 8820, 0, 2205},
        {44, 22050, 0, 4410}, {3, 5, 12000, 7},
        {0, 5, 12000, 7}, {3, 0, 12000, 7}
    };
    const uint32_t blocks[] = {1, 16, 64, 256, 2048};
    for (unsigned e = 0; e < sizeof(envelopes) / sizeof(envelopes[0]); e++) {
        const adsr_t *env = &envelopes[e];
        uint32_t total = env->attack_samples + env->decay_samples + env->release_samples + 1;
        for (unsigned b = 0; b < sizeof(blocks) / sizeof(blocks[0]); b++) {
            uint32_t phase = 0;
            while (phase < total) {
                uint32_t end = phase;
                int32_t value = 0, step = 0;
                for (uint32_t i = 0; i < blocks[b] && phase < total; i++, phase++) {
                    if (phase == end)
                        end = synth_adsr_ramp(phase, env, &value, &step);
                    int32_t difference = value / 256 - adsr_envelope(phase, env);
                    CHECK(difference >= -2 && difference <= 2);
                    value += step;
                }
            }
        }
    }
    puts("FM-1 synthesis controls passed");
    return 0;
}
