/* SPDX-License-Identifier: GPL-3.0-only */

#include "kit_processing.h"

static const br_drum_kit_processing_config_t PRESETS[
    BR_DRUM_KIT_STYLE_COUNT] = {
    {16, 0, 0, 0, "STUDIO"},
    {12, 16, 24, 0, "SOFT"},
    {16, 0, 96, 0, "PUNCHY"},
    {16, 0, 32, 32, "BRIGHT"},
    {8, 48, 48, 0, "DUSTY"}
};

static int32_t clamp_sample(int32_t sample)
{
    if (sample > 32767)
        return 32767;
    if (sample < -32768)
        return -32768;
    return sample;
}

static int32_t drive_sample(int32_t sample, uint8_t drive)
{
    int32_t magnitude;
    int32_t gain;
    int32_t denominator;

    if (drive == 0)
        return sample;

    sample = clamp_sample(sample);
    magnitude = sample < 0 ? -sample : sample;
    gain = 32767 + ((int32_t)drive << 8);
    denominator = 32767 + ((gain - 32767) * magnitude >> 15);
    return clamp_sample((sample * gain) / denominator);
}

static int32_t crush_sample(br_drum_kit_processing_state_t *state,
                            const br_drum_kit_processing_config_t *config,
                            int32_t sample)
{
    uint8_t bits = config->crush_bits;
    uint8_t shift;
    int32_t step;

    if (bits == 0 && config->crush_snh == 0)
        return sample;
    if (bits < 4)
        bits = 4;

    if (state->hold_counter == 0) {
        if (bits >= 16) {
            state->held_sample = sample;
        } else {
            shift = (uint8_t)(16 - bits);
            step = 1 << shift;
            state->held_sample = (sample / step) * step;
        }
        state->hold_counter = (uint16_t)(1u + ((uint16_t)config->crush_snh * 7u) / 127u);
    } else {
        state->hold_counter--;
    }
    return state->held_sample;
}

const br_drum_kit_processing_config_t *
br_drum_kit_processing_preset(br_drum_kit_style_t style)
{
    if (style >= BR_DRUM_KIT_STYLE_COUNT)
        style = BR_DRUM_KIT_STYLE_STUDIO;
    return &PRESETS[style];
}

void br_drum_kit_processing_init(br_drum_kit_processing_state_t *state)
{
    state->held_sample = 0;
    state->high_pass_state = 0;
    state->hold_counter = 0;
}

int32_t br_drum_kit_processing_apply(
    br_drum_kit_processing_state_t *state,
    const br_drum_kit_processing_config_t *config,
    int32_t sample)
{
    int32_t filtered;

    sample = drive_sample(sample, config->drive);
    sample = crush_sample(state, config, sample);
    if (config->high_pass != 0) {
        state->high_pass_state +=
            ((sample - state->high_pass_state) * config->high_pass) >> 7;
        filtered = sample - state->high_pass_state;
    } else {
        filtered = sample;
    }
    return clamp_sample(filtered);
}
