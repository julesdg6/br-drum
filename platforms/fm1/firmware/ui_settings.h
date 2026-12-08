/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Settings and Global Configuration UI Page */

#ifndef UI_SETTINGS_H
#define UI_SETTINGS_H

#include <stdint.h>

#define SETTINGS_NUM_PARAMS 8

typedef struct {
    int current_param;                        /* 0-7 */
    int editing;                              /* 1 if actively adjusting parameter */
    
    /* Global settings */
    int midi_channel;         /* 1-16 */
    int clock_sync;           /* 0 = INTERNAL, 1 = MIDI, 2 = AUTO */
    int output_level;         /* 0-100% */
    int key_transpose;        /* -12 to +12 semitones */
    int velocity_curve;       /* 0 = LINEAR, 1 = LOGARITHMIC, 2 = EXPONENTIAL */
    int swing_amount;         /* 0-100% */
    int midi_clock_div;       /* 0 = 24, 1 = 48, 2 = 96 (PPQN) */
    int save_on_exit;         /* 0 = never, 1 = always, 2 = prompt */
} settings_state_t;

void settings_init(settings_state_t* state);
void settings_handle_input(settings_state_t* state, uint32_t btn_edges,
                           int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta);
void settings_draw(const settings_state_t* state);

#endif /* UI_SETTINGS_H */