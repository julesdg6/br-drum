/**
 * BR-DRUM FM-1 Mixer Controls Test Suite
 * 
 * Tests for Issue #196: ATM Jumble Henge-style mixer controls
 * - Tighten macro (shortens drum tails, tightens envelopes)
 * - Sidechain/kick compression (ducking amount)
 * - 16-drum mute view with individual toggles
 * - State preservation when navigating away and back
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

// Include the mixer header under test
#include "../platforms/fm1/firmware/mixer.h"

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

#define RUN_TEST(func) do { \
    printf("Running %s...\n", #func); \
    func(); \
    tests_passed++; \
} while(0)

// ============================================================================
// MIXER STATE INITIALIZATION TESTS
// ============================================================================

void test_mixer_state_init(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Default values should be neutral (no tightening, no sidechain)
    ASSERT_EQ(state.tighten_amount, 0, "Default tighten should be 0");
    ASSERT_EQ(state.sidechain_amount, 0, "Default sidechain should be 0");
    
    // All drums should be unmuted by default
    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(state.drum_mute[i], 0, "All drums should start unmuted");
    }
}

// ============================================================================
// TIGHTEN PARAMETER TESTS
// ============================================================================

void test_tighten_bounds(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test setting tighten within bounds
    mixer_set_tighten(&state, 64);
    ASSERT_EQ(state.tighten_amount, 64, "Tighten should be 64");
    
    // Test clamping at max (127)
    mixer_set_tighten(&state, 200);
    ASSERT_EQ(state.tighten_amount, 127, "Tighten should clamp to 127");
    
    // Test clamping at min (0) - using signed arithmetic
    mixer_set_tighten(&state, 50);
    ASSERT_EQ(state.tighten_amount, 50, "Tighten should be 50");
}

void test_tighten_increment_decrement(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test increment
    mixer_adjust_tighten(&state, 10);
    ASSERT_EQ(state.tighten_amount, 10, "Tighten should be 10 after +10");
    
    // Test decrement
    mixer_adjust_tighten(&state, -5);
    ASSERT_EQ(state.tighten_amount, 5, "Tighten should be 5 after -5");
    
    // Test clamping on negative overflow
    mixer_adjust_tighten(&state, -100);
    ASSERT_EQ(state.tighten_amount, 0, "Tighten should clamp to 0");
}

// ============================================================================
// SIDECHAIN PARAMETER TESTS
// ============================================================================

void test_sidechain_bounds(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test setting sidechain within bounds
    mixer_set_sidechain(&state, 100);
    ASSERT_EQ(state.sidechain_amount, 100, "Sidechain should be 100");
    
    // Test clamping at max (127)
    mixer_set_sidechain(&state, 255);
    ASSERT_EQ(state.sidechain_amount, 127, "Sidechain should clamp to 127");
}

void test_sidechain_increment_decrement(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test increment
    mixer_adjust_sidechain(&state, 20);
    ASSERT_EQ(state.sidechain_amount, 20, "Sidechain should be 20 after +20");
    
    // Test decrement
    mixer_adjust_sidechain(&state, -10);
    ASSERT_EQ(state.sidechain_amount, 10, "Sidechain should be 10 after -10");
}

// ============================================================================
// MUTE TOGGLE TESTS
// ============================================================================

void test_mute_toggle_all_drums(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Toggle mute for all 16 drums
    for (int i = 0; i < 16; i++) {
        mixer_toggle_mute(&state, i);
        ASSERT_EQ(state.drum_mute[i], 1, "Drum should be muted after toggle");
    }
    
    // Toggle all back off
    for (int i = 0; i < 16; i++) {
        mixer_toggle_mute(&state, i);
        ASSERT_EQ(state.drum_mute[i], 0, "Drum should be unmuted after second toggle");
    }
}

void test_mute_individual_drums(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Mute specific drums
    mixer_toggle_mute(&state, 0);   // Kick
    mixer_toggle_mute(&state, 5);   // Tom low
    mixer_toggle_mute(&state, 15);  // Last drum
    
    ASSERT_EQ(state.drum_mute[0], 1, "Drum 0 should be muted");
    ASSERT_EQ(state.drum_mute[1], 0, "Drum 1 should not be muted");
    ASSERT_EQ(state.drum_mute[5], 1, "Drum 5 should be muted");
    ASSERT_EQ(state.drum_mute[14], 0, "Drum 14 should not be muted");
    ASSERT_EQ(state.drum_mute[15], 1, "Drum 15 should be muted");
}

void test_mute_invalid_index(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // These should not crash or modify state
    mixer_toggle_mute(&state, -1);
    mixer_toggle_mute(&state, 16);
    mixer_toggle_mute(&state, 100);
    
    // State should remain unchanged
    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(state.drum_mute[i], 0, "Invalid indices should not affect state");
    }
}

// ============================================================================
// STATE PRESERVATION TESTS
// ============================================================================

void test_state_preservation(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Set some values
    mixer_set_tighten(&state, 75);
    mixer_set_sidechain(&state, 42);
    mixer_toggle_mute(&state, 3);
    mixer_toggle_mute(&state, 7);
    
    // Copy state (simulating navigation away)
    mixer_state_t saved_state = state;
    
    // Modify original
    mixer_set_tighten(&state, 0);
    mixer_set_sidechain(&state, 0);
    mixer_toggle_mute(&state, 3);  // Unmute drum 3
    
    // Restore from saved (simulating navigation back)
    state = saved_state;
    
    // Verify preservation
    ASSERT_EQ(state.tighten_amount, 75, "Tighten should be preserved");
    ASSERT_EQ(state.sidechain_amount, 42, "Sidechain should be preserved");
    ASSERT_EQ(state.drum_mute[3], 1, "Drum 3 mute should be preserved");
    ASSERT_EQ(state.drum_mute[7], 1, "Drum 7 mute should be preserved");
}

void test_tighten_effect_calculation(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test tighten factor calculation (0-127 maps to envelope scaling)
    mixer_set_tighten(&state, 0);
    int32_t factor_low = mixer_get_tighten_factor(&state);
    
    mixer_set_tighten(&state, 127);
    int32_t factor_high = mixer_get_tighten_factor(&state);
    
    // Higher tighten should result in smaller factor (shorter envelopes)
    ASSERT(factor_low > factor_high, "Higher tighten should reduce envelope duration");
    
    // At 0 tighten, factor should be 1.0 (Q15: 32768)
    ASSERT_EQ(factor_low, 32768, "Factor at 0 tighten should be 1.0 in Q15");
}

void test_sidechain_duck_calculation(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Test sidechain duck amount calculation
    mixer_set_sidechain(&state, 0);
    int32_t duck_none = mixer_get_sidechain_duck(&state);
    
    mixer_set_sidechain(&state, 127);
    int32_t duck_max = mixer_get_sidechain_duck(&state);
    
    // Higher sidechain should result in more ducking (smaller gain)
    ASSERT(duck_none > duck_max, "Higher sidechain should reduce gain more");
    
    // At 0 sidechain, no ducking (gain = 1.0 = Q15: 32768)
    ASSERT_EQ(duck_none, 32768, "Duck at 0 sidechain should be 1.0 in Q15");
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(void) {
    printf("=== BR-DRUM FM-1 Mixer Controls Test Suite ===\n\n");
    
    RUN_TEST(test_mixer_state_init);
    RUN_TEST(test_tighten_bounds);
    RUN_TEST(test_tighten_increment_decrement);
    RUN_TEST(test_sidechain_bounds);
    RUN_TEST(test_sidechain_increment_decrement);
    RUN_TEST(test_mute_toggle_all_drums);
    RUN_TEST(test_mute_individual_drums);
    RUN_TEST(test_mute_invalid_index);
    RUN_TEST(test_state_preservation);
    RUN_TEST(test_tighten_effect_calculation);
    RUN_TEST(test_sidechain_duck_calculation);
    
    printf("\n=== Results ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}
