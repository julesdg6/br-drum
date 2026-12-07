/**
 * BR-DRUM LinnDrum Style Models - Test Suite
 * 
 * Tests for LinnDrum drum sounds: kick, snare, clap, toms, cowbell
 * Following TDD approach - tests written before implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../core/engines/linndrum_drum.h"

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

/**
 * Test: LinnDrum kick drum initialization and trigger
 */
void test_linndrum_kick_init_trigger(void) {
    br_drum_linndrum_kick_t kick;
    br_drum_linndrum_kick_params_t params = {
        .start_frequency = 50.0f,
        .end_frequency = 35.0f,
        .pitch_decay_time_ms = 60.0f,
        .amplitude_decay_time_ms = 600.0f,
        .punch_amount = 0.7f
    };
    
    br_drum_linndrum_kick_init(&kick, &params, 44100);
    ASSERT_EQ(kick.active, 0, "Kick should be inactive after init");
    
    br_drum_linndrum_kick_trigger(&kick, 0.8f, 44100);
    ASSERT_EQ(kick.active, 1, "Kick should be active after trigger");
}

/**
 * Test: LinnDrum kick generates audio with long decay
 */
void test_linndrum_kick_audio_generation(void) {
    br_drum_linndrum_kick_t kick;
    br_drum_linndrum_kick_params_t params = {
        .start_frequency = 50.0f,
        .end_frequency = 35.0f,
        .pitch_decay_time_ms = 60.0f,
        .amplitude_decay_time_ms = 600.0f,
        .punch_amount = 0.7f
    };
    
    br_drum_linndrum_kick_init(&kick, &params, 44100);
    br_drum_linndrum_kick_trigger(&kick, 1.0f, 44100);
    
    // Generate samples - should have audio for extended time (long decay)
    int non_zero_count = 0;
    for (int i = 0; i < 26460; i++) {  // ~600ms at 44.1kHz
        int16_t sample = br_drum_linndrum_kick_next(&kick);
        if (sample != 0) {
            non_zero_count++;
        }
    }
    
    ASSERT(non_zero_count > 20000, "Kick should have long decay (~600ms)");
}

/**
 * Test: LinnDrum snare initialization and characteristics
 */
void test_linndrum_snare_init_trigger(void) {
    br_drum_linndrum_snare_t snare;
    br_drum_linndrum_snare_params_t params = {
        .membrane_frequency = 180.0f,
        .noise_amount = 0.6f,
        .crack_amount = 0.8f,
        .amplitude_decay_time_ms = 200.0f
    };
    
    br_drum_linndrum_snare_init(&snare, &params, 44100);
    ASSERT_EQ(snare.active, 0, "Snare should be inactive after init");
    
    br_drum_linndrum_snare_trigger(&snare, 0.9f, 44100);
    ASSERT_EQ(snare.active, 1, "Snare should be active after trigger");
}

/**
 * Test: LinnDrum snare generates distinctive crack sound
 */
void test_linndrum_snare_crack_character(void) {
    br_drum_linndrum_snare_t snare;
    br_drum_linndrum_snare_params_t params = {
        .membrane_frequency = 180.0f,
        .noise_amount = 0.6f,
        .crack_amount = 0.8f,
        .amplitude_decay_time_ms = 200.0f
    };
    
    br_drum_linndrum_snare_init(&snare, &params, 44100);
    br_drum_linndrum_snare_trigger(&snare, 1.0f, 44100);
    
    // First few samples should have high crack content
    int32_t max_sample = 0;
    for (int i = 0; i < 50; i++) {
        int16_t sample = br_drum_linndrum_snare_next(&snare);
        int32_t abs_sample = sample < 0 ? -sample : sample;
        if (abs_sample > max_sample) {
            max_sample = abs_sample;
        }
    }
    
    ASSERT(max_sample > 15000, "Snare should have distinctive initial crack");
}

/**
 * Test: LinnDrum clap with layered noise bursts
 */
void test_linndrum_clap_init_trigger(void) {
    br_drum_linndrum_clap_t clap;
    br_drum_linndrum_clap_params_t params = {
        .noise_amount = 0.9f,
        .comb_filter_delay_ms = 1.0f,
        .amplitude_decay_time_ms = 250.0f
    };
    
    br_drum_linndrum_clap_init(&clap, &params, 44100);
    ASSERT_EQ(clap.active, 0, "Clap should be inactive after init");
    
    br_drum_linndrum_clap_trigger(&clap, 1.0f, 44100);
    ASSERT_EQ(clap.active, 1, "Clap should be active after trigger");
}

