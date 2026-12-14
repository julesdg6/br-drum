/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 UI Foundation Implementation
 *
 * Common UI components, state machine, and input handling.
 * Uses Dinghy framework LCD and graphics APIs.
 */

#include "ui_common.h"
#include "ui_theme.h"

/* lcd_fill / draw_text_box are static in lcd.c / gfx.c, which platform.c includes
 * into this same translation unit before the UI files — no extern declarations needed. */

/* Page names for display */
static const char* PAGE_NAMES[PAGE_COUNT] = {
    "BOOT",
    "PERFORMANCE",
    "KIT SELECT",
    "DRUM EDITOR",
    "SEQUENCER",
    "GRIDS",
    "EFFECTS",
    "SETTINGS",
    "MIXER",
    "MUTE"
};

void ui_init(ui_state_t* state)
{
    state->current_page = PAGE_PERFORMANCE;
    state->previous_page = PAGE_BOOT;
    state->last_button_state = 0;
    state->page_enter_time = 0;
    
    for (int i = 0; i < (int)(sizeof(state->encoder_accum) /
                              sizeof(state->encoder_accum[0])); i++) {
        state->encoder_accum[i] = 0;
    }
}

void ui_navigate_to(ui_state_t* state, ui_page_t page)
{
    if (page >= PAGE_BOOT && page < PAGE_COUNT) {
        state->previous_page = state->current_page;
        state->current_page = page;
        state->page_enter_time = 0;  /* Reset animation timer */
    }
}

void ui_go_back(ui_state_t* state)
{
    /* Don't go back from BOOT or PERFORMANCE to itself */
    if (state->current_page != PAGE_BOOT && 
        state->current_page != PAGE_PERFORMANCE) {
        ui_page_t temp = state->current_page;
        state->current_page = state->previous_page;
        state->previous_page = temp;
        state->page_enter_time = 0;
    }
}

ui_page_t ui_get_current_page(const ui_state_t* state)
{
    return state->current_page;
}

void ui_handle_input(ui_state_t* state, uint32_t btn_edges, uint32_t* rel)
{
    (void)rel;  /* Not used yet */
    
    /* HOME button — go back to previous page */
    if (btn_edges & (1u << BTN_HOME)) {
        ui_go_back(state);
    }
    
    /* GLO button — settings page */
    if (btn_edges & (1u << BTN_GLO)) {
        ui_navigate_to(state, PAGE_SETTINGS);
    }
    
    /* SEL button — kit select page */
    if (btn_edges & (1u << BTN_SEL)) {
        ui_navigate_to(state, PAGE_KIT_SELECT);
    }
    
    /* SEQ button — sequencer config */
    if (btn_edges & (1u << BTN_SEQ)) {
        ui_navigate_to(state, PAGE_SEQUENCER);
    }

    /* ARP button — open the full-screen Grids editor */
    if (btn_edges & (1u << BTN_ARP)) {
        if (state->current_page == PAGE_GRIDS) {
            ui_go_back(state);
        } else {
            ui_navigate_to(state, PAGE_GRIDS);
        }
    }
    
    /* FX button — effects page */
    if (btn_edges & (1u << BTN_FX)) {
        ui_navigate_to(state, PAGE_FX);
    }
    
    /* EDIT button — drum editor */
    if (btn_edges & (1u << BTN_EDIT)) {
        ui_navigate_to(state, PAGE_DRUM_EDITOR);
    }
    
    /* Update encoder accumulators (call fm1_enc_take elsewhere) */
    state->last_button_state = btn_edges;
}

void ui_draw_header(const char* title, int page_num, int total_pages)
{
    char buf[64];
    int len = 0;
    
    /* Clear header area */
    lcd_fill(0, 0, 240, UI_HEADER_HEIGHT, C_BLACK);
    
    /* Draw title centered */
    draw_text_box(UI_MARGIN_X, 2, 240 - (2 * UI_MARGIN_X), &FONT_L, title, C_WHITE, 1);
    
    /* Draw page indicator if multi-page */
    if (total_pages > 1) {
        len = 0;
        buf[len++] = 'P';
        buf[len++] = 'a';
        buf[len++] = 'g';
        buf[len++] = 'e';
        buf[len++] = ' ';
        buf[len++] = '0' + (page_num / 10);
        buf[len++] = '0' + (page_num % 10);
        buf[len++] = '/';
        buf[len++] = '0' + (total_pages / 10);
        buf[len++] = '0' + (total_pages % 10);
        buf[len] = 0;
        
        draw_text_box(240 - 60, 2, 60, &FONT_S, buf, C_GRAY, 0);
    }
}

