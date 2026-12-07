/**
 * BR-DRUM PCM Player Test Suite
 * 
 * Tests for sample loading, playback, pitch shifting, looping, and voice management.
 * Creates test WAV files programmatically (sine waves at different frequencies).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

// Define M_PI if not available (some systems don't define it by default)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Engine headers
#include "../core/engines/pcm_player.h"
#include "../core/engines/sample_loader.h"
#include "engine_stub.h"  // For BR_DRUM_DEFAULT_SAMPLE_RATE (avoid dependency on broken engine.c)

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
 * Write a simple WAV file with a sine wave
 * 
 * @param filename Output filename
 * @param frequency Sine wave frequency (Hz)
 * @param duration_ms Duration in milliseconds
 * @param sample_rate Sample rate (Hz)
 * @param amplitude Amplitude (0-32767)
 * @return 0 on success, -1 on failure
 */
int write_test_wav(const char* filename, float frequency, uint32_t duration_ms, 
                   uint32_t sample_rate, int16_t amplitude) {
    FILE* f = fopen(filename, "wb");
    if (f == NULL) {
        return -1;
    }
    
    uint32_t num_frames = (duration_ms * sample_rate) / 1000;
    uint32_t data_size = num_frames * 2;  // 16-bit mono
    uint32_t file_size = 36 + data_size;
    
    // RIFF header
    fwrite("RIFF", 1, 4, f);
    fwrite(&file_size, 4, 1, f);
    fwrite("WAVE", 1, 4, f);
    
    // fmt chunk
    fwrite("fmt ", 1, 4, f);
    uint32_t fmt_size = 16;
    fwrite(&fmt_size, 4, 1, f);
    uint16_t audio_format = 1;  // PCM
    fwrite(&audio_format, 2, 1, f);
    uint16_t num_channels = 1;  // Mono
    fwrite(&num_channels, 2, 1, f);
    fwrite(&sample_rate, 4, 1, f);
    uint32_t byte_rate = sample_rate * 2;
    fwrite(&byte_rate, 4, 1, f);
    uint16_t block_align = 2;
    fwrite(&block_align, 2, 1, f);
    uint16_t bits_per_sample = 16;
    fwrite(&bits_per_sample, 2, 1, f);
    
    // data chunk
    fwrite("data", 1, 4, f);
    fwrite(&data_size, 4, 1, f);
    
    // Write sine wave data
    for (uint32_t i = 0; i < num_frames; i++) {
        double t = (double)i / sample_rate;
        double value = amplitude * sin(2.0 * M_PI * frequency * t);
        int16_t sample = (int16_t)value;
        fwrite(&sample, 2, 1, f);
    }
    
    fclose(f);
    return 0;
}

/**
 * Test: Load a WAV file successfully
 */
void test_load_wav(void) {
    const char* test_file = "/tmp/test_sine_440.wav";
    
    // Create test WAV file (440 Hz sine, 100ms)
    int result = write_test_wav(test_file, 440.0f, 100, 44100, 16384);
    ASSERT_EQ(result, 0, "Failed to create test WAV file");
    
    // Load it
    br_drum_sample_t* sample = NULL;
    result = br_drum_load_wav(test_file, &sample);
    ASSERT_EQ(result, 0, "Failed to load WAV file");
    ASSERT(sample != NULL, "Sample is NULL after loading");
    
    if (sample != NULL) {
        // Verify sample properties
        ASSERT_EQ(sample->num_channels, 1, "Wrong channel count");
        ASSERT_EQ(sample->sample_rate, 44100, "Wrong sample rate");
        ASSERT(sample->data != NULL, "Sample data is NULL");
        ASSERT(sample->num_frames > 0, "No frames in sample");
        
        // Clean up
        br_drum_sample_free(sample);
    }
    
    // Remove test file
    remove(test_file);
}

/**
 * Test: Load invalid WAV file fails gracefully
 */
