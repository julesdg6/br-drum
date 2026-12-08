/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Sequencer Configuration UI Page Implementation */

#include "ui_sequencer.h"
#include "ui_common.h"
#include "platform.c"  /* For lcd_*, draw_text_box, fm1_enc_take, etc. */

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

void sequencer_init(sequencer_state_t* state)
{
    state->current_row = 0;
    state->current_mode = ROW_MODE_GRIDS;
    state->editing_param = 0;
    
    /* Initialize all rows to GRIDS mode with default parameters */
    for (int i = 0; i < SEQUENCER_NUM_ROWS; i++) {
        state->row_configs[i].mode = ROW_MODE_GRIDS;
        state->row_configs[i].random.probability = 64;
        state->row_configs[i].euclidean.pulses = 4;
        state->row_configs[i].grids.x = 64;
        state->row_configs[i].grids.y = 64;
        state->row_configs[i].turing.seed_length = 8;
        state->row_configs[i].turing.mutation_rate = 32;
    }
}

void sequencer_handle_input(sequencer_state_t* state, uint32_t btn_edges,
                            int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    (void)btn_edges;  /* BTN_SEL and BTN_HOME handled by ui_common */
    
    /* Knob 1 — select row */
    if (knob1_delta != 0) {
        state->current_row += knob1_delta;
        if (state->current_row < 0) state->current_row = SEQUENCER_NUM_ROWS - 1;
        if (state->current_row >= SEQUENCER_NUM_ROWS) state->current_row = 0;
        
        /* Update current mode from row config */
        state->current_mode = state->row_configs[state->current_row].mode;
    }
    
    /* Knob 2 — cycle through modes */
    if (knob2_delta != 0) {
        state->current_mode += knob2_delta;
        if (state->current_mode < 0) state->current_mode = ROW_MODE_COUNT - 1;
        if (state->current_mode >= ROW_MODE_COUNT) state->current_mode = 0;
        
        /* Update row config */
        state->row_configs[state->current_row].mode = state->current_mode;
    }
    
    /* Knob 3 — adjust mode-specific parameter */
    if (knob3_delta != 0) {
        row_config_t* config = &state->row_configs[state->current_row];
        
        switch (config->mode) {
        case ROW_MODE_RANDOM:
            config->random.probability += knob3_delta;
            if (config->random.probability < 0) config->random.probability = 0;
            if (config->random.probability > 127) config->random.probability = 127;
            break;
            
        case ROW_MODE_EUCLIDEAN:
            config->euclidean.pulses += knob3_delta;
            if (config->euclidean.pulses < 1) config->euclidean.pulses = 1;
            if (config->euclidean.pulses > 32) config->euclidean.pulses = 32;
            break;
            
        case ROW_MODE_GRIDS:
            /* Knob 3 adjusts X position when editing_param == 1, Y when == 2 */
            if (state->editing_param == 1) {
                config->grids.x += knob3_delta;
                if (config->grids.x < 0) config->grids.x = 0;
                if (config->grids.x > 127) config->grids.x = 127;
            } else if (state->editing_param == 2) {
                config->grids.y += knob3_delta;
                if (config->grids.y < 0) config->grids.y = 0;
                if (config->grids.y > 127) config->grids.y = 127;
            }
            break;
            
        case ROW_MODE_TURING:
            /* Knob 3 adjusts seed length when editing_param == 1, mutation when == 2 */
            if (state->editing_param == 1) {
                config->turing.seed_length += knob3_delta;
                if (config->turing.seed_length < 4) config->turing.seed_length = 4;
                if (config->turing.seed_length > 16) config->turing.seed_length = 16;
            } else if (state->editing_param == 2) {
                config->turing.mutation_rate += knob3_delta;
                if (config->turing.mutation_rate < 0) config->turing.mutation_rate = 0;
                if (config->turing.mutation_rate > 127) config->turing.mutation_rate = 127;
            }
            break;
            
        case ROW_MODE_MIDI:
            /* No adjustable parameters for MIDI mode */
            break;
        }
    }
}

void sequencer_draw(const sequencer_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header */
    ui_draw_header("SEQUENCER", 1, 1);
    
    /* Draw current row name */
    draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 4, 240 - (2 * UI_MARGIN_X), 
                  &FONT_L, ROW_NAMES[state->current_row], C_HI, 1);
    
    /* Draw mode selector */
    len = 0;
    buf[len++] = 'M'; buf[len++] = 'O'; buf[len++] = 'D'; buf[len++] = 'E'; buf[len++] = ':'; buf[len++] = ' ';
    for (const char* m = MODE_NAMES[state->current_mode]; *m && len < 30; ) {
        buf[len++] = *m++;
    }
    buf[len] = 0;
    draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 28, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_AMB, 0);
    
    /* Draw mode-specific parameters */
    int y = UI_HEADER_HEIGHT + 50;
    const row_config_t* config = &state->row_configs[state->current_row];
    
    switch (config->mode) {
    case ROW_MODE_RANDOM:
        len = 0;
        buf[len++] = 'P'; buf[len++] = 'R'; buf[len++] = 'O'; buf[len++] = 'B'; buf[len++] = ':'; buf[len++] = ' ';
        buf[len++] = '0' + (config->random.probability / 100);
        buf[len++] = '0' + ((config->random.probability / 10) % 10);
        buf[len++] = '0' + (config->random.probability % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_EUCLIDEAN:
        len = 0;
        buf[len++] = 'P'; buf[len++] = 'U'; buf[len++] = 'L'; buf[len++] = 'S'; buf[len++] = 'E'; buf[len++] = 'S'; buf[len++] = ':'; buf[len++] = ' ';
        if (config->euclidean.pulses < 10) {
            buf[len++] = ' ';
        }
        buf[len++] = '0' + (config->euclidean.pulses / 10);
        buf[len++] = '0' + (config->euclidean.pulses % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_GRIDS:
        len = 0;
        buf[len++] = 'X'; buf[len++] = ':'; buf[len++] = ' ';
        if (config->grids.x < 10) buf[len++] = ' ';
        buf[len++] = '0' + (config->grids.x / 10);
        buf[len++] = '0' + (config->grids.x % 10);
        buf[len++] = ' ';
        buf[len++] = 'Y'; buf[len++] = ':'; buf[len++] = ' ';
        if (config->grids.y < 10) buf[len++] = ' ';
        buf[len++] = '0' + (config->grids.y / 10);
        buf[len++] = '0' + (config->grids.y % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_TURING:
        len = 0;
        buf[len++] = 'S'; buf[len++] = 'E'; buf[len++] = 'E'; buf[len++] = 'D'; buf[len++] = ':'; buf[len++] = ' ';
        if (config->turing.seed_length < 10) buf[len++] = ' ';
        buf[len++] = '0' + (config->turing.seed_length / 10);
        buf[len++] = '0' + (config->turing.seed_length % 10);
        buf[len++] = ' ';
        buf[len++] = 'M'; buf[len++] = 'U'; buf[len++] = 'T'; buf[len++] = ':'; buf[len++] = ' ';
        if (config->turing.mutation_rate < 10) buf[len++] = ' ';
        buf[len++] = '0' + (config->turing.mutation_rate / 10);
        buf[len++] = '0' + (config->turing.mutation_rate % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 0);
        break;
        
    case ROW_MODE_MIDI:
        draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, 
                      "MIDI INPUT PASSTHROUGH", C_DIM, 0);
        break;
    }
    
    /* Draw footer */
    ui_draw_footer("SEL:ROW SEQ:MODE KNOB3:ADJUST HOME:BACK");
}