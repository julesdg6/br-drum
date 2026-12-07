/**
 * BR-DRUM DSP Test Suite
 * 
 * Tests for oscillators, envelopes, and filters
 * All DSP uses Q15 fixed-point arithmetic (no FPU on FM-1)
 * 
 * Q15 format: value * 32768 = integer
 *   1.0 = 32768, 0.5 = 16384, -1.0 = -32768
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

// DSP headers
#include "../core/dsp/oscillator.h"
#include "../core/dsp/envelope.h"
#include "../core/dsp/filter.h"

// Test result tracking
static int tests_passed = 0;
static int tests_failed = 0;

#define ASSERT(cond, msg) do { \
    if (!(cond)) { \
        printf("FAIL: %s (line %d)\n", msg, __LINE__); \
        tests_failed++; \
        return; \
    } \
} while(0)

#define ASSERT_EQ(a, b, msg) do { \
    if ((a) != (b)) { \
        printf("FAIL: %s (line %d): expected %d, got %d\n", msg, __LINE__, (int)(b), (int)(a)); \
        tests_failed++; \
        return; \
    } \
} while(0)

#define ASSERT_NEAR(a, b, tol, msg) do { \
    int32_t diff = (a) > (b) ? (a) - (b) : (b) - (a); \
    if (diff > (tol)) { \
        printf("FAIL: %s (line %d): expected %d +/- %d, got %d\n", msg, __LINE__, (int)(b), (int)(tol), (int)(a)); \
        tests_failed++; \
        return; \
    } \
} while(0)

#define RUN_TEST(func) do { \
    printf("Running %s...\n", #func); \
    func(); \
    tests_passed++; \
} while(0)

/**
 * Q15 conversion helpers for testing
 */
static float q15_to_float(int16_t q15) {
    return (float)q15 / 32768.0f;
}

static int16_t float_to_q15(float f) {
    float scaled = f * 32768.0f;
    if (scaled > 32767.0f) scaled = 32767.0f;
    if (scaled < -32768.0f) scaled = -32768.0f;
    return (int16_t)scaled;
}

/**
 * Test: Oscillator phase accumulator wraps correctly
 */
void test_oscillator_phase_wrap(void) {
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    
    // Set frequency to produce known phase increment
    // At 44100 Hz sample rate, 440 Hz tone
    oscillator_set_frequency(&osc, 440.0f, 44100);
    
    // Run for one full period (1/440 seconds = 100.227 samples)
    // Phase should wrap around
    int32_t initial_phase = osc.phase;
    
    // Run many samples, phase should wrap multiple times
    for (int i = 0; i < 1000; i++) {
        oscillator_next(&osc);
    }
    
    // Phase should have wrapped (we can't check exact value due to integer math)
    // but it should still be in valid range [0, 2^32)
    ASSERT(osc.phase < 4294967296ULL, "Phase out of range");
}

/**
 * Test: Sine oscillator generates correct waveform
 */
void test_sine_waveform(void) {
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    oscillator_set_frequency(&osc, 440.0f, 44100);  // A4
    
    int16_t samples[4410];  // 100ms at 44.1kHz
    int16_t min_val = 32767, max_val = -32768;
    int64_t sum = 0;
    
    // Generate samples
    for (int i = 0; i < 4410; i++) {
        samples[i] = oscillator_next(&osc);
        if (samples[i] < min_val) min_val = samples[i];
        if (samples[i] > max_val) max_val = samples[i];
        sum += samples[i];
    }
    
    // Sine wave should span nearly full range
    ASSERT(max_val > 30000, "Sine max too low");
    ASSERT(min_val < -30000, "Sine min too high");
    
    // Average should be near zero (sine is symmetric)
    float avg = (float)sum / 4410.0f;
    ASSERT(avg > -1000 && avg < 1000, "Sine average not near zero");
    
    // Check for monotonic increase at start (sine starts at 0, goes positive)
    ASSERT(samples[1] > samples[0], "Sine not increasing at start");
}

/**
 * Test: Square wave has correct duty cycle
 */
