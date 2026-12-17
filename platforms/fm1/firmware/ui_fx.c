/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Effects and Sidechain UI Page Implementation */

#include "ui_fx.h"
#include "ui_common.h"
#include "ui_theme.h"

/* Effect names */
static const char* EFFECT_NAMES[FX_NUM_EFFECTS] = {
    "REVERB",
    "DELAY",
    "COMPRESSOR",
    "SIDECHAIN"
};

/* Parameter names per effect */
static const char* REVERB_PARAMS[4] = {"MIX", "DECAY", "PREDELAY", "DAMPING"};
static const char* DELAY_PARAMS[4] = {"TIME", "FEEDBACK", "MIX", "FILTER"};
static const char* COMP_PARAMS[5] = {"THRESHOLD", "RATIO", "ATTACK", "RELEASE", "MAKEUP"};
static const char* SC_PARAMS[4] = {"SOURCE", "DEPTH", "ATTACK", "RELEASE"};

void fx_init(fx_state_t* state)
{
    state->current_effect = 0;
    state->current_param = 0;
    state->editing = 0;
    
    /* Initialize reverb defaults */
    state->reverb.mix = 30;
    state->reverb.decay = 50;
    state->reverb.predelay = 20;
    state->reverb.damping = 60;
    
    /* Initialize delay defaults */
    state->delay.time = 250;
    state->delay.feedback = 40;
    state->delay.mix = 25;
    state->delay.filter = 70;
    
    /* Initialize compressor defaults */
    state->compressor.threshold = -20;
    state->compressor.ratio = 4;
    state->compressor.attack = 10;
    state->compressor.release = 100;
    state->compressor.makeup = 0;
    
    /* Initialize sidechain defaults */
    state->sidechain.source_drum = 0;  /* KICK */
    state->sidechain.depth = 70;
    state->sidechain.attack = 5;
    state->sidechain.release = 150;
}

