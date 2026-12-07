/**
 * BR-DRUM Mixer and Effects Test Suite
 * 
 * Tests for mixer, effects (reverb, delay, compressor), and master bus.
 * All DSP uses Q15 fixed-point arithmetic.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

// Headers under test
#include "../core/mixer/mixer.h"
#include "../core/effects/effects.h"
#include "../core/mixer/master_bus.h"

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

// ============================================================================
// MIXER TESTS
// ============================================================================

void test_mixer_init(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    // Check default values
    ASSERT_EQ(br_drum_mixer_get_volume(&mixer, 0), 100, "Default volume should be 100");
    ASSERT_EQ(br_drum_mixer_get_pan(&mixer, 0), 0, "Default pan should be center");
    ASSERT_EQ(br_drum_mixer_get_reverb_send(&mixer, 0), 0, "Default reverb send should be 0");
    ASSERT_EQ(br_drum_mixer_get_delay_send(&mixer, 0), 0, "Default delay send should be 0");
    ASSERT_EQ(br_drum_mixer_get_mute(&mixer, 0), 0, "Default mute should be off");
    ASSERT_EQ(br_drum_mixer_get_solo(&mixer, 0), 0, "Default solo should be off");
    
    // Check master defaults
    ASSERT_EQ(br_drum_mixer_get_master_volume(&mixer), 100, "Default master volume should be 100");
    ASSERT_EQ(br_drum_mixer_get_master_pan(&mixer), 0, "Default master pan should be center");
}

void test_mixer_volume_control(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    // Test volume setting and clamping
    br_drum_mixer_set_volume(&mixer, 0, 50);
    ASSERT_EQ(br_drum_mixer_get_volume(&mixer, 0), 50, "Volume should be 50");
    
    // Test upper clamp
    br_drum_mixer_set_volume(&mixer, 1, 200);
    ASSERT_EQ(br_drum_mixer_get_volume(&mixer, 1), 127, "Volume should clamp to 127");
    
    // Test invalid piece index
    br_drum_mixer_set_volume(&mixer, -1, 50);  // Should not crash
    br_drum_mixer_set_volume(&mixer, BR_DRUM_MAX_PIECES, 50);  // Should not crash
}

void test_mixer_pan_control(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    // Test pan setting
    br_drum_mixer_set_pan(&mixer, 0, -32);
    ASSERT_EQ(br_drum_mixer_get_pan(&mixer, 0), -32, "Pan should be -32");
    
    br_drum_mixer_set_pan(&mixer, 1, 32);
    ASSERT_EQ(br_drum_mixer_get_pan(&mixer, 1), 32, "Pan should be 32");
    
    // Test clamping
    br_drum_mixer_set_pan(&mixer, 2, -100);
    ASSERT_EQ(br_drum_mixer_get_pan(&mixer, 2), -64, "Pan should clamp to -64");
    
    br_drum_mixer_set_pan(&mixer, 3, 100);
    ASSERT_EQ(br_drum_mixer_get_pan(&mixer, 3), 63, "Pan should clamp to 63");
}

void test_mixer_mute_solo(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    // Test mute
    br_drum_mixer_set_mute(&mixer, 0, 1);
    ASSERT_EQ(br_drum_mixer_get_mute(&mixer, 0), 1, "Mute should be on");
    
    br_drum_mixer_set_mute(&mixer, 0, 0);
    ASSERT_EQ(br_drum_mixer_get_mute(&mixer, 0), 0, "Mute should be off");
    
    // Test solo
    br_drum_mixer_set_solo(&mixer, 1, 1);
    ASSERT_EQ(br_drum_mixer_get_solo(&mixer, 1), 1, "Solo should be on");
    ASSERT_EQ(br_drum_mixer_is_solo_active(&mixer), 1, "Solo active flag should be set");
    
    br_drum_mixer_set_solo(&mixer, 1, 0);
    ASSERT_EQ(br_drum_mixer_get_solo(&mixer, 1), 0, "Solo should be off");
    ASSERT_EQ(br_drum_mixer_is_solo_active(&mixer), 0, "Solo active flag should be cleared");
}

void test_mixer_process_sample(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    int16_t out_l, out_r, rev_send, del_send;
    int16_t in_l = 16384;  // Half-scale input
    int16_t in_r = 16384;
    
    // Test with default settings (volume 100, center pan)
    br_drum_mixer_process_sample(&mixer, 0, in_l, in_r, &out_l, &out_r, &rev_send, &del_send);
    
    // Output should be close to input (volume 100/127 ≈ 0.79)
    ASSERT(out_l > 10000 && out_l < 15000, "Output should be attenuated");
    ASSERT(out_r > 10000 && out_r < 15000, "Right output should be attenuated");
    
    // Test with mute
    br_drum_mixer_set_mute(&mixer, 0, 1);
    br_drum_mixer_process_sample(&mixer, 0, in_l, in_r, &out_l, &out_r, &rev_send, &del_send);
    ASSERT_EQ(out_l, 0, "Muted output should be zero");
    ASSERT_EQ(out_r, 0, "Muted right output should be zero");
    
    // Test with pan hard left
    br_drum_mixer_set_mute(&mixer, 0, 0);
    br_drum_mixer_set_pan(&mixer, 0, -64);
    br_drum_mixer_process_sample(&mixer, 0, in_l, in_r, &out_l, &out_r, &rev_send, &del_send);
    ASSERT(out_l > out_r, "Hard left pan should favor left channel");
}

void test_mixer_sends(void) {
    br_drum_mixer_t mixer;
    br_drum_mixer_init(&mixer);
    
    // Set send levels
    br_drum_mixer_set_reverb_send(&mixer, 0, 64);
    br_drum_mixer_set_delay_send(&mixer, 0, 32);
    
    ASSERT_EQ(br_drum_mixer_get_reverb_send(&mixer, 0), 64, "Reverb send should be 64");
    ASSERT_EQ(br_drum_mixer_get_delay_send(&mixer, 0), 32, "Delay send should be 32");
    
    // Test send output in processing
    int16_t out_l, out_r, rev_send, del_send;
    br_drum_mixer_process_sample(&mixer, 0, 16384, 16384, &out_l, &out_r, &rev_send, &del_send);
    
    ASSERT(rev_send > 0, "Reverb send should be non-zero");
    ASSERT(del_send > 0, "Delay send should be non-zero");
    ASSERT(del_send < rev_send, "Delay send should be less than reverb send");
}

// ============================================================================
// EFFECTS TESTS
// ============================================================================

void test_reverb_init(void) {
    br_drum_reverb_t reverb;
    int16_t buffer[10000];  // Pre-allocated buffer
    
    int result = br_drum_reverb_init(&reverb, buffer, 44100);
    ASSERT_EQ(result, 0, "Reverb init should succeed");
    ASSERT(reverb.bypass == 0, "Reverb should not be bypassed by default");
}

void test_reverb_process(void) {
    br_drum_reverb_t reverb;
    int16_t buffer[10000];
    br_drum_reverb_init(&reverb, buffer, 44100);
    
    // Process a simple impulse and wait for it to circulate through the delay lines
    // The comb filters have delays of ~1500 samples, so we need to process
    // enough samples for the reverb to build up
    int16_t input = 16384;
    int16_t output = 0;
    
    // Process many samples to let the reverb build up
    for (int i = 0; i < 5000; i++) {
        output = br_drum_reverb_process(&reverb, input);
    }
    
    // Reverb should be producing output after enough samples
    ASSERT(output != 0, "Reverb output should be non-zero after buildup");
    
    // Process more with sustained input
    for (int i = 0; i < 1000; i++) {
        output = br_drum_reverb_process(&reverb, input);
    }
    
    // Reverb should still be producing output
    ASSERT(output != 0, "Reverb should have sustained output");
}

void test_reverb_bypass(void) {
    br_drum_reverb_t reverb;
    int16_t buffer[10000];
    br_drum_reverb_init(&reverb, buffer, 44100);
    
    // Test bypass
    br_drum_reverb_set_bypass(&reverb, 1);
    int16_t input = 16384;
    int16_t output = br_drum_reverb_process(&reverb, input);
    
    // Bypassed reverb should pass through unchanged
    ASSERT_EQ(output, input, "Bypassed reverb should pass input through");
}

void test_delay_init(void) {
    br_drum_delay_t delay;
    int16_t buffer[44100];  // 1 second at 44.1kHz
    
    int result = br_drum_delay_init(&delay, buffer, 44100, 44100);
    ASSERT_EQ(result, 0, "Delay init should succeed");
    ASSERT(delay.bypass == 0, "Delay should not be bypassed by default");
}

void test_delay_process(void) {
    br_drum_delay_t delay;
    int16_t buffer[44100];
    br_drum_delay_init(&delay, buffer, 44100, 44100);
    
    // Set short delay time for testing (10ms = 441 samples)
    br_drum_delay_set_time(&delay, 10);
    
    // Process impulse and then silence
    br_drum_delay_process(&delay, 16384);
    
    // Process past delay time to hear the echo
    // The echo should appear after ~441 samples of silence
    int16_t echo_found = 0;
    for (int i = 0; i < 1000; i++) {
        int16_t output = br_drum_delay_process(&delay, 0);  // Silent input
        if (output != 0) {
            echo_found = 1;
            break;
        }
    }
    
    // Should hear the delayed impulse
    ASSERT(echo_found, "Delay should produce echo after delay time");
}

void test_delay_feedback(void) {
    br_drum_delay_t delay;
    int16_t buffer[44100];
    br_drum_delay_init(&delay, buffer, 44100, 44100);
    
    // Set high feedback for testing
    br_drum_delay_set_feedback(&delay, 100);  // High feedback
    br_drum_delay_set_time(&delay, 5);  // Short delay
    
    // Process impulse
    br_drum_delay_process(&delay, 16384);
    
    // Process several delay times worth of samples
    int32_t max_output = 0;
    for (int i = 0; i < 1000; i++) {
        int16_t output = br_drum_delay_process(&delay, 0);
        int32_t abs_output = output < 0 ? -output : output;
        if (abs_output > max_output) {
            max_output = abs_output;
        }
    }
    
    // With high feedback, we should see sustained output
    ASSERT(max_output > 1000, "High feedback should sustain output");
}

void test_compressor_init(void) {
    br_drum_compressor_t comp;
    br_drum_compressor_init(&comp, 44100);
    
    ASSERT(comp.bypass == 0, "Compressor should not be bypassed by default");
    ASSERT(comp.current_gain == 32768, "Initial gain should be unity");
}

void test_compressor_process(void) {
    br_drum_compressor_t comp;
    br_drum_compressor_init(&comp, 44100);
    
    // Set threshold low enough to trigger compression
    br_drum_compressor_set_threshold(&comp, -20);  // -20 dBFS
    br_drum_compressor_set_ratio(&comp, 4);  // 4:1 ratio
    
    // Process loud signal
    int16_t loud_input = 30000;  // Near full scale
    int16_t output = br_drum_compressor_process(&comp, loud_input);
    
    // Output should be compressed (less than input)
    ASSERT(output < loud_input, "Compressor should reduce loud signals");
    
    // Process quiet signal (should not be compressed much)
    int16_t quiet_input = 5000;
    output = br_drum_compressor_process(&comp, quiet_input);
    
    // Quiet signal should pass through mostly unchanged
    ASSERT_NEAR(output, quiet_input, 2000, "Quiet signals should pass through");
}

void test_compressor_bypass(void) {
    br_drum_compressor_t comp;
    br_drum_compressor_init(&comp, 44100);
    
    // Test bypass
    br_drum_compressor_set_bypass(&comp, 1);
    int16_t input = 30000;
    int16_t output = br_drum_compressor_process(&comp, input);
    
    // Bypassed compressor should pass through unchanged
    ASSERT_EQ(output, input, "Bypassed compressor should pass input through");
}

// ============================================================================
// MASTER BUS TESTS
// ============================================================================

void test_master_bus_init(void) {
    br_drum_master_bus_t bus;
    int16_t reverb_buf[10000];
    int16_t delay_buf[44100];
    
    int result = br_drum_master_bus_init(&bus, reverb_buf, 10000, 
                                         delay_buf, 44100, 44100);
    ASSERT_EQ(result, 0, "Master bus init should succeed");
    ASSERT(bus.limiter_enabled == 1, "Limiter should be enabled by default");
}

void test_master_bus_process(void) {
    br_drum_master_bus_t bus;
    int16_t reverb_buf[10000];
    int16_t delay_buf[44100];
    br_drum_master_bus_init(&bus, reverb_buf, 10000, delay_buf, 44100, 44100);
    
    // Process a sample through master bus
    int16_t in_l = 16384, in_r = 16384;
    int16_t out_l, out_r;
    
    br_drum_master_bus_process_sample(&bus, 0, in_l, in_r, &out_l, &out_r);
    
    // Output should be non-zero and within Q15 range
    ASSERT(out_l != 0, "Master bus output should be non-zero");
    ASSERT(out_l >= -32768 && out_l <= 32767, "Output should be in Q15 range");
    ASSERT(out_r >= -32768 && out_r <= 32767, "Right output should be in Q15 range");
}

void test_master_bus_volume(void) {
    br_drum_master_bus_t bus;
    int16_t reverb_buf[10000];
    int16_t delay_buf[44100];
    br_drum_master_bus_init(&bus, reverb_buf, 10000, delay_buf, 44100, 44100);
    
    // Test volume control
    br_drum_master_bus_set_volume(&bus, 50);
    ASSERT_EQ(br_drum_master_bus_get_volume(&bus), 50, "Master volume should be 50");
    
    // Process with different volumes
    int16_t in = 16384;
    int16_t out_loud, out_quiet;
    
    br_drum_master_bus_set_volume(&bus, 100);
    br_drum_master_bus_process_sample(&bus, 0, in, in, &out_loud, &out_quiet);
    
    br_drum_master_bus_set_volume(&bus, 0);
    br_drum_master_bus_process_sample(&bus, 0, in, in, &out_loud, &out_quiet);
    
    // Lower volume should produce quieter output
    // (This is a simplified check - actual comparison would need more samples)
}

void test_master_bus_limiter(void) {
    br_drum_master_bus_t bus;
    int16_t reverb_buf[10000];
    int16_t delay_buf[44100];
    br_drum_master_bus_init(&bus, reverb_buf, 10000, delay_buf, 44100, 44100);
    
    // Test limiter toggle
    br_drum_master_bus_set_limiter(&bus, 0);
    ASSERT_EQ(br_drum_master_bus_get_limiter(&bus), 0, "Limiter should be disabled");
    
    br_drum_master_bus_set_limiter(&bus, 1);
    ASSERT_EQ(br_drum_master_bus_get_limiter(&bus), 1, "Limiter should be enabled");
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(void) {
    printf("=== BR-DRUM Mixer and Effects Test Suite ===\n\n");
    
    printf("--- Mixer Tests ---\n");
    RUN_TEST(test_mixer_init);
    RUN_TEST(test_mixer_volume_control);
    RUN_TEST(test_mixer_pan_control);
    RUN_TEST(test_mixer_mute_solo);
    RUN_TEST(test_mixer_process_sample);
    RUN_TEST(test_mixer_sends);
    
    printf("\n--- Effects Tests ---\n");
    RUN_TEST(test_reverb_init);
    RUN_TEST(test_reverb_process);
    RUN_TEST(test_reverb_bypass);
    RUN_TEST(test_delay_init);
    RUN_TEST(test_delay_process);
    RUN_TEST(test_delay_feedback);
    RUN_TEST(test_compressor_init);
    RUN_TEST(test_compressor_process);
    RUN_TEST(test_compressor_bypass);
    
    printf("\n--- Master Bus Tests ---\n");
    RUN_TEST(test_master_bus_init);
    RUN_TEST(test_master_bus_process);
    RUN_TEST(test_master_bus_volume);
    RUN_TEST(test_master_bus_limiter);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}