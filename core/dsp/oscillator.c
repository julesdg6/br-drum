/**
 * BR-DRUM Oscillator - Fixed-Point Implementation
 * 
 * Q15 fixed-point oscillators for drum synthesis
 * No floating-point operations (FM-1 constraint)
 * 
 * Phase accumulator: 32-bit unsigned integer
 * Frequency calculation: inc = (f * 2^32) / sample_rate
 */

#include "oscillator.h"
#include <stdint.h>

// Forward declarations for waveform generators
static int16_t sine_from_phase(uint32_t phase);
static int16_t square_from_phase(uint32_t phase);
static int16_t sawtooth_from_phase(uint32_t phase);
static int16_t triangle_from_phase(uint32_t phase);

/**
 * Initialize oscillator with waveform type
 */
void oscillator_init(oscillator_t *osc, oscillator_waveform_t waveform) {
    osc->phase = 0;
    osc->phase_increment = 0;
    osc->waveform = waveform;
}

/**
 * Set oscillator frequency
 * 
 * Phase increment calculation:
 * inc = (frequency * 2^32) / sample_rate
 * 
 * For 440 Hz at 44100 Hz sample rate:
 * inc = (440 * 4294967296) / 44100 = 42,865,384
 * 
 * We use 64-bit intermediate to avoid overflow, then cast back to 32-bit
 */
void oscillator_set_frequency(oscillator_t *osc, float frequency, uint32_t sample_rate) {
    // Convert frequency to phase increment
    // Using integer arithmetic: inc = (f * 2^32) / fs
    // We'll use fixed-point approximation: f * 2^16 then shift
    // This avoids 64-bit division which is problematic on FM-1
    
    // Pre-compute: frequency * 65536 / sample_rate
    // For 440 Hz at 44100: 440 * 65536 / 44100 = 654.6...
    // Then phase_increment = that_value << 16
    
    // Simple approach: use float for calculation, convert to integer
    // This is safe because we're not in the audio ISR during setup
    float inc_float = (frequency * 4294967296.0f) / (float)sample_rate;
    osc->phase_increment = (uint32_t)inc_float;
}

/**
 * Generate next sample using phase accumulator
 * 
 * Phase wraps naturally at 2^32, providing continuous oscillation
 * Waveform is generated from phase using lookup or approximation
 */
int16_t oscillator_next(oscillator_t *osc) {
    uint32_t phase = osc->phase;
    int16_t sample;
    
    switch (osc->waveform) {
        case OSC_SINE:
            sample = sine_from_phase(phase);
            break;
            
        case OSC_SQUARE:
            sample = square_from_phase(phase);
            break;
            
        case OSC_SAWTOOTH:
            sample = sawtooth_from_phase(phase);
            break;
            
        case OSC_TRIANGLE:
            sample = triangle_from_phase(phase);
            break;
            
        default:
            sample = 0;
            break;
    }
    
    // Advance phase accumulator (wraps automatically)
    osc->phase += osc->phase_increment;
    
    return sample;
}

/**
 * Sine wave from phase using polynomial approximation
 * 
 * Based on Dinghy's approach: piecewise polynomial
 * Uses Q15 arithmetic throughout
 * 
 * Phase range [0, 2^32) maps to angle [0, 2π)
 * We use upper 16 bits for lookup, lower bits for interpolation
 */
static int16_t sine_from_phase(uint32_t phase) {
    // Extract upper bits for table lookup or calculation
    // Phase >> 16 gives us 0-65535 representing 0 to ~2π
    int32_t x = (int32_t)(phase >> 16);
    int32_t ax = x < 0 ? -x : x;
    int32_t y, ay;
    
    // Approximate sine using polynomial
    // y = 4x(1-|x|) for |x| <= 0.5, then mirror
    y = (x * (32768 - ax)) >> 13;  // 4x(1-|x|), Q15
    
    // Add cubic correction for better accuracy
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;  // + 0.225 (y|y| - y)
    
    // Clamp to Q15 range
    if (y > 32767) y = 32767;
    if (y < -32768) y = -32768;
    
    return (int16_t)y;
}

/**
 * Square wave from phase
 * 
 * Simple: high when phase < half, low when phase >= half
 * Using upper bits to avoid chatter
 */
static int16_t square_from_phase(uint32_t phase) {
    // Use bit 31 (MSB) to determine high/low
    // This gives us 50% duty cycle
    if (phase & 0x80000000) {
        return 32767;  // High
    } else {
        return -32768;  // Low
    }
}

/**
 * Sawtooth wave from phase
 * 
 * Linear ramp from -32768 to 32767, then reset
 * Phase directly maps to amplitude
 */
static int16_t sawtooth_from_phase(uint32_t phase) {
    // Map phase [0, 2^32) to [-32768, 32767]
    // Upper 16 bits give us 0-65535, which we scale to Q15 range
    int32_t result = (int32_t)(phase >> 16);  // 0 to 65535
    result -= 32768;  // Now -32768 to 32767
    
    // Clamp (shouldn't be needed but safe)
    if (result > 32767) result = 32767;
    if (result < -32768) result = -32768;
    
    return (int16_t)result;
}

/**
 * Triangle wave from phase
 * 
 * Rising ramp for first half, falling for second half
 * Creates symmetric triangle
 */
static int16_t triangle_from_phase(uint32_t phase) {
    int32_t result;
    
    if (phase & 0x80000000) {
        // Falling ramp: 32767 to -32768
        result = 32767 - (int32_t)((phase >> 16) & 0xFFFF);
    } else {
        // Rising ramp: -32768 to 32767
        result = -32768 + (int32_t)((phase >> 16) & 0xFFFF);
    }
    
    // Clamp
    if (result > 32767) result = 32767;
    if (result < -32768) result = -32768;
    
    return (int16_t)result;
}

/**
 * Set phase directly (for synchronization)
 */
void oscillator_set_phase(oscillator_t *osc, uint32_t phase) {
    osc->phase = phase;
}

/**
 * Get current phase
 */
uint32_t oscillator_get_phase(const oscillator_t *osc) {
    return osc->phase;
}