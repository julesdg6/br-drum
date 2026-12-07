/**
 * BR-DRUM Filter - Fixed-Point Implementation
 * 
 * Simple one-pole lowpass and highpass filters
 * All coefficients in Q15 format
 * No floating-point in audio path (FM-1 constraint)
 * 
 * One-pole lowpass: y[n] = y[n-1] + alpha * (x[n] - y[n-1])
 * One-pole highpass: y[n] = x[n] - x[n-1] + beta * y[n-1]
 * 
 * Where alpha and beta are derived from cutoff frequency
 */

#include "filter.h"
#include <stdint.h>

/**
 * Initialize filter
 * 
 * @param filter Filter state to initialize
 * @param type Filter type (lowpass or highpass)
 */
void filter_init(filter_t *filter, filter_type_t type) {
    filter->type = type;
    filter->state = 0;
    filter->prev_input = 0;
    filter->cutoff = 0;
    filter->alpha = 0;
    filter->beta = 0;
}

/**
 * Set filter cutoff frequency
 * 
 * @param filter Filter state
 * @param cutoff Cutoff frequency in Hz
 * @param sample_rate Sample rate in Hz (e.g., 44100)
 * 
 * For one-pole filters:
 *   alpha = 1 - exp(-2π * fc / fs)
 *   beta = 1 - alpha
 * 
 * We approximate using fixed-point math:
 *   alpha ≈ (2π * fc / fs) * 32768, clamped to [0, 32767]
 * 
 * Note: This uses float for calculation but is only called during setup,
 * not in the audio ISR.
 */
void filter_set_cutoff(filter_t *filter, float cutoff, uint32_t sample_rate) {
    // Calculate alpha for lowpass
    // alpha = 1 - exp(-2π * fc / fs)
    // For small values: alpha ≈ 2π * fc / fs
    // We use a simple approximation that works well for audio
    
    float fc_ratio = cutoff / (float)sample_rate;
    float alpha_float = 2.0f * 3.14159265359f * fc_ratio;
    
    // Clamp to reasonable range
    if (alpha_float > 1.0f) alpha_float = 1.0f;
    if (alpha_float < 0.0001f) alpha_float = 0.0001f;
    
    // Convert to Q15
    filter->alpha = (int16_t)(alpha_float * 32768.0f);
    filter->beta = 32768 - filter->alpha;
    
    filter->cutoff = cutoff;
}

/**
 * Process one sample through filter
 * 
 * @param filter Filter state
 * @param input Input sample (Q15, -32768 to 32767)
 * @return Filtered output sample (Q15)
 * 
 * This is the main audio callback. Must be fast: simple integer arithmetic only.
 * 
 * Lowpass implementation:
 *   y[n] = y[n-1] + (alpha * (x[n] - y[n-1])) >> 15
 * 
 * Highpass implementation:
 *   y[n] = x[n] - x[n-1] + (beta * y[n-1]) >> 15
 */
int32_t filter_next(filter_t *filter, int32_t input) {
    int32_t output;
    
    switch (filter->type) {
        case FILTER_LOWPASS:
            // One-pole lowpass: y[n] = y[n-1] + alpha * (x[n] - y[n-1])
            {
                int32_t error = input - filter->state;
                int32_t delta = ((int32_t)filter->alpha * error) >> 15;
                filter->state += delta;
                
                // Clamp to Q15 range
                if (filter->state > 32767) filter->state = 32767;
                if (filter->state < -32768) filter->state = -32768;
                
                output = filter->state;
            }
            break;
            
        case FILTER_HIGHPASS:
            // One-pole highpass: y[n] = x[n] - x[n-1] + beta * y[n-1]
            {
                int32_t diff = input - filter->prev_input;
                int32_t feedback = ((int32_t)filter->beta * filter->state) >> 15;
                output = diff + feedback;
                
                // Clamp to Q15 range
                if (output > 32767) output = 32767;
                if (output < -32768) output = -32768;
                
                // Update state for next iteration
                filter->state = output;
                filter->prev_input = input;
            }
            break;
            
        default:
            output = input;
            break;
    }
    
    return output;
}

/**
 * Reset filter state
 * 
 * @param filter Filter state
 * 
 * Clears all internal state (useful for re-triggering)
 */
void filter_reset(filter_t *filter) {
    filter->state = 0;
    filter->prev_input = 0;
}

/**
 * Get current filter state (output)
 * 
 * @param filter Filter state (const)
 * @return Current state (previous output)
 */
int32_t filter_get_state(const filter_t *filter) {
    return filter->state;
}

/**
 * Set filter Q factor (for future SVF implementation)
 * 
 * @param filter Filter state
 * @param q Q factor (1.0 = Butterworth, higher = more resonance)
 * 
 * Note: Currently ignored for one-pole filters, but reserved for
 * future state-variable filter implementation.
 */
void filter_set_q(filter_t *filter, float q) {
    (void)filter;  // Unused for now
    (void)q;       // Unused for now
}