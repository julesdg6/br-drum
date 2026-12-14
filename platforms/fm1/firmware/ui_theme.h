/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 UI theme - ORBIT teenage-engineering style.
 *
 * Black background, grey scale for hierarchy, white for active elements.
 * Based on ORBIT ui_studio.c palette (TE_G1..TE_G4).
 */

#ifndef UI_THEME_H
#define UI_THEME_H

#include <stdint.h>

#define UI_RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* ORBIT teenage-engineering palette */
#define UI_C_BLACK UI_RGB(0, 0, 0)           /* Pure black background */
#define UI_C_WHITE UI_RGB(255, 255, 255)     /* Active/touched elements */

/* Grey scale hierarchy (from ORBIT TE_G1..TE_G4) */
#define UI_C_LINE  UI_RGB(26, 26, 30)        /* TE_G1: darkest - rules, separators */
#define UI_C_DIM   UI_RGB(54, 54, 60)        /* TE_G2: inactive, empty steps, dial tracks */
#define UI_C_GRAY  UI_RGB(118, 118, 126)     /* TE_G3: labels */
#define UI_C_AMB   UI_RGB(196, 196, 204)     /* TE_G4: secondary text, values */
#define UI_C_HI    UI_RGB(255, 255, 255)     /* Selection highlight (same as white) */

/* Accent colours for tracks/knobs (ORBIT uses blue, green, white, orange) */
#define UI_C_ACCENT_BLUE   UI_RGB(64, 156, 255)
#define UI_C_ACCENT_GREEN  UI_RGB(56, 200, 92)
#define UI_C_ACCENT_ORANGE UI_RGB(255, 140, 0)
#define UI_C_REC_RED       UI_RGB(255, 64, 64)   /* Recording state */

/* The UI files use the gfx.c colour names (C_BLACK, C_WHITE, C_LINE, C_DIM, C_GRAY,
 * C_AMB, C_HI). gfx.c is included into this translation unit by platform.c before the
 * UI files, so those macros are already defined there — do not redefine them here. */

#endif /* UI_THEME_H */