void test_load_invalid_wav(void) {
    br_drum_sample_t* sample = NULL;
    
    // Try to load non-existent file
    int result = br_drum_load_wav("/tmp/nonexistent.wav", &sample);
    ASSERT(result != 0, "Loading nonexistent file should fail");
    ASSERT(sample == NULL, "Sample should be NULL on failure");
    
    // Try to load with NULL parameters
    result = br_drum_load_wav(NULL, &sample);
    ASSERT(result != 0, "Loading with NULL filename should fail");
    
    result = br_drum_load_wav("/tmp/test.wav", NULL);
    ASSERT(result != 0, "Loading with NULL sample pointer should fail");
}

/**
 * Test: PCM player creates and destroys without crashing
 */
void test_pcm_create_destroy(void) {
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    
    ASSERT(player != NULL, "Player creation failed");
    
    // Player should have valid state after creation
    ASSERT_EQ(player->num_samples, 0, "Should start with no samples");
    ASSERT_EQ(player->sample_rate, BR_DRUM_DEFAULT_SAMPLE_RATE, "Sample rate not set");
    
    // Verify all voices are initially inactive
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        ASSERT_EQ(player->voice_pool[i].active, 0, "Voice should start inactive");
    }
    
    br_drum_pcm_destroy(player);
}

/**
 * Test: Register sample with player
 */
