/**
 * BR-DRUM Analogue Drum - 808-style Kick Drum
 * 
 * Classic TR-808 kick drum synthesis using sine wave with pitch envelope.
 * Optimized for embedded platforms (no dynamic allocation).
 */

#ifndef BR_DRUM_ANALOGUE_KICK_H
#define BR_DRUM_ANALOGUE_KICK_H

#include <stdint.h>

/**
 * 808 Kick Drum State
 * 
 * Contains all parameters for one kick drum voice.
 * Uses Q15 fixed-point arithmetic throughout.
 */
typedef struct {
    // Oscillator state
    uint32_t phase;                 ///< Phase accumulator (0 to 2^32-1)
    uint32_t phase_increment;       ///< Phase increment per sample
    
    // Pitch envelope state
    uint32_t pitch_counter;         ///< Counter for pitch envelope timing
    int32_t current_pitch_increment; ///< Current pitch increment (frequency)
    
    // Amplitude envelope state
    int16_t amplitude_level;        ///< Current amplitude (Q15)
    int16_t amplitude_increment;    ///< Amplitude increment per sample (Q15)
    
    // Envelope control
    int active;                     ///< Voice is active
    int envelope_stage;             ///< 0=attack, 1=decay, 2=off
    uint32_t sample_counter;        ///< Samples since trigger
} br_drum_808_kick_t;

/**
 * 808 Kick Drum Parameters
 * 
 * These control the characteristic TR-808 kick sound.
 */
typedef struct {
    float start_frequency;          ///< Starting frequency (Hz) - typically 50-70 Hz
    float end_frequency;            ///< Ending frequency (Hz) - typically 35-45 Hz
    float pitch_decay_time_ms;      ///< Pitch envelope decay time (ms) - typically 30-80 ms
    float amplitude_decay_time_ms;  ///< Amplitude envelope decay (ms) - typically 300-600 ms
    float click_amount;             ///< Click/transient amount (0.0-1.0)
} br_drum_808_kick_params_t;

/**
 * Default 808 kick parameters (classic TR-808 sound)
 */
#define BR_DRUM_808_KICK_START_FREQ 60.0f
#define BR_DRUM_808_KICK_END_FREQ 40.0f
#define BR_DRUM_808_KICK_PITCH_DECAY_MS 50.0f
#define BR_DRUM_808_KICK_AMPLITUDE_DECAY_MS 400.0f
#define BR_DRUM_808_KICK_CLICK_AMOUNT 0.3f

/**
 * Initialize 808 kick drum
 * 
 * @param kick Kick drum state to initialize
 * @param params Parameters for kick sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_808_kick_init(br_drum_808_kick_t* kick, 
                           const br_drum_808_kick_params_t* params,
                           uint32_t sample_rate);

/**
 * Trigger the kick drum
 * 
 * Starts the envelope and resets oscillators.
 * 
 * @param kick Kick drum state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_808_kick_trigger(br_drum_808_kick_t* kick, 
                              float velocity,
                              uint32_t sample_rate);

/**
 * Generate one sample of the kick drum
 * 
 * @param kick Kick drum state
 * @return Output sample in Q15 format
 * 
 * This is the main audio callback. Must be fast and deterministic.
 */
int16_t br_drum_808_kick_next(br_drum_808_kick_t* kick);

/**
 * Check if kick drum is still active
 * 
 * @param kick Kick drum state
 * @return 1 if active, 0 if finished
 */
int br_drum_808_kick_is_active(const br_drum_808_kick_t* kick);

/**
 * Calculate phase increment from frequency
 * 
 * @param frequency Frequency in Hz
 * @param sample_rate Sample rate in Hz
 * @return Phase increment value
 */
uint32_t br_drum_808_kick_calc_freq_inc(float frequency, uint32_t sample_rate);

#endif // BR_DRUM_ANALOGUE_KICK_H