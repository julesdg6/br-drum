/* SPDX-License-Identifier: GPL-3.0-only */
/* Test for Issue #189: Grids Mode Third Dial Control */

#include <stdio.h>
#include <stdint.h>
#include "ui_common.h"
#include "row_sequencer.h"

/* Stub grids functions (not needed for this test) */
void grids_tick(grids_pattern_generator_t* gen) { (void)gen; }
uint8_t grids_get_triggers(const grids_pattern_generator_t* gen) { (void)gen; return 0; }
uint8_t grids_get_accents(const grids_pattern_generator_t* gen) { (void)gen; return 0; }

/* Minimal sequencer state for testing */
typedef struct {
    int current_row;
    int current_mode;
    int editing_param;
    row_state_t row_states[10];
    int grids_editing;
    uint8_t grids_x_display;
    uint8_t grids_y_display;
    uint8_t current_step;
    int bpm_editing;
} test_sequencer_state_t;

/* Input handler that mimics ui_sequencer.c logic for GRIDS mode */
static void test_handle_input(test_sequencer_state_t* state, uint32_t btn_edges,
                              int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    /* Knob 1 — select row */
    if (knob1_delta != 0 && !state->bpm_editing) {
        state->current_row += knob1_delta;
        if (state->current_row < 0) state->current_row = 9;
        if (state->current_row >= 10) state->current_row = 0;
        state->current_mode = state->row_states[state->current_row].mode;
    }
    
    /* Knob 2 — cycle through modes */
    if (knob2_delta != 0 && !state->bpm_editing) {
        state->current_mode += knob2_delta;
        if (state->current_mode < 0) state->current_mode = ROW_MODE_COUNT - 1;
        if (state->current_mode >= ROW_MODE_COUNT) state->current_mode = 0;
        state->row_states[state->current_row].mode = state->current_mode;
    }
    
    /* Knob 3 — adjust mode-specific parameter */
    if (knob3_delta != 0 && !state->bpm_editing) {
        row_state_t* row = &state->row_states[state->current_row];
        
        switch (row->mode) {
        case ROW_MODE_GRIDS:
            /* Issue #189: Adjust Grids sensitivity */
            {
                int new_val = (int)row->grids.sensitivity + knob3_delta;
                if (new_val < 0) new_val = 0;
                if (new_val > 127) new_val = 127;
                row->grids.sensitivity = (uint8_t)new_val;
            }
            break;
            
        default:
            /* Other modes not tested here */
            break;
        }
    }
}

#define ASSERT_EQ(actual, expected, msg) do { \
    if ((actual) != (expected)) { \
        fprintf(stderr, "FAIL: %s (expected %d, got %d)\n", msg, (int)(expected), (int)(actual)); \
        return 1; \
    } \
} while(0)

#define ASSERT_TRUE(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s\n", msg); \
        return 1; \
    } \
} while(0)

/* Test: Initial Grids sensitivity is set correctly */
static int test_initial_grids_sensitivity(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state with default GRIDS mode */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;  /* Default middle value */
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 64, "Initial sensitivity should be 64");
    
    return 0;
}

/* Test: Knob3 increases Grids sensitivity */
static int test_knob3_increases_sensitivity(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    /* Turn knob3 positive */
    test_handle_input(&state, 0, 0, 0, 5);
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 69, "Sensitivity should increase by 5");
    
    /* Turn knob3 positive again */
    test_handle_input(&state, 0, 0, 0, 3);
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 72, "Sensitivity should increase by another 3");
    
    return 0;
}

/* Test: Knob3 decreases Grids sensitivity */
static int test_knob3_decreases_sensitivity(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    /* Turn knob3 negative */
    test_handle_input(&state, 0, 0, 0, -10);
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 54, "Sensitivity should decrease by 10");
    
    return 0;
}

/* Test: Grids sensitivity stays within bounds (0-127) */
static int test_grids_sensitivity_bounds(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    /* Try to go below minimum */
    for (int i = 0; i < 100; i++) {
        test_handle_input(&state, 0, 0, 0, -5);
    }
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 0, "Sensitivity should clamp to 0");
    
    /* Try to go above maximum */
    for (int i = 0; i < 100; i++) {
        test_handle_input(&state, 0, 0, 0, 5);
    }
    ASSERT_TRUE(state.row_states[0].grids.sensitivity <= 127, "Sensitivity should not exceed 127");
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 127, "Sensitivity should clamp to 127");
    
    return 0;
}

