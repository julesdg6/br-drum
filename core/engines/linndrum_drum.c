/**
 * BR-DRUM LinnDrum Style Models - Implementation
 * 
 * Classic LinnDrum drum synthesis: kick, snare, clap, toms, cowbell
 * Warmer, more organic sound than TR-808/909
 * Fixed-point Q15 arithmetic throughout
 * No dynamic allocation in audio path
 */

#include "linndrum_drum.h"
#include "../dsp/oscillator.h"
#include <math.h>
#include <string.h>

/**
 * Simple linear congruential generator for noise
 * Fast, deterministic, no dynamic allocation
 */
static uint32_t linn_noise_next(uint32_t* state) {
    *state = (*state * 1664525 + 1013904223) & 0xFFFFFFFF;
    return *state;
}

/**
 * Generate noise sample in Q15 format
 */
static int16_t linn_noise_sample(uint32_t* state) {
    uint32_t rand = linn_noise_next(state);
    return (int16_t)((rand >> 16) - 32768);
}

/**
 * Calculate phase increment from frequency
 * inc = (frequency * 2^32) / sample_rate
 */
static uint32_t calc_freq_inc(float frequency, uint32_t sample_rate) {
    double inc = (double)frequency * 4294967296.0 / (double)sample_rate;
    return (uint32_t)inc;
}

/**
 * Calculate envelope increment for decay over time
 */
static int16_t calc_decay_increment(int16_t start_level, float time_ms, uint32_t sample_rate) {
    int32_t num_samples = (int32_t)(time_ms * sample_rate / 1000.0f);
    if (num_samples <= 0) return -32767;
    return -(int16_t)(start_level / num_samples);
}

// ============================================================================
// LINNRUM KICK DRUM IMPLEMENTATION
// ============================================================================

void br_drum_linndrum_kick_init(br_drum_linndrum_kick_t* kick, 
                                 const br_drum_linndrum_kick_params_t* params,
                                 uint32_t sample_rate) {
    (void)sample_rate;  // Used in trigger
    
    kick->phase = 0;
    kick->phase_increment = calc_freq_inc(params->start_frequency, sample_rate);
    kick->amplitude_level = 0;
    kick->amplitude_increment = 0;
    kick->active = 0;
    kick->sample_counter = 0;
    kick->pitch_counter = 0;
    kick->current_frequency = params->start_frequency;
}

void br_drum_linndrum_kick_trigger(br_drum_linndrum_kick_t* kick, 
                                    float velocity,
                                    uint32_t sample_rate) {
    // Reset oscillator
    kick->phase = 0;
    kick->sample_counter = 0;
    kick->pitch_counter = 0;
    
    // Start envelope at full level based on velocity
    kick->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate decay increment for long LinnDrum decay (~600ms)
    int32_t decay_samples = (int32_t)(BR_DRUM_LINNRUM_KICK_AMPLITUDE_DECAY_MS * sample_rate / 1000.0f);
    kick->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    // Start with high pitch for punch
    float start_freq = BR_DRUM_LINNRUM_KICK_START_FREQ;
    kick->current_frequency = start_freq;
    kick->phase_increment = calc_freq_inc(start_freq, sample_rate);
    
    kick->active = 1;
}

