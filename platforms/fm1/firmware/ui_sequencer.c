/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Sequencer Configuration UI Page Implementation */

#include "ui_sequencer.h"
#include "ui_common.h"
#include "ui_theme.h"

/* Row names (same as drum editor) */
static const char* ROW_NAMES[SEQUENCER_NUM_ROWS] = {
    "KICK",
    "SNARE",
    "HI-HAT C",
    "HI-HAT O",
    "CLAP",
    "TOM LOW",
    "TOM MID",
    "TOM HIGH",
    "RIMSHOT",
    "COWBELL"
};

/* Mode names */
static const char* MODE_NAMES[ROW_MODE_COUNT] = {
    "RANDOM",
    "EUCLIDEAN",
    "GRIDS",
    "MIDI",
    "TURING"
};

/* Helper: get pattern data for a row (for visualization) */
static void sequencer_get_row_pattern(const sequencer_state_t* state, int row, uint8_t* pattern, int max_steps) {
    const row_state_t* row_state = &state->row_states[row];
    
    /* Initialize pattern to zeros */
    for (int i = 0; i < max_steps; i++) {
        pattern[i] = 0;
    }
    
    switch (row_state->mode) {
    case ROW_MODE_EUCLIDEAN:
        /* Copy Euclidean pattern */
        for (int i = 0; i < max_steps && i < ROW_SEQ_MAX_STEPS; i++) {
            pattern[i] = row_state->euclidean.pattern[i];
        }
        break;
        
    case ROW_MODE_TURING:
        /* Copy Turing pattern */
        for (int i = 0; i < max_steps && i < ROW_SEQ_MAX_STEPS; i++) {
            pattern[i] = row_state->turing.pattern[i];
        }
        break;
        
    case ROW_MODE_RANDOM:
        /* For random mode, show probability as a visual indicator */
        /* Higher probability = more steps lit (approximation) */
        {
            int prob = row_state->random.probability;
            for (int i = 0; i < max_steps; i++) {
                /* Simple threshold: light up steps based on probability */
                pattern[i] = (i * 127 / max_steps) < prob ? 1 : 0;
            }
        }
        break;
        
    default:
        /* GRIDS, MIDI, etc. - no static pattern to show */
        break;
    }
}

void sequencer_init(sequencer_state_t* state)
{
    state->current_row = 0;
    state->current_mode = ROW_MODE_GRIDS;
    state->editing_param = 0;
    state->grids_editing = 0;
    state->grids_x_display = 0;
    state->grids_y_display = 0;
    state->current_step = 0;  /* Initialize playback position (Issue #152) */
    state->bpm_editing = 0;   /* Not in BPM edit mode (Issue #169) */
    
    /* Initialize all rows to GRIDS mode with default parameters */
    for (int i = 0; i < SEQUENCER_NUM_ROWS; i++) {
        state->row_states[i].mode = ROW_MODE_GRIDS;
        state->row_states[i].random.probability = 64;
        state->row_states[i].euclidean.pulses = 4;
        state->row_states[i].grids.sensitivity = 64;  /* Issue #189: Default Grids sensitivity */
        /* Grids mode uses shared grids generator, no per-row XY */
        state->row_states[i].turing.seed_length = 8;
        state->row_states[i].turing.mutation_rate = 32;
    }
}

void sequencer_sync_row_sequencer(const sequencer_state_t* state,
                                  row_sequencer_t* seq)
{
    for (int row = 0; row < SEQUENCER_NUM_ROWS; row++) {
        const row_state_t* ui_row = &state->row_states[row];

        if (seq->rows[row].mode != ui_row->mode) {
            row_seq_set_mode(seq, (uint8_t)row, ui_row->mode);
        }
        if (seq->rows[row].euclidean.pulses != ui_row->euclidean.pulses) {
            row_seq_set_euclidean(seq, (uint8_t)row, ui_row->euclidean.pulses);
        }
        if (seq->rows[row].random.probability != ui_row->random.probability) {
            row_seq_set_random_prob(seq, (uint8_t)row, ui_row->random.probability);
        }
        if (seq->rows[row].turing.seed_length != ui_row->turing.seed_length ||
            seq->rows[row].turing.mutation_rate != ui_row->turing.mutation_rate) {
            row_seq_set_turing(seq, (uint8_t)row, ui_row->turing.seed_length,
                               ui_row->turing.mutation_rate);
        }
    }
    
    /* Sync playback position for UI display (Issue #152) */
    sequencer_state_t* mutable_state = (sequencer_state_t*)state;
    mutable_state->current_step = seq->current_step;
}

