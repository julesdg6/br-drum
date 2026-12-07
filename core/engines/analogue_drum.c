/**
 * BR-DRUM Analogue Drum - 808-style Kick Drum Implementation
 * 
 * Classic TR-808 kick drum synthesis using sine wave with pitch envelope.
 * No dynamic allocation - all state is provided by caller.
 */

#include "analogue_drum.h"
#include "../dsp/oscillator.h"
#include <math.h>

/**
 * Initialize 808 kick drum
 */
void br_drum_808_kick_init(br_drum_808_kick_t* kick, 
                           const br_drum_808_kick_params_t* params,
                           uint32_t sample_rate) {
    // Reset all state
    kick->phase = 0;
    kick->phase_increment = 0;
    kick->pitch_counter = 0;
    kick->current_pitch_increment = 0;
    kick->amplitude_level = 0;
    kick->amplitude_increment = 0;
    kick->active = 0;
    kick->envelope_stage = 0;
    kick->sample_counter = 0;
    
    // Pre-calculate pitch increment for starting frequency
    // This will be interpolated during pitch envelope decay
    kick->phase_increment = br_drum_808_kick_calc_freq_inc(params->start_frequency, sample_rate);
    kick->current_pitch_increment = kick->phase_increment;
}

/**
 * Trigger the kick drum
 */
void br_drum_808_kick_trigger(br_drum_808_kick_t* kick, 
                              float velocity,
                              uint32_t sample_rate) {
    // Reset oscillator phase
    kick->phase = 0;
    kick->pitch_counter = 0;
    kick->sample_counter = 0;
    
    // Start envelope at full level
    kick->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment
    // Decay from full level to zero over the decay time
    int32_t decay_samples = (int32_t)(BR_DRUM_808_KICK_AMPLITUDE_DECAY_MS * sample_rate / 1000.0f);
    kick->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    // Start attack stage (instant for kick drum)
    kick->envelope_stage = 1;  // 1 = decay stage (attack is instant)
    kick->active = 1;
    
    // Set initial pitch
    // For 808 kick, pitch starts high and drops quickly
    kick->current_pitch_increment = br_drum_808_kick_calc_freq_inc(
        BR_DRUM_808_KICK_START_FREQ, sample_rate);
    kick->phase_increment = kick->current_pitch_increment;
}

/**
 * Generate one sample of the kick drum
 */
int16_t br_drum_808_kick_next(br_drum_808_kick_t* kick) {
    if (!kick->active) {
        return 0;
    }
    
    // Generate sine wave at current pitch
    // Use oscillator API for consistency with rest of engine
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = kick->phase;
    osc.phase_increment = kick->phase_increment;
    
    int16_t sine_sample = oscillator_next(&osc);
    kick->phase = osc.phase;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)sine_sample * kick->amplitude_level) >> 15;
    
    // Add click transient (high-frequency burst at start)
    if (kick->sample_counter < 100) {  // First ~2ms
        // Generate click using high-frequency oscillator
        // This adds the characteristic "punch" of the 808 kick
        int32_t click_env = 32767 - (kick->sample_counter * 327);  // Fast decay
        int32_t click = ((int32_t)(sine_sample * 4) * click_env) >> 15;
        
        // Mix click with main tone
        output = (output * 7 + click * 3) >> 3;
    }
    
    // Update pitch envelope
    kick->pitch_counter++;
    kick->sample_counter++;
    
    // Pitch decay: interpolate from start to end frequency over pitch decay time
    if (kick->pitch_counter < (uint32_t)(BR_DRUM_808_KICK_PITCH_DECAY_MS * 44100 / 1000.0f)) {
        // Linear interpolation between start and end frequency
        float progress = (float)kick->pitch_counter / (BR_DRUM_808_KICK_PITCH_DECAY_MS * 44100 / 1000.0f);
        float current_freq = BR_DRUM_808_KICK_START_FREQ * (1.0f - progress) + 
                            BR_DRUM_808_KICK_END_FREQ * progress;
        
        kick->phase_increment = br_drum_808_kick_calc_freq_inc(current_freq, 44100);
    } else {
        // After pitch decay, stay at end frequency
        kick->phase_increment = br_drum_808_kick_calc_freq_inc(BR_DRUM_808_KICK_END_FREQ, 44100);
    }
    
    // Update amplitude envelope
    kick->amplitude_level += kick->amplitude_increment;
    
    // Check if envelope is complete
    if (kick->amplitude_level <= 0) {
        kick->amplitude_level = 0;
        kick->active = 0;
        kick->envelope_stage = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

/**
 * Check if kick drum is still active
 */
int br_drum_808_kick_is_active(const br_drum_808_kick_t* kick) {
    return kick->active;
}

/**
 * Calculate phase increment from frequency
 * 
 * inc = (frequency * 2^32) / sample_rate
 * 
 * Uses 64-bit intermediate to avoid overflow on large frequencies.
 */
uint32_t br_drum_808_kick_calc_freq_inc(float frequency, uint32_t sample_rate) {
    // Use double precision to avoid overflow
    double inc = (double)frequency * 4294967296.0 / (double)sample_rate;
    return (uint32_t)inc;
}