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
} sequencer_state_t;

void sequencer_init(sequencer_state_t* state);
void sequencer_handle_input(sequencer_state_t* state, uint32_t btn_edges,
                            int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta);
void sequencer_draw(const sequencer_state_t* state);

#endif /* UI_SEQUENCER_H */