void fx_handle_input(fx_state_t* state, uint32_t btn_edges,
                     int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta)
{
    (void)btn_edges;  /* BTN_SEL and BTN_HOME handled by ui_common */
    
    /* Knob 1 — select effect */
    if (knob1_delta != 0) {
        state->current_effect += knob1_delta;
        if (state->current_effect < 0) state->current_effect = FX_NUM_EFFECTS - 1;
        if (state->current_effect >= FX_NUM_EFFECTS) state->current_effect = 0;
        state->current_param = 0;  /* Reset param selection when changing effect */
    }
    
    /* Knob 2 — select parameter within current effect */
    if (knob2_delta != 0) {
        int max_params = 0;
        switch (state->current_effect) {
        case 0: max_params = 4; break;  /* REVERB */
        case 1: max_params = 4; break;  /* DELAY */
        case 2: max_params = 5; break;  /* COMPRESSOR */
        case 3: max_params = 4; break;  /* SIDECHAIN */
        }
        
        state->current_param += knob2_delta;
        if (state->current_param < 0) state->current_param = max_params - 1;
        if (state->current_param >= max_params) state->current_param = 0;
    }
    
    /* Knob 3 — adjust parameter value */
    if (knob3_delta != 0 && state->editing) {
        switch (state->current_effect) {
        case 0:  /* REVERB */
            switch (state->current_param) {
            case 0:  /* MIX */
                state->reverb.mix += knob3_delta;
                if (state->reverb.mix < 0) state->reverb.mix = 0;
                if (state->reverb.mix > 100) state->reverb.mix = 100;
                break;
            case 1:  /* DECAY */
                state->reverb.decay += knob3_delta;
                if (state->reverb.decay < 0) state->reverb.decay = 0;
                if (state->reverb.decay > 100) state->reverb.decay = 100;
                break;
            case 2:  /* PREDELAY */
                state->reverb.predelay += knob3_delta;
                if (state->reverb.predelay < 0) state->reverb.predelay = 0;
                if (state->reverb.predelay > 200) state->reverb.predelay = 200;
                break;
            case 3:  /* DAMPING */
                state->reverb.damping += knob3_delta;
                if (state->reverb.damping < 0) state->reverb.damping = 0;
                if (state->reverb.damping > 100) state->reverb.damping = 100;
                break;
            }
            break;
            
        case 1:  /* DELAY */
            switch (state->current_param) {
            case 0:  /* TIME */
                state->delay.time += knob3_delta * 10;
                if (state->delay.time < 0) state->delay.time = 0;
                if (state->delay.time > 1000) state->delay.time = 1000;
                break;
            case 1:  /* FEEDBACK */
                state->delay.feedback += knob3_delta;
                if (state->delay.feedback < 0) state->delay.feedback = 0;
                if (state->delay.feedback > 100) state->delay.feedback = 100;
                break;
            case 2:  /* MIX */
                state->delay.mix += knob3_delta;
                if (state->delay.mix < 0) state->delay.mix = 0;
                if (state->delay.mix > 100) state->delay.mix = 100;
                break;
            case 3:  /* FILTER */
                state->delay.filter += knob3_delta;
                if (state->delay.filter < 0) state->delay.filter = 0;
                if (state->delay.filter > 100) state->delay.filter = 100;
                break;
            }
            break;
            
        case 2:  /* COMPRESSOR */
            switch (state->current_param) {
            case 0:  /* THRESHOLD */
                state->compressor.threshold += knob3_delta;
                if (state->compressor.threshold < -60) state->compressor.threshold = -60;
                if (state->compressor.threshold > 0) state->compressor.threshold = 0;
                break;
            case 1:  /* RATIO */
                state->compressor.ratio += knob3_delta;
                if (state->compressor.ratio < 1) state->compressor.ratio = 1;
                if (state->compressor.ratio > 20) state->compressor.ratio = 20;
                break;
            case 2:  /* ATTACK */
                state->compressor.attack += knob3_delta;
                if (state->compressor.attack < 0) state->compressor.attack = 0;
                if (state->compressor.attack > 100) state->compressor.attack = 100;
                break;
            case 3:  /* RELEASE */
                state->compressor.release += knob3_delta * 5;
                if (state->compressor.release < 0) state->compressor.release = 0;
                if (state->compressor.release > 500) state->compressor.release = 500;
                break;
            case 4:  /* MAKEUP */
                state->compressor.makeup += knob3_delta;
                if (state->compressor.makeup < 0) state->compressor.makeup = 0;
                if (state->compressor.makeup > 24) state->compressor.makeup = 24;
                break;
            }
            break;
            
        case 3:  /* SIDECHAIN */
            switch (state->current_param) {
            case 0:  /* SOURCE */
                state->sidechain.source_drum += knob3_delta;
                if (state->sidechain.source_drum < 0) state->sidechain.source_drum = 0;
                if (state->sidechain.source_drum > 9) state->sidechain.source_drum = 9;
                break;
            case 1:  /* DEPTH */
                state->sidechain.depth += knob3_delta;
                if (state->sidechain.depth < 0) state->sidechain.depth = 0;
                if (state->sidechain.depth > 100) state->sidechain.depth = 100;
                break;
            case 2:  /* ATTACK */
                state->sidechain.attack += knob3_delta;
                if (state->sidechain.attack < 0) state->sidechain.attack = 0;
                if (state->sidechain.attack > 100) state->sidechain.attack = 100;
                break;
            case 3:  /* RELEASE */
                state->sidechain.release += knob3_delta * 5;
                if (state->sidechain.release < 0) state->sidechain.release = 0;
                if (state->sidechain.release > 500) state->sidechain.release = 500;
                break;
            }
            break;
        }
    }
}