void sequencer_handle_input(sequencer_state_t* state, uint32_t btn_edges,
                            int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    /* BTN_EDIT toggles BPM edit mode (Issue #169) */
    if (btn_edges & (1u << BTN_EDIT)) {
        state->bpm_editing = !state->bpm_editing;
    }
    
    /* Knob 1 — select row (disabled when editing BPM) */
    if (knob1_delta != 0 && !state->bpm_editing) {
        state->current_row += knob1_delta;
        if (state->current_row < 0) state->current_row = SEQUENCER_NUM_ROWS - 1;
        if (state->current_row >= SEQUENCER_NUM_ROWS) state->current_row = 0;
        
        /* Update current mode from row state */
        state->current_mode = state->row_states[state->current_row].mode;
    }
    
    /* Knob 2 — cycle through modes (disabled when editing BPM) */
    if (knob2_delta != 0 && !state->bpm_editing) {
        state->current_mode += knob2_delta;
        if (state->current_mode < 0) state->current_mode = ROW_MODE_COUNT - 1;
        if (state->current_mode >= ROW_MODE_COUNT) state->current_mode = 0;
        
        /* Update row state */
        state->row_states[state->current_row].mode = state->current_mode;
    }
    
    /* Knob 3 — adjust BPM (when in BPM edit mode) or mode-specific parameter */
    if (knob3_delta != 0) {
        if (state->bpm_editing) {
            /* BPM edit mode: knob3 adjusts tempo (Issue #169) */
            /* Note: actual BPM change happens in brdrum_fm1.c via row_seq_set_bpm() */
            /* This is a placeholder to indicate we're in BPM edit mode */
        } else {
            row_state_t* row = &state->row_states[state->current_row];
        
        switch (row->mode) {
        case ROW_MODE_RANDOM:
            row->random.probability += knob3_delta;
            if (row->random.probability < 0) row->random.probability = 0;
            if (row->random.probability > 127) row->random.probability = 127;
            break;
            
        case ROW_MODE_EUCLIDEAN:
            row->euclidean.pulses += knob3_delta;
            if (row->euclidean.pulses < 1) row->euclidean.pulses = 1;
            if (row->euclidean.pulses > 32) row->euclidean.pulses = 32;
            break;
            
        case ROW_MODE_GRIDS:
            /* Issue #189: Knob 3 adjusts per-row Grids sensitivity */
            {
                int new_val = (int)row->grids.sensitivity + knob3_delta;
                if (new_val < 0) new_val = 0;
                if (new_val > 127) new_val = 127;
                row->grids.sensitivity = (uint8_t)new_val;
            }
            break;
            
        case ROW_MODE_TURING:
            /* Knob 3 adjusts seed length when editing_param == 1, mutation when == 2 */
            if (state->editing_param == 1) {
                row->turing.seed_length += knob3_delta;
                if (row->turing.seed_length < 4) row->turing.seed_length = 4;
                if (row->turing.seed_length > 16) row->turing.seed_length = 16;
            } else if (state->editing_param == 2) {
                row->turing.mutation_rate += knob3_delta;
                if (row->turing.mutation_rate < 0) row->turing.mutation_rate = 0;
                if (row->turing.mutation_rate > 127) row->turing.mutation_rate = 127;
            }
            break;
            
        case ROW_MODE_MIDI:
            /* No adjustable parameters for MIDI mode */
            break;

        case ROW_MODE_COUNT:
            break;
        }
        }  /* end else (not bpm_editing) */
    }
}

static void draw_grids_indicator(const sequencer_state_t* state);