void ui_draw_footer(const char* hints)
{
    int y = 240 - UI_FOOTER_HEIGHT;
    
    /* Clear footer area */
    lcd_fill(0, y, 240, UI_FOOTER_HEIGHT, C_BLACK);
    
    /* Draw separator line (lcd_pixel does not exist in Dinghy; a 1px fill is the same thing) */
    lcd_fill(0, y, 240, 1, C_LINE);
    
    /* Draw hints centered */
    draw_text_box(UI_MARGIN_X, y + 2, 240 - (2 * UI_MARGIN_X), &FONT_S, hints, C_DIM, 1);
}

void ui_draw_param(int y, const char* label, int value, int min, int max)
{
    char buf[32];
    int len = 0;
    
    /* Draw label */
    draw_text_box(UI_MARGIN_X, y, 120, &FONT_S, label, C_GRAY, 0);
    
    /* Draw value right-aligned */
    len = 0;
    if (value < 0) {
        buf[len++] = '-';
        value = -value;
    }
    
    /* Convert to string (simple integer) */
    if (value == 0) {
        buf[len++] = '0';
    } else {
        char digits[10];
        int digit_count = 0;
        while (value > 0 && digit_count < 10) {
            digits[digit_count++] = '0' + (value % 10);
            value /= 10;
        }
        for (int i = digit_count - 1; i >= 0; i--) {
            buf[len++] = digits[i];
        }
    }
    buf[len] = 0;
    
    draw_text_box(120, y, 120 - UI_MARGIN_X, &FONT_S, buf, C_HI, 2);
}

void ui_draw_list_item(int y, const char* text, int selected)
{
    uint16_t bg_color = selected ? C_AMB : C_BLACK;
    uint16_t text_color = selected ? C_WHITE : C_GRAY;
    
    /* Draw background */
    lcd_fill(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), UI_ROW_HEIGHT, bg_color);
    
    /* Draw text */
    draw_text_box(UI_MARGIN_X + 4, y + 2, 240 - (2 * UI_MARGIN_X) - 8, &FONT_S, text, text_color, 0);
}

void ui_draw_slider(int y, const char* label, int value, int min, int max)
{
    int bar_x = UI_MARGIN_X;
    int bar_y = y + UI_ROW_HEIGHT - 6;
    int bar_width = 240 - (2 * UI_MARGIN_X);
    int bar_height = 4;
    
    /* Draw label */
    draw_text_box(UI_MARGIN_X, y, bar_width, &FONT_S, label, C_GRAY, 0);
    
    /* Draw slider track */
    lcd_fill(bar_x, bar_y, bar_width, bar_height, C_DIM);
    
    /* Draw slider handle position */
    int range = max - min;
    if (range > 0) {
        int handle_pos = ((value - min) * bar_width) / range;
        if (handle_pos < 0) handle_pos = 0;
        if (handle_pos >= bar_width) handle_pos = bar_width - 1;
        
        lcd_fill(bar_x + handle_pos - 2, bar_y - 2, 4, bar_height + 4, C_HI);
    }
}

/* New professional UI components */

void ui_draw_step_grid(int x, int y, int steps, int rows, int current_step, 
                       const uint8_t* pattern, int pattern_stride)
{
    for (int row = 0; row < rows; row++) {
        for (int step = 0; step < steps; step++) {
            int step_x = x + step * (UI_STEP_SIZE + UI_STEP_SPACING);
            int step_y = y + row * (UI_STEP_SIZE + UI_STEP_SPACING);
            
            /* Check if this step is active */
            int active = 0;
            if (pattern && row < rows) {
                int pattern_idx = row * pattern_stride + step;
                if (pattern_idx < pattern_stride * rows) {
                    active = pattern[pattern_idx] & 1;
                }
            }
            
            /* Draw step background */
            uint16_t bg_color = active ? C_HI : C_DIM;
            lcd_fill(step_x, step_y, UI_STEP_SIZE, UI_STEP_SIZE, bg_color);
            
            /* Highlight current step column */
            if (step == current_step) {
                lcd_fill(step_x - 1, step_y - 1, UI_STEP_SIZE + 2, UI_STEP_SIZE + 2, C_AMB);
                /* Redraw the step on top */
                lcd_fill(step_x, step_y, UI_STEP_SIZE, UI_STEP_SIZE, bg_color);
            }
        }
    }
}

