/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 UI theme bridge.
 *
 * The Dinghy palette (gfx.c) is a runtime array: C_LINE..C_HI expand to pal[0]..pal[4],
 * which are only valid after palette_set(). The UI code was written against plain colour
 * macros, so map the UI names onto fixed RGB565 constants here. Same five-step idea as
 * the green palette in gfx.c: dark -> bright, plus white for what is being touched.
 */

#ifndef UI_THEME_H
#define UI_THEME_H

#include <stdint.h>

#define UI_RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

#define UI_C_BLACK UI_RGB(0, 0, 0)
#define UI_C_WHITE UI_RGB(255, 255, 255)
#define UI_C_LINE  UI_RGB(0, 40, 12)     /* darkest: rules, separators */
#define UI_C_DIM   UI_RGB(0, 84, 30)     /* inactive, empty steps, units */
#define UI_C_GRAY  UI_RGB(16, 140, 54)   /* labels */
#define UI_C_AMB   UI_RGB(56, 200, 92)   /* secondary text */
#define UI_C_HI    UI_RGB(120, 255, 146) /* values, selection highlight */

/* The UI files use the gfx.c colour names (C_BLACK, C_WHITE, C_LINE, C_DIM, C_GRAY,
 * C_AMB, C_HI). gfx.c is included into this translation unit by platform.c before the
 * UI files, so those macros are already defined there — do not redefine them here. */

#endif /* UI_THEME_H */