/**
 * Test: LinnDrum clap generates multiple noise bursts
 */
void test_linndrum_clap_burst_pattern(void) {
    br_drum_linndrum_clap_t clap;
    br_drum_linndrum_clap_params_t params = {
        .noise_amount = 0.9f,
        .comb_filter_delay_ms = 1.0f,
        .amplitude_decay_time_ms = 250.0f
    };
    
    br_drum_linndrum_clap_init(&clap, &params, 44100);
    br_drum_linndrum_clap_trigger(&clap, 1.0f, 44100);
    
    // Generate samples - should have characteristic burst pattern
    int peak_count = 0;
    int32_t prev_sample = 0;
    
    for (int i = 0; i < 11025; i++) {  // ~250ms
        int16_t sample = br_drum_linndrum_clap_next(&clap);
        
        // Detect peaks in amplitude envelope
        if (sample > prev_sample && sample > 10000) {
            peak_count++;
        }
        prev_sample = sample;
    }
    
    ASSERT(peak_count >= 3, "Clap should have multiple noise bursts");
}

/**
 * Test: LinnDrum tom with pitched tonal character
 */
void test_linndrum_tom_init_trigger(void) {
    br_drum_linndrum_tom_t tom;
    br_drum_linndrum_tom_params_t params = {
        .base_frequency = 120.0f,
        .pitch_ratio = 1.5f,
        .amplitude_decay_time_ms = 400.0f
    };
    
    br_drum_linndrum_tom_init(&tom, &params, 44100);
    ASSERT_EQ(tom.active, 0, "Tom should be inactive after init");
    
    br_drum_linndrum_tom_trigger(&tom, 0.8f, 44100);
    ASSERT_EQ(tom.active, 1, "Tom should be active after trigger");
}

/**
 * Test: LinnDrum tom has clear tonal pitch
 */
void test_linndrum_tom_pitched_character(void) {
    br_drum_linndrum_tom_t tom;
    br_drum_linndrum_tom_params_t params = {
        .base_frequency = 120.0f,
        .pitch_ratio = 1.5f,
        .amplitude_decay_time_ms = 400.0f
    };
    
    br_drum_linndrum_tom_init(&tom, &params, 44100);
    br_drum_linndrum_tom_trigger(&tom, 1.0f, 44100);
    
    // Generate samples and check for periodicity (tonal character)
    int32_t zero_crossings = 0;
    int32_t prev_sign = 0;
    
    for (int i = 0; i < 8820; i++) {  // ~200ms
        int16_t sample = br_drum_linndrum_tom_next(&tom);
        int32_t sign = (sample > 0) ? 1 : -1;
        
        if (sign != prev_sign && prev_sign != 0) {
            zero_crossings++;
        }
        prev_sign = sign;
    }
    
    // Should have regular zero crossings indicating tonal pitch
    ASSERT(zero_crossings > 50, "Tom should have clear tonal pitch");
}

/**
 * Test: LinnDrum cowbell with two square waves through bandpass
 */
