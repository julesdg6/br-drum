/**
 * BR-DRUM TR-909 Drums - Classic Roland TR-909 Synthesis
 * 
 * Implements TR-909 style drums: kick, snare, hi-hat, toms, clap
 * Uses fixed-point Q15 arithmetic throughout (no FPU on FM-1)
 * No dynamic allocation in audio processing path
 */

#ifndef BR_DRUM_TR909_H
#define BR_DRUM_TR909_H

#include <stdint.h>

// ============================================================================
// TR-909 Kick Drum
// ============================================================================

/**
 * TR-909 Kick Drum State
 * 
 * Sine wave with pitch envelope (60Hz → 45Hz), punchy attack, ~400ms decay
 */
typedef struct {
    // Oscillator state
    uint32_t phase;                   ///< Phase accumulator (0 to 2^32-1)
    uint32_t phase_increment;         ///< Phase increment per sample
    
    // Pitch envelope state
    uint32_t pitch_counter;           ///< Counter for pitch envelope timing
    int32_t current_pitch_increment;  ///< Current pitch increment (frequency)
    
    // Amplitude envelope state
    int16_t amplitude_level;          ///< Current amplitude (Q15)
    int16_t amplitude_increment;      ///< Amplitude increment per sample (Q15)
    
    // Punch transient state
    uint32_t punch_counter;           ///< Counter for punch transient
    int16_t punch_level;              ///< Current punch level (Q15)
    
    // Envelope control
    int active;                       ///< Voice is active
    int envelope_stage;               ///< 0=attack, 1=decay, 2=off
    uint32_t sample_counter;          ///< Samples since trigger
} br_drum_tr909_kick_t;

/**
 * TR-909 Kick Drum Parameters
 */
typedef struct {
    float start_frequency;            ///< Starting frequency (Hz) - typically 60 Hz
    float end_frequency;              ///< Ending frequency (Hz) - typically 45 Hz
    float pitch_decay_time_ms;        ///< Pitch envelope decay time (ms) - typically 50 ms
    float amplitude_decay_time_ms;    ///< Amplitude envelope decay (ms) - typically 400 ms
    float punch_amount;               ///< Punch/transient amount (0.0-1.0) - typically 0.3-0.5
} br_drum_tr909_kick_params_t;

/**
 * Initialize TR-909 kick drum
 */
void br_drum_tr909_kick_init(br_drum_tr909_kick_t* kick, 
                             const br_drum_tr909_kick_params_t* params,
                             uint32_t sample_rate);

/**
 * Trigger the TR-909 kick drum
 */
void br_drum_tr909_kick_trigger(br_drum_tr909_kick_t* kick, 
                                float velocity,
                                uint32_t sample_rate);

/**
 * Generate one sample of the TR-909 kick drum
 */
int16_t br_drum_tr909_kick_next(br_drum_tr909_kick_t* kick);

/**
 * Check if TR-909 kick is still active
 */
int br_drum_tr909_kick_is_active(const br_drum_tr909_kick_t* kick);

// ============================================================================
// TR-909 Snare Drum
// ============================================================================

/**
 * TR-909 Snare Drum State
 * 
 * Noise + tone mixture, bandpass filtered, sharp attack
 */
typedef struct {
    // Tone oscillator state
    uint32_t tone_phase;              ///< Phase accumulator for tone
    uint32_t tone_phase_increment;    ///< Phase increment for tone
    
    // Noise generator state
    uint32_t noise_state;             ///< LFSR state for noise generation
    
    // Filter state (bandpass)
    int32_t filter_state1;            ///< Bandpass filter state 1
    int32_t filter_state2;            ///< Bandpass filter state 2
    int32_t prev_input;               ///< Previous input (for highpass)
    
    // Amplitude envelope state
    int16_t amplitude_level;          ///< Current amplitude (Q15)
    int16_t amplitude_increment;      ///< Amplitude increment per sample (Q15)
    
    // Envelope control
    int active;                       ///< Voice is active
    uint32_t sample_counter;          ///< Samples since trigger
} br_drum_tr909_snare_t;

/**
 * TR-909 Snare Drum Parameters
 */