void fx_draw(const fx_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header */
    ui_draw_header("EFFECTS", 1, 1);
    
    /* === EFFECT ROUTING VISUALIZATION (NEW) === */
    int routing_y = UI_HEADER_HEIGHT + 4;
    int box_width = 32;
    int box_height = 16;
    int spacing = 6;
    int x_start = 8;
    
    /* Draw signal flow: INPUT → REV → DLY → COMP → OUT */
    const char* effect_labels[] = {"IN", "REV", "DLY", "CMP", "OUT"};
    uint16_t active_flags[] = {
        C_GRAY,  /* Input always active */
        state->reverb.mix > 0 ? C_AMB : C_DIM,
        state->delay.mix > 0 ? C_AMB : C_DIM,
        (state->compressor.threshold < 0) ? C_AMB : C_DIM,
        C_HI     /* Output always active */
    };
    
    for (int i = 0; i < 5; i++) {
        int x = x_start + (i * (box_width + spacing));
        
        /* Draw effect box */
        lcd_fill(x, routing_y, box_width, box_height, C_BLACK);
        draw_text_box(x, routing_y + 2, box_width, &FONT_S, effect_labels[i], active_flags[i], 1);
        
        /* Draw arrow between boxes (except after last) */
        if (i < 4) {
            int arrow_x = x + box_width;
            int arrow_y = routing_y + box_height / 2;
            lcd_fill(arrow_x, arrow_y - 1, spacing, 2, C_LINE);
            /* Arrow head */
            lcd_fill(arrow_x + spacing - 3, arrow_y - 2, 3, 4, C_LINE);
        }
    }
    
    /* Draw current effect name prominently below routing diagram */
    draw_text_box(UI_MARGIN_X, routing_y + box_height + 8, 240 - (2 * UI_MARGIN_X), 
                  &FONT_L, EFFECT_NAMES[state->current_effect], C_HI, 1);
    
    /* Draw parameter list based on current effect with better visual hierarchy */
    /* FONT_L is 32px tall, starts at routing_y+box_height+8=48, ends at y=80. Start params at y=84 */
    int y = routing_y + box_height + 60;
    const char** params = (const char**)0;
    int num_params = 0;
    
    switch (state->current_effect) {
    case 0: params = REVERB_PARAMS; num_params = 4; break;
    case 1: params = DELAY_PARAMS; num_params = 4; break;
    case 2: params = COMP_PARAMS; num_params = 5; break;
    case 3: params = SC_PARAMS; num_params = 4; break;
    }
    
    for (int i = 0; i < num_params && i < 6; i++) {
        int selected = (i == state->current_param);
        
        /* Draw parameter name and value */
        len = 0;
        buf[len++] = ' ';
        for (const char* p = params[i]; *p && len < 20; ) {
            buf[len++] = *p++;
        }
        buf[len++] = ':';
        buf[len++] = ' ';
        
        /* Add value based on effect and parameter */
        int val = 0;
        switch (state->current_effect) {
        case 0:  /* REVERB */
            switch (i) {
            case 0: val = state->reverb.mix; break;
            case 1: val = state->reverb.decay; break;
            case 2: val = state->reverb.predelay; break;
            case 3: val = state->reverb.damping; break;
            }
            break;
        case 1:  /* DELAY */
            switch (i) {
            case 0: val = state->delay.time; break;
            case 1: val = state->delay.feedback; break;
            case 2: val = state->delay.mix; break;
            case 3: val = state->delay.filter; break;
            }
            break;
        case 2:  /* COMPRESSOR */
            switch (i) {
            case 0: val = state->compressor.threshold; break;
            case 1: val = state->compressor.ratio; break;
            case 2: val = state->compressor.attack; break;
            case 3: val = state->compressor.release; break;
            case 4: val = state->compressor.makeup; break;
            }
            break;
        case 3:  /* SIDECHAIN */
            switch (i) {
            case 0: val = state->sidechain.source_drum; break;
            case 1: val = state->sidechain.depth; break;
            case 2: val = state->sidechain.attack; break;
            case 3: val = state->sidechain.release; break;
            }
            break;
        }
        
        /* Format value */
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