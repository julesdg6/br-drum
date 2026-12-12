/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Kit Selection UI Page */

#ifndef UI_KIT_SELECT_H
#define UI_KIT_SELECT_H

#include <stdint.h>

#define KIT_SELECT_MAX_KITS 40
#define KIT_SELECT_VISIBLE_ROWS 6

typedef struct {
    int current_kit;          /* 0-39 */
    int scroll_offset;        /* Top visible kit index */
} kit_select_state_t;

void kit_select_init(kit_select_state_t* state);
void kit_select_set_kit(kit_select_state_t* state, uint8_t kit);
void kit_select_handle_input(kit_select_state_t* state, uint32_t btn_edges, int8_t knob_delta);
void kit_select_draw(const kit_select_state_t* state);
int kit_select_get_kit(const kit_select_state_t* state);

#endif /* UI_KIT_SELECT_H */