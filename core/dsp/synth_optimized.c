/* SPDX-License-Identifier: GPL-3.0-only */
/**
 * BR-DRUM Phase 2 Optimization: Simplified Synthesis Algorithms
 * 
 * This module provides optimized synthesis functions using precomputed lookup tables.
 * Target: Reduce synthesis calls per ISR from 110+ to < 50
 * 
 * Key optimizations:
 * 1. Precomputed sine wave LUT (no polynomial approximation)
 * 2. Precomputed frequency sweep curves for kicks
 * 3. Simplified filter processing
 * 4. Reduced control rate updates
 */

#include "synth_lut.h"
#include "../platforms/fm1/firmware/synth_control.h"

/* Optimized 808 kick synthesis using precomputed tables */
static int32_t synth_kick_808_optimized(voice_t* voice, uint8_t velocity) {
    /* Use precomputed sweep curve instead of calculating frequency each time */
    uint32_t control_index = (voice->env_phase / 32u) % 138u;
    voice->sweep_increment = kick_808_sweep[control_index];
    
    voice->phase += voice->sweep_increment;
    
    /* Use LUT-based sine instead of polynomial approximation */
    int32_t sample = sine_lut_lookup(voice->phase);
    
    /* Use precomputed envelope instead of calculating each time */
    uint32_t env_index = voice->env_phase % 22050u;
    voice->kick_envelope = kick_808_envelope[env_index];
    
    sample = (sample * voice->kick_envelope) >> 15;
    
    return sample;
}

/* Optimized 909 kick synthesis */
static int32_t synth_kick_909_optimized(voice_t* voice, uint8_t velocity) {
    /* Use precomputed sweep curve */
    uint32_t control_index = (voice->env_phase / 32u) % 111u;
    voice->sweep_increment = kick_909_sweep[control_index];
    
    voice->phase += voice->sweep_increment;
    
    /* Use LUT-based sine */
    int32_t sample = sine_lut_lookup(voice->phase);
    
    /* Simplified click transient (only first 1.5ms) */
    if (voice->env_phase < 66u) {  /* 1.5ms at 44.1kHz */
        sample += noise_next() >> 2;
    }
    
    /* Simplified bandpass filter (single pole instead of two-pole) */
    int32_t coeff = 200u * 65536u / 44100u;  /* Precomputed for 200Hz */
    if (coeff > 32767) coeff = 32767;
    
    int32_t diff = sample - voice->bpf.state1;
    voice->bpf.state1 += (diff * (int32_t)coeff) >> 15;
    int32_t lp_out = voice->bpf.state2 + ((diff - voice->bpf.state2) * (int32_t)coeff) >> 15;
    voice->bpf.state2 = lp_out;
    
    return lp_out;
}

/* Optimized 606 kick synthesis */
static int32_t synth_kick_606_optimized(voice_t* voice, uint8_t velocity) {
    /* Use precomputed sweep curve */
    uint32_t control_index = (voice->env_phase / 32u) % 166u;
    voice->sweep_increment = kick_606_sweep[control_index];
    
    voice->phase += voice->sweep_increment;
    
    /* Use LUT-based sine */
    int32_t sample = sine_lut_lookup(voice->phase);
    
    /* Minimal click transient */
    if (voice->env_phase < 44u) {  /* 1ms at 44.1kHz */
        sample += noise_next() >> 4;
    }
    
    /* Simplified low-pass filter */
    int32_t cutoff = 5000u;  /* Precomputed Q15 value */
    int32_t diff = sample - voice->lpf.state;
    voice->lpf.state += (diff * cutoff) >> 15;
    
    return voice->lpf.state;
}

/* Optimized snare synthesis using precomputed phase increments */
static int32_t synth_snare_909_optimized(voice_t* voice, uint8_t velocity) {
    /* Use precomputed phase increment for 180Hz */
    voice->phase += PHASE_INC_180HZ;
    
    /* Use fast triangle wave */
    int32_t body = triangle_fast(voice->phase);
    
    /* Noise component */
    int32_t noise_comp = noise_next();
    
    /* Mix body and noise (50/50 for balanced 909) */
    int32_t mixed = ((noise_comp * 2) + (body * 2)) >> 2;
    
    /* Simplified bandpass filter at 300Hz */
    uint32_t coeff = 300u * 65536u / 44100u;
    if (coeff > 32767) coeff = 32767;
    
    int32_t hp_out = mixed - voice->bpf.state1;
    voice->bpf.state1 += (hp_out * (int32_t)coeff) >> 15;
    
    int32_t lp_out = voice->bpf.state2 + ((hp_out - voice->bpf.state2) * (int32_t)coeff) >> 15;
    voice->bpf.state2 = lp_out;
    
    return lp_out;
}

/* Optimized generic kick synthesis */
static int32_t synth_kick_generic_optimized(voice_t* voice, uint8_t velocity) {
    /* Use precomputed phase increment for 150Hz */
    uint32_t freq_inc = 150u * 97391u + (150u * 24196u) / 44100u;
    voice->phase += freq_inc;
    
    /* Use LUT-based sine */
    int32_t sample = sine_lut_lookup(voice->phase);
    
    /* Simplified low-pass filter */
    sample = lpf_process(&voice->lpf, sample, 8000);
    
    return sample;
}

/* Export optimized synthesis dispatcher */
int32_t synth_drum_optimized(voice_t* voice, uint8_t velocity) {
    switch (voice->type) {
        case DRUM_KICK:
            if (current_kit_style == KIT_STYLE_808) {
                return synth_kick_808_optimized(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_909) {
                return synth_kick_909_optimized(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_606) {
                return synth_kick_606_optimized(voice, velocity);
            } else {
                return synth_kick_generic_optimized(voice, velocity);
            }
            
        case DRUM_SNARE:
            if (current_kit_style == KIT_STYLE_909) {
                return synth_snare_909_optimized(voice, velocity);
            } else {
                /* Fall back to original for other styles */
                return synth_snare_909(voice, velocity);
            }
            
        default:
            /* For now, use original synthesis for other drums */
            /* Can be optimized further in Phase 3 */
            return synth_drum(voice, velocity);
    }
}