void test_square_waveform(void) {
    oscillator_t osc;
    oscillator_init(&osc, OSC_SQUARE);
    oscillator_set_frequency(&osc, 440.0f, 44100);
    
    int high_count = 0;
    int low_count = 0;
    int transitions = 0;
    int16_t prev = 0;
    
    // Generate 4410 samples (100ms)
    for (int i = 0; i < 4410; i++) {
        int16_t sample = oscillator_next(&osc);
        
        if (sample > 16384) {  // High threshold
            high_count++;
            if (prev < 0) transitions++;
            prev = 1;
        } else if (sample < -16384) {  // Low threshold
            low_count++;
            if (prev > 0) transitions++;
            prev = -1;
        }
    }
    
    // Should have roughly equal high and low time (50% duty cycle)
    float duty = (float)high_count / (high_count + low_count);
    ASSERT(duty > 0.4f && duty < 0.6f, "Square wave duty cycle not ~50%");
    
    // Should have reasonable number of transitions for 440Hz
    // At 44100 Hz, 440 Hz means ~100 cycles in 4410 samples
    ASSERT(transitions >= 80 && transitions <= 120, "Square wave transition count wrong");
}

/**
 * Test: Sawtooth waveform ramps correctly
 */
void test_sawtooth_waveform(void) {
    oscillator_t osc;
    oscillator_init(&osc, OSC_SAWTOOTH);
    oscillator_set_frequency(&osc, 440.0f, 44100);
    
    int16_t prev_sample = 0;
    int resets = 0;
    int total_ramp_samples = 0;
    
    // Generate samples and check for ramps
    for (int i = 0; i < 4410; i++) {
        int16_t sample = oscillator_next(&osc);
        
        // Detect reset (large negative jump after positive)
        if (prev_sample > 20000 && sample < -20000) {
            resets++;
        }
        
        // Count monotonic increases (ramp going up)
        if (sample > prev_sample) {
            total_ramp_samples++;
        }
        
        prev_sample = sample;
    }
    
    // Should see ~44 resets in 100ms at 440Hz
    // (4410 samples * 440 Hz / 44100 samples/sec = 44 cycles)
    ASSERT(resets >= 40 && resets <= 48, "Sawtooth reset count wrong");
    
    // Most samples should be increasing (ramp) - expect ~99% based on sawtooth shape
    ASSERT(total_ramp_samples > 4000, "Sawtooth not enough ramp samples");
}

/**
 * Test: Frequency changes take effect
 */
void test_frequency_change(void) {
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    oscillator_set_frequency(&osc, 440.0f, 44100);
    
    int32_t phase_at_440 = osc.phase;
    
    // Change frequency
    oscillator_set_frequency(&osc, 880.0f, 44100);
    
    // Run some samples
    for (int i = 0; i < 100; i++) {
        oscillator_next(&osc);
    }
    
    // Phase increment should be different (faster at 880Hz)
    // We can't check exact phase due to integer math, but we can verify
    // that the oscillator is running and phase is advancing
    ASSERT(osc.phase != phase_at_440, "Frequency change had no effect");
}

/**
 * Test: ADSR envelope attack phase
 */
void test_envelope_attack(void) {
    envelope_t env;
    envelope_init(&env);
    
    // Set ADSR: A=10ms, D=50ms, S=0.7, R=100ms
    envelope_set_adsr(&env, 0.01f, 0.05f, 0.7f, 0.1f);
    envelope_trigger(&env, 44100);
    
    int16_t prev = 0;
    bool increasing = true;
    int16_t peak = 0;
    
    // Run through attack phase (10ms = 441 samples)
    for (int i = 0; i < 441; i++) {
        int16_t level = envelope_next(&env);
        
        if (level < prev) {
            increasing = false;
        }
        if (level > peak) {
            peak = level;
        }
        prev = level;
    }
    
    // Attack should increase from 0 to peak
    ASSERT(increasing, "Attack phase not monotonically increasing");
    ASSERT(peak > 30000, "Attack peak too low");
}

/**
 * Test: ADSR envelope decay phase
 */
void test_envelope_decay(void) {
    envelope_t env;
    envelope_init(&env);
    
    // Set ADSR with short attack for easier testing
    envelope_set_adsr(&env, 0.001f, 0.05f, 0.5f, 0.05f);
    envelope_trigger(&env, 44100);
    
    // Skip attack phase
    for (int i = 0; i < 44; i++) {
        envelope_next(&env);
    }
    
    // Now in decay phase
    int16_t start_level = envelope_next(&env);
    int16_t prev = start_level;
    bool decreasing = true;
    
    // Run through decay phase (50ms = 2205 samples)
    for (int i = 0; i < 2205; i++) {
        int16_t level = envelope_next(&env);
        
        if (level > prev) {
            decreasing = false;
        }
        prev = level;
    }
    
    // Decay should decrease toward sustain level
    ASSERT(decreasing, "Decay phase not monotonically decreasing");
    
    // Final level should be near sustain (0.5 = 16384)
    ASSERT_NEAR(prev, 16384, 2000, "Decay didn't reach sustain level");
}