void ui_draw_kit_grid(int x, int y, int cols, int rows, int selected_kit,
                      const char** kit_names, int kit_count)
{
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int kit_idx = row * cols + col;
            if (kit_idx >= kit_count) break;
            
            int btn_x = x + col * (UI_KIT_BUTTON_WIDTH + UI_GRID_MARGIN);
            int btn_y = y + row * (UI_KIT_BUTTON_HEIGHT + UI_GRID_MARGIN);
            
            /* Draw button background */
            uint16_t bg_color = (kit_idx == selected_kit) ? C_AMB : C_DIM;
            lcd_fill(btn_x, btn_y, UI_KIT_BUTTON_WIDTH, UI_KIT_BUTTON_HEIGHT, bg_color);
            
            /* Draw kit name */
            uint16_t text_color = (kit_idx == selected_kit) ? C_WHITE : C_GRAY;
            draw_text_box(btn_x + 2, btn_y + 4, UI_KIT_BUTTON_WIDTH - 4, &FONT_S, 
                         kit_names[kit_idx], text_color, 1);
        }
    }
}

void ui_draw_param_bar(int y, const char* label, int value, int min, int max, int width)
{
    char buf[32];
    int len = 0;
    
    /* Draw label */
    draw_text_box(UI_MARGIN_X, y, 80, &FONT_S, label, C_GRAY, 0);
    
    /* Draw value */
    len = 0;
    if (value < 0) {
        buf[len++] = '-';
        value = -value;
    }
    if (value == 0) {
        buf[len++] = '0';
    } else {
        char digits[10];
        int digit_count = 0;
        while (value > 0 && digit_count < 10) {
            digits[digit_count++] = '0' + (value % 10);
            value /= 10;
        }
        for (int i = digit_count - 1; i >= 0; i--) {
            buf[len++] = digits[i];
        }
    }
    buf[len] = 0;
    
    draw_text_box(90, y, 40, &FONT_S, buf, C_HI, 2);
    
    /* Draw bar */
    int bar_x = 135;
    int bar_y = y + 4;
    int bar_height = UI_PARAM_BAR_HEIGHT;
    
    /* Draw track */
    lcd_fill(bar_x, bar_y, width, bar_height, C_DIM);
    
    /* Draw fill */
    int range = max - min;
    if (range > 0) {
        int fill_width = ((value - min) * width) / range;
        if (fill_width < 0) fill_width = 0;
        if (fill_width > width) fill_width = width;
        
        lcd_fill(bar_x, bar_y, fill_width, bar_height, C_HI);
    }
}

void ui_draw_transport_status(int y, int playing)
{
    const char* status = playing ? "PLAY" : "STOP";
    uint16_t color = playing ? C_HI : C_DIM;
    
    draw_text_box(UI_MARGIN_X, y, 240 - (2 * UI_MARGIN_X), &FONT_S, status, color, 1);
}

void ui_draw_bpm_display(int x, int y, int bpm)
{
    char buf[16];
    int len = 0;
    
    /* Draw "BPM" label */
    draw_text_box(x, y, 40, &FONT_S, "BPM", C_GRAY, 0);
    
    /* Draw BPM value */
    len = 0;
    if (bpm >= 100) {
        buf[len++] = '0' + (bpm / 100);
        buf[len++] = '0' + ((bpm / 10) % 10);
        buf[len++] = '0' + (bpm % 10);
    } else if (bpm >= 10) {
        buf[len++] = ' ';
        buf[len++] = '0' + (bpm / 10);
        buf[len++] = '0' + (bpm % 10);
    } else {
        buf[len++] = ' ';
        buf[len++] = ' ';
        buf[len++] = '0' + bpm;
    }
    buf[len] = 0;
    
    draw_text_box(x + 45, y, 60, &FONT_L, buf, C_HI, 0);
}

void ui_draw_pattern_indicator(int x, int y, int pattern_num, int total_patterns)
{
    char buf[16];
    int len = 0;
    
    /* Draw "PAT" label */
    draw_text_box(x, y, 40, &FONT_S, "PAT", C_GRAY, 0);
    
    /* Draw pattern number */
    len = 0;
    buf[len++] = '0' + ((pattern_num + 1) / 10);
    buf[len++] = '0' + ((pattern_num + 1) % 10);
    buf[len++] = '/';
    buf[len++] = '0' + (total_patterns / 10);
    buf[len++] = '0' + (total_patterns % 10);
    buf[len] = 0;
    
    draw_text_box(x + 35, y, 60, &FONT_S, buf, C_HI, 0);
}
