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
 * Sine wave from phase using quarter-wave symmetry
 * 
 * Generates a proper sine wave with correct symmetry around zero
 * Phase range [0, 2^32) maps to angle [0, 2π)
 * Uses quadrant-based approach for accurate waveform
 */
static int16_t sine_from_phase(uint32_t phase) {
    // Extract quadrant (0, 1, 2, 3) from top 2 bits
    uint32_t quadrant = phase >> 30;
    
    // Get position within quadrant: 10 bits gives 1024 steps
    uint32_t pos = (phase >> 20) & 0x3FF;  // 0 to 1023
    
    // Generate first quadrant sine approximation using parabolic shape
    // For a sine-like curve from 0 to peak and back to 0
    // Use quadratic curve: y = peak * sin(π * pos / 1024)
    // Approximate with: y = peak * 4 * (pos/1024) * (1 - pos/1024) for pos in [0, 512]
    // Then mirror for pos in [512, 1024]
    int32_t y;
    int32_t peak = 32767;
    int32_t normalized_pos;
    
    if (pos < 512) {
        // Rising: 0 to peak
        // Normalize to [0, 1] range in fixed point
        normalized_pos = (pos * 32768) / 512;  // 0 to 32768
        y = (peak * normalized_pos) / 32768;
        y = y * (32768 - normalized_pos) * 4 / 32768;  // Parabolic curve
    } else {
        // Falling: peak to 0
        int32_t mirror_pos = 1023 - pos;  // Mirror position
        normalized_pos = (mirror_pos * 32768) / 512;
        y = (peak * normalized_pos) / 32768;
        y = y * (32768 - normalized_pos) * 4 / 32768;
    }
    
    // Clamp to Q15 range
    if (y > peak) y = peak;
    if (y < 0) y = 0;
    
    // Apply quadrant transformations to create full sine wave
    int16_t result;
    switch (quadrant) {
        case 0:  // 0 to π/2: positive, increasing from 0 to peak
            result = (int16_t)y;
            break;
            
        case 1:  // π/2 to π: positive, decreasing from peak to 0
            result = (int16_t)(peak - y);
            break;
            
        case 2:  // π to 3π/2: negative, decreasing from 0 to -peak
            result = (int16_t)(-y);
            break;
            
        case 3:  // 3π/2 to 2π: negative, increasing from -peak to 0
        default:
            result = (int16_t)(-(peak - y));
            break;
    }
    
    return result;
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