int16_t br_drum_linndrum_kick_next(br_drum_linndrum_kick_t* kick) {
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
    
    // Add punch transient (very important for LinnDrum character)
    if (kick->sample_counter < 150) {  // First ~3.4ms at 44.1kHz
        // Strong click/punch using high-frequency content
        int32_t punch_env = 32767 - (kick->sample_counter * 218);  // Fast decay
        int32_t punch = ((int32_t)(sine_sample * 6) * punch_env) >> 15;
        
        // Mix punch with main tone - LinnDrum is very punchy
        output = (output * 4 + punch * 6) >> 3;
    }
    
    // Update pitch envelope - subtle drop over longer time than 808
    kick->pitch_counter++;
    kick->sample_counter++;
    
    uint32_t pitch_decay_samples = (uint32_t)(BR_DRUM_LINNRUM_KICK_PITCH_DECAY_MS * 44100 / 1000.0f);
    if (kick->pitch_counter < pitch_decay_samples) {
        // Linear interpolation from start to end frequency
        float progress = (float)kick->pitch_counter / (float)pitch_decay_samples;
        kick->current_frequency = BR_DRUM_LINNRUM_KICK_START_FREQ * (1.0f - progress) + 
                                  BR_DRUM_LINNRUM_KICK_END_FREQ * progress;
        kick->phase_increment = calc_freq_inc(kick->current_frequency, 44100);
    } else {
        // Stay at end frequency after pitch decay
        kick->phase_increment = calc_freq_inc(BR_DRUM_LINNRUM_KICK_END_FREQ, 44100);
    }
    
    // Update amplitude envelope
    kick->amplitude_level += kick->amplitude_increment;
    
    // Check if envelope is complete
    if (kick->amplitude_level <= 0) {
        kick->amplitude_level = 0;
        kick->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_linndrum_kick_is_active(const br_drum_linndrum_kick_t* kick) {
    return kick->active;
}

// ============================================================================
// LINNRUM SNARE IMPLEMENTATION
// ============================================================================

void br_drum_linndrum_snare_init(br_drum_linndrum_snare_t* snare, 
                                  const br_drum_linndrum_snare_params_t* params,
                                  uint32_t sample_rate) {
    (void)params;
    (void)sample_rate;
    
    snare->membrane_phase = 0;
    snare->noise_state = 12345;  // Seed for noise generator
    snare->amplitude_level = 0;
    snare->crack_level = 0;
    snare->active = 0;
    snare->sample_counter = 0;
}

void br_drum_linndrum_snare_trigger(br_drum_linndrum_snare_t* snare, 
                                     float velocity,
                                     uint32_t sample_rate) {
    // Reset state
    snare->membrane_phase = 0;
    snare->sample_counter = 0;
    snare->noise_state = (uint32_t)(velocity * 54321) + 12345;  // Vary noise seed
    
    // Start envelope at full level
    snare->amplitude_level = (int16_t)(32767 * velocity);
    
    // Strong initial crack for distinctive LinnDrum sound
    snare->crack_level = (int16_t)(32767 * BR_DRUM_LINNRUM_SNARE_CRACK_AMOUNT * velocity);
    
    snare->active = 1;
}

int16_t br_drum_linndrum_snare_next(br_drum_linndrum_snare_t* snare) {
    if (!snare->active) {
        return 0;
    }
    
    // Generate membrane tone (tuned oscillator)
    oscillator_t membrane_osc;
    oscillator_init(&membrane_osc, OSC_TRIANGLE);
    membrane_osc.phase = snare->membrane_phase;
    membrane_osc.phase_increment = calc_freq_inc(BR_DRUM_LINNRUM_SNARE_MEMBRANE_FREQ, 44100);
    
    int16_t membrane_sample = oscillator_next(&membrane_osc);
    snare->membrane_phase = membrane_osc.phase;
    
    // Generate noise component
    int16_t noise_sample = linn_noise_sample(&snare->noise_state);
    
    // Mix membrane and noise based on parameters
    int32_t mixed = ((int32_t)membrane_sample * (int32_t)(32767 * (1.0f - BR_DRUM_LINNRUM_SNARE_NOISE_AMOUNT)) + 
                     (int32_t)noise_sample * (int32_t)(32767 * BR_DRUM_LINNRUM_SNARE_NOISE_AMOUNT)) >> 15;
    
    // Apply main amplitude envelope
    int32_t output = (mixed * snare->amplitude_level) >> 15;
    
    // Add crack transient (very fast decay, high initial level)
    if (snare->crack_level > 0) {
        int32_t crack_output = ((int32_t)noise_sample * snare->crack_level) >> 15;
        output += crack_output;
        
        // Crack decays very quickly (~10ms)
        snare->crack_level -= (int16_t)(snare->crack_level / 441);  // Decay over ~10ms
        if (snare->crack_level < 0) snare->crack_level = 0;
    }
    
    // Update main amplitude envelope (medium decay ~200ms)
    snare->sample_counter++;
    int32_t decay_samples = (int32_t)(BR_DRUM_LINNRUM_SNARE_AMPLITUDE_DECAY_MS * 44100 / 1000.0f);
    snare->amplitude_level -= (int16_t)(snare->amplitude_level / decay_samples);
    
    // Check if envelope is complete
    if (snare->amplitude_level <= 0 && snare->crack_level <= 0) {
        snare->amplitude_level = 0;
        snare->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_linndrum_snare_is_active(const br_drum_linndrum_snare_t* snare) {
    return snare->active;
}

// ============================================================================
// LINNRUM CLAP IMPLEMENTATION
// ============================================================================

void br_drum_linndrum_clap_init(br_drum_linndrum_clap_t* clap, 
                                 const br_drum_linndrum_clap_params_t* params,
                                 uint32_t sample_rate) {
    (void)params;
    (void)sample_rate;
    
    // Initialize multiple noise generators for layered bursts
    clap->noise_state[0] = 11111;
    clap->noise_state[1] = 22222;
    clap->noise_state[2] = 33333;
    clap->noise_state[3] = 44444;
    
    // Clear comb filter buffer
    memset(clap->comb_buffer, 0, sizeof(clap->comb_buffer));
    clap->comb_index = 0;
    
    clap->amplitude_level = 0;
    clap->active = 0;
    clap->sample_counter = 0;
    clap->burst_counter = 0;
}

void br_drum_linndrum_clap_trigger(br_drum_linndrum_clap_t* clap, 
                                    float velocity,
                                    uint32_t sample_rate) {
    // Reset state
    clap->sample_counter = 0;
    clap->burst_counter = 0;
    clap->comb_index = 0;
    
    // Start envelope at full level
    clap->amplitude_level = (int16_t)(32767 * velocity);
    
    // Randomize noise seeds for variation
    clap->noise_state[0] = (uint32_t)(velocity * 11111) + 11111;
    clap->noise_state[1] = (uint32_t)(velocity * 22222) + 22222;
    clap->noise_state[2] = (uint32_t)(velocity * 33333) + 33333;
    clap->noise_state[3] = (uint32_t)(velocity * 44444) + 44444;
    
    clap->active = 1;
}

int16_t br_drum_linndrum_clap_next(br_drum_linndrum_clap_t* clap) {
    if (!clap->active) {
        return 0;
    }
    
    // Generate layered noise bursts (characteristic of LinnDrum clap)
    int32_t noise_mix = 0;
    
    // Mix multiple noise generators with different characteristics
    for (int i = 0; i < 4; i++) {
        int16_t noise = linn_noise_sample(&clap->noise_state[i]);
        noise_mix += noise;
    }
    noise_mix >>= 2;  // Average the 4 noise sources
    
    // Apply comb filtering effect (creates the "clap" character)
    int32_t delayed = clap->comb_buffer[clap->comb_index];
    int32_t comb_output = noise_mix - (delayed >> 1);  // Simple comb filter
    
    // Store current sample in comb buffer
    clap->comb_buffer[clap->comb_index] = (int16_t)noise_mix;
    clap->comb_index = (clap->comb_index + 1) % 8;
    
    // Apply amplitude envelope with burst pattern
    clap->sample_counter++;
    clap->burst_counter++;
    
    // Create burst pattern: multiple quick bursts then decay
    int32_t burst_envelope = 32767;
    if (clap->burst_counter < 50) {
        // Initial strong burst
        burst_envelope = 32767;
    } else if (clap->burst_counter < 100) {
        // Second burst
        burst_envelope = 28000;
    } else if (clap->burst_counter < 150) {
        // Third burst
        burst_envelope = 24000;
    } else {
        // Decay phase
        int32_t decay_samples = (int32_t)(BR_DRUM_LINNRUM_CLAP_AMPLITUDE_DECAY_MS * 44100 / 1000.0f);
        int32_t decay_progress = clap->burst_counter - 150;
        burst_envelope = (int32_t)((float)24000 * (1.0f - (float)decay_progress / (float)decay_samples));
    }
    
    if (burst_envelope < 0) burst_envelope = 0;
    
    // Apply envelope
    int32_t output = (comb_output * burst_envelope) >> 15;
    
    // Update main amplitude
    clap->amplitude_level = (int16_t)burst_envelope;
    
    // Check if clap is finished
    if (clap->burst_counter > 150 + (uint32_t)(BR_DRUM_LINNRUM_CLAP_AMPLITUDE_DECAY_MS * 44100 / 1000.0f)) {
        clap->active = 0;
        clap->amplitude_level = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_linndrum_clap_is_active(const br_drum_linndrum_clap_t* clap) {
    return clap->active;
}

// ============================================================================
// LINNRUM TOM IMPLEMENTATION
// ============================================================================

void br_drum_linndrum_tom_init(br_drum_linndrum_tom_t* tom, 
                                const br_drum_linndrum_tom_params_t* params,
                                uint32_t sample_rate) {
    (void)sample_rate;
    
    tom->phase = 0;
    tom->phase_increment = calc_freq_inc(params->base_frequency * params->pitch_ratio, sample_rate);
    tom->amplitude_level = 0;
    tom->amplitude_increment = 0;
    tom->active = 0;
    tom->sample_counter = 0;
}

void br_drum_linndrum_tom_trigger(br_drum_linndrum_tom_t* tom, 
                                   float velocity,
                                   uint32_t sample_rate) {
    // Reset oscillator
    tom->phase = 0;
    tom->sample_counter = 0;
    
    // Start envelope at full level
    tom->amplitude_level = (int16_t)(32767 * velocity);
    
    // Calculate decay for longer LinnDrum tom decay (~400ms)
    int32_t decay_samples = (int32_t)(BR_DRUM_LINNRUM_TOM_AMPLITUDE_DECAY_MS * sample_rate / 1000.0f);
    tom->amplitude_increment = -(int16_t)(32767 / decay_samples);
    
    // Set pitch based on parameters
    float freq = BR_DRUM_LINNRUM_TOM_BASE_FREQ * BR_DRUM_LINNRUM_TOM_PITCH_RATIO;
    tom->phase_increment = calc_freq_inc(freq, sample_rate);
    
    tom->active = 1;
}

int16_t br_drum_linndrum_tom_next(br_drum_linndrum_tom_t* tom) {
    if (!tom->active) {
        return 0;
    }
    
    // Generate sine wave for clear tonal character
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = tom->phase;
    osc.phase_increment = tom->phase_increment;
    
    int16_t sine_sample = oscillator_next(&osc);
    tom->phase = osc.phase;
    
    // Apply amplitude envelope
    int32_t output = ((int32_t)sine_sample * tom->amplitude_level) >> 15;
    
    // Update amplitude envelope
    tom->sample_counter++;
    tom->amplitude_level += tom->amplitude_increment;
    
    // Check if envelope is complete
    if (tom->amplitude_level <= 0) {
        tom->amplitude_level = 0;
        tom->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_linndrum_tom_is_active(const br_drum_linndrum_tom_t* tom) {
    return tom->active;
}

// ============================================================================
// LINNRUM COWBELL IMPLEMENTATION
// ============================================================================

void br_drum_linndrum_cowbell_init(br_drum_linndrum_cowbell_t* cowbell, 
                                    const br_drum_linndrum_cowbell_params_t* params,
                                    uint32_t sample_rate) {
    (void)sample_rate;
    
    cowbell->phase_low = 0;
    cowbell->phase_high = 0;
    cowbell->filter_state = 0;
    cowbell->amplitude_level = 0;
    cowbell->active = 0;
    cowbell->sample_counter = 0;
}

void br_drum_linndrum_cowbell_trigger(br_drum_linndrum_cowbell_t* cowbell, 
                                       float velocity,
                                       uint32_t sample_rate) {
    // Reset oscillators
    cowbell->phase_low = 0;
    cowbell->phase_high = 0;
    cowbell->sample_counter = 0;
    cowbell->filter_state = 0;
    
    // Start envelope at full level
    cowbell->amplitude_level = (int16_t)(32767 * velocity);
    
    cowbell->active = 1;
}

int16_t br_drum_linndrum_cowbell_next(br_drum_linndrum_cowbell_t* cowbell) {
    if (!cowbell->active) {
        return 0;
    }
    
    // Generate two square waves (iconic LinnDrum cowbell sound)
    oscillator_t osc_low, osc_high;
    oscillator_init(&osc_low, OSC_SQUARE);
    oscillator_init(&osc_high, OSC_SQUARE);
    
    osc_low.phase = cowbell->phase_low;
    osc_low.phase_increment = calc_freq_inc(BR_DRUM_LINNRUM_COWBELL_FREQ_LOW, 44100);
    
    osc_high.phase = cowbell->phase_high;
    osc_high.phase_increment = calc_freq_inc(BR_DRUM_LINNRUM_COWBELL_FREQ_HIGH, 44100);
    
    int16_t square_low = oscillator_next(&osc_low);
    int16_t square_high = oscillator_next(&osc_high);
    
    cowbell->phase_low = osc_low.phase;
    cowbell->phase_high = osc_high.phase;
    
    // Mix the two square waves
    int32_t mixed = ((int32_t)square_low + (int32_t)square_high) >> 1;
    
    // Apply simple bandpass filtering (one-pole approximation)
    // This emphasizes the characteristic cowbell frequencies
    int32_t filtered = mixed - (cowbell->filter_state >> 2);
    cowbell->filter_state = mixed;
    
    // Apply amplitude envelope
    int32_t output = (filtered * cowbell->amplitude_level) >> 15;
    
    // Update amplitude envelope (~300ms decay)
    cowbell->sample_counter++;
    int32_t decay_samples = (int32_t)(BR_DRUM_LINNRUM_COWBELL_AMPLITUDE_DECAY_MS * 44100 / 1000.0f);
    cowbell->amplitude_level -= (int16_t)(cowbell->amplitude_level / decay_samples);
    
    // Check if envelope is complete
    if (cowbell->amplitude_level <= 0) {
        cowbell->amplitude_level = 0;
        cowbell->active = 0;
    }
    
    // Clamp output to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

int br_drum_linndrum_cowbell_is_active(const br_drum_linndrum_cowbell_t* cowbell) {
    return cowbell->active;
}

// ============================================================================
// LINNRUM NOTE MAPPING
// ============================================================================

br_drum_linndrum_note_t br_drum_linndrum_get_note(int midi_note) {
    br_drum_linndrum_note_t note;
    note.midi_note = midi_note;
    note.type = BR_DRUM_LINNRUM_NONE;
    
    // Initialize all parameters to defaults
    note.params.kick.start_frequency = BR_DRUM_LINNRUM_KICK_START_FREQ;
    note.params.kick.end_frequency = BR_DRUM_LINNRUM_KICK_END_FREQ;
    note.params.kick.pitch_decay_time_ms = BR_DRUM_LINNRUM_KICK_PITCH_DECAY_MS;
    note.params.kick.amplitude_decay_time_ms = BR_DRUM_LINNRUM_KICK_AMPLITUDE_DECAY_MS;
    note.params.kick.punch_amount = BR_DRUM_LINNRUM_KICK_PUNCH_AMOUNT;
    
    note.params.snare.membrane_frequency = BR_DRUM_LINNRUM_SNARE_MEMBRANE_FREQ;
    note.params.snare.noise_amount = BR_DRUM_LINNRUM_SNARE_NOISE_AMOUNT;
    note.params.snare.crack_amount = BR_DRUM_LINNRUM_SNARE_CRACK_AMOUNT;
    note.params.snare.amplitude_decay_time_ms = BR_DRUM_LINNRUM_SNARE_AMPLITUDE_DECAY_MS;
    
    note.params.clap.noise_amount = BR_DRUM_LINNRUM_CLAP_NOISE_AMOUNT;
    note.params.clap.comb_filter_delay_ms = BR_DRUM_LINNRUM_CLAP_COMB_DELAY_MS;
    note.params.clap.amplitude_decay_time_ms = BR_DRUM_LINNRUM_CLAP_AMPLITUDE_DECAY_MS;
    
    note.params.tom.base_frequency = BR_DRUM_LINNRUM_TOM_BASE_FREQ;
    note.params.tom.pitch_ratio = BR_DRUM_LINNRUM_TOM_PITCH_RATIO;
    note.params.tom.amplitude_decay_time_ms = BR_DRUM_LINNRUM_TOM_AMPLITUDE_DECAY_MS;
    
    note.params.cowbell.frequency_low = BR_DRUM_LINNRUM_COWBELL_FREQ_LOW;
    note.params.cowbell.frequency_high = BR_DRUM_LINNRUM_COWBELL_FREQ_HIGH;
    note.params.cowbell.bandpass_frequency = BR_DRUM_LINNRUM_COWBELL_BANDPASS_FREQ;
    note.params.cowbell.amplitude_decay_time_ms = BR_DRUM_LINNRUM_COWBELL_AMPLITUDE_DECAY_MS;
    
    // Map GM drum notes to LinnDrum sounds
    switch (midi_note) {
        case 35:  // Bass Drum 2 (alternative kick)
            note.type = BR_DRUM_LINNRUM_KICK_ALT;
            break;
            
        case 36:  // Bass Drum 1 (main kick)
            note.type = BR_DRUM_LINNRUM_KICK_MAIN;
            break;
            
        case 38:  // Acoustic Snare
            note.type = BR_DRUM_LINNRUM_SNARE;
            break;
            
        case 39:  // Hand Clap
            note.type = BR_DRUM_LINNRUM_CLAP;
            break;
            
        case 41:  // Low-Mid Tom
        case 43:  // Low Tom
        case 45:  // Mid Tom
        case 47:  // High-Mid Tom
        case 48:  // High Tom
            note.type = BR_DRUM_LINNRUM_TOM;
            // Adjust pitch based on tom position (higher notes = higher frequency)
            if (midi_note == 41) {
                note.params.tom.base_frequency = 80.0f;   // Floor tom
                note.params.tom.pitch_ratio = 1.2f;
            } else if (midi_note == 43) {
                note.params.tom.base_frequency = 100.0f;  // Low tom
                note.params.tom.pitch_ratio = 1.3f;
            } else if (midi_note == 45) {
                note.params.tom.base_frequency = 120.0f;  // Mid tom
                note.params.tom.pitch_ratio = 1.5f;
            } else if (midi_note == 47) {
                note.params.tom.base_frequency = 150.0f;  // High-mid tom
                note.params.tom.pitch_ratio = 1.7f;
            } else if (midi_note == 48) {
                note.params.tom.base_frequency = 180.0f;  // High tom
                note.params.tom.pitch_ratio = 2.0f;
            }
            break;
            
        case 56:  // Cowbell
            note.type = BR_DRUM_LINNRUM_COWBELL;
            break;
            
        default:
            note.type = BR_DRUM_LINNRUM_NONE;
            break;
    }
    
    return note;
}