void sequencer_draw_grids_fullscreen(const sequencer_state_t* state,
                                     uint8_t x, uint8_t y)
{
    char buf[48];
    int len;
    int pad_x = 8;
    int pad_y = 30;
    int pad_size = 204;

    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(8, 4, 224, &FONT_L, "GRIDS", C_WHITE, 1);

    lcd_fill(pad_x - 2, pad_y - 2, pad_size + 4, pad_size + 4, C_DIM);
    lcd_fill(pad_x, pad_y, pad_size, pad_size, C_BLACK);

    for (int i = 1; i < 4; i++) {
        int line = pad_x + (i * pad_size) / 4;
        lcd_fill(line, pad_y, 1, pad_size, C_DIM);
        line = pad_y + (i * pad_size) / 4;
        lcd_fill(pad_x, line, pad_size, 1, C_DIM);
    }

    int marker_x = pad_x + ((int)x * (pad_size - 1)) / 127;
    int marker_y = pad_y + (((int)127 - y) * (pad_size - 1)) / 127;
    lcd_fill(marker_x - 4, marker_y - 4, 9, 9, C_HI);
    lcd_fill(marker_x - 1, marker_y - 1, 3, 3, C_BLACK);

    len = 0;
    buf[len++] = 'X'; buf[len++] = ':'; buf[len++] = ' ';
    if (x >= 100) buf[len++] = '0' + (x / 100);
    if (x >= 10) buf[len++] = '0' + ((x / 10) % 10);
    buf[len++] = '0' + (x % 10);
    buf[len++] = ' '; buf[len++] = 'Y'; buf[len++] = ':'; buf[len++] = ' ';
    if (y >= 100) buf[len++] = '0' + (y / 100);
    if (y >= 10) buf[len++] = '0' + ((y / 10) % 10);
    buf[len++] = '0' + (y % 10);
    buf[len] = '\0';
    draw_text_box(8, 218, 112, &FONT_S, buf, C_AMB, 0);

    len = 0;
    buf[len++] = 'G'; buf[len++] = 'R'; buf[len++] = 'I'; buf[len++] = 'D';
    buf[len++] = 'S'; buf[len++] = ':'; buf[len++] = ' ';
    for (int row = 0; row < SEQUENCER_NUM_ROWS && len < 42; row++) {
        buf[len++] = state->row_states[row].mode == ROW_MODE_GRIDS ? '1' : '-';
    }
    buf[len] = '\0';
    draw_text_box(120, 218, 112, &FONT_S, buf, C_GRAY, 2);
}

