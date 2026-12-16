/* SPDX-License-Identifier: GPL-3.0-only */
/**
 * BR-DRUM Phase 2 Optimization: Precomputed Lookup Tables
 * 
 * This module provides precomputed tables for:
 * - Sine wave generation (1024-entry LUT)
 * - Frequency sweep curves for kick drums
 * - Envelope shapes
 * 
 * All calculations are integer-only (FM-1 constraint, no FPU)
 */

#ifndef SYNTH_LUT_H
#define SYNTH_LUT_H

#include <stdint.h>

/* Sine wave lookup table: 1024 entries, Q15 format */
/* Generated from sin(2π * i / 1024) for i = 0..1023 */
extern const int16_t sine_lut[1024];

/* Kick frequency sweep curves (precomputed phase increments) */
/* 808 kick: 65Hz -> 55Hz over 100ms at 44.1kHz = 4410 samples */
/* Updated every 32 samples = 138 control points */
extern const uint32_t kick_808_sweep[138];

/* 909 kick: 70Hz -> 55Hz over 80ms at 44.1kHz = 3528 samples */
/* Updated every 32 samples = 111 control points */
extern const uint32_t kick_909_sweep[111];

/* 606 kick: 60Hz -> 50Hz over 120ms at 44.1kHz = 5292 samples */
/* Updated every 32 samples = 166 control points */
extern const uint32_t kick_606_sweep[166];

/* Kick envelope curves (precomputed) */
/* 808 envelope: attack 1ms, decay 500ms */
extern const int32_t kick_808_envelope[22050]; /* 500ms at 44.1kHz */

/* Fast sine wave from phase using LUT */
static inline int32_t sine_lut_lookup(uint32_t phase) {
    /* Use top 10 bits for table index (1024 entries) */
    uint32_t index = (phase >> 22) & 0x3FF;
    return sine_lut[index];
}

/* Fast triangle wave from phase (simplified, no branches) */
static inline int32_t triangle_fast(uint32_t phase) {
    /* Map phase to triangle wave using bit manipulation */
    /* First half: rising ramp, second half: falling ramp */
    uint32_t p = phase >> 20;  /* 0..4095 */
    
    /* Use conditional move instead of branches */
    int32_t rising = (int32_t)p * 16 - 32768;
    int32_t falling = 32767 - ((int32_t)(p & 0xFFF) * 16);
    
    /* Select based on upper bits */
    return (phase & 0x80000000) ? (falling >> 1) : (rising >> 1);
}

/* Precomputed phase increment for common frequencies */
/* Formula: inc = freq * 2^32 / sample_rate */
/* For 44.1kHz: inc = freq * 97391 + (freq * 24196) / 44100 */

/* Common kick frequencies */
#define PHASE_INC_50HZ   4869550u   /* 50 Hz */
#define PHASE_INC_55HZ   5356505u   /* 55 Hz */
#define PHASE_INC_60HZ   5843460u   /* 60 Hz */
#define PHASE_INC_65HZ   6330415u   /* 65 Hz */
#define PHASE_INC_70HZ   6817370u   /* 70 Hz */

/* Common snare/tom frequencies */
#define PHASE_INC_180HZ  17530380u  /* 180 Hz */
#define PHASE_INC_220HZ  21426960u  /* 220 Hz */

/* Common hat/cymbal frequencies (for reference) */
#define PHASE_INC_800HZ  77912560u  /* 800 Hz */

#endif /* SYNTH_LUT_H */
