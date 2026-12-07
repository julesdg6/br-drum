/**
 * BR-DRUM TR-909 Drums - Implementation
 * 
 * Classic Roland TR-909 drum synthesis using fixed-point Q15 arithmetic.
 * No dynamic allocation - all state is provided by caller.
 */

#include "tr909_drum.h"
#include "../dsp/oscillator.h"
#include <math.h>

// ============================================================================
// Helper Functions
// ============================================================================

/**
 * Calculate phase increment from frequency
 * 
 * inc = (frequency * 2^32) / sample_rate
 */
static uint32_t calc_freq_inc(float frequency, uint32_t sample_rate) {
    double inc = (double)frequency * 4294967296.0 / (double)sample_rate;
    return (uint32_t)inc;
}

/**
 * Generate noise using LFSR (Linear Feedback Shift Register)
 * 
 * Fast, deterministic noise generation without lookup tables
 */
static int16_t generate_noise(uint32_t* state) {
    // 32-bit LFSR with taps at positions 32, 22, 2, 1
    uint32_t bit = ((*state >> 31) ^ (*state >> 21) ^ (*state >> 1) ^ *state) & 1;
    *state = (*state >> 1) | (bit << 31);
    
    // Convert to Q15 (-32768 to 32767)
    return (int16_t)((*state >> 17) - 16384);
}

// ============================================================================
// TR-909 Kick Drum Implementation
// ============================================================================

void br_drum_tr909_kick_init(br_drum_tr909_kick_t* kick, 
                             const br_drum_tr909_kick_params_t* params,
                             uint32_t sample_rate) {
    // Reset all state
    kick->phase = 0;
    kick->phase_increment = 0;
    kick->pitch_counter = 0;
    kick->current_pitch_increment = 0;
    kick->amplitude_level = 0;
    kick->amplitude_increment = 0;
    kick->punch_counter = 0;
    kick->punch_level = 0;
    kick->active = 0;
    kick->envelope_stage = 0;
    kick->sample_counter = 0;
    
    // Pre-calculate pitch increment for starting frequency
    kick->phase_increment = calc_freq_inc(params->start_frequency, sample_rate);
    kick->current_pitch_increment = kick->phase_increment;
}

void br_drum_tr909_kick_trigger(br_drum_tr909_kick_t* kick, 
                                float velocity,
                                uint32_t sample_rate) {
    // Reset oscillator phase
    kick->phase = 0;
    kick->pitch_counter = 0;
    kick->sample_counter = 0;
    kick->punch_counter = 0;
    
    // Start envelope at full level
    kick->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment
    int32_t decay_samples = (int32_t)(400.0f * sample_rate / 1000.0f);
    kick->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    // Start attack stage (instant for kick drum)
    kick->envelope_stage = 1;  // 1 = decay stage (attack is instant)
    kick->active = 1;
    
    // Set initial pitch
    kick->current_pitch_increment = calc_freq_inc(60.0f, sample_rate);
    kick->phase_increment = kick->current_pitch_increment;
    
    // Initialize punch transient
    kick->punch_level = (int16_t)(32767 * velocity * 0.4f);
}

