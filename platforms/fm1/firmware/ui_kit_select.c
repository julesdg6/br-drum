/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Kit Selection UI Page Implementation */

#include "ui_kit_select.h"
#include "ui_common.h"
#include "ui_theme.h"

/* Drum kit names (from SLOOP firmware reference) */
static const char* KIT_NAMES[KIT_SELECT_MAX_KITS] = {
    "ACOUSTIC",      /* 0 */
    "DEEP HOUSE",    /* 1 */
    "TIGHT",         /* 2 */
    "BRIGHT",        /* 3 */
    "DUST",          /* 4 */
    "808",           /* 5 */
    "909",           /* 6 */
    "606",           /* 7 */
    "80S",           /* 8 */
    "VINTAGE",       /* 9 */
    "TRAP",          /* 10 */
    "DRILL",         /* 11 */
    "BOOMBAP",       /* 12 */
    "PHONK",         /* 13 */
    "HOUSE",         /* 14 */
    "TECHNO",        /* 15 */
    "MINIMAL",       /* 16 */
    "ELECTRO",       /* 17 */
    "DISCO",         /* 18 */
    "GARAGE",        /* 19 */
    "JUNGLE",        /* 20 */
    "DUBSTEP",       /* 21 */
    "DEMBOW",        /* 22 */
    "AMAPIANO",      /* 23 */
    "AFRO",          /* 24 */
    "LATIN",         /* 25 */
    "TRIBAL",        /* 26 */
    "SYNTHWV",       /* 27 */
    "CHIP",          /* 28 */
    "ARCADE",        /* 29 */
    "GLITCH",        /* 30 */
    "INDUSTR",       /* 31 */
    "HYPER",         /* 32 */
    "AMBIENT",       /* 33 */
    "JAZZ",          /* 34 */
    "USR1",          /* 35 */
    "USR2",          /* 36 */
    "USR3",          /* 37 */
    "USR4",          /* 38 */
    "USR3+4"         /* 39 */
};

void kit_select_init(kit_select_state_t* state)
{
    state->current_kit = 0;
    state->scroll_offset = 0;
}

void kit_select_handle_input(kit_select_state_t* state, uint32_t btn_edges, int8_t knob_delta)
{
    (void)btn_edges;  /* BTN_SEL and BTN_HOME handled by ui_common */
    
    /* Encoder knob 1 — scroll through kits */
    if (knob_delta != 0) {
        state->current_kit += knob_delta;
        
        /* Wrap around */
        if (state->current_kit < 0) {
            state->current_kit = KIT_SELECT_MAX_KITS - 1;
        } else if (state->current_kit >= KIT_SELECT_MAX_KITS) {
            state->current_kit = 0;
        }
        
        /* Update global kit selection for audio engine */
        extern uint8_t current_kit;
        current_kit = state->current_kit;
        
        /* Update kit style for synthesis (Issue #28) */
        extern uint8_t current_kit_style;
        switch (state->current_kit) {
            case 5:  /* 808 */
                current_kit_style = 1;  /* KIT_STYLE_808 */
                break;
            case 6:  /* 909 */
                current_kit_style = 2;  /* KIT_STYLE_909 */
                break;
            case 7:  /* 606 */
                current_kit_style = 3;  /* KIT_STYLE_606 */
                break;
            default:
                current_kit_style = 4;  /* KIT_STYLE_GENERIC */
                break;
        }
        
        /* Adjust scroll offset to keep current kit visible */
        if (state->current_kit < state->scroll_offset) {
            state->scroll_offset = state->current_kit;
        } else if (state->current_kit >= state->scroll_offset + KIT_SELECT_VISIBLE_ROWS) {
            state->scroll_offset = state->current_kit - KIT_SELECT_VISIBLE_ROWS + 1;
        }
    }
}

void kit_select_draw(const kit_select_state_t* state)
{
    char buf[64];
    int len = 0;
    
    /* Clear screen */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    
    /* Draw header with kit number */
    ui_draw_header("KIT SELECT", 1, 1);
    
    /* Draw current kit name prominently in center */
    len = 0;
    buf[len++] = 'K'; buf[len++] = 'I'; buf[len++] = 'T'; buf[len++] = ' ';
    buf[len++] = '0' + ((state->current_kit + 1) / 10);
    buf[len++] = '0' + ((state->current_kit + 1) % 10);
    buf[len++] = '/';
    buf[len++] = '4'; buf[len++] = '0';
    buf[len] = 0;
    draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 4, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_DIM, 1);
    
    /* Draw kit grid using visible rows limit to fit on screen */
    int grid_x = UI_MARGIN_X;
    int grid_y = UI_HEADER_HEIGHT + 24;
    int cols = 4;
    int rows = KIT_SELECT_VISIBLE_ROWS;  /* Use constant instead of hardcoded 10 */
    int button_width = 50;
    int button_height = 18;
    int margin = 4;
    
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int kit_idx = state->scroll_offset + row * cols + col;
            if (kit_idx >= KIT_SELECT_MAX_KITS) break;
            
            int btn_x = grid_x + col * (button_width + margin);
            int btn_y = grid_y + row * (button_height + margin);
            
            /* Ensure button is within screen bounds */
            if (btn_y + button_height > 240 - UI_FOOTER_HEIGHT) continue;
            
            /* Draw button background with selection highlight */
            uint16_t bg_color;
            if (kit_idx == state->current_kit) {
                bg_color = C_AMB;  /* Selected: bright amber */
            } else {
                bg_color = C_DIM;  /* Unselected: dark green */
            }
            lcd_fill(btn_x, btn_y, button_width, button_height, bg_color);
            
            /* Draw kit name with appropriate contrast */
            uint16_t text_color = (kit_idx == state->current_kit) ? C_WHITE : C_GRAY;
            draw_text_box(btn_x + 2, btn_y + 4, button_width - 4, &FONT_S, 
                         KIT_NAMES[kit_idx], text_color, 1);
        }
    }
    
    /* Draw footer */
    ui_draw_footer("SEL:SELECT HOME:BACK");
}

int kit_select_get_kit(const kit_select_state_t* state)
{
    return state->current_kit;
}
