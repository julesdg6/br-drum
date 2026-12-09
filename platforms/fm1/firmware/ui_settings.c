/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Settings and Global Configuration UI Page Implementation */

#include "ui_settings.h"
#include "ui_common.h"
#include "ui_theme.h"

/* Parameter names */
static const char* SETTINGS_PARAM_NAMES[SETTINGS_NUM_PARAMS] = {
    "MIDI CHANNEL",
    "CLOCK SYNC",
    "OUTPUT LEVEL",
    "KEY TRANSPOSE",
    "VELOCITY CURVE",
    "SWING AMOUNT",
    "MIDI CLOCK DIV",
    "SAVE ON EXIT"
};

/* Value names for enum parameters */
static const char* CLOCK_SYNC_NAMES[3] = {"INTERNAL", "MIDI", "AUTO"};
static const char* VELOCITY_CURVE_NAMES[3] = {"LINEAR", "LOG", "EXP"};
static const char* MIDI_CLOCK_DIV_NAMES[3] = {"24", "48", "96"};
static const char* SAVE_ON_EXIT_NAMES[3] = {"NEVER", "ALWAYS", "PROMPT"};

void settings_init(settings_state_t* state)
{
    state->current_param = 0;
    state->editing = 0;
    
    /* Initialize defaults */
    state->midi_channel = 10;  /* Standard GM drum channel */
    state->clock_sync = 0;     /* INTERNAL */
    state->output_level = 80;
    state->key_transpose = 0;
    state->velocity_curve = 0; /* LINEAR */
    state->swing_amount = 0;
    state->midi_clock_div = 1; /* 48 PPQN */
    state->save_on_exit = 2;   /* PROMPT */
}

void settings_handle_input(settings_state_t* state, uint32_t btn_edges,
                           int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    (void)btn_edges;  /* BTN_SEL and BTN_HOME handled by ui_common */
    
    /* Knob 1 — select parameter */
    if (knob1_delta != 0) {
        state->current_param += knob1_delta;
        if (state->current_param < 0) state->current_param = SETTINGS_NUM_PARAMS - 1;
        if (state->current_param >= SETTINGS_NUM_PARAMS) state->current_param = 0;
    }
    
    /* Knob 2 — cycle through enum values (for enum parameters) */
    if (knob2_delta != 0) {
        switch (state->current_param) {
        case 1:  /* CLOCK SYNC */
            state->clock_sync += knob2_delta;
            if (state->clock_sync < 0) state->clock_sync = 2;
            if (state->clock_sync > 2) state->clock_sync = 0;
            break;
        case 4:  /* VELOCITY CURVE */
            state->velocity_curve += knob2_delta;
            if (state->velocity_curve < 0) state->velocity_curve = 2;
            if (state->velocity_curve > 2) state->velocity_curve = 0;
            break;
        case 6:  /* MIDI CLOCK DIV */
            state->midi_clock_div += knob2_delta;
            if (state->midi_clock_div < 0) state->midi_clock_div = 2;
            if (state->midi_clock_div > 2) state->midi_clock_div = 0;
            break;
        case 7:  /* SAVE ON EXIT */
            state->save_on_exit += knob2_delta;
            if (state->save_on_exit < 0) state->save_on_exit = 2;
            if (state->save_on_exit > 2) state->save_on_exit = 0;
            break;
        }
    }
    
    /* Knob 3 — adjust numeric parameter value */
    if (knob3_delta != 0 && state->editing) {
        switch (state->current_param) {
        case 0:  /* MIDI CHANNEL */
            state->midi_channel += knob3_delta;
            if (state->midi_channel < 1) state->midi_channel = 1;
            if (state->midi_channel > 16) state->midi_channel = 16;
            break;
        case 2:  /* OUTPUT LEVEL */
            state->output_level += knob3_delta;
            if (state->output_level < 0) state->output_level = 0;
            if (state->output_level > 100) state->output_level = 100;
            break;
        case 3:  /* KEY TRANSPOSE */
            state->key_transpose += knob3_delta;
            if (state->key_transpose < -12) state->key_transpose = -12;
            if (state->key_transpose > 12) state->key_transpose = 12;
            break;
        case 5:  /* SWING AMOUNT */
            state->swing_amount += knob3_delta;
            if (state->swing_amount < 0) state->swing_amount = 0;
            if (state->swing_amount > 100) state->swing_amount = 100;
            break;
        }
    }
}

void settings_draw(const settings_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header */
    ui_draw_header("SETTINGS", 1, 1);
    
    /* Draw parameter list with better visual hierarchy */
    int y = UI_HEADER_HEIGHT + 8;
    for (int i = 0; i < SETTINGS_NUM_PARAMS; i++) {
        int selected = (i == state->current_param);
        
        /* Draw parameter name and value */
        len = 0;
        buf[len++] = ' ';
        for (const char* p = SETTINGS_PARAM_NAMES[i]; *p && len < 24; ) {
            buf[len++] = *p++;
        }
        buf[len++] = ':';
        buf[len++] = ' ';
        
        /* Add value based on parameter type */
        switch (i) {
        case 0:  /* MIDI CHANNEL */
            buf[len++] = '0' + ((state->midi_channel / 10) % 10);
            buf[len++] = '0' + (state->midi_channel % 10);
            break;
            
        case 1:  /* CLOCK SYNC */
            for (const char* v = CLOCK_SYNC_NAMES[state->clock_sync]; *v && len < 32; ) {
                buf[len++] = *v++;
            }
            break;
            
        case 2:  /* OUTPUT LEVEL */
            if (state->output_level < 10) buf[len++] = ' ';
            buf[len++] = '0' + ((state->output_level / 10) % 10);
            buf[len++] = '0' + (state->output_level % 10);
            break;
            
        case 3:  /* KEY TRANSPOSE */
            if (state->key_transpose < 0) {
                buf[len++] = '-';
                int abs_val = -state->key_transpose;
                if (abs_val < 10) buf[len++] = ' ';
                buf[len++] = '0' + ((abs_val / 10) % 10);
                buf[len++] = '0' + (abs_val % 10);
            } else {
                buf[len++] = '+';
                if (state->key_transpose < 10) buf[len++] = ' ';
                buf[len++] = '0' + ((state->key_transpose / 10) % 10);
                buf[len++] = '0' + (state->key_transpose % 10);
            }
            break;
            
        case 4:  /* VELOCITY CURVE */
            for (const char* v = VELOCITY_CURVE_NAMES[state->velocity_curve]; *v && len < 32; ) {
                buf[len++] = *v++;
            }
            break;
            
        case 5:  /* SWING AMOUNT */
            if (state->swing_amount < 10) buf[len++] = ' ';
            buf[len++] = '0' + ((state->swing_amount / 10) % 10);
            buf[len++] = '0' + (state->swing_amount % 10);
            break;
            
        case 6:  /* MIDI CLOCK DIV */
            for (const char* v = MIDI_CLOCK_DIV_NAMES[state->midi_clock_div]; *v && len < 32; ) {
                buf[len++] = *v++;
            }
            break;
            
        case 7:  /* SAVE ON EXIT */
            for (const char* v = SAVE_ON_EXIT_NAMES[state->save_on_exit]; *v && len < 32; ) {
                buf[len++] = *v++;
            }
            break;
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