int16_t br_drum_tr909_kick_next(br_drum_tr909_kick_t* kick) {
    if (!kick->active) {
        return 0;
    }
    
    // Generate sine wave at current pitch
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = kick->phase;
    osc.phase_increment = kick->phase_increment;
    
    int16_t sine_sample = oscillator_next(&osc);
    kick->phase = osc.phase;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)sine_sample * kick->amplitude_level) >> 15;
    
    // Add punch transient (high-frequency burst at start)
    if (kick->punch_counter < 200) {  // First ~4.5ms
        int32_t punch_env = 32767 - (kick->punch_counter * 164);  // Fast decay
        int32_t punch = ((int32_t)(sine_sample * 3) * punch_env) >> 15;
        
        // Mix punch with main tone
        output = (output * 6 + punch * 4) >> 3;
        kick->punch_counter++;
    }
    
    // Update pitch envelope
    kick->pitch_counter++;
    kick->sample_counter++;
    
    // Pitch decay: interpolate from start to end frequency over pitch decay time
    uint32_t pitch_decay_samples = (uint32_t)(50.0f * 44100 / 1000.0f);
    if (kick->pitch_counter < pitch_decay_samples) {
        // Linear interpolation between start and end frequency
        float progress = (float)kick->pitch_counter / (float)pitch_decay_samples;
        float current_freq = 60.0f * (1.0f - progress) + 45.0f * progress;
        
        kick->phase_increment = calc_freq_inc(current_freq, 44100);
        kick->current_pitch_increment = kick->phase_increment;  // Update current pitch tracking
    } else {
        // After pitch decay, stay at end frequency
        kick->phase_increment = calc_freq_inc(45.0f, 44100);
        kick->current_pitch_increment = kick->phase_increment;  // Update current pitch tracking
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

int br_drum_tr909_kick_is_active(const br_drum_tr909_kick_t* kick) {
    return kick->active;
}

// ============================================================================
// TR-909 Snare Drum Implementation
// ============================================================================

void br_drum_tr909_snare_init(br_drum_tr909_snare_t* snare, 
                              const br_drum_tr909_snare_params_t* params,
                              uint32_t sample_rate) {
    // Reset all state
    snare->tone_phase = 0;
    snare->tone_phase_increment = calc_freq_inc(params->tone_frequency, sample_rate);
    snare->noise_state = 12345;  // Initial LFSR state
    snare->filter_state1 = 0;
    snare->filter_state2 = 0;
    snare->amplitude_level = 0;
    snare->amplitude_increment = 0;
    snare->active = 0;
    snare->sample_counter = 0;
}

void br_drum_tr909_snare_trigger(br_drum_tr909_snare_t* snare, 
                                 float velocity,
                                 uint32_t sample_rate) {
    // Reset phases
    snare->tone_phase = 0;
    snare->noise_state = 12345;
    snare->sample_counter = 0;
    
    // Start envelope at full level
    snare->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment
    int32_t decay_samples = (int32_t)(200.0f * sample_rate / 1000.0f);
    snare->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    snare->active = 1;
}

int16_t br_drum_tr909_snare_next(br_drum_tr909_snare_t* snare) {
    if (!snare->active) {
        return 0;
    }
    
    // Generate tone (sine wave)
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = snare->tone_phase;
    osc.phase_increment = snare->tone_phase_increment;
    
    int16_t tone_sample = oscillator_next(&osc);
    snare->tone_phase = osc.phase;
    
    // Generate noise
    int16_t noise_sample = generate_noise(&snare->noise_state);
    
    // Mix tone and noise (50/50 for classic TR-909 snare)
    int32_t mixed = ((int32_t)tone_sample * 16384 + (int32_t)noise_sample * 16384) >> 15;
    
    // Simple bandpass filter (one-pole highpass followed by one-pole lowpass)
    // Highpass at ~200 Hz
    int32_t hp_alpha = 28000;  // Q15 coefficient for ~200 Hz at 44.1kHz
    int32_t hp_output = ((hp_alpha * (mixed - snare->prev_input) + 
                         (65536 - hp_alpha) * snare->filter_state1)) >> 16;
    snare->filter_state1 = hp_output;
    snare->prev_input = mixed;
    
    // Lowpass at ~4000 Hz
    int32_t lp_alpha = 5600;  // Q15 coefficient for ~4000 Hz at 44.1kHz
    int32_t lp_output = ((lp_alpha * hp_output + 
                         (32768 - lp_alpha) * snare->filter_state2)) >> 15;
    snare->filter_state2 = lp_output;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)lp_output * snare->amplitude_level) >> 15;
    
    // Update amplitude envelope
    snare->amplitude_level += snare->amplitude_increment;
    snare->sample_counter++;
    
    // Check if envelope is complete
    if (snare->amplitude_level <= 0) {
        snare->amplitude_level = 0;
        snare->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_tr909_snare_is_active(const br_drum_tr909_snare_t* snare) {
    return snare->active;
}

// ============================================================================
// TR-909 Hi-Hat Implementation
// ============================================================================

void br_drum_tr909_hi_hat_init(br_drum_tr909_hi_hat_t* hi_hat, 
                               const br_drum_tr909_hi_hat_params_t* params,
                               uint32_t sample_rate) {
    // Reset all state
    hi_hat->noise_state = 54321;  // Initial LFSR state (different from snare)
    hi_hat->filter_state = 0;
    hi_hat->prev_input = 0;
    hi_hat->amplitude_level = 0;
    hi_hat->amplitude_increment = 0;
    hi_hat->active = 0;
    hi_hat->is_open = params->is_open;
    hi_hat->sample_counter = 0;
}

void br_drum_tr909_hi_hat_trigger(br_drum_tr909_hi_hat_t* hi_hat, 
                                  float velocity,
                                  uint32_t sample_rate) {
    // Reset noise generator
    hi_hat->noise_state = 54321;
    hi_hat->sample_counter = 0;
    
    // Start envelope at full level
    hi_hat->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment using Q15 fixed-point
    float decay_ms = hi_hat->is_open ? 400.0f : 50.0f;
    int32_t decay_samples = (int32_t)(decay_ms * sample_rate / 1000.0f);
    
    // Use Q15 arithmetic: increment = -(32767 << 15) / decay_samples >> 15
    // This gives us sub-integer precision for the step size
    if (decay_samples > 0) {
        int32_t inc_q15 = -((int32_t)32767 << 15) / decay_samples;
        hi_hat->amplitude_increment = (int16_t)(inc_q15 >> 15);
        // Ensure non-zero increment for long decays
        if (hi_hat->amplitude_increment == 0) {
            hi_hat->amplitude_increment = -1;
        }
    } else {
        hi_hat->amplitude_increment = -32767;
    }
    
    hi_hat->active = 1;
}

int16_t br_drum_tr909_hi_hat_next(br_drum_tr909_hi_hat_t* hi_hat) {
    if (!hi_hat->active) {
        return 0;
    }
    
    // Generate noise
    int16_t noise_sample = generate_noise(&hi_hat->noise_state);
    
    // Highpass filter at ~6000 Hz (classic TR-909 hi-hat sound)
    int32_t hp_alpha = 8400;  // Q15 coefficient for ~6000 Hz at 44.1kHz
    int32_t hp_output = ((hp_alpha * (noise_sample - hi_hat->prev_input) + 
                         (65536 - hp_alpha) * hi_hat->filter_state)) >> 16;
    hi_hat->filter_state = hp_output;
    hi_hat->prev_input = noise_sample;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)hp_output * hi_hat->amplitude_level) >> 15;
    
    // Update amplitude envelope
    hi_hat->amplitude_level += hi_hat->amplitude_increment;
    hi_hat->sample_counter++;
    
    // Check if envelope should end based on sample counter
    float decay_ms = hi_hat->is_open ? 400.0f : 50.0f;
    uint32_t max_samples = (uint32_t)(decay_ms * 44100 / 1000.0f);
    
    // Force envelope to zero after decay time (handles integer rounding issues)
    if (hi_hat->sample_counter >= max_samples || hi_hat->amplitude_level <= 0) {
        hi_hat->amplitude_level = 0;
        hi_hat->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_tr909_hi_hat_is_active(const br_drum_tr909_hi_hat_t* hi_hat) {
    return hi_hat->active;
}

// ============================================================================
// TR-909 Tom Implementation
// ============================================================================

void br_drum_tr909_tom_init(br_drum_tr909_tom_t* tom, 
                            const br_drum_tr909_tom_params_t* params,
                            uint32_t sample_rate) {
    // Reset all state
    tom->phase = 0;
    tom->phase_increment = calc_freq_inc(params->base_frequency, sample_rate);
    tom->pitch_counter = 0;
    tom->current_pitch_increment = tom->phase_increment;
    tom->amplitude_level = 0;
    tom->amplitude_increment = 0;
    tom->active = 0;
    tom->envelope_stage = 0;
    tom->sample_counter = 0;
}

void br_drum_tr909_tom_trigger(br_drum_tr909_tom_t* tom, 
                               float velocity,
                               uint32_t sample_rate) {
    // Reset oscillator phase
    tom->phase = 0;
    tom->pitch_counter = 0;
    tom->sample_counter = 0;
    
    // Start envelope at full level
    tom->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment
    int32_t decay_samples = (int32_t)(300.0f * sample_rate / 1000.0f);
    tom->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    // Start attack stage (instant for tom)
    tom->envelope_stage = 1;  // 1 = decay stage
    tom->active = 1;
    
    // Set initial pitch
    tom->current_pitch_increment = calc_freq_inc(200.0f, sample_rate);
    tom->phase_increment = tom->current_pitch_increment;
}

int16_t br_drum_tr909_tom_next(br_drum_tr909_tom_t* tom) {
    if (!tom->active) {
        return 0;
    }
    
    // Generate sine wave at current pitch
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = tom->phase;
    osc.phase_increment = tom->phase_increment;
    
    int16_t sine_sample = oscillator_next(&osc);
    tom->phase = osc.phase;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)sine_sample * tom->amplitude_level) >> 15;
    
    // Update pitch envelope
    tom->pitch_counter++;
    tom->sample_counter++;
    
    // Pitch decay: interpolate from base to lower frequency over pitch decay time
    uint32_t pitch_decay_samples = (uint32_t)(80.0f * 44100 / 1000.0f);
    if (tom->pitch_counter < pitch_decay_samples) {
        // Linear interpolation between start and end frequency
        float progress = (float)tom->pitch_counter / (float)pitch_decay_samples;
        float current_freq = 200.0f * (1.0f - 0.5f * progress);  // Drop to 50%
        
        tom->phase_increment = calc_freq_inc(current_freq, 44100);
        tom->current_pitch_increment = tom->phase_increment;  // Update current pitch tracking
    } else {
        // After pitch decay, stay at lower frequency
        tom->phase_increment = calc_freq_inc(100.0f, 44100);
        tom->current_pitch_increment = tom->phase_increment;  // Update current pitch tracking
    }
    
    // Update amplitude envelope
    tom->amplitude_level += tom->amplitude_increment;
    
    // Check if envelope is complete
    if (tom->amplitude_level <= 0) {
        tom->amplitude_level = 0;
        tom->active = 0;
        tom->envelope_stage = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_tr909_tom_is_active(const br_drum_tr909_tom_t* tom) {
    return tom->active;
}

// ============================================================================
// TR-909 Clap Implementation
// ============================================================================

void br_drum_tr909_clap_init(br_drum_tr909_clap_t* clap, 
                             const br_drum_tr909_clap_params_t* params,
                             uint32_t sample_rate) {
    // Reset all state
    clap->noise_state = 98765;  // Initial LFSR state
    clap->burst_counter = 0;
    clap->current_burst = 0;
    clap->delay_index = 0;
    clap->amplitude_level = 0;
    clap->amplitude_increment = 0;
    clap->active = 0;
    clap->sample_counter = 0;
    
    // Clear delay buffer
    for (int i = 0; i < 8; i++) {
        clap->delay_buffer[i] = 0;
    }
}

void br_drum_tr909_clap_trigger(br_drum_tr909_clap_t* clap, 
                                float velocity,
                                uint32_t sample_rate) {
    // Reset noise generator and burst state
    clap->noise_state = 98765;
    clap->burst_counter = 0;
    clap->current_burst = 0;
    clap->sample_counter = 0;
    
    // Clear delay buffer
    for (int i = 0; i < 8; i++) {
        clap->delay_buffer[i] = 0;
    }
    
    // Start envelope at full level
    clap->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate amplitude decay increment
    int32_t decay_samples = (int32_t)(300.0f * sample_rate / 1000.0f);
    clap->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    clap->active = 1;
}

int16_t br_drum_tr909_clap_next(br_drum_tr909_clap_t* clap) {
    if (!clap->active) {
        return 0;
    }
    
    // Generate noise
    int16_t noise_sample = generate_noise(&clap->noise_state);
    
    // Apply burst envelope (multiple bursts)
    uint32_t burst_duration = (uint32_t)(5.0f * 44100 / 1000.0f);  // 5ms per burst
    int32_t burst_envelope = 0;
    
    if (clap->burst_counter < burst_duration) {
        // First burst
        burst_envelope = 32767 - (clap->burst_counter * 6554);  // Fast decay
    } else if (clap->current_burst == 1 && clap->burst_counter < burst_duration * 2) {
        // Second burst
        burst_envelope = 26214 - ((clap->burst_counter - burst_duration) * 6554);
    } else if (clap->current_burst == 2) {
        // Third burst
        burst_envelope = 19660;
    }
    
    clap->burst_counter++;
    if (clap->burst_counter >= burst_duration * 3) {
        clap->current_burst = 3;  // All bursts complete
    }
    
    // Apply burst envelope to noise
    int32_t burst_output = ((int32_t)noise_sample * burst_envelope) >> 15;
    
    // Add reverb-like tail using simple delay line
    int32_t delayed = clap->delay_buffer[clap->delay_index];
    clap->delay_buffer[clap->delay_index] = (int16_t)(burst_output / 2);
    clap->delay_index = (clap->delay_index + 1) % 8;
    
    // Mix dry and delayed signal
    int32_t output = burst_output + (delayed / 4);
    
    // Apply amplitude envelope
    output = ((int32_t)output * clap->amplitude_level) >> 15;
    
    // Update amplitude envelope
    clap->amplitude_level += clap->amplitude_increment;
    clap->sample_counter++;
    
    // Check if envelope is complete
    if (clap->amplitude_level <= 0) {
        clap->amplitude_level = 0;
        clap->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_tr909_clap_is_active(const br_drum_tr909_clap_t* clap) {
    return clap->active;
}

// ============================================================================
// GM Note Mapping
// ============================================================================

br_drum_tr909_note_mapping_t br_drum_tr909_map_gm_note(int note) {
    br_drum_tr909_note_mapping_t mapping = {0};
    
    switch (note) {
        case 36:  // Bass Drum 1
            mapping.drum_type = 0;  // kick
            break;
            
        case 38:  // Acoustic Snare
            mapping.drum_type = 1;  // snare
            break;
            
        case 42:  // Closed Hi-Hat
            mapping.drum_type = 2;  // hi-hat
            mapping.is_open = 0;
            break;
            
        case 46:  // Open Hi-Hat (Pedal Hi-Hat in some mappings)
            mapping.drum_type = 2;  // hi-hat
            mapping.is_open = 1;
            break;
            
        case 39:  // Hand Clap
            mapping.drum_type = 4;  // clap
            break;
            
        case 45:  // Low Tom
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 120.0f;
            break;
            
        case 43:  // Low-Mid Tom (note 43 is actually Low-Mid in GM, but we'll map it here)
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 150.0f;
            break;
            
        case 47:  // Mid Tom
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 180.0f;
            break;
            
        case 41:  // Low Floor Tom
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 100.0f;
            break;
            
        case 48:  // Hi-Mid Tom
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 210.0f;
            break;
            
        case 50:  // High Tom (note 50 is actually High Tom in GM)
            mapping.drum_type = 3;  // tom
            mapping.base_frequency = 240.0f;
            break;
            
        default:
            // Default to kick for unmapped notes
            mapping.drum_type = 0;
            break;
    }
    
    return mapping;
}