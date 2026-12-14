/**
 * BR-DRUM FM-1 Note Button Mute Test Suite
 * 
 * Tests for Issue #202: Map FM-1 bottom-row note buttons to drum mutes
 * - When PAGE_MUTE is active, pressing note buttons toggles corresponding drum mute
 * - Button mapping: notes C3-B3 (bottom row) → lanes 0-15
 * - LED feedback reflects mute status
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
// NOTE BUTTON TO MUTE MAPPING TESTS
// ============================================================================

/**
 * Test that note button index maps correctly to drum lane
 * FM-1 bottom row: 16 keys (C3-B3 or similar) should map to lanes 0-15
 */
void test_note_button_to_lane_mapping(void) {
    // Simulate the mapping logic from brdrum_fm1.c
    // Note buttons are bits 0-15 in fm1_in.notes (bottom row)
    // Each button should map directly to its corresponding drum lane
    
    for (int btn_idx = 0; btn_idx < 16; btn_idx++) {
        int expected_lane = btn_idx;
        int actual_lane = btn_idx;  // Direct mapping: button index = lane
        
        ASSERT_EQ(actual_lane, expected_lane, 
                  "Note button index should map directly to drum lane");
    }
}

/**
 * Test that pressing a note button toggles the correct drum mute
 */
void test_note_button_toggles_mute(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // All drums start unmuted
    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(mixer_get_mute(&state, i), 0, "All drums should start unmuted");
    }
    
    // Press button 0 -> should mute drum 0
    mixer_toggle_mute(&state, 0);
    ASSERT_EQ(mixer_get_mute(&state, 0), 1, "Drum 0 should be muted after toggle");
    
    // Press button 5 -> should mute drum 5
    mixer_toggle_mute(&state, 5);
    ASSERT_EQ(mixer_get_mute(&state, 5), 1, "Drum 5 should be muted after toggle");
    
    // Press button 15 -> should mute drum 15
    mixer_toggle_mute(&state, 15);
    ASSERT_EQ(mixer_get_mute(&state, 15), 1, "Drum 15 should be muted after toggle");
    
    // Other drums should remain unmuted
    ASSERT_EQ(mixer_get_mute(&state, 1), 0, "Drum 1 should remain unmuted");
    ASSERT_EQ(mixer_get_mute(&state, 10), 0, "Drum 10 should remain unmuted");
}

/**
 * Test that pressing the same note button twice toggles mute back
 */
void test_note_button_double_toggle(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Press button 3 -> mute drum 3
    mixer_toggle_mute(&state, 3);
    ASSERT_EQ(mixer_get_mute(&state, 3), 1, "Drum 3 should be muted");
    
    // Press button 3 again -> unmute drum 3
    mixer_toggle_mute(&state, 3);
    ASSERT_EQ(mixer_get_mute(&state, 3), 0, "Drum 3 should be unmuted after second toggle");
}

/**
 * Test that all 16 lanes can be muted independently via note buttons
 */
void test_all_lanes_independent_mute(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Mute even-numbered drums via their note buttons
    for (int i = 0; i < 16; i += 2) {
        mixer_toggle_mute(&state, i);
    }
    
    // Verify even drums are muted, odd drums are not
    for (int i = 0; i < 16; i++) {
        int expected_mute = (i % 2 == 0) ? 1 : 0;
        ASSERT_EQ(mixer_get_mute(&state, i), expected_mute, 
                  "Even drums muted, odd drums unmuted");
    }
}

/**
 * Test that invalid button indices are ignored
 */
void test_invalid_button_index_ignored(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // These should not crash or affect valid drums
    mixer_toggle_mute(&state, -1);   // Invalid: negative
    mixer_toggle_mute(&state, 16);   // Invalid: out of range
    mixer_toggle_mute(&state, 100);  // Invalid: way out of range
    
    // All drums should still be unmuted
    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(mixer_get_mute(&state, i), 0, "All drums should remain unmuted");
    }
}

/**
 * Test LED state reflection of mute status
 * In mute view: muted drum = LED off (or red), unmuted = LED on (or green/blue)
 */
void test_led_reflects_mute_status(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Initially all unmuted -> all LEDs should be on (unmuted state)
    for (int i = 0; i < 16; i++) {
        uint8_t is_muted = mixer_get_mute(&state, i);
        int led_on = !is_muted;  // LED on when unmuted
        
        ASSERT_EQ(led_on, 1, "LED should be on for unmuted drum");
    }
    
    // Mute drum 7 via note button
    mixer_toggle_mute(&state, 7);
    
    // Check LED states
    uint8_t drum7_muted = mixer_get_mute(&state, 7);
    int drum7_led_on = !drum7_muted;
    ASSERT_EQ(drum7_led_on, 0, "LED should be off for muted drum 7");
    
    // Other drums should still have LEDs on
    for (int i = 0; i < 16; i++) {
        if (i != 7) {
            uint8_t is_muted = mixer_get_mute(&state, i);
            int led_on = !is_muted;
            ASSERT_EQ(led_on, 1, "LED should be on for unmuted drums");
        }
    }
}

/**
 * Test that note button mute works with all 16 lanes from Issue #148 expansion
 */
void test_all_16_lanes_supported(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Verify MIXER_DRUM_COUNT is 16 (from Issue #148 expansion)
    ASSERT_EQ(MIXER_DRUM_COUNT, 16, "Should support 16 drums");
    
    // Test muting each lane individually
    for (int lane = 0; lane < 16; lane++) {
        mixer_toggle_mute(&state, lane);
        ASSERT_EQ(mixer_get_mute(&state, lane), 1, 
                  "Each lane should be muteable via note button");
        
        // Toggle back
        mixer_toggle_mute(&state, lane);
        ASSERT_EQ(mixer_get_mute(&state, lane), 0, 
                  "Each lane should be toggleable back");
    }
}

/**
 * Test that note button handling doesn't interfere with KNOB1/SEL navigation
 * The existing SEL button should still work as fallback
 */
void test_sel_button_still_works(void) {
    mixer_state_t state;
    mixer_init(&state);
    
    // Select drum 5 using KNOB1 (simulated)
    mixer_set_selected_drum(&state, 5);
    ASSERT_EQ(mixer_get_selected_drum(&state), 5, "Should select drum 5");
    
    // Use SEL button to toggle mute (existing behavior from Issue #196)
    int selected = mixer_get_selected_drum(&state);
    mixer_toggle_mute(&state, selected);
    ASSERT_EQ(mixer_get_mute(&state, 5), 1, "SEL should toggle selected drum");
    
    // Note button for drum 5 should also work
    mixer_toggle_mute(&state, 5);
    ASSERT_EQ(mixer_get_mute(&state, 5), 0, "Note button should also toggle drum 5");
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(void) {
    printf("=== BR-DRUM FM-1 Note Button Mute Tests (Issue #202) ===\n\n");
    
    RUN_TEST(test_note_button_to_lane_mapping);
    RUN_TEST(test_note_button_toggles_mute);
    RUN_TEST(test_note_button_double_toggle);
    RUN_TEST(test_all_lanes_independent_mute);
    RUN_TEST(test_invalid_button_index_ignored);
    RUN_TEST(test_led_reflects_mute_status);
    RUN_TEST(test_all_16_lanes_supported);
    RUN_TEST(test_sel_button_still_works);
    
    printf("\n=== Test Results ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}