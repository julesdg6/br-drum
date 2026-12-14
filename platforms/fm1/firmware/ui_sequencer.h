/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Sequencer Configuration UI Page */

#ifndef UI_SEQUENCER_H
#define UI_SEQUENCER_H

#include <stdint.h>
#include "row_sequencer.h"

#define SEQUENCER_NUM_ROWS 10

typedef struct {
    int current_row;                              /* 0-9 */
    int current_mode;                             /* ROW_MODE_RANDOM, etc. */
    int editing_param;                            /* 0 = none, 1 = primary, 2 = secondary */
    row_state_t row_states[SEQUENCER_NUM_ROWS];   /* Per-row state (from row_sequencer.h) */
    
    /* Grids editing state (Issue #126) */
    int grids_editing;                            /* 0 = normal, 1 = editing X, 2 = editing Y */
    uint8_t grids_x_display;                      /* Current X value for display */
    uint8_t grids_y_display;                      /* Current Y value for display */
    
    /* Playback position (Issue #152) */
    uint8_t current_step;                         /* Current step in pattern (0-15) */
    
    /* BPM edit mode (Issue #169) */
    int bpm_editing;                              /* 0 = normal, 1 = editing BPM with knob3 */
} sequencer_state_t;

void sequencer_init(sequencer_state_t* state);
void sequencer_handle_input(sequencer_state_t* state, uint32_t btn_edges,
                            int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta);
void sequencer_draw(const sequencer_state_t* state);
void sequencer_draw_grids_fullscreen(const sequencer_state_t* state,
                                     uint8_t x, uint8_t y);
void sequencer_sync_row_sequencer(const sequencer_state_t* state,
                                  row_sequencer_t* seq);

/* Grids editing functions (Issue #126) */
void sequencer_toggle_grids_editing(sequencer_state_t* state);
void sequencer_update_grids_display(sequencer_state_t* state, uint8_t x, uint8_t y);

#endif /* UI_SEQUENCER_H */