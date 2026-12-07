/**
 * BR-DRUM Filter - Fixed-Point API
 * 
 * One-pole lowpass and highpass filters
 * All coefficients in Q15 format
 * No floating-point in audio path (FM-1 constraint)
 */

#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>

/**
 * Filter types
 */
typedef enum {
    FILTER_LOWPASS = 0,   ///< One-pole lowpass (attenuates highs)
    FILTER_HIGHPASS = 1   ///< One-pole highpass (attenuates lows)
} filter_type_t;

/**
 * Filter state
 * 
 * All coefficients and state in Q15 format
 * For one-pole filters:
 *   alpha = 1 - exp(-2π * fc / fs)  [lowpass coefficient]
 *   beta = 1 - alpha                 [highpass feedback]
 */
typedef struct {
    filter_type_t type;     ///< Filter type
    int32_t state;          ///< Current state (previous output)
    int32_t prev_input;     ///< Previous input (for highpass)
    
    float cutoff;           ///< Cutoff frequency (Hz, for reference)
    int16_t alpha;          ///< Lowpass coefficient (Q15)
    int16_t beta;           ///< Highpass feedback (Q15)
} filter_t;

/**
 * Initialize filter
 * 
 * @param filter Filter state to initialize
 * @param type Filter type (lowpass or highpass)
 */
void filter_init(filter_t *filter, filter_type_t type);

/**
 * Set filter cutoff frequency
 * 
 * @param filter Filter state
 * @param cutoff Cutoff frequency in Hz (e.g., 1000.0 for 1kHz)
 * @param sample_rate Sample rate in Hz (e.g., 44100)
 * 
 * Note: This uses float for calculation but is only called during setup,
 * not in the audio ISR. The resulting coefficients are pure integer.
 */
void filter_set_cutoff(filter_t *filter, float cutoff, uint32_t sample_rate);

/**
 * Process one sample through filter
 * 
 * @param filter Filter state
 * @param input Input sample (Q15, -32768 to 32767)
 * @return Filtered output sample (Q15)
 * 
 * This is the main audio callback. Must be fast: simple integer arithmetic only.
 * Called once per sample in the audio ISR.
 */
int32_t filter_next(filter_t *filter, int32_t input);

/**
 * Reset filter state
 * 
 * @param filter Filter state
 * 
 * Clears all internal state (useful for re-triggering)
 */
void filter_reset(filter_t *filter);

/**
 * Get current filter state (output)
 * 
 * @param filter Filter state (const)
 * @return Current state (previous output)
 */
int32_t filter_get_state(const filter_t *filter);

/**
 * Set filter Q factor (for future SVF implementation)
 * 
 * @param filter Filter state
 * @param q Q factor (1.0 = Butterworth, higher = more resonance)
 * 
 * Note: Currently ignored for one-pole filters, but reserved for
 * future state-variable filter implementation.
 */
void filter_set_q(filter_t *filter, float q);

#endif // FILTER_H