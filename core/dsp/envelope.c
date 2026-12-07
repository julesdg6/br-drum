/**
 * BR-DRUM ADSR Envelope Generator - Fixed-Point Implementation
 * 
 * All levels and rates in Q15 format
 * Time calculations use sample counts (no float in audio path)
 * 
 * Stages: Attack -> Decay -> Sustain (held) -> Release
 */

#include "envelope.h"
#include <stdint.h>

/**
 * Initialize envelope to idle state
 */
void envelope_init(envelope_t *env) {
    env->stage = ENV_IDLE;
    env->level = 0;
    env->attack_rate = 0;
    env->decay_rate = 0;
    env->release_rate = 0;
    env->sustain_level = 0;
    env->sample_counter = 0;
}

/**
 * Set ADSR parameters
 * 
 * @param env Envelope state
 * @param attack_time Attack time in seconds (0 to infinity)
 * @param decay_time Decay time in seconds
 * @param sustain_level Sustain level (0.0 to 1.0, converted to Q15)
 * @param release_time Release time in seconds
 * 
 * Rates are calculated as: level_change_per_sample = target_level / time_samples
 * We use integer math: rate = (level << 16) / time_samples
 */
void envelope_set_adsr(envelope_t *env, float attack_time, float decay_time,
                       float sustain_level, float release_time) {
    // Convert sustain level to Q15
    env->sustain_level = (int16_t)(sustain_level * 32768.0f);
    
    // Store times for later calculation when sample_rate is known
    env->attack_time = attack_time;
    env->decay_time = decay_time;
    env->release_time = release_time;
}

/**
 * Set sample rate (must be called before triggering envelope)
 */
void envelope_set_sample_rate(envelope_t *env, uint32_t sample_rate) {
    env->sample_rate = sample_rate;
}

/**
 * Trigger envelope (gate on)
 * 
 * @param env Envelope state
 * @param sample_rate Sample rate in Hz (can be 0 if previously set)
 * 
 * Starts attack phase from current level
 */
void envelope_trigger(envelope_t *env, uint32_t sample_rate) {
    if (sample_rate > 0) {
        envelope_set_sample_rate(env, sample_rate);
    }
    
    // Calculate rates based on sample rate
    // attack_rate = (32767 << 16) / (attack_time * sample_rate)
    // We use 64-bit intermediate to avoid overflow
    
    uint32_t attack_samples = (uint32_t)(env->attack_time * (float)sample_rate);
    uint32_t decay_samples = (uint32_t)(env->decay_time * (float)sample_rate);
    uint32_t release_samples = (uint32_t)(env->release_time * (float)sample_rate);
    
    // Prevent division by zero
    if (attack_samples == 0) attack_samples = 1;
    if (decay_samples == 0) decay_samples = 1;
    if (release_samples == 0) release_samples = 1;
    
    // Calculate rates in Q16 format
    // attack_rate = (32767 << 16) / attack_samples
    // This gives us the increment per sample in Q16 format
    env->attack_rate = (int32_t)(((int64_t)32767 << 16) / attack_samples);
    env->decay_rate = (int32_t)(((int64_t)(32767 - env->sustain_level) << 16) / decay_samples);
    env->release_rate = (int32_t)(((int64_t)env->level << 16) / release_samples);
    
    // Start attack
    env->stage = ENV_ATTACK;
    env->sample_counter = 0;
}

/**
 * Release envelope (gate off)
 * 
 * @param env Envelope state
 * @param sample_rate Sample rate in Hz (can be 0 if previously set)
 * 
 * Starts release phase from current level
 */
void envelope_release(envelope_t *env, uint32_t sample_rate) {
    if (sample_rate > 0) {
        envelope_set_sample_rate(env, sample_rate);
    }
    
    // Calculate release rate based on current level
    uint32_t release_samples = (uint32_t)(env->release_time * (float)sample_rate);
    if (release_samples == 0) release_samples = 1;
    
    env->release_rate = (int32_t)(((int64_t)env->level << 16) / release_samples);
    
    env->stage = ENV_RELEASE;
    env->sample_counter = 0;
}

/**
 * Gate on - trigger envelope
 */
void envelope_gate_on(envelope_t *env, uint32_t sample_rate) {
    envelope_trigger(env, sample_rate);
}

/**
 * Gate off - release envelope
 */
void envelope_gate_off(envelope_t *env, uint32_t sample_rate) {
    envelope_release(env, sample_rate);
}

/**
 * Generate next envelope level
 * 
 * @param env Envelope state
 * @return Q15 envelope level (0 to 32767)
 * 
 * This is called per-sample in the audio ISR.
 * Must be fast: simple integer arithmetic only.
 */
int16_t envelope_next(envelope_t *env) {
    switch (env->stage) {
        case ENV_ATTACK:
            // Increase toward peak with rounding, using int32 to prevent overflow
            int32_t attack_step = (env->attack_rate + 32767) >> 16;
            int32_t new_level = (int32_t)env->level + attack_step;
            if (new_level >= 32767) {
                env->level = 32767;
                env->stage = ENV_DECAY;
            } else {
                env->level = (int16_t)new_level;
            }
            break;
            
        case ENV_DECAY:
            // Decrease toward sustain level with rounding
            // Ensure we always decrease by at least 1 to guarantee monotonic decrease
            int32_t decay_step = ((env->decay_rate + 32767) >> 16);
            if (decay_step < 1) decay_step = 1;
            new_level = (int32_t)env->level - decay_step;
            if (new_level <= (int32_t)env->sustain_level) {
                env->level = env->sustain_level;
                env->stage = ENV_SUSTAIN;
            } else {
                env->level = (int16_t)new_level;
            }
            break;
            
        case ENV_SUSTAIN:
            // Hold at sustain level (no change)
            break;
            
        case ENV_RELEASE:
            // Decrease toward zero with rounding
            int32_t release_step = ((env->release_rate + 32767) >> 16);
            if (release_step < 1) release_step = 1;
            new_level = (int32_t)env->level - release_step;
            if (new_level <= 0) {
                env->level = 0;
                env->stage = ENV_IDLE;
            } else {
                env->level = (int16_t)new_level;
            }
            break;
            
        case ENV_IDLE:
        default:
            // Stay at zero
            env->level = 0;
            break;
    }
    
    env->sample_counter++;
    return env->level;
}

/**
 * Get current envelope stage
 */
envelope_stage_t envelope_get_stage(const envelope_t *env) {
    return env->stage;
}

/**
 * Get current envelope level
 */
int16_t envelope_get_level(const envelope_t *env) {
    return env->level;
}