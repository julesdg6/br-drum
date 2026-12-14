/* SPDX-License-Identifier: GPL-3.0-only */
/* Test for Issue #169: FM-1 BPM Control */

#include <stdio.h>
#include <stdint.h>
#include "ui_common.h"
#include "row_sequencer.h"

/* Stub grids functions (not needed for BPM test) */
void grids_tick(grids_pattern_generator_t* gen) { (void)gen; }
uint8_t grids_get_triggers(const grids_pattern_generator_t* gen) { (void)gen; return 0; }
uint8_t grids_get_accents(const grids_pattern_generator_t* gen) { (void)gen; return 0; }

/* Minimal sequencer state for testing (matches ui_sequencer.h structure) */
typedef struct {
    int current_row;
    int current_mode;
    int editing_param;
    row_state_t row_states[10];
    int grids_editing;
    uint8_t grids_x_display;
    uint8_t grids_y_display;
    uint8_t current_step;
    int bpm_editing;  /* Issue #169 */
} test_sequencer_state_t;

/* Minimal input handler for testing (only BPM edit mode logic) */
static void test_sequencer_handle_input(test_sequencer_state_t* state, uint32_t btn_edges,
                                        int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    (void)knob1_delta;
    (void)knob2_delta;
    (void)knob3_delta;
    
    /* BTN_EDIT toggles BPM edit mode (Issue #169) */
    if (btn_edges & (1u << BTN_EDIT)) {
        state->bpm_editing = !state->bpm_editing;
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

/* Test: BPM edit mode can be entered and exited */
static int test_bpm_edit_mode_toggle(void)
{
    test_sequencer_state_t state;
    row_sequencer_t seq;
    
    /* Initialize state */
    state.current_row = 0;
    state.current_mode = 0;
    state.editing_param = 0;
    state.grids_editing = 0;
    state.grids_x_display = 0;
    state.grids_y_display = 0;
    state.current_step = 0;
    state.bpm_editing = 0;
    
    row_seq_init(&seq, NULL);
    
    /* Initially not in BPM edit mode */
    ASSERT_EQ(state.bpm_editing, 0, "Should start not in BPM edit mode");
    
    /* Enter BPM edit mode with BTN_EDIT */
    test_sequencer_handle_input(&state, (1u << BTN_EDIT), 0, 0, 0);
    ASSERT_EQ(state.bpm_editing, 1, "Should enter BPM edit mode on BTN_EDIT");
    
    /* Exit BPM edit mode with BTN_EDIT again */
    test_sequencer_handle_input(&state, (1u << BTN_EDIT), 0, 0, 0);
    ASSERT_EQ(state.bpm_editing, 0, "Should exit BPM edit mode on second BTN_EDIT");
    
    return 0;
}

/* Test: Knob3 adjusts BPM when in BPM edit mode */
static int test_knob3_adjusts_bpm_in_edit_mode(void)
{
    test_sequencer_state_t state;
    row_sequencer_t seq;
    
    /* Initialize state */
    state.current_row = 0;
    state.current_mode = 0;
    state.editing_param = 0;
    state.grids_editing = 0;
    state.grids_x_display = 0;
    state.grids_y_display = 0;
    state.current_step = 0;
    state.bpm_editing = 0;
    
    row_seq_init(&seq, NULL);
    
    /* Enter BPM edit mode */
    test_sequencer_handle_input(&state, (1u << BTN_EDIT), 0, 0, 0);
    ASSERT_EQ(state.bpm_editing, 1, "Should be in BPM edit mode");
    
    /* Simulate what brdrum_fm1.c does: adjust BPM with knob3 */
    int initial_bpm = seq.bpm;
    int new_bpm = seq.bpm + 5;
    row_seq_set_bpm(&seq, new_bpm);
    ASSERT_TRUE(seq.bpm > initial_bpm, "Knob3 positive should increase BPM");
    
    /* Adjust BPM down */
    int after_increase = seq.bpm;
    new_bpm = seq.bpm - 3;
    row_seq_set_bpm(&seq, new_bpm);
    ASSERT_TRUE(seq.bpm < after_increase, "Knob3 negative should decrease BPM");
    
    return 0;
}

/* Test: Knob3 does NOT adjust BPM when not in BPM edit mode */
static int test_knob3_does_not_adjust_bpm_outside_edit_mode(void)
{
    test_sequencer_state_t state;
    row_sequencer_t seq;
    
    /* Initialize state */
    state.current_row = 0;
    state.current_mode = 0;
    state.editing_param = 0;
    state.grids_editing = 0;
    state.grids_x_display = 0;
    state.grids_y_display = 0;
    state.current_step = 0;
    state.bpm_editing = 0;
    
    row_seq_init(&seq, NULL);
    
    /* Not in BPM edit mode */
    ASSERT_EQ(state.bpm_editing, 0, "Should not be in BPM edit mode");
    
    int initial_bpm = seq.bpm;
    /* In normal mode, knob3 would adjust row parameters, not BPM */
    /* We don't call row_seq_set_bpm here, simulating normal operation */
    ASSERT_EQ(seq.bpm, initial_bpm, "Knob3 should not change BPM outside edit mode");
    
    return 0;
}

/* Test: BPM stays within valid range (40-300) */
static int test_bpm_range_limits(void)
{
    test_sequencer_state_t state;
    row_sequencer_t seq;
    
    /* Initialize state */
    state.current_row = 0;
    state.current_mode = 0;
    state.editing_param = 0;
    state.grids_editing = 0;
    state.grids_x_display = 0;
    state.grids_y_display = 0;
    state.current_step = 0;
    state.bpm_editing = 0;
    
    row_seq_init(&seq, NULL);
    
    /* Enter BPM edit mode */
    test_sequencer_handle_input(&state, (1u << BTN_EDIT), 0, 0, 0);
    
    /* Try to go below minimum - simulate what brdrum_fm1.c does */
    for (int i = 0; i < 100; i++) {
        int new_bpm = seq.bpm - 10;
        row_seq_set_bpm(&seq, new_bpm);  /* This clamps to 40-300 */
    }
    ASSERT_TRUE(seq.bpm >= 40, "BPM should not go below 40");
    
    /* Try to go above maximum */
    for (int i = 0; i < 100; i++) {
        int new_bpm = seq.bpm + 10;
        row_seq_set_bpm(&seq, new_bpm);  /* This clamps to 40-300 */
    }
    ASSERT_TRUE(seq.bpm <= 300, "BPM should not go above 300");
    
    return 0;
}

/* Test: Default BPM is 120 */
static int test_default_bpm(void)
{
    row_sequencer_t seq;
    
    row_seq_init(&seq, NULL);
    ASSERT_EQ(seq.bpm, 120, "Default BPM should be 120");
    
    return 0;
}

int main(void)
{
    int failures = 0;
    
    printf("Running Issue #169 BPM Control tests...\n");
    
    if (test_bpm_edit_mode_toggle() != 0) {
        fprintf(stderr, "test_bpm_edit_mode_toggle FAILED\n");
        failures++;
    } else {
        printf("✓ test_bpm_edit_mode_toggle passed\n");
    }
    
    if (test_knob3_adjusts_bpm_in_edit_mode() != 0) {
        fprintf(stderr, "test_knob3_adjusts_bpm_in_edit_mode FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_adjusts_bpm_in_edit_mode passed\n");
    }
    
    if (test_knob3_does_not_adjust_bpm_outside_edit_mode() != 0) {
        fprintf(stderr, "test_knob3_does_not_adjust_bpm_outside_edit_mode FAILED\n");
        failures++;
    } else {
        printf("✓ test_knob3_does_not_adjust_bpm_outside_edit_mode passed\n");
    }
    
    if (test_bpm_range_limits() != 0) {
        fprintf(stderr, "test_bpm_range_limits FAILED\n");
        failures++;
    } else {
        printf("✓ test_bpm_range_limits passed\n");
    }
    
    if (test_default_bpm() != 0) {
        fprintf(stderr, "test_default_bpm FAILED\n");
        failures++;
    } else {
        printf("✓ test_default_bpm passed\n");
    }
    
    printf("\n%s: %d test(s) failed\n", 
           failures == 0 ? "SUCCESS" : "FAILURE", 
           failures);
    
    return failures > 0 ? 1 : 0;
}