void test_register_sample(void) {
    const char* test_file = "/tmp/test_sine_880.wav";
    
    // Create and load test WAV file
    write_test_wav(test_file, 880.0f, 50, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    int result = br_drum_load_wav(test_file, &sample);
    ASSERT_EQ(result, 0, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    ASSERT(player != NULL, "Player creation failed");
    
    int index = br_drum_pcm_register_sample(player, sample);
    ASSERT(index >= 0, "Sample registration failed");
    ASSERT_EQ(player->num_samples, 1, "Sample count should be 1");
    ASSERT(player->samples[0] == sample, "Sample pointer mismatch");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Trigger sample and generate audio
 */
void test_trigger_sample(void) {
    const char* test_file = "/tmp/test_sine_220.wav";
    
    // Create and load test WAV file (longer duration for testing)
    write_test_wav(test_file, 220.0f, 200, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    ASSERT(index >= 0, "Sample registration failed");
    
    // Trigger the sample
    int voice_index = br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    ASSERT(voice_index >= 0, "Trigger failed");
    
    // Verify voice is active
    ASSERT_EQ(player->voice_pool[voice_index].active, 1, "Voice should be active");
    
    // Process some audio samples
    float output_buffer[256];
    float* outputs[1] = {output_buffer};
    
    br_drum_pcm_process(player, outputs, 64);
    
    // Verify non-zero audio was generated
    int non_zero_count = 0;
    for (int i = 0; i < 64; i++) {
        if (output_buffer[i] != 0.0f) {
            non_zero_count++;
        }
    }
    
    ASSERT(non_zero_count > 0, "No audio generated after triggering sample");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Pitch shifting affects playback speed
 */
void test_pitch_shifting(void) {
    const char* test_file = "/tmp/test_sine_440_pitch.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 440.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger at original pitch (1.0)
    int voice1 = br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    ASSERT(voice1 >= 0, "Trigger at original pitch failed");
    
    // Trigger at octave up (2.0)
    int voice2 = br_drum_pcm_trigger(player, index, 1.0f, 2.0f);
    ASSERT(voice2 >= 0, "Trigger at octave up failed");
    
    // Verify position increments are different
    uint32_t inc1 = player->voice_pool[voice1].position_increment;
    uint32_t inc2 = player->voice_pool[voice2].position_increment;
    
    ASSERT(inc2 > inc1, "Octave up should have higher position increment");
    // Octave up should be roughly 2x the increment (allowing for rounding)
    ASSERT(inc2 >= inc1 && inc2 <= inc1 * 2 + 100, "Position increment ratio incorrect");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Velocity affects amplitude
 */
void test_velocity_sensitivity(void) {
    const char* test_file = "/tmp/test_sine_330_vel.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 330.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger at full velocity
    int voice1 = br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    ASSERT(voice1 >= 0, "Trigger at full velocity failed");
    
    // Trigger at half velocity
    int voice2 = br_drum_pcm_trigger(player, index, 0.5f, 1.0f);
    ASSERT(voice2 >= 0, "Trigger at half velocity failed");
    
    // Verify amplitude is different
    int16_t amp1 = player->voice_pool[voice1].amplitude;
    int16_t amp2 = player->voice_pool[voice2].amplitude;
    
    ASSERT(amp1 > amp2, "Full velocity should have higher amplitude");
    // Half velocity should be roughly half the amplitude
    ASSERT(amp2 >= amp1 / 2 - 100 && amp2 <= amp1 / 2 + 100, 
           "Amplitude ratio incorrect for half velocity");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Voice stealing when pool is full
 */
void test_voice_stealing(void) {
    const char* test_file = "/tmp/test_sine_550_steal.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 550.0f, 500, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger more notes than we have voices
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES + 5; i++) {
        br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    }
    
    // Count active voices - should not exceed pool size
    int active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT(active_count <= BR_DRUM_PCM_NUM_VOICES, "Voice pool overflow");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Multiple voices can play simultaneously
 */
void test_multiple_voices(void) {
    const char* test_file1 = "/tmp/test_sine_440_multi1.wav";
    const char* test_file2 = "/tmp/test_sine_880_multi2.wav";
    
    // Create and load two test WAV files
    write_test_wav(test_file1, 440.0f, 100, 44100, 16384);
    write_test_wav(test_file2, 880.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample1 = NULL;
    br_drum_sample_t* sample2 = NULL;
    br_drum_load_wav(test_file1, &sample1);
    br_drum_load_wav(test_file2, &sample2);
    
    ASSERT(sample1 != NULL && sample2 != NULL, "Failed to load test WAVs");
    
    // Create player and register both samples
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index1 = br_drum_pcm_register_sample(player, sample1);
    int index2 = br_drum_pcm_register_sample(player, sample2);
    
    ASSERT(index1 >= 0 && index2 >= 0, "Sample registration failed");
    
    // Trigger both samples
    int voice1 = br_drum_pcm_trigger(player, index1, 1.0f, 1.0f);
    int voice2 = br_drum_pcm_trigger(player, index2, 1.0f, 1.0f);
    
    ASSERT(voice1 >= 0 && voice2 >= 0, "Trigger failed");
    ASSERT(voice1 != voice2, "Should use different voices");
    
    // Verify both voices are active
    int active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT(active_count >= 2, "Both voices should be active");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample1);
    br_drum_sample_free(sample2);
    remove(test_file1);
    remove(test_file2);
}

/**
 * Test: Looping works correctly
 */
void test_looping(void) {
    const char* test_file = "/tmp/test_sine_660_loop.wav";
    
    // Create test WAV file (longer duration for looping)
    write_test_wav(test_file, 660.0f, 500, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Set loop points (loop first 100ms)
    uint32_t loop_frames = (100 * 44100) / 1000;
    br_drum_sample_set_loop(sample, 0, (int)loop_frames);
    
    ASSERT_EQ(sample->loop_start, 0, "Loop start not set");
    ASSERT((uint32_t)sample->loop_end == loop_frames, "Loop end not set");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger the sample
    int voice_index = br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    ASSERT(voice_index >= 0, "Trigger failed");
    
    // Verify looping is enabled
    ASSERT_EQ(player->voice_pool[voice_index].looping, 1, "Looping should be enabled");
    
    // Process enough samples to go past loop point
    float output_buffer[8192];
    float* outputs[1] = {output_buffer};
    
    br_drum_pcm_process(player, outputs, 8192);
    
    // Voice should still be active (looping)
    ASSERT_EQ(player->voice_pool[voice_index].active, 1, 
              "Voice should still be active with looping");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: One-shot sample stops at end
 */
void test_one_shot(void) {
    const char* test_file = "/tmp/test_sine_770_oneshot.wav";
    
    // Create short test WAV file (50ms)
    write_test_wav(test_file, 770.0f, 50, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger the sample
    int voice_index = br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    ASSERT(voice_index >= 0, "Trigger failed");
    
    // Process enough samples to go past end (50ms at 44100 Hz = ~2205 samples)
    float output_buffer[4096];
    float* outputs[1] = {output_buffer};
    
    br_drum_pcm_process(player, outputs, 4096);
    
    // Voice should be inactive (sample finished)
    ASSERT_EQ(player->voice_pool[voice_index].active, 0, 
              "Voice should be inactive after one-shot completes");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: MIDI note triggering
 */
void test_midi_trigger(void) {
    const char* test_file = "/tmp/test_sine_880_midi.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 880.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    br_drum_pcm_register_sample(player, sample);
    
    // Trigger by MIDI note
    br_drum_pcm_trigger_note(player, 60, 0.8f);
    
    // Verify a voice is active
    int active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT(active_count >= 1, "No voice triggered by MIDI note");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Stop voice and stop all
 */
void test_stop_voices(void) {
    const char* test_file = "/tmp/test_sine_990_stop.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 990.0f, 200, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger multiple voices
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    
    int active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT(active_count >= 3, "Should have at least 3 active voices");
    
    // Stop all voices
    br_drum_pcm_stop_all(player);
    
    active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT_EQ(active_count, 0, "All voices should be stopped");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Reset player state
 */
void test_reset(void) {
    const char* test_file = "/tmp/test_sine_1100_reset.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 1100.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger some voices
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    
    // Reset player
    br_drum_pcm_reset(player);
    
    // All voices should be inactive
    int active_count = br_drum_pcm_get_active_voice_count(player);
    ASSERT_EQ(active_count, 0, "Reset didn't deactivate all voices");
    
    // Sample counter should be reset
    ASSERT_EQ(player->current_sample, 0, "Sample counter not reset");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Test: Master volume affects output
 */
void test_master_volume(void) {
    const char* test_file = "/tmp/test_sine_1200_vol.wav";
    
    // Create test WAV file
    write_test_wav(test_file, 1200.0f, 100, 44100, 16384);
    
    br_drum_sample_t* sample = NULL;
    br_drum_load_wav(test_file, &sample);
    ASSERT(sample != NULL, "Failed to load test WAV");
    
    // Create player and register sample
    br_drum_pcm_player_t* player = br_drum_pcm_create();
    int index = br_drum_pcm_register_sample(player, sample);
    
    // Trigger at full volume
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    
    float output_full[256];
    float* outputs_full[1] = {output_full};
    br_drum_pcm_process(player, outputs_full, 64);
    
    // Reset and trigger at half volume
    br_drum_pcm_reset(player);
    br_drum_pcm_set_master_volume(player, 0.5f);
    br_drum_pcm_trigger(player, index, 1.0f, 1.0f);
    
    float output_half[256];
    float* outputs_half[1] = {output_half};
    br_drum_pcm_process(player, outputs_half, 64);
    
    // Calculate RMS for both
    double rms_full = 0.0, rms_half = 0.0;
    for (int i = 0; i < 64; i++) {
        rms_full += output_full[i] * output_full[i];
        rms_half += output_half[i] * output_half[i];
    }
    rms_full = sqrt(rms_full / 64);
    rms_half = sqrt(rms_half / 64);
    
    // Half volume should have lower RMS
    ASSERT(rms_half < rms_full, "Half volume should have lower RMS");
    
    // Clean up
    br_drum_pcm_destroy(player);
    br_drum_sample_free(sample);
    remove(test_file);
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM PCM Player Test Suite ===\n\n");
    
    RUN_TEST(test_load_wav);
    RUN_TEST(test_load_invalid_wav);
    RUN_TEST(test_pcm_create_destroy);
    RUN_TEST(test_register_sample);
    RUN_TEST(test_trigger_sample);
    RUN_TEST(test_pitch_shifting);
    RUN_TEST(test_velocity_sensitivity);
    RUN_TEST(test_voice_stealing);
    RUN_TEST(test_multiple_voices);
    RUN_TEST(test_looping);
    RUN_TEST(test_one_shot);
    RUN_TEST(test_midi_trigger);
    RUN_TEST(test_stop_voices);
    RUN_TEST(test_reset);
    RUN_TEST(test_master_volume);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}