typedef struct {
    float tone_frequency;             ///< Tone frequency (Hz) - typically 180 Hz
    float noise_bandwidth;            ///< Noise bandwidth (Hz) - typically 2000 Hz
    float amplitude_decay_time_ms;    ///< Amplitude envelope decay (ms) - typically 200 ms
    float tone_noise_mix;             ///< Tone/noise mix (0.0-1.0) - typically 0.5
} br_drum_tr909_snare_params_t;

/**
 * Initialize TR-909 snare drum
 */
void br_drum_tr909_snare_init(br_drum_tr909_snare_t* snare, 
                              const br_drum_tr909_snare_params_t* params,
                              uint32_t sample_rate);

/**
 * Trigger the TR-909 snare drum
 */
void br_drum_tr909_snare_trigger(br_drum_tr909_snare_t* snare, 
                                 float velocity,
                                 uint32_t sample_rate);

/**
 * Generate one sample of the TR-909 snare drum
 */
int16_t br_drum_tr909_snare_next(br_drum_tr909_snare_t* snare);

/**
 * Check if TR-909 snare is still active
 */
int br_drum_tr909_snare_is_active(const br_drum_tr909_snare_t* snare);

// ============================================================================
// TR-909 Hi-Hat
// ============================================================================

/**
 * TR-909 Hi-Hat State
 * 
 * High-passed noise, short decay for closed, longer for open
 */
typedef struct {
    // Noise generator state
    uint32_t noise_state;             ///< LFSR state for noise generation
    
    // Filter state (highpass)
    int32_t filter_state;             ///< Highpass filter state
    int32_t prev_input;               ///< Previous input (for highpass)
    
    // Amplitude envelope state
    int16_t amplitude_level;          ///< Current amplitude (Q15)
    int16_t amplitude_increment;      ///< Amplitude increment per sample (Q15)
    
    // Envelope control
    int active;                       ///< Voice is active
    int is_open;                      ///< 1 for open hat, 0 for closed hat
    uint32_t sample_counter;          ///< Samples since trigger
} br_drum_tr909_hi_hat_t;

/**
 * TR-909 Hi-Hat Parameters
 */
typedef struct {
    float noise_bandwidth;            ///< Noise bandwidth (Hz) - typically 8000 Hz
    float amplitude_decay_time_ms;    ///< Amplitude envelope decay (ms) - 50ms closed, 400ms open
    int is_open;                      ///< 1 for open hat, 0 for closed hat
} br_drum_tr909_hi_hat_params_t;

/**
 * Initialize TR-909 hi-hat
 */
void br_drum_tr909_hi_hat_init(br_drum_tr909_hi_hat_t* hi_hat, 
                               const br_drum_tr909_hi_hat_params_t* params,
                               uint32_t sample_rate);

/**
 * Trigger the TR-909 hi-hat
 */
void br_drum_tr909_hi_hat_trigger(br_drum_tr909_hi_hat_t* hi_hat, 
                                  float velocity,
                                  uint32_t sample_rate);

/**
 * Generate one sample of the TR-909 hi-hat
 */
int16_t br_drum_tr909_hi_hat_next(br_drum_tr909_hi_hat_t* hi_hat);

/**
 * Check if TR-909 hi-hat is still active
 */
int br_drum_tr909_hi_hat_is_active(const br_drum_tr909_hi_hat_t* hi_hat);

// ============================================================================
// TR-909 Tom
// ============================================================================

/**
 * TR-909 Tom State
 * 
 * Sine with pitch envelope, different frequencies per tom
 */
typedef struct {
    // Oscillator state
    uint32_t phase;                   ///< Phase accumulator (0 to 2^32-1)
    uint32_t phase_increment;         ///< Phase increment per sample
    
    // Pitch envelope state
    uint32_t pitch_counter;           ///< Counter for pitch envelope timing
    int32_t current_pitch_increment;  ///< Current pitch increment (frequency)
    
    // Amplitude envelope state
    int16_t amplitude_level;          ///< Current amplitude (Q15)
    int16_t amplitude_increment;      ///< Amplitude increment per sample (Q15)
    
    // Envelope control
    int active;                       ///< Voice is active
    int envelope_stage;               ///< 0=attack, 1=decay, 2=off
    uint32_t sample_counter;          ///< Samples since trigger
} br_drum_tr909_tom_t;

/**
 * TR-909 Tom Parameters
 */
