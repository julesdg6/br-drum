/**
 * BR-DRUM Oscillator - Fixed-Point API
 * 
 * All oscillators use 32-bit phase accumulator with Q15 output
 * No floating-point in audio path (FM-1 constraint)
 */

#ifndef OSCILLATOR_H
#define OSCILLATOR_H

#include <stdint.h>

/**
 * Oscillator waveform types
 */
typedef enum {
    OSC_SINE = 0,      ///< Sine wave (smooth, musical)
    OSC_SQUARE = 1,    ///< Square wave (hollow, reedy)
    OSC_SAWTOOTH = 2,  ///< Sawtooth wave (bright, rich)
    OSC_TRIANGLE = 3   ///< Triangle wave (softer than saw)
} oscillator_waveform_t;

/**
 * Oscillator state
 * 
 * Phase accumulator: 32-bit unsigned integer that wraps at 2^32
 * Phase increment: determines frequency (inc = f * 2^32 / sample_rate)
 * Waveform: which shape to generate
 */
typedef struct {
    uint32_t phase;              ///< Current phase (0 to 2^32-1)
    uint32_t phase_increment;    ///< Phase step per sample
    oscillator_waveform_t waveform;  ///< Waveform type
} oscillator_t;

/**
 * Initialize oscillator
 * 
 * @param osc Oscillator state to initialize
 * @param waveform Waveform type (sine, square, saw, triangle)
 */
void oscillator_init(oscillator_t *osc, oscillator_waveform_t waveform);

/**
 * Set oscillator frequency
 * 
 * @param osc Oscillator state
 * @param frequency Frequency in Hz (e.g., 440.0 for A4)
 * @param sample_rate Sample rate in Hz (e.g., 44100)
 * 
 * Note: This uses float for calculation but is only called during setup,
 * not in the audio ISR. The resulting phase_increment is pure integer.
 */
void oscillator_set_frequency(oscillator_t *osc, float frequency, uint32_t sample_rate);

/**
 * Generate next sample
 * 
 * @param osc Oscillator state
 * @return Q15 sample value (-32768 to 32767)
 * 
 * This is the main audio callback. Must be fast and deterministic.
 * Phase advances by phase_increment each call.
 */
int16_t oscillator_next(oscillator_t *osc);

/**
 * Set phase directly (for synchronization)
 * 
 * @param osc Oscillator state
 * @param phase New phase value (0 to 2^32-1)
 */
void oscillator_set_phase(oscillator_t *osc, uint32_t phase);

/**
 * Get current phase
 * 
 * @param osc Oscillator state (const)
 * @return Current phase value
 */
uint32_t oscillator_get_phase(const oscillator_t *osc);

#endif // OSCILLATOR_H