void test_linndrum_cowbell_init_trigger(void) {
    br_drum_linndrum_cowbell_t cowbell;
    br_drum_linndrum_cowbell_params_t params = {
        .frequency_low = 660.0f,
        .frequency_high = 800.0f,
        .bandpass_frequency = 2600.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    br_drum_linndrum_cowbell_init(&cowbell, &params, 44100);
    ASSERT_EQ(cowbell.active, 0, "Cowbell should be inactive after init");
    
    br_drum_linndrum_cowbell_trigger(&cowbell, 1.0f, 44100);
    ASSERT_EQ(cowbell.active, 1, "Cowbell should be active after trigger");
}

/**
 * Test: LinnDrum cowbell has characteristic dual square wave sound
 */
void test_linndrum_cowbell_dual_square_waves(void) {
    br_drum_linndrum_cowbell_t cowbell;
    br_drum_linndrum_cowbell_params_t params = {
        .frequency_low = 660.0f,
        .frequency_high = 800.0f,
        .bandpass_frequency = 2600.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    
    br_drum_linndrum_cowbell_init(&cowbell, &params, 44100);
    br_drum_linndrum_cowbell_trigger(&cowbell, 1.0f, 44100);
    
    // Generate samples - should have high frequency content from square waves
    int32_t high_freq_energy = 0;
    int32_t prev_sample = 0;
    
    for (int i = 0; i < 4410; i++) {  // ~100ms
        int16_t sample = br_drum_linndrum_cowbell_next(&cowbell);
        
        // Detect high frequency changes (square waves have sharp transitions)
        if ((sample - prev_sample) > 5000 || (prev_sample - sample) > 5000) {
            high_freq_energy++;
        }
        prev_sample = sample;
    }
    
    ASSERT(high_freq_energy > 100, "Cowbell should have dual square wave character");
}

/**
 * Test: LinnDrum GM note mapping for kick drums
 */
void test_linndrum_gm_kick_mapping(void) {
    // Note 35: Bass Drum 2 (alternative kick)
    // Note 36: Bass Drum 1 (main kick)
    
    br_drum_linndrum_note_t note35 = br_drum_linndrum_get_note(35);
    ASSERT_EQ(note35.type, BR_DRUM_LINNRUM_KICK_ALT, "Note 35 should be alternative kick");
    
    br_drum_linndrum_note_t note36 = br_drum_linndrum_get_note(36);
    ASSERT_EQ(note36.type, BR_DRUM_LINNRUM_KICK_MAIN, "Note 36 should be main kick");
}

/**
 * Test: LinnDrum GM note mapping for snare and clap
 */
void test_linndrum_gm_snare_clap_mapping(void) {
    // Note 38: Acoustic Snare
    br_drum_linndrum_note_t note38 = br_drum_linndrum_get_note(38);
    ASSERT_EQ(note38.type, BR_DRUM_LINNRUM_SNARE, "Note 38 should be snare");
    
    // Note 39: Hand Clap
    br_drum_linndrum_note_t note39 = br_drum_linndrum_get_note(39);
    ASSERT_EQ(note39.type, BR_DRUM_LINNRUM_CLAP, "Note 39 should be clap");
}

/**
 * Test: LinnDrum GM note mapping for cowbell and toms
 */
void test_linndrum_gm_cowbell_tom_mapping(void) {
    // Note 56: Cowbell
    br_drum_linndrum_note_t note56 = br_drum_linndrum_get_note(56);
    ASSERT_EQ(note56.type, BR_DRUM_LINNRUM_COWBELL, "Note 56 should be cowbell");
    
    // Notes 41-48: Toms (floor to high) - test specific notes that are mapped
    int tom_notes[] = {41, 43, 45, 47, 48};
    for (int i = 0; i < 5; i++) {
        int note = tom_notes[i];
        br_drum_linndrum_note_t tom_note = br_drum_linndrum_get_note(note);
        ASSERT_EQ(tom_note.type, BR_DRUM_LINNRUM_TOM, "Tom notes should be toms");
    }
}

/**
 * Test: LinnDrum note mapping returns correct parameters
 */
void test_linndrum_note_parameters(void) {
    br_drum_linndrum_note_t note36 = br_drum_linndrum_get_note(36);
    ASSERT(note36.params.kick.start_frequency > 0, "Kick should have valid start frequency");
    ASSERT(note36.params.kick.amplitude_decay_time_ms >= 500.0f, 
           "LinnDrum kick should have longer decay than 808");
    
    br_drum_linndrum_note_t note56 = br_drum_linndrum_get_note(56);
    ASSERT_EQ(note56.params.cowbell.frequency_low, 660.0f, "Cowbell low freq should be 660Hz");
    ASSERT_EQ(note56.params.cowbell.frequency_high, 800.0f, "Cowbell high freq should be 800Hz");
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM LinnDrum Test Suite ===\n\n");
    
    RUN_TEST(test_linndrum_kick_init_trigger);
    RUN_TEST(test_linndrum_kick_audio_generation);
    RUN_TEST(test_linndrum_snare_init_trigger);
    RUN_TEST(test_linndrum_snare_crack_character);
    RUN_TEST(test_linndrum_clap_init_trigger);
    RUN_TEST(test_linndrum_clap_burst_pattern);
    RUN_TEST(test_linndrum_tom_init_trigger);
    RUN_TEST(test_linndrum_tom_pitched_character);
    RUN_TEST(test_linndrum_cowbell_init_trigger);
    RUN_TEST(test_linndrum_cowbell_dual_square_waves);
    RUN_TEST(test_linndrum_gm_kick_mapping);
    RUN_TEST(test_linndrum_gm_snare_clap_mapping);
    RUN_TEST(test_linndrum_gm_cowbell_tom_mapping);
    RUN_TEST(test_linndrum_note_parameters);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}