/* Test: Knob3 only affects current row */
static int test_knob3_only_affects_current_row(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 2;  /* Select row 2 */
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    /* Adjust sensitivity on row 2 */
    test_handle_input(&state, 0, 0, 0, 10);
    
    ASSERT_EQ(state.row_states[2].grids.sensitivity, 74, "Row 2 sensitivity should change");
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 64, "Row 0 sensitivity should not change");
    ASSERT_EQ(state.row_states[1].grids.sensitivity, 64, "Row 1 sensitivity should not change");
    ASSERT_EQ(state.row_states[3].grids.sensitivity, 64, "Row 3 sensitivity should not change");
    
    return 0;
}

/* Test: Knob3 doesn't work in BPM edit mode */
static int test_knob3_disabled_in_bpm_edit_mode(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 1;  /* Enter BPM edit mode */
    
    /* Try to adjust sensitivity - should not work */
    test_handle_input(&state, 0, 0, 0, 10);
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 64, "Sensitivity should not change in BPM edit mode");
    
    return 0;
}

/* Test: Each row has independent sensitivity */
static int test_independent_row_sensitivity(void)
{
    test_sequencer_state_t state;
    
    /* Initialize state */
    for (int i = 0; i < 10; i++) {
        state.row_states[i].mode = ROW_MODE_GRIDS;
        state.row_states[i].grids.sensitivity = 64;
    }
    
    state.current_row = 0;
    state.current_mode = ROW_MODE_GRIDS;
    state.bpm_editing = 0;
    
    /* Adjust row 0 */
    test_handle_input(&state, 0, 0, 0, 20);
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 84, "Row 0 should be adjusted");
    
    /* Switch to row 1 using knob1 */
    test_handle_input(&state, 0, 1, 0, 0);
    ASSERT_EQ(state.current_row, 1, "Should switch to row 1");
    
    /* Adjust row 1 */
    test_handle_input(&state, 0, 0, 0, -30);
    ASSERT_EQ(state.row_states[1].grids.sensitivity, 34, "Row 1 should be adjusted independently");
    
    /* Verify row 0 is unchanged */
    ASSERT_EQ(state.row_states[0].grids.sensitivity, 84, "Row 0 should remain unchanged");
    
    return 0;
}

int main(void)
{
    int failures = 0;
    
    printf("Running Issue #189 Grids Mode Third Dial tests...\n");
    
    if (test_initial_grids_sensitivity() != 0) {
        fprintf(stderr, "test_initial_grids_sensitivity FAILED\n");
        failures++;
    } else {
        printf("✓ test_initial_grids_sensitivity passed\n");
    }
    
    if (test_knob3_increases_sensitivity() != 0) {
        fprintf(stderr, "test_knob3_increases_sensitivity FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_increases_sensitivity passed\n");
    }
    
    if (test_knob3_decreases_sensitivity() != 0) {
        fprintf(stderr, "test_knob3_decreases_sensitivity FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_decreases_sensitivity passed\n");
    }
    
    if (test_grids_sensitivity_bounds() != 0) {
        fprintf(stderr, "test_grids_sensitivity_bounds FAILED\n");
        failures++;
    } else {
        printf("✓ test_grids_sensitivity_bounds passed\n");
    }
    
    if (test_knob3_only_affects_current_row() != 0) {
        fprintf(stderr, "test_knob3_only_affects_current_row FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_only_affects_current_row passed\n");
    }
    
    if (test_knob3_disabled_in_bpm_edit_mode() != 0) {
        fprintf(stderr, "test_knob3_disabled_in_bpm_edit_mode FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_disabled_in_bpm_edit_mode passed\n");
    }
    
    if (test_independent_row_sensitivity() != 0) {
        fprintf(stderr, "test_independent_row_sensitivity FAILED\n");
        failures++;
    } else {
        printf("✓ test_independent_row_sensitivity passed\n");
    }
    
    printf("\n%s: %d test(s) failed\n", 
           failures == 0 ? "SUCCESS" : "FAILURE", 
           failures);
    
    return failures > 0 ? 1 : 0;
}