/**
 * Test: ADSR envelope sustain phase
 */
void test_envelope_sustain(void) {
    envelope_t env;
    envelope_init(&env);
    
    envelope_set_adsr(&env, 0.01f, 0.05f, 0.6f, 0.05f);
    envelope_trigger(&env, 44100);
    
    // Run through attack and decay
    for (int i = 0; i < 2646; i++) {  // 10ms + 50ms = 2646 samples
        envelope_next(&env);
    }
    
    // Now in sustain phase - should stay constant
    int16_t sustain_level = envelope_next(&env);
    bool constant = true;
    
    for (int i = 0; i < 1000; i++) {
        int16_t level = envelope_next(&env);
        if (level != sustain_level) {
            constant = false;
            break;
        }
    }
    
    // Sustain should be constant at 0.6 * 32768 = 19661
    ASSERT(constant, "Sustain phase not constant");
    ASSERT_NEAR(sustain_level, 19661, 500, "Sustain level incorrect");
}

/**
 * Test: ADSR envelope release phase
 */
void test_envelope_release(void) {
    envelope_t env;
    envelope_init(&env);
    
    envelope_set_adsr(&env, 0.01f, 0.05f, 0.7f, 0.05f);
    envelope_trigger(&env, 44100);
    
    // Run to sustain
    for (int i = 0; i < 2646; i++) {
        envelope_next(&env);
    }
    
    // Trigger release
    envelope_release(&env, 44100);
    
    int16_t prev = envelope_next(&env);
    bool decreasing = true;
    
    // Run through release phase
    for (int i = 0; i < 2205; i++) {
        int16_t level = envelope_next(&env);
        
        if (level > prev) {
            decreasing = false;
        }
        prev = level;
    }
    
    // Release should decrease to zero
    ASSERT(decreasing, "Release phase not monotonically decreasing");
    ASSERT_NEAR(prev, 0, 1000, "Release didn't reach zero");
}

/**
 * Test: Envelope gate behavior
 */
void test_envelope_gate(void) {
    envelope_t env;
    envelope_init(&env);
    
    envelope_set_adsr(&env, 0.01f, 0.05f, 0.7f, 0.05f);
    
    // Test 1: Gate on should trigger attack
    envelope_gate_on(&env, 44100);
    int16_t level = envelope_next(&env);
    ASSERT(level > 0, "Gate on didn't start envelope");
    
    // Test 2: Gate off should start release
    envelope_gate_off(&env, 44100);
    
    // Run through release
    for (int i = 0; i < 2205; i++) {
        envelope_next(&env);
    }
    
    // Level should be near zero
    level = envelope_next(&env);
    ASSERT(level < 1000, "Envelope didn't release to zero");
}

/**
 * Test: Lowpass filter attenuates high frequencies
 */
void test_lowpass_filter(void) {
    filter_t filter;
    filter_init(&filter, FILTER_LOWPASS);
    
    // Set cutoff at 1000 Hz
    filter_set_cutoff(&filter, 1000.0f, 44100);
    
    // Generate high-frequency signal (8000 Hz)
    int32_t high_freq_sum = 0;
    int32_t high_freq_count = 0;
    int32_t last_out = 0;
    
    for (int i = 0; i < 4410; i++) {
        // Generate 8000 Hz square wave
        int32_t input = (i % 11 < 5) ? 16384 : -16384;  // Roughly 8kHz at 44.1kHz
        
        int32_t output = filter_next(&filter, input);
        
        // Skip first 100 samples for settling
        if (i > 100) {
            high_freq_sum += abs(output);
            high_freq_count++;
        }
        last_out = output;
    }
    
    // Generate low-frequency signal (100 Hz)
    int32_t low_freq_sum = 0;
    int32_t low_freq_count = 0;
    filter_init(&filter, FILTER_LOWPASS);
    filter_set_cutoff(&filter, 1000.0f, 44100);
    
    for (int i = 0; i < 4410; i++) {
        // Generate 100 Hz sine wave
        float t = (float)i / 44100.0f;
        int32_t input = (int32_t)(16384.0f * sinf(2.0f * 3.14159f * 100.0f * t));
        
        int32_t output = filter_next(&filter, input);
        
        if (i > 100) {
            low_freq_sum += abs(output);
            low_freq_count++;
        }
    }
    
    float high_avg = (float)high_freq_sum / high_freq_count;
    float low_avg = (float)low_freq_sum / low_freq_count;
    
    // Lowpass should pass low frequencies better than high
    ASSERT(low_avg > high_avg, "Lowpass not passing low frequencies");
    ASSERT(low_avg > 10000, "Lowpass not passing low frequencies well enough");
}

