/**
 * BR-DRUM ADSR Envelope Generator - Fixed-Point API
 * 
 * All levels in Q15 format (0 to 32767)
 * No floating-point in audio path (FM-1 constraint)
 */

#ifndef ENVELOPE_H
#define ENVELOPE_H

#include <stdint.h>

/**
 * Envelope stages
 */
typedef enum {
    ENV_IDLE = 0,      ///< Idle, level = 0
    ENV_ATTACK = 1,    ///< Rising to peak
    ENV_DECAY = 2,     ///< Falling to sustain level
    ENV_SUSTAIN = 3,   ///< Held at sustain level
    ENV_RELEASE = 4    ///< Falling to zero
} envelope_stage_t;

/**
 * ADSR envelope state
 * 
 * All rates are in Q16 format (value << 16) for precision
 * Levels are Q15 (0 to 32767)
 */
typedef struct {
    envelope_stage_t stage;     ///< Current stage
    int16_t level;              ///< Current level (Q15)
    
    // Parameters (set by envelope_set_adsr)
    int32_t attack_rate;        ///< Attack rate (Q16)
    int32_t decay_rate;         ///< Decay rate (Q16)
    int32_t release_rate;       ///< Release rate (Q16)
    int16_t sustain_level;      ///< Sustain level (Q15)
    
    // Time parameters (for rate calculation)
    float attack_time;          ///< Attack time in seconds
    float decay_time;           ///< Decay time in seconds
    float release_time;         ///< Release time in seconds
    
    // Runtime state
    uint32_t sample_rate;       ///< Sample rate (Hz)
    uint32_t sample_counter;    ///< Samples elapsed in current stage
} envelope_t;

/**
 * Initialize envelope to idle state
 * 
 * @param env Envelope state to initialize
 */
void envelope_init(envelope_t *env);

/**
 * Set ADSR parameters
 * 
 * @param env Envelope state
 * @param attack_time Attack time in seconds (time from 0 to peak)
 * @param decay_time Decay time in seconds (time from peak to sustain)
 * @param sustain_level Sustain level (0.0 to 1.0, converted to Q15 internally)
 * @param release_time Release time in seconds (time from sustain to 0)
 * 
 * Note: This stores times for later calculation. Rates are computed
 * when trigger() is called with a sample rate.
 */
void envelope_set_adsr(envelope_t *env, float attack_time, float decay_time,
                       float sustain_level, float release_time);

/**
 * Set sample rate (must be called before triggering envelope)
 * 
 * @param env Envelope state
 * @param sample_rate Sample rate in Hz (e.g., 44100)
 */
void envelope_set_sample_rate(envelope_t *env, uint32_t sample_rate);

/**
 * Trigger envelope (gate on)
 * 
 * @param env Envelope state
 * @param sample_rate Sample rate in Hz (can be 0 if previously set)
 * 
 * Starts attack phase from current level (usually 0)
 */
void envelope_trigger(envelope_t *env, uint32_t sample_rate);

/**
 * Release envelope (gate off)
 * 
 * @param env Envelope state
 * @param sample_rate Sample rate in Hz (can be 0 if previously set)
 * 
 * Starts release phase from current level
 */
void envelope_release(envelope_t *env, uint32_t sample_rate);

/**
 * Gate on - trigger envelope (convenience wrapper)
 */
void envelope_gate_on(envelope_t *env, uint32_t sample_rate);

/**
 * Gate off - release envelope (convenience wrapper)
 */
void envelope_gate_off(envelope_t *env, uint32_t sample_rate);

/**
 * Generate next envelope level
 * 
 * @param env Envelope state
 * @return Q15 envelope level (0 to 32767)
 * 
 * This is the main audio callback. Must be fast: simple integer arithmetic only.
 * Called once per sample in the audio ISR.
 */
int16_t envelope_next(envelope_t *env);

/**
 * Get current envelope stage
 * 
 * @param env Envelope state (const)
 * @return Current stage
 */
envelope_stage_t envelope_get_stage(const envelope_t *env);

/**
 * Get current envelope level
 * 
 * @param env Envelope state (const)
 * @return Current level (Q15)
 */
int16_t envelope_get_level(const envelope_t *env);

#endif // ENVELOPE_H