void sequencer_draw(const sequencer_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header */
    ui_draw_header("SEQUENCER", 1, 1);
    
    /* Draw step grid visualization (16 steps x 10 rows) */
    int grid_x = UI_MARGIN_X;
    int grid_y = UI_HEADER_HEIGHT + 8;
    int grid_width = 240 - (2 * UI_MARGIN_X);
    int grid_height = 120;
    
    /* Draw grid background */
    lcd_fill(grid_x, grid_y, grid_width, grid_height, C_BLACK);
    
    /* Draw row labels on the left */
    for (int row = 0; row < SEQUENCER_NUM_ROWS; row++) {
        int label_y = grid_y + row * (UI_STEP_SIZE + UI_STEP_SPACING);
        draw_text_box(grid_x, label_y + 2, 40, &FONT_S, ROW_NAMES[row], C_GRAY, 0);
    }
    
    /* Draw step grid with actual pattern data */
    int step_grid_x = grid_x + 45;
    int step_grid_width = grid_width - 45;
    int steps_per_row = 16;
    int step_size = (step_grid_width - (steps_per_row * UI_STEP_SPACING)) / steps_per_row;
    
    /* Get pattern data for each row and draw it */
    uint8_t pattern[ROW_SEQ_MAX_STEPS];
    for (int row = 0; row < SEQUENCER_NUM_ROWS; row++) {
        sequencer_get_row_pattern(state, row, pattern, steps_per_row);
        
        for (int step = 0; step < steps_per_row; step++) {
            int step_x = step_grid_x + step * (step_size + UI_STEP_SPACING);
            int step_y = grid_y + row * (UI_STEP_SIZE + UI_STEP_SPACING);
            
            /* Draw step background based on pattern data */
            uint16_t bg_color = pattern[step] ? C_HI : C_DIM;
            
            /* Highlight current playback step (Issue #152) */
            if (step == state->current_step) {
                bg_color = C_WHITE;  /* Bright white for current step */
            }
            
            lcd_fill(step_x, step_y, step_size, UI_STEP_SIZE, bg_color);
        }
    }
    
    /* Draw Grids editing help if active */
    if (state->grids_editing != 0) {
        char help_text[48];
        int pos = 0;
        
        if (state->grids_editing == 1) {
            help_text[pos++] = 'K'; help_text[pos++] = 'N'; help_text[pos++] = 'O';
            help_text[pos++] = 'B'; help_text[pos++] = '1'; help_text[pos++] = ':';
            help_text[pos++] = ' '; help_text[pos++] = 'X'; help_text[pos++] = ' ';
            help_text[pos++] = 'P'; help_text[pos++] = 'O'; help_text[pos++] = 'S';
        } else {
            help_text[pos++] = 'K'; help_text[pos++] = 'N'; help_text[pos++] = 'O';
            help_text[pos++] = 'B'; help_text[pos++] = '2'; help_text[pos++] = ':';
            help_text[pos++] = ' '; help_text[pos++] = 'Y'; help_text[pos++] = ' ';
            help_text[pos++] = 'P'; help_text[pos++] = 'O'; help_text[pos++] = 'S';
        }
        help_text[pos] = '\0';
        
        /* Draw help text at bottom of screen */
        draw_text_box(UI_MARGIN_X, 225, 200, &FONT_S, help_text, C_DIM, 0);
    }
    
    /* Draw current row indicator */
    int current_row_y = grid_y + state->current_row * (UI_STEP_SIZE + UI_STEP_SPACING);
    lcd_fill(grid_x - 2, current_row_y - 1, 45, UI_STEP_SIZE + 2, C_AMB);
    draw_text_box(grid_x, current_row_y + 2, 40, &FONT_S, ROW_NAMES[state->current_row], C_WHITE, 0);
    
    /* Draw mode selector */
    len = 0;
    buf[len++] = 'M'; buf[len++] = 'O'; buf[len++] = 'D'; buf[len++] = 'E'; buf[len++] = ':'; buf[len++] = ' ';
    for (const char* m = MODE_NAMES[state->current_mode]; *m && len < 30; ) {
        buf[len++] = *m++;
    }
    buf[len] = 0;
    draw_text_box(UI_MARGIN_X, grid_y + grid_height + 8, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_AMB, 0);
    
    /* Draw mode-specific parameters */
    int y = grid_y + grid_height + 28;
    const row_state_t* row = &state->row_states[state->current_row];
    
    switch (row->mode) {
    case ROW_MODE_RANDOM:
        len = 0;
        buf[len++] = 'P'; buf[len++] = 'R'; buf[len++] = 'O'; buf[len++] = 'B'; buf[len++] = ':'; buf[len++] = ' ';
        buf[len++] = '0' + (row->random.probability / 100);
        buf[len++] = '0' + ((row->random.probability / 10) % 10);
        buf[len++] = '0' + (row->random.probability % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_EUCLIDEAN:
        len = 0;
        buf[len++] = 'P'; buf[len++] = 'U'; buf[len++] = 'L'; buf[len++] = 'S'; buf[len++] = 'E'; buf[len++] = 'S'; buf[len++] = ':'; buf[len++] = ' ';
        if (row->euclidean.pulses < 10) {
            buf[len++] = ' ';
        }
        buf[len++] = '0' + (row->euclidean.pulses / 10);
        buf[len++] = '0' + (row->euclidean.pulses % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_GRIDS:
        /* Issue #189: Display Grids sensitivity value */
        len = 0;
        buf[len++] = 'S'; buf[len++] = 'E'; buf[len++] = 'N'; buf[len++] = ':'; buf[len++] = ' ';
        if (row->grids.sensitivity < 10) {
            buf[len++] = ' ';
        } else if (row->grids.sensitivity < 100) {
            buf[len++] = '0' + (row->grids.sensitivity / 10);
        } else {
            buf[len++] = '0' + (row->grids.sensitivity / 100);
            buf[len++] = '0' + ((row->grids.sensitivity / 10) % 10);
        }
        buf[len++] = '0' + (row->grids.sensitivity % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_TURING:
        len = 0;
        buf[len++] = 'S'; buf[len++] = 'E'; buf[len++] = 'E'; buf[len++] = 'D'; buf[len++] = ':'; buf[len++] = ' ';
        if (row->turing.seed_length < 10) buf[len++] = ' ';
        buf[len++] = '0' + (row->turing.seed_length / 10);
        buf[len++] = '0' + (row->turing.seed_length % 10);
        buf[len++] = ' ';
        buf[len++] = 'M'; buf[len++] = 'U'; buf[len++] = 'T'; buf[len++] = ':'; buf[len++] = ' ';
        if (row->turing.mutation_rate < 10) buf[len++] = ' ';
        buf[len++] = '0' + (row->turing.mutation_rate / 10);
        buf[len++] = '0' + (row->turing.mutation_rate % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_MIDI:
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, 
                      "MIDI INPUT PASSTHROUGH", C_DIM, 0);
        break;

    case ROW_MODE_COUNT:
        break;
    }
    
    /* Draw footer */
    ui_draw_footer("SEL:ROW SEQ:MODE KNOB3:ADJUST HOME:BACK");
    draw_grids_indicator(state);
}


/* Grids editing functions (Issue #126) */
void sequencer_toggle_grids_editing(sequencer_state_t* state)
{
    /* Cycle through editing modes: 0 -> 1 (X) -> 2 (Y) -> 0 */
    state->grids_editing = (state->grids_editing + 1) % 3;
}

void sequencer_update_grids_display(sequencer_state_t* state, uint8_t x, uint8_t y)
{
    state->grids_x_display = x;
    state->grids_y_display = y;
}

/* Draw Grids XY position indicator on screen */
static void draw_grids_indicator(const sequencer_state_t* state)
{
    if (state->grids_editing == 0) {
        return;  /* Not editing, don't show */
    }
    
    /* Draw XY pad visualization in bottom-right corner */
    int pad_x = 175;
    int pad_y = 195;
    int pad_size = 45;
    
    /* Background with border */
    lcd_fill(pad_x - 2, pad_y - 2, pad_size + 4, pad_size + 4, C_DIM);
    lcd_fill(pad_x, pad_y, pad_size, pad_size, C_BLACK);
    
    /* Highlight active axis being edited */
    uint16_t axis_color = (state->grids_editing == 1) ? C_HI : C_AMB;
    if (state->grids_editing == 1) {
        /* Editing X - highlight vertical line through marker */
        int marker_x = pad_x + (state->grids_x_display * pad_size) / 127;
        lcd_fill(marker_x, pad_y, 1, pad_size, axis_color);
    } else if (state->grids_editing == 2) {
        /* Editing Y - highlight horizontal line through marker */
        int marker_y = pad_y + ((127 - state->grids_y_display) * pad_size) / 127;
        lcd_fill(pad_x, marker_y, pad_size, 1, axis_color);
    }
    
    /* Current position marker (larger and more visible) */
    int marker_x = pad_x + (state->grids_x_display * pad_size) / 127;
    int marker_y = pad_y + ((127 - state->grids_y_display) * pad_size) / 127;
    
    uint16_t marker_color = (state->grids_editing == 1) ? C_HI : C_AMB;
    lcd_fill(marker_x - 3, marker_y - 3, 7, 7, marker_color);
    /* Inner dot for clarity */
    lcd_fill(marker_x - 1, marker_y - 1, 3, 3, C_BLACK);
    
    /* Mode indicator text at top */
    char mode_label[16];
    int pos = 0;
    if (state->grids_editing == 1) {
        mode_label[pos++] = 'E'; mode_label[pos++] = 'D'; mode_label[pos++] = 'I'; 
        mode_label[pos++] = 'T'; mode_label[pos++] = 'I'; mode_label[pos++] = 'N';
        mode_label[pos++] = 'G'; mode_label[pos++] = ':'; mode_label[pos++] = 'X';
    } else {
        mode_label[pos++] = 'E'; mode_label[pos++] = 'D'; mode_label[pos++] = 'I';
        mode_label[pos++] = 'T'; mode_label[pos++] = 'I'; mode_label[pos++] = 'N';
        mode_label[pos++] = 'G'; mode_label[pos++] = ':'; mode_label[pos++] = 'Y';
    }
    mode_label[pos] = '\0';
    draw_text_box(pad_x - 10, pad_y - 14, 60, &FONT_S, mode_label, axis_color, 0);
    
    /* Value display below pad */
    char value_label[24];
    pos = 0;
    value_label[pos++] = 'X'; value_label[pos++] = ':';
    uint8_t x_val = state->grids_x_display;
    if (x_val >= 100) value_label[pos++] = '0' + (x_val / 100);
    if (x_val >= 10) value_label[pos++] = '0' + ((x_val / 10) % 10);
    value_label[pos++] = '0' + (x_val % 10);
    value_label[pos++] = ' ';
    value_label[pos++] = 'Y'; value_label[pos++] = ':';
    uint8_t y_val = state->grids_y_display;
    if (y_val >= 100) value_label[pos++] = '0' + (y_val / 100);
    if (y_val >= 10) value_label[pos++] = '0' + ((y_val / 10) % 10);
    value_label[pos++] = '0' + (y_val % 10);
    value_label[pos] = '\0';
    draw_text_box(pad_x - 5, pad_y + pad_size + 4, 70, &FONT_S, value_label, C_GRAY, 0);
}