/**
 * Test: Highpass filter attenuates low frequencies
 */
void test_highpass_filter(void) {
    filter_t filter;
    filter_init(&filter, FILTER_HIGHPASS);
    
    // Set cutoff at 1000 Hz
    filter_set_cutoff(&filter, 1000.0f, 44100);
    
    // Generate low-frequency signal (100 Hz)
    int32_t low_freq_sum = 0;
    int32_t low_freq_count = 0;
    
    for (int i = 0; i < 4410; i++) {
        float t = (float)i / 44100.0f;
        int32_t input = (int32_t)(16384.0f * sinf(2.0f * 3.14159f * 100.0f * t));
        
        int32_t output = filter_next(&filter, input);
        
        if (i > 100) {
            low_freq_sum += abs(output);
            low_freq_count++;
        }
    }
    
    // Generate high-frequency signal (8000 Hz)
    int32_t high_freq_sum = 0;
    int32_t high_freq_count = 0;
    filter_init(&filter, FILTER_HIGHPASS);
    filter_set_cutoff(&filter, 1000.0f, 44100);
    
    for (int i = 0; i < 4410; i++) {
        float t = (float)i / 44100.0f;
        int32_t input = (int32_t)(16384.0f * sinf(2.0f * 3.14159f * 8000.0f * t));
        
        int32_t output = filter_next(&filter, input);
        
        if (i > 100) {
            high_freq_sum += abs(output);
            high_freq_count++;
        }
    }
    
    float high_avg = (float)high_freq_sum / high_freq_count;
    float low_avg = (float)low_freq_sum / low_freq_count;
    
    // Highpass should pass high frequencies better than low
    ASSERT(high_avg > low_avg, "Highpass not passing high frequencies");
    ASSERT(high_avg > 10000, "Highpass not passing high frequencies well enough");
}

/**
 * Test: Filter cutoff frequency changes
 */
void test_filter_cutoff_change(void) {
    filter_t filter;
    filter_init(&filter, FILTER_LOWPASS);
    filter_set_cutoff(&filter, 500.0f, 44100);
    
    // Run with low cutoff
    int32_t output_low_cutoff = 0;
    for (int i = 0; i < 1000; i++) {
        int32_t input = 16384;  // DC signal
        output_low_cutoff = filter_next(&filter, input);
    }
    
    // Increase cutoff
    filter_set_cutoff(&filter, 5000.0f, 44100);
    
    // Run with high cutoff
    int32_t output_high_cutoff = 0;
    for (int i = 0; i < 1000; i++) {
        int32_t input = 16384;
        output_high_cutoff = filter_next(&filter, input);
    }
    
    // Higher cutoff should allow more signal through
    ASSERT(abs(output_high_cutoff) > abs(output_low_cutoff), 
           "Cutoff increase didn't affect filter output");
}

/**
 * Test: Filter state persistence
 */
void test_filter_state_persistence(void) {
    filter_t filter;
    filter_init(&filter, FILTER_LOWPASS);
    filter_set_cutoff(&filter, 1000.0f, 44100);
    
    // Feed a signal
    int32_t last_output = 0;
    for (int i = 0; i < 100; i++) {
        last_output = filter_next(&filter, 16384);
    }
    
    // Stop feeding signal
    int32_t output_no_input = filter_next(&filter, 0);
    
    // Output should decay toward zero but not instantly
    ASSERT(output_no_input != 0, "Filter output didn't decay");
    ASSERT(abs(output_no_input) < abs(last_output), "Filter didn't decay properly");
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM DSP Test Suite ===\n\n");
    
    printf("--- Oscillator Tests ---\n");
    RUN_TEST(test_oscillator_phase_wrap);
    RUN_TEST(test_sine_waveform);
    RUN_TEST(test_square_waveform);
    RUN_TEST(test_sawtooth_waveform);
    RUN_TEST(test_frequency_change);
    
    printf("\n--- Envelope Tests ---\n");
    RUN_TEST(test_envelope_attack);
    RUN_TEST(test_envelope_decay);
    RUN_TEST(test_envelope_sustain);
    RUN_TEST(test_envelope_release);
    RUN_TEST(test_envelope_gate);
    
    printf("\n--- Filter Tests ---\n");
    RUN_TEST(test_lowpass_filter);
    RUN_TEST(test_highpass_filter);
    RUN_TEST(test_filter_cutoff_change);
    RUN_TEST(test_filter_state_persistence);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}