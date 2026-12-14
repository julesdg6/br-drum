/* SPDX-License-Identifier: GPL-3.0-only */

#ifndef BR_DRUM_KIT_PROCESSING_H
#define BR_DRUM_KIT_PROCESSING_H

#include <stdint.h>

typedef enum {
    BR_DRUM_KIT_STYLE_STUDIO = 0,
    BR_DRUM_KIT_STYLE_SOFT,
    BR_DRUM_KIT_STYLE_PUNCHY,
    BR_DRUM_KIT_STYLE_BRIGHT,
    BR_DRUM_KIT_STYLE_DUSTY,
    BR_DRUM_KIT_STYLE_COUNT
} br_drum_kit_style_t;

typedef struct {
    uint8_t crush_bits;
    uint8_t crush_snh;
    uint8_t drive;
    uint8_t high_pass;
    const char *style_name;
} br_drum_kit_processing_config_t;

typedef struct {
    int32_t held_sample;
    int32_t high_pass_state;
    uint16_t hold_counter;
} br_drum_kit_processing_state_t;

const br_drum_kit_processing_config_t *
br_drum_kit_processing_preset(br_drum_kit_style_t style);

void br_drum_kit_processing_init(br_drum_kit_processing_state_t *state);

int32_t br_drum_kit_processing_apply(
    br_drum_kit_processing_state_t *state,
    const br_drum_kit_processing_config_t *config,
    int32_t sample);

#endif