typedef struct {
    float base_frequency;             ///< Base frequency (Hz) - varies per tom
    float frequency_ratio;            ///< End frequency ratio (0.0-1.0) - typically 0.5
    float pitch_decay_time_ms;        ///< Pitch envelope decay time (ms) - typically 80 ms
    float amplitude_decay_time_ms;    ///< Amplitude envelope decay (ms) - typically 300 ms
} br_drum_tr909_tom_params_t;

/**
 * Initialize TR-909 tom
 */
void br_drum_tr909_tom_init(br_drum_tr909_tom_t* tom, 
                            const br_drum_tr909_tom_params_t* params,
                            uint32_t sample_rate);

/**
 * Trigger the TR-909 tom
 */
void br_drum_tr909_tom_trigger(br_drum_tr909_tom_t* tom, 
                               float velocity,
                               uint32_t sample_rate);

/**
 * Generate one sample of the TR-909 tom
 */
int16_t br_drum_tr909_tom_next(br_drum_tr909_tom_t* tom);

/**
 * Check if TR-909 tom is still active
 */
int br_drum_tr909_tom_is_active(const br_drum_tr909_tom_t* tom);

// ============================================================================
// TR-909 Clap
// ============================================================================

/**
 * TR-909 Clap State
 * 
 * Multiple noise bursts with reverb-like tail
 */
typedef struct {
    // Noise generator state
    uint32_t noise_state;             ///< LFSR state for noise generation
    
    // Burst envelope state
    uint32_t burst_counter;           ///< Counter for current burst
    int current_burst;                ///< Current burst number (0 to num_bursts-1)
    
    // Reverb-like tail state (simple delay line)
    int16_t delay_buffer[8];          ///< Small delay buffer for reverb effect
    uint32_t delay_index;             ///< Current index in delay buffer
    
    // Amplitude envelope state
    int16_t amplitude_level;          ///< Current amplitude (Q15)
    int16_t amplitude_increment;      ///< Amplitude increment per sample (Q15)
    
    // Envelope control
    int active;                       ///< Voice is active
    uint32_t sample_counter;          ///< Samples since trigger
} br_drum_tr909_clap_t;

/**
 * TR-909 Clap Parameters
 */
typedef struct {
    float noise_bandwidth;            ///< Noise bandwidth (Hz) - typically 3000 Hz
    int num_bursts;                   ///< Number of bursts - typically 3
    float burst_spacing_ms;           ///< Spacing between bursts (ms) - typically 10 ms
    float amplitude_decay_time_ms;    ///< Amplitude envelope decay (ms) - typically 300 ms
    float reverb_amount;              ///< Reverb amount (0.0-1.0) - typically 0.2-0.4
} br_drum_tr909_clap_params_t;

/**
 * Initialize TR-909 clap
 */
void br_drum_tr909_clap_init(br_drum_tr909_clap_t* clap, 
                             const br_drum_tr909_clap_params_t* params,
                             uint32_t sample_rate);

/**
 * Trigger the TR-909 clap
 */
void br_drum_tr909_clap_trigger(br_drum_tr909_clap_t* clap, 
                                float velocity,
                                uint32_t sample_rate);

/**
 * Generate one sample of the TR-909 clap
 */
int16_t br_drum_tr909_clap_next(br_drum_tr909_clap_t* clap);

/**
 * Check if TR-909 clap is still active
 */
int br_drum_tr909_clap_is_active(const br_drum_tr909_clap_t* clap);

// ============================================================================
// GM Drum Note Mapping for TR-909
// ============================================================================

/**
 * Get TR-909 drum parameters for a GM note
 * 
 * GM Drum Mapping:
 * - Note 36: Bass Drum 1 (kick)
 * - Note 38: Acoustic Snare (snare)
 * - Note 42: Closed Hi-Hat
 * - Note 46: Open Hi-Hat
 * - Note 39: Hand Clap
 * - Notes 45, 43, 47, 41, 48, 50: Toms (low to high)
 */
typedef struct {
    int drum_type;                    ///< 0=kick, 1=snare, 2=hi-hat, 3=tom, 4=clap
    float base_frequency;             ///< Base frequency for toms (Hz)
    int is_open;                      ///< 1 for open hi-hat, 0 for closed
} br_drum_tr909_note_mapping_t;

/**
 * Map GM note to TR-909 drum type and parameters
 */
br_drum_tr909_note_mapping_t br_drum_tr909_map_gm_note(int note);

#endif // BR_DRUM_TR909_H