/**
 * BR-DRUM TR-909 Drum Test Suite
 * 
 * Tests for TR-909 style drums: kick, snare, hi-hat, toms, clap
 * All DSP uses Q15 fixed-point arithmetic (no FPU on FM-1)
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

// TR-909 headers
#include "../core/engines/tr909_drum.h"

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
 * Test: TR-909 kick generates audio with pitch envelope
 */
void test_tr909_kick_generation(void) {
    br_drum_tr909_kick_t kick;
    br_drum_tr909_kick_params_t params = {
        .start_frequency = 60.0f,
        .end_frequency = 45.0f,
        .pitch_decay_time_ms = 50.0f,
        .amplitude_decay_time_ms = 400.0f,
        .punch_amount = 0.4f
    };
    
    br_drum_tr909_kick_init(&kick, &params, 44100);
    
    // Trigger at full velocity
    br_drum_tr909_kick_trigger(&kick, 1.0f, 44100);
    
    // Process some samples
    int16_t samples[256];
    int non_zero_count = 0;
    
    for (int i = 0; i < 256; i++) {
        samples[i] = br_drum_tr909_kick_next(&kick);
        if (samples[i] != 0) {
            non_zero_count++;
        }
    }
    
    // Should generate non-zero audio
    ASSERT(non_zero_count > 0, "TR-909 kick generated no audio");
    
    // Kick should still be active (400ms decay = ~17640 samples)
    ASSERT(br_drum_tr909_kick_is_active(&kick), "TR-909 kick ended too early");
}

/**
 * Test: TR-909 kick pitch envelope changes frequency
 */
void test_tr909_kick_pitch_envelope(void) {
    br_drum_tr909_kick_t kick;
    br_drum_tr909_kick_params_t params = {
        .start_frequency = 60.0f,
        .end_frequency = 45.0f,
        .pitch_decay_time_ms = 50.0f,
        .amplitude_decay_time_ms = 400.0f,
        .punch_amount = 0.4f
    };
    
    br_drum_tr909_kick_init(&kick, &params, 44100);
    br_drum_tr909_kick_trigger(&kick, 1.0f, 44100);
    
    // Run for 100ms (longer than pitch decay)
    int32_t initial_inc = (int32_t)kick.current_pitch_increment;
    
    for (int i = 0; i < 4410; i++) {
        br_drum_tr909_kick_next(&kick);
    }
    
    // Pitch increment should have decreased (lower frequency)
    ASSERT((int32_t)kick.current_pitch_increment < initial_inc, 
           "TR-909 kick pitch envelope not working");
}

/**
 * Test: TR-909 snare generates noise and tone mixture
 */
void test_tr909_snare_generation(void) {
    br_drum_tr909_snare_t snare;
    br_drum_tr909_snare_params_t params = {
        .tone_frequency = 180.0f,
        .noise_bandwidth = 2000.0f,
        .amplitude_decay_time_ms = 200.0f,
        .tone_noise_mix = 0.5f
    };
    
    br_drum_tr909_snare_init(&snare, &params, 44100);
    br_drum_tr909_snare_trigger(&snare, 1.0f, 44100);
    
    // Process samples
    int16_t samples[256];
    int non_zero_count = 0;
    int32_t sum_squared = 0;
    
    for (int i = 0; i < 256; i++) {
        samples[i] = br_drum_tr909_snare_next(&snare);
        if (samples[i] != 0) {
            non_zero_count++;
        }
        sum_squared += (int32_t)samples[i] * samples[i];
    }
    
    // Should generate non-zero audio
    ASSERT(non_zero_count > 0, "TR-909 snare generated no audio");
    
    // Should have energy (noise + tone) - relaxed threshold for filtering
    float rms = sqrtf((float)sum_squared / 256.0f);
    ASSERT(rms > 500, "TR-909 snare has too little energy");
}

/**
 * Test: TR-909 closed hi-hat has short decay
 */
