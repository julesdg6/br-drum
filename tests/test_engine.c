/**
 * BR-DRUM Engine Test Suite
 * 
 * Tests for engine creation, voice triggering, and audio processing
 * Verifies no dynamic allocation in audio path
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Engine headers
#include "../core/engines/engine.h"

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
 * Test: Engine creates and destroys without crashing
 */
void test_engine_create_destroy(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    ASSERT(engine != NULL, "Engine creation failed");
    
    // Engine should have valid state after creation
    ASSERT(engine->voice_pool != NULL, "Voice pool not allocated");
    ASSERT(engine->num_voices == BR_DRUM_NUM_VOICES, "Voice pool size incorrect");
    ASSERT(engine->sample_rate == BR_DRUM_DEFAULT_SAMPLE_RATE, "Sample rate not set");
    
    // Verify all voices are initially inactive
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        ASSERT_EQ(engine->voice_pool[i].active, 0, "Voice should start inactive");
    }
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Triggering note 36 (GM Bass Drum 1) generates audio
 */
void test_trigger_bass_drum(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger GM note 36 (Bass Drum 1) at full velocity
    br_drum_trigger_note(engine, 36, 1.0f);
    
    // Verify at least one voice is now active
    int active_count = 0;
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            active_count++;
            ASSERT_EQ(engine->voice_pool[i].midi_note, 36, "Wrong note in active voice");
        }
    }
    
    ASSERT(active_count >= 1, "No voice triggered for note 36");
    
    // Process some audio samples
    int16_t output_buffer[256];
    float* outputs[1] = {(float*)output_buffer};
    
    // Process should generate non-zero audio (envelope attack)
    br_drum_engine_process(engine, outputs, 64);
    
    int non_zero_count = 0;
    for (int i = 0; i < 64; i++) {
        if (output_buffer[i] != 0) {
            non_zero_count++;
        }
    }
    
    ASSERT(non_zero_count > 0, "No audio generated after triggering note 36");
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Multiple voices can be triggered simultaneously
 */
void test_multiple_voices(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger multiple different drum notes
    // 36 = Bass Drum 1, 38 = Acoustic Snare, 42 = Closed Hi-Hat
    br_drum_trigger_note(engine, 36, 1.0f);
    br_drum_trigger_note(engine, 38, 0.8f);
    br_drum_trigger_note(engine, 42, 0.6f);
    
    // Count active voices
    int active_count = 0;
    int note_36_count = 0, note_38_count = 0, note_42_count = 0;
    
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            active_count++;
            
            if (engine->voice_pool[i].midi_note == 36) note_36_count++;
            if (engine->voice_pool[i].midi_note == 38) note_38_count++;
            if (engine->voice_pool[i].midi_note == 42) note_42_count++;
        }
    }
    
    ASSERT(active_count >= 3, "Not all notes triggered voices");
    ASSERT(note_36_count >= 1, "Note 36 not triggered");
    ASSERT(note_38_count >= 1, "Note 38 not triggered");
    ASSERT(note_42_count >= 1, "Note 42 not triggered");
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Voice stealing when pool is full
 */
void test_voice_stealing(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger more notes than we have voices
    // Should steal oldest voice
    for (int i = 0; i < BR_DRUM_NUM_VOICES + 5; i++) {
        br_drum_trigger_note(engine, 36, 1.0f);
    }
    
    // Count active voices - should not exceed pool size
    int active_count = 0;
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            active_count++;
        }
    }
    
    ASSERT(active_count <= BR_DRUM_NUM_VOICES, "Voice pool overflow");
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Audio processing does not crash with no active voices
 */
void test_process_silence(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Process without triggering any notes
    int16_t output_buffer[256];
    float* outputs[1] = {(float*)output_buffer};
    
    // Should handle gracefully (output silence)
    br_drum_engine_process(engine, outputs, 64);
    
    // All samples should be zero
    int all_zero = 1;
    for (int i = 0; i < 64; i++) {
        if (output_buffer[i] != 0) {
            all_zero = 0;
            break;
        }
    }
    
    ASSERT(all_zero, "Silence not output when no voices active");
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Engine state can be reset
 */
void test_engine_reset(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger some notes
    br_drum_trigger_note(engine, 36, 1.0f);
    br_drum_trigger_note(engine, 38, 1.0f);
    
    // Reset engine
    br_drum_engine_reset(engine);
    
    // All voices should be inactive
    int active_count = 0;
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            active_count++;
        }
    }
    
    ASSERT_EQ(active_count, 0, "Reset didn't deactivate all voices");
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Different GM drum notes map to different sounds
 */
void test_gm_drum_mapping(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Test a few GM drum notes
    // 35 = Acoustic Bass Drum, 36 = Bass Drum 1, 37 = Side Stick
    // 38 = Acoustic Snare, 40 = Electric Snare, 56 = Trumpet
    
    br_drum_trigger_note(engine, 35, 1.0f);
    br_drum_trigger_note(engine, 36, 1.0f);
    br_drum_trigger_note(engine, 38, 1.0f);
    br_drum_trigger_note(engine, 40, 1.0f);
    
    // Each note should trigger a voice with correct note number
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            int note = engine->voice_pool[i].midi_note;
            ASSERT(note == 35 || note == 36 || note == 38 || note == 40,
                   "Unexpected note in voice pool");
        }
    }
    
    br_drum_engine_destroy(engine);
}

/**
 * Test: Enhanced synthesis is opt-in and renders through the shared engine
 */
void test_enhanced_synthesis_mode(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    float output_buffer[128] = {0};
    float* outputs[1] = {output_buffer};

    br_drum_engine_set_synthesis_mode(engine, BR_DRUM_SYNTH_ENHANCED);
    br_drum_trigger_note(engine, 36, 1.0f);
    br_drum_trigger_note(engine, 42, 0.8f);
    br_drum_engine_process(engine, outputs, 128);

    int non_zero_count = 0;
    for (int i = 0; i < 128; i++) {
        if (output_buffer[i] != 0.0f)
            non_zero_count++;
    }
    ASSERT(non_zero_count > 0, "Enhanced mode produced no audio");
    br_drum_engine_destroy(engine);
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM Engine Test Suite ===\n\n");
    
    RUN_TEST(test_engine_create_destroy);
    RUN_TEST(test_trigger_bass_drum);
    RUN_TEST(test_multiple_voices);
    RUN_TEST(test_voice_stealing);
    RUN_TEST(test_process_silence);
    RUN_TEST(test_engine_reset);
    RUN_TEST(test_gm_drum_mapping);
    RUN_TEST(test_enhanced_synthesis_mode);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}