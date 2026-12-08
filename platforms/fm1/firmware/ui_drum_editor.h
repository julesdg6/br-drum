/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Drum Editor UI Page */

#ifndef UI_DRUM_EDITOR_H
#define UI_DRUM_EDITOR_H

#include <stdint.h>

#define DRUM_EDITOR_NUM_DRUMS 10
#define DRUM_EDITOR_NUM_PARAMS 6

typedef struct {
    int current_drum;                     /* 0-9 (BD, SD, HH, etc.) */
    int current_param;                    /* 0-5 (PITCH, DECAY, TONE, LEVEL, PAN, ATTACK) */
    int editing;                          /* 1 if actively adjusting parameter */
    int param_values[DRUM_EDITOR_NUM_DRUMS][DRUM_EDITOR_NUM_PARAMS];
} drum_editor_state_t;

void drum_editor_init(drum_editor_state_t* state);
void drum_editor_handle_input(drum_editor_state_t* state, uint32_t btn_edges,
                              int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta);
void drum_editor_draw(const drum_editor_state_t* state);

#endif /* UI_DRUM_EDITOR_H */