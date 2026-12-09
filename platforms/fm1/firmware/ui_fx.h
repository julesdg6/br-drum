/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Effects and Sidechain UI Page */

#ifndef UI_FX_H
#define UI_FX_H

#include <stdint.h>

#define FX_NUM_EFFECTS 4
#define FX_NUM_PARAMS 8

typedef struct {
    int current_effect;                       /* 0-3 (REVERB, DELAY, COMP, SIDECHAIN) */
    int current_param;                        /* 0-7 (varies by effect) */
    int editing;                              /* 1 if actively adjusting parameter */
    
    /* Effect parameters */
    struct {
        int mix;          /* 0-100% */
        int decay;        /* 0-100% */
        int predelay;     /* 0-200ms */
        int damping;      /* 0-100% */
    } reverb;
    
    struct {
        int time;         /* 0-1000ms */
        int feedback;     /* 0-100% */
        int mix;          /* 0-100% */
        int filter;       /* 0-100% (lowpass cutoff) */
    } delay;
    
    struct {
        int threshold;    /* -60 to 0 dB */
        int ratio;        /* 1:1 to 20:1 */
        int attack;       /* 0-100ms */
        int release;      /* 0-500ms */
        int makeup;       /* 0-24 dB */
    } compressor;
    
    struct {
        int source_drum;  /* 0-9 (which drum triggers sidechain) */
        int depth;        /* 0-100% */
        int attack;       /* 0-100ms */
        int release;      /* 0-500ms */
    } sidechain;
} fx_state_t;

void fx_init(fx_state_t* state);
void fx_handle_input(fx_state_t* state, uint32_t btn_edges,
                     int8_t knob1_delta, int8_t knob2_delta, int8_t knob3_delta);
void fx_draw(const fx_state_t* state);

#endif /* UI_FX_H */