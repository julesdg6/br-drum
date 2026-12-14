/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 UI Foundation
 *
 * Common UI components, state machine, and input handling for all pages.
 * Visual-only feedback — no audio from UI interactions.
 */

#ifndef UI_COMMON_H
#define UI_COMMON_H

#include <stdint.h>

/* Button identifiers (must match platform.c enum for FM-1) */
#define BTN_OCT_DOWN 0
#define BTN_OCT_UP   1
#define BTN_FX       2
#define BTN_SEL      3
#define BTN_ENV      4
#define BTN_LFO      5
#define BTN_EDIT     6
#define BTN_GLO      7
#define BTN_HOME     8
#define BTN_SAVE     9
#define BTN_ARP      10
#define BTN_SEQ      11
#define BTN_PLAY     12
#define BTN_REC      13

/* Page identifiers */
typedef enum {
    PAGE_BOOT = 0,
    PAGE_PERFORMANCE,
    PAGE_KIT_SELECT,
    PAGE_DRUM_EDITOR,
    PAGE_SEQUENCER,
    PAGE_GRIDS,
    PAGE_FX,
    PAGE_SETTINGS,
    PAGE_MIXER,           /* Issue #196: Mixer macro controls (tighten/sidechain) */
    PAGE_MUTE,            /* Issue #196: 16-drum mute view */
    PAGE_COUNT
} ui_page_t;

/* UI state */
typedef struct {
    ui_page_t current_page;
    ui_page_t previous_page;       /* For HOME button navigation */
    uint32_t last_button_state;
    int8_t encoder_accum[7];       /* One per encoder (SELECT, ALGORITHM, KNOB1-4, PRESETS) */
    uint32_t page_enter_time;      /* For animation timing */
} ui_state_t;

/* Initialize UI system */
void ui_init(ui_state_t* state);

/* Handle input events — call from main loop */
void ui_handle_input(ui_state_t* state, uint32_t btn_edges, uint32_t* rel);

/* Get current page */
ui_page_t ui_get_current_page(const ui_state_t* state);

/* Navigate to a specific page */
void ui_navigate_to(ui_state_t* state, ui_page_t page);

/* Return to previous page (HOME button) */
void ui_go_back(ui_state_t* state);

/* Draw common components */
void ui_draw_header(const char* title, int page_num, int total_pages);
void ui_draw_footer(const char* hints);
void ui_draw_param(int y, const char* label, int value, int min, int max);
void ui_draw_list_item(int y, const char* text, int selected);
void ui_draw_slider(int y, const char* label, int value, int min, int max);

/* New professional UI components */
void ui_draw_step_grid(int x, int y, int steps, int rows, int current_step, 
                       const uint8_t* pattern, int pattern_stride);
void ui_draw_kit_grid(int x, int y, int cols, int rows, int selected_kit,
                      const char** kit_names, int kit_count);
void ui_draw_param_bar(int y, const char* label, int value, int min, int max, int width);
void ui_draw_transport_status(int y, int playing);
void ui_draw_bpm_display(int x, int y, int bpm);
void ui_draw_pattern_indicator(int x, int y, int pattern_num, int total_patterns);

/* Theme constants (from Dinghy gfx.c) */
#define UI_MARGIN_X 8
#define UI_MARGIN_Y 4
#define UI_HEADER_HEIGHT 20
#define UI_FOOTER_HEIGHT 16
#define UI_ROW_HEIGHT 18
#define UI_LIST_VISIBLE_ROWS 8

/* New layout constants for professional UI */
#define UI_STEP_SIZE 12
#define UI_STEP_SPACING 2
#define UI_GRID_MARGIN 4
#define UI_KIT_BUTTON_WIDTH 50
#define UI_KIT_BUTTON_HEIGHT 20
#define UI_PARAM_BAR_HEIGHT 6
#define UI_PARAM_BAR_WIDTH 100

#endif /* UI_COMMON_H */
