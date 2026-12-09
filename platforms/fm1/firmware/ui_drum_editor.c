/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Drum Editor UI Page Implementation */

#include "ui_drum_editor.h"
#include "ui_common.h"
#include "ui_theme.h"

/* Drum names */
static const char* DRUM_NAMES[DRUM_EDITOR_NUM_DRUMS] = {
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

/* Parameter names */
static const char* PARAM_NAMES[DRUM_EDITOR_NUM_PARAMS] = {
    "PITCH",
    "DECAY",
    "TONE",
    "LEVEL",
    "PAN",
    "ATTACK"
};

/* Parameter ranges: min, max, default */
static const int PARAM_RANGES[DRUM_EDITOR_NUM_PARAMS][3] = {
    {-12, 12, 0},      /* PITCH (semitones) */
    {0, 100, 50},      /* DECAY (%) */
    {0, 100, 60},      /* TONE (%) */
    {0, 100, 80},      /* LEVEL (%) */
    {-63, 63, 0},      /* PAN (L-R) */
    {0, 2, 1}          /* ATTACK (SOFT=0, NORMAL=1, HARD=2) */
};

void drum_editor_init(drum_editor_state_t* state)
{
    state->current_drum = 0;
    state->current_param = 0;
    state->editing = 0;
    
    /* Initialize all parameters to defaults */
    for (int d = 0; d < DRUM_EDITOR_NUM_DRUMS; d++) {
        for (int p = 0; p < DRUM_EDITOR_NUM_PARAMS; p++) {
            state->param_values[d][p] = PARAM_RANGES[p][2];  /* Default value */
        }
    }
}

void drum_editor_handle_input(drum_editor_state_t* state, uint32_t btn_edges,
                              int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    (void)btn_edges;  /* BTN_SEL and BTN_HOME handled by ui_common */
    
    /* Knob 1 — select drum */
    if (knob1_delta != 0) {
        state->current_drum += knob1_delta;
        if (state->current_drum < 0) state->current_drum = DRUM_EDITOR_NUM_DRUMS - 1;
        if (state->current_drum >= DRUM_EDITOR_NUM_DRUMS) state->current_drum = 0;
    }
    
    /* Knob 2 — select parameter */
    if (knob2_delta != 0) {
        state->current_param += knob2_delta;
        if (state->current_param < 0) state->current_param = DRUM_EDITOR_NUM_PARAMS - 1;
        if (state->current_param >= DRUM_EDITOR_NUM_PARAMS) state->current_param = 0;
    }
    
    /* Knob 3 — adjust parameter value */
    if (knob3_delta != 0 && state->editing) {
        int min = PARAM_RANGES[state->current_param][0];
        int max = PARAM_RANGES[state->current_param][1];
        
        state->param_values[state->current_drum][state->current_param] += knob3_delta;
        
        /* Clamp to range */
        if (state->param_values[state->current_drum][state->current_param] < min) {
            state->param_values[state->current_drum][state->current_param] = min;
        }
        if (state->param_values[state->current_drum][state->current_param] > max) {
            state->param_values[state->current_drum][state->current_param] = max;
        }
    }
}

void drum_editor_draw(const drum_editor_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header */
    ui_draw_header("DRUM EDITOR", 1, 1);
    
    /* Draw current drum name prominently */
    draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 4, 240 - (2 * UI_MARGIN_X), 
                  &FONT_L, DRUM_NAMES[state->current_drum], C_HI, 1);
    
    /* Draw parameter list with better visual hierarchy */
    int y = UI_HEADER_HEIGHT + 28;
    for (int i = 0; i < DRUM_EDITOR_NUM_PARAMS; i++) {
        int selected = (i == state->current_param);
        
        /* Draw parameter name and value */
        len = 0;
        buf[len++] = ' ';
        for (const char* p = PARAM_NAMES[i]; *p && len < 20; ) {
            buf[len++] = *p++;
        }
        buf[len++] = ':';
        buf[len++] = ' ';
        
        /* Add value */
        int val = state->param_values[state->current_drum][i];
        if (val < 0) {
            buf[len++] = '-';
            val = -val;
        }
        if (val == 0) {
            buf[len++] = '0';
        } else {
            char digits[10];
            int digit_count = 0;
            while (val > 0 && digit_count < 10) {
                digits[digit_count++] = '0' + (val % 10);
                val /= 10;
            }
            for (int j = digit_count - 1; j >= 0; j--) {
                buf[len++] = digits[j];
            }
        }
        buf[len] = 0;
        
        ui_draw_list_item(y + (i * UI_ROW_HEIGHT), buf, selected);
    }
    
    /* Draw editing indicator with clear visual feedback */
    if (state->editing) {
        draw_text_box(240 - 60, UI_HEADER_HEIGHT + 4, 60, &FONT_S, "EDITING", C_AMB, 2);
    }
    
    /* Draw footer */
    ui_draw_footer("SEL:EDIT KNOB3:ADJUST HOME:BACK");
}