void test_tr909_closed_hi_hat(void) {
    br_drum_tr909_hi_hat_t hi_hat;
    br_drum_tr909_hi_hat_params_t params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 50.0f,  // Short decay for closed hat
        .is_open = 0
    };
    
    br_drum_tr909_hi_hat_init(&hi_hat, &params, 44100);
    br_drum_tr909_hi_hat_trigger(&hi_hat, 1.0f, 44100);
    
    // Process samples until envelope decays
    int active_samples = 0;
    
    for (int i = 0; i < 4410; i++) {  // 100ms
        int16_t sample = br_drum_tr909_hi_hat_next(&hi_hat);
        if (sample != 0) {
            active_samples = i;
        }
    }
    
    // Closed hat should decay within 60ms (~2646 samples) with some margin
    ASSERT(active_samples < 2646, "TR-909 closed hi-hat decay too long");
    ASSERT(active_samples > 0, "TR-909 closed hi-hat generated no audio");
}

/**
 * Test: TR-909 open hi-hat has longer decay
 */
void test_tr909_open_hi_hat(void) {
    br_drum_tr909_hi_hat_t hi_hat;
    br_drum_tr909_hi_hat_params_t params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 400.0f,  // Longer decay for open hat
        .is_open = 1
    };
    
    br_drum_tr909_hi_hat_init(&hi_hat, &params, 44100);
    br_drum_tr909_hi_hat_trigger(&hi_hat, 1.0f, 44100);
    
    // Process samples
    int active_samples = 0;
    
    for (int i = 0; i < 44100; i++) {  // 1 second
        int16_t sample = br_drum_tr909_hi_hat_next(&hi_hat);
        if (sample != 0) {
            active_samples = i;
        }
    }
    
    // Open hat should decay within 450ms (~19845 samples) with some margin
    // but longer than closed hat
    ASSERT(active_samples > 2646, "TR-909 open hi-hat decay too short");
    ASSERT(active_samples < 19845, "TR-909 open hi-hat decay too long");
}

/**
 * Test: TR-909 tom generates audio with pitch envelope
 */
void test_tr909_tom_generation(void) {
    br_drum_tr909_tom_t tom;
    br_drum_tr909_tom_params_t params = {
        .base_frequency = 200.0f,
        .frequency_ratio = 0.5f,  // Pitch drops to 50%
        .pitch_decay_time_ms = 80.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    br_drum_tr909_tom_init(&tom, &params, 44100);
    br_drum_tr909_tom_trigger(&tom, 1.0f, 44100);
    
    // Process samples
    int16_t samples[256];
    int non_zero_count = 0;
    
    for (int i = 0; i < 256; i++) {
        samples[i] = br_drum_tr909_tom_next(&tom);
        if (samples[i] != 0) {
            non_zero_count++;
        }
    }
    
    // Should generate non-zero audio
    ASSERT(non_zero_count > 0, "TR-909 tom generated no audio");
    
    // Check pitch envelope
    int32_t initial_inc = (int32_t)tom.current_pitch_increment;
    
    for (int i = 0; i < 4410; i++) {  // 100ms
        br_drum_tr909_tom_next(&tom);
    }
    
    // Pitch should have dropped
    ASSERT((int32_t)tom.current_pitch_increment < initial_inc, 
           "TR-909 tom pitch envelope not working");
}

/**
 * Test: TR-909 clap generates multiple noise bursts
 */
void test_tr909_clap_generation(void) {
    br_drum_tr909_clap_t clap;
    br_drum_tr909_clap_params_t params = {
        .noise_bandwidth = 3000.0f,
        .num_bursts = 3,
        .burst_spacing_ms = 10.0f,
        .amplitude_decay_time_ms = 300.0f,
        .reverb_amount = 0.3f
    };
    
    br_drum_tr909_clap_init(&clap, &params, 44100);
    br_drum_tr909_clap_trigger(&clap, 1.0f, 44100);
    
    // Process samples
    int16_t samples[512];
    int non_zero_count = 0;
    int burst_transitions = 0;
    int prev_positive = 0;
    
    for (int i = 0; i < 512; i++) {
        samples[i] = br_drum_tr909_clap_next(&clap);
        if (samples[i] != 0) {
            non_zero_count++;
        }
        
        // Count bursts (positive to negative transitions)
        int is_positive = (samples[i] > 0);
        if (is_positive && !prev_positive) {
            burst_transitions++;
        }
        prev_positive = is_positive;
    }
    
    // Should generate non-zero audio
    ASSERT(non_zero_count > 0, "TR-909 clap generated no audio");
    
    // Should have multiple bursts (at least 2 transitions for 3 bursts)
    ASSERT(burst_transitions >= 2, "TR-909 clap didn't generate multiple bursts");
}

/**
 * Test: TR-909 drum velocity affects amplitude
 */
void test_tr909_velocity_sensitivity(void) {
    br_drum_tr909_kick_t kick_low, kick_high;
    br_drum_tr909_kick_params_t params = {
        .start_frequency = 60.0f,
        .end_frequency = 45.0f,
        .pitch_decay_time_ms = 50.0f,
        .amplitude_decay_time_ms = 400.0f,
        .punch_amount = 0.4f
    };
    
    br_drum_tr909_kick_init(&kick_low, &params, 44100);
    br_drum_tr909_kick_init(&kick_high, &params, 44100);
    
    // Trigger at different velocities
    br_drum_tr909_kick_trigger(&kick_low, 0.3f, 44100);
    br_drum_tr909_kick_trigger(&kick_high, 1.0f, 44100);
    
    // Get initial amplitude
    int16_t amp_low = kick_low.amplitude_level;
    int16_t amp_high = kick_high.amplitude_level;
    
    // Higher velocity should produce higher amplitude
    ASSERT(amp_high > amp_low, "TR-909 kick velocity not affecting amplitude");
}

/**
 * Test: TR-909 drum can be triggered multiple times
 */
void test_tr909_retrigger(void) {
    br_drum_tr909_snare_t snare;
    br_drum_tr909_snare_params_t params = {
        .tone_frequency = 180.0f,
        .noise_bandwidth = 2000.0f,
        .amplitude_decay_time_ms = 200.0f,
        .tone_noise_mix = 0.5f
    };
    
    br_drum_tr909_snare_init(&snare, &params, 44100);
    
    // Trigger multiple times
    for (int trigger = 0; trigger < 3; trigger++) {
        br_drum_tr909_snare_trigger(&snare, 1.0f, 44100);
        
        // Process some samples
        int non_zero_count = 0;
        for (int i = 0; i < 100; i++) {
            int16_t sample = br_drum_tr909_snare_next(&snare);
            if (sample != 0) {
                non_zero_count++;
            }
        }
        
        ASSERT(non_zero_count > 0, "TR-909 snare retrigger failed");
    }
}

/**
 * Test: TR-909 toms have different frequencies
 */
void test_tr909_tom_frequencies(void) {
    // Test low tom (note 45)
    br_drum_tr909_tom_t tom_low;
    br_drum_tr909_tom_params_t params_low = {
        .base_frequency = 120.0f,  // Low tom
        .frequency_ratio = 0.5f,
        .pitch_decay_time_ms = 80.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    // Test high tom (note 50)
    br_drum_tr909_tom_t tom_high;
    br_drum_tr909_tom_params_t params_high = {
        .base_frequency = 240.0f,  // High tom (octave up)
        .frequency_ratio = 0.5f,
        .pitch_decay_time_ms = 80.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    br_drum_tr909_tom_init(&tom_low, &params_low, 44100);
    br_drum_tr909_tom_init(&tom_high, &params_high, 44100);
    
    // Initial frequencies should be different
    ASSERT(tom_low.current_pitch_increment != tom_high.current_pitch_increment,
           "TR-909 toms have same frequency");
    
    // High tom should have higher pitch increment
    ASSERT(tom_high.current_pitch_increment > tom_low.current_pitch_increment,
           "TR-909 high tom not higher frequency");
}

/**
 * Test: TR-909 engine integration with GM note mapping
 */
void test_tr909_gm_note_mapping(void) {
    // Test that TR-909 drums can be initialized for various GM notes
    br_drum_tr909_kick_t kick;
    br_drum_tr909_snare_t snare;
    br_drum_tr909_hi_hat_t closed_hat, open_hat;
    br_drum_tr909_tom_t tom;
    br_drum_tr909_clap_t clap;
    
    // Initialize each drum type
    br_drum_tr909_kick_params_t kick_params = {
        .start_frequency = 60.0f,
        .end_frequency = 45.0f,
        .pitch_decay_time_ms = 50.0f,
        .amplitude_decay_time_ms = 400.0f,
        .punch_amount = 0.4f
    };
    
    br_drum_tr909_snare_params_t snare_params = {
        .tone_frequency = 180.0f,
        .noise_bandwidth = 2000.0f,
        .amplitude_decay_time_ms = 200.0f,
        .tone_noise_mix = 0.5f
    };
    
    br_drum_tr909_hi_hat_params_t closed_hat_params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 50.0f,
        .is_open = 0
    };
    
    br_drum_tr909_hi_hat_params_t open_hat_params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 400.0f,
        .is_open = 1
    };
    
    br_drum_tr909_tom_params_t tom_params = {
        .base_frequency = 200.0f,
        .frequency_ratio = 0.5f,
        .pitch_decay_time_ms = 80.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    br_drum_tr909_clap_params_t clap_params = {
        .noise_bandwidth = 3000.0f,
        .num_bursts = 3,
        .burst_spacing_ms = 10.0f,
        .amplitude_decay_time_ms = 300.0f,
        .reverb_amount = 0.3f
    };
    
    // Initialize all drums
    br_drum_tr909_kick_init(&kick, &kick_params, 44100);
    br_drum_tr909_snare_init(&snare, &snare_params, 44100);
    br_drum_tr909_hi_hat_init(&closed_hat, &closed_hat_params, 44100);
    br_drum_tr909_hi_hat_init(&open_hat, &open_hat_params, 44100);
    br_drum_tr909_tom_init(&tom, &tom_params, 44100);
    br_drum_tr909_clap_init(&clap, &clap_params, 44100);
    
    // All should start inactive
    ASSERT_EQ(br_drum_tr909_kick_is_active(&kick), 0, "Kick should start inactive");
    ASSERT_EQ(br_drum_tr909_snare_is_active(&snare), 0, "Snare should start inactive");
    ASSERT_EQ(br_drum_tr909_hi_hat_is_active(&closed_hat), 0, "Closed hat should start inactive");
    ASSERT_EQ(br_drum_tr909_hi_hat_is_active(&open_hat), 0, "Open hat should start inactive");
    ASSERT_EQ(br_drum_tr909_tom_is_active(&tom), 0, "Tom should start inactive");
    ASSERT_EQ(br_drum_tr909_clap_is_active(&clap), 0, "Clap should start inactive");
    
    // Trigger each and verify they become active
    br_drum_tr909_kick_trigger(&kick, 1.0f, 44100);
    br_drum_tr909_snare_trigger(&snare, 1.0f, 44100);
    br_drum_tr909_hi_hat_trigger(&closed_hat, 1.0f, 44100);
    br_drum_tr909_hi_hat_trigger(&open_hat, 1.0f, 44100);
    br_drum_tr909_tom_trigger(&tom, 1.0f, 44100);
    br_drum_tr909_clap_trigger(&clap, 1.0f, 44100);
    
    ASSERT(br_drum_tr909_kick_is_active(&kick), "Kick not active after trigger");
    ASSERT(br_drum_tr909_snare_is_active(&snare), "Snare not active after trigger");
    ASSERT(br_drum_tr909_hi_hat_is_active(&closed_hat), "Closed hat not active after trigger");
    ASSERT(br_drum_tr909_hi_hat_is_active(&open_hat), "Open hat not active after trigger");
    ASSERT(br_drum_tr909_tom_is_active(&tom), "Tom not active after trigger");
    ASSERT(br_drum_tr909_clap_is_active(&clap), "Clap not active after trigger");
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM TR-909 Test Suite ===\n\n");
    
    printf("--- TR-909 Kick Tests ---\n");
    RUN_TEST(test_tr909_kick_generation);
    RUN_TEST(test_tr909_kick_pitch_envelope);
    
    printf("\n--- TR-909 Snare Tests ---\n");
    RUN_TEST(test_tr909_snare_generation);
    
    printf("\n--- TR-909 Hi-Hat Tests ---\n");
    RUN_TEST(test_tr909_closed_hi_hat);
    RUN_TEST(test_tr909_open_hi_hat);
    
    printf("\n--- TR-909 Tom Tests ---\n");
    RUN_TEST(test_tr909_tom_generation);
    RUN_TEST(test_tr909_tom_frequencies);
    
    printf("\n--- TR-909 Clap Tests ---\n");
    RUN_TEST(test_tr909_clap_generation);
    
    printf("\n--- TR-909 Integration Tests ---\n");
    RUN_TEST(test_tr909_velocity_sensitivity);
    RUN_TEST(test_tr909_retrigger);
    RUN_TEST(test_tr909_gm_note_mapping);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}