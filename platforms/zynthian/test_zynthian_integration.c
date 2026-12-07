/**
 * Zynthian Integration Test Suite
 * 
 * Tests the BR-DRUM Zynthian integration layer components.
 * Validates engine wrapper, controller mappings, and preset manager.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "zynthian_engine.h"
#include "controller_mappings.h"
#include "preset_manager.h"

// Test counters
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    do { \
        printf("TEST: %s ... ", #name); \
        name(); \
        printf("PASS\n"); \
        tests_passed++; \
    } while(0)

#define ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            printf("FAIL\n"); \
            printf("  Assertion failed: %s\n", msg); \
            tests_failed++; \
            return; \
        } \
    } while(0)

// ============================================================================
// Engine Wrapper Tests
// ============================================================================

void test_engine_creation() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    ASSERT(engine != NULL, "Engine creation should succeed");
    
    if (engine) {
        ASSERT(engine->is_initialized == false, "Engine should not be initialized yet");
        ASSERT(engine->current_kit == 0, "Default kit should be 0");
        ASSERT(engine->master_volume >= 0.0f && engine->master_volume <= 1.0f, 
               "Volume should be in valid range");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

void test_engine_initialization() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    ASSERT(engine != NULL, "Engine creation should succeed");
    
    if (engine) {
        int result = br_drum_zynthian_engine_init(engine);
        ASSERT(result == 0, "Engine initialization should succeed");
        ASSERT(engine->is_initialized == true, "Engine should be initialized");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

void test_volume_control() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    if (engine) {
        // Test volume setting
        br_drum_zynthian_set_volume(engine, 0.5f);
        ASSERT(engine->master_volume == 0.5f, "Volume should be set to 0.5");
        
        // Test clamping
        br_drum_zynthian_set_volume(engine, 1.5f);
        ASSERT(engine->master_volume == 1.0f, "Volume should clamp to 1.0");
        
        br_drum_zynthian_set_volume(engine, -0.5f);
        ASSERT(engine->master_volume == 0.0f, "Volume should clamp to 0.0");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

void test_mode_control() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    if (engine) {
        // Test mode setting
        br_drum_zynthian_set_mode(engine, 1);
        ASSERT(engine->operating_mode == 1, "Mode should be set to 1");
        
        br_drum_zynthian_set_mode(engine, 0);
        ASSERT(engine->operating_mode == 0, "Mode should be set to 0");
        
        // Test invalid mode (should default to 0)
        br_drum_zynthian_set_mode(engine, 999);
        ASSERT(engine->operating_mode == 0, "Invalid mode should default to 0");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

void test_kit_selection() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    if (engine) {
        // Test kit setting
        br_drum_zynthian_set_kit(engine, 42);
        ASSERT(br_drum_zynthian_get_kit(engine) == 42, "Kit should be set to 42");
        
        // Test clamping
        br_drum_zynthian_set_kit(engine, 200);
        ASSERT(br_drum_zynthian_get_kit(engine) == 127, "Kit should clamp to 127");
        
        br_drum_zynthian_set_kit(engine, -10);
        ASSERT(br_drum_zynthian_get_kit(engine) == 0, "Kit should clamp to 0");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

void test_audio_processing() {
    br_drum_zynthian_engine_t* engine = br_drum_zynthian_engine_create();
    if (engine) {
        br_drum_zynthian_engine_init(engine);
        
        // Create test buffers
        float left_buffer[128];
        float right_buffer[128];
        float* outputs[2] = {left_buffer, right_buffer};
        
        // Trigger a note
        br_drum_zynthian_trigger_note(engine, 36, 0.8f);  // Bass drum
        
        // Process audio
        br_drum_zynthian_process(engine, outputs, 128);
        
        // Verify buffers were written (should contain non-zero samples)
        int has_audio = 0;
        for (int i = 0; i < 128; i++) {
            if (left_buffer[i] != 0.0f || right_buffer[i] != 0.0f) {
                has_audio = 1;
                break;
            }
        }
        
        ASSERT(has_audio, "Audio processing should generate samples");
        
        br_drum_zynthian_engine_destroy(engine);
    }
}

// ============================================================================
// Controller Mapping Tests
// ============================================================================

void test_controller_initialization() {
    zynthian_controller_state_t state;
    br_drum_zynthian_init_controllers(&state);
    
    ASSERT(state.current_page == ZYNTHIAN_PAGE_MAIN, 
           "Default page should be MAIN");
    ASSERT(state.selected_drum == 0, "Default drum should be 0");
    ASSERT(state.shift_active == false, "Shift should be inactive");
}

void test_page_navigation() {
    zynthian_controller_state_t state;
    br_drum_zynthian_init_controllers(&state);
    
    // Test page setting
    br_drum_zynthian_set_page(&state, ZYNTHIAN_PAGE_MIXER);
    ASSERT(br_drum_zynthian_get_page(&state) == ZYNTHIAN_PAGE_MIXER, 
           "Page should be MIXER");
    
    br_drum_zynthian_set_page(&state, ZYNTHIAN_PAGE_DRUM_EDIT);
    ASSERT(br_drum_zynthian_get_page(&state) == ZYNTHIAN_PAGE_DRUM_EDIT, 
           "Page should be DRUM_EDIT");
    
    // Test invalid page (should not crash)
    br_drum_zynthian_set_page(&state, (zynthian_page_t)999);
    // Page should remain unchanged
}

void test_encoder_processing() {
    zynthian_controller_state_t state;
    br_drum_zynthian_init_controllers(&state);
    
    br_drum_param_t param_id;
    float value = 0.5f;
    
    // Test encoder on main page (should control master volume)
    bool result = br_drum_zynthian_process_encoder(&state, ZYNTHIAN_ENC_KNOB1, 
                                                   1, &param_id, &value);
    ASSERT(result == true, "Encoder processing should succeed");
    ASSERT(param_id == BR_PARAM_MASTER_VOLUME, 
           "ENC_KNOB1 on main page should control master volume");
}

void test_button_processing() {
    zynthian_controller_state_t state;
    br_drum_zynthian_init_controllers(&state);
    
    // Test play button
    int action = br_drum_zynthian_process_button(&state, ZYNTHIAN_BTN_PLAY, true);
    ASSERT(action == 1, "Play button press should return action 1");
    
    // Test shift button
    br_drum_zynthian_process_button(&state, ZYNTHIAN_BTN_SHIFT, true);
    ASSERT(state.shift_active == true, "Shift should be active after press");
    
    br_drum_zynthian_process_button(&state, ZYNTHIAN_BTN_SHIFT, false);
    ASSERT(state.shift_active == false, "Shift should be inactive after release");
}

void test_parameter_names() {
    const char* name = br_drum_zynthian_get_param_name(BR_PARAM_MASTER_VOLUME);
    ASSERT(name != NULL, "Parameter name should not be NULL");
    ASSERT(strcmp(name, "Master Volume") == 0, 
           "BR_PARAM_MASTER_VOLUME should be 'Master Volume'");
    
    name = br_drum_zynthian_get_param_name(BR_PARAM_TEMPO);
    ASSERT(strcmp(name, "Tempo") == 0, "BR_PARAM_TEMPO should be 'Tempo'");
}

void test_parameter_ranges() {
    float min_val, max_val;
    
    bool result = br_drum_zynthian_get_param_range(BR_PARAM_MASTER_VOLUME, 
                                                   &min_val, &max_val);
    ASSERT(result == true, "Should get valid range for master volume");
    ASSERT(min_val == 0.0f, "Master volume min should be 0.0");
    ASSERT(max_val == 1.0f, "Master volume max should be 1.0");
    
    result = br_drum_zynthian_get_param_range(BR_PARAM_TEMPO, &min_val, &max_val);
    ASSERT(result == true, "Should get valid range for tempo");
    ASSERT(min_val == 40.0f, "Tempo min should be 40.0");
    ASSERT(max_val == 300.0f, "Tempo max should be 300.0");
}

// ============================================================================
// Preset Manager Tests
// ============================================================================

void test_preset_browser_initialization() {
    br_drum_preset_browser_t browser;
    br_drum_zynthian_init_preset_browser(&browser);
    
    ASSERT(browser.preset_count == 0, "Initial preset count should be 0");
    ASSERT(browser.selected_index == -1, "Initial selection should be -1");
    ASSERT(browser.show_factory_only == false, "Factory filter should be off");
    ASSERT(browser.show_user_only == false, "User filter should be off");
}

void test_preset_directory_paths() {
    const char* factory_dir = br_drum_zynthian_get_preset_dir(true);
    ASSERT(factory_dir != NULL, "Factory directory should not be NULL");
    ASSERT(strstr(factory_dir, "factory") != NULL, 
           "Factory directory should contain 'factory'");
    
    const char* user_dir = br_drum_zynthian_get_preset_dir(false);
    ASSERT(user_dir != NULL, "User directory should not be NULL");
    ASSERT(strstr(user_dir, "user") != NULL, 
           "User directory should contain 'user'");
}

void test_preset_validation() {
    // Test with non-existent file
    bool valid = br_drum_zynthian_validate_preset("/nonexistent/preset.json");
    ASSERT(valid == false, "Non-existent preset should be invalid");
    
    // Test with invalid extension
    valid = br_drum_zynthian_validate_preset("/tmp/test.txt");
    ASSERT(valid == false, "Non-JSON file should be invalid");
}

// ============================================================================
// Main Test Runner
// ============================================================================

int main(int argc, char** argv) {
    (void)argc;  // Unused
    (void)argv;  // Unused
    
    printf("========================================\n");
    printf("BR-DRUM Zynthian Integration Test Suite\n");
    printf("========================================\n\n");
    
    // Engine wrapper tests
    printf("--- Engine Wrapper Tests ---\n");
    TEST(test_engine_creation);
    TEST(test_engine_initialization);
    TEST(test_volume_control);
    TEST(test_mode_control);
    TEST(test_kit_selection);
    TEST(test_audio_processing);
    
    // Controller mapping tests
    printf("\n--- Controller Mapping Tests ---\n");
    TEST(test_controller_initialization);
    TEST(test_page_navigation);
    TEST(test_encoder_processing);
    TEST(test_button_processing);
    TEST(test_parameter_names);
    TEST(test_parameter_ranges);
    
    // Preset manager tests
    printf("\n--- Preset Manager Tests ---\n");
    TEST(test_preset_browser_initialization);
    TEST(test_preset_directory_paths);
    TEST(test_preset_validation);
    
    // Summary
    printf("\n========================================\n");
    printf("Test Summary:\n");
    printf("  Passed: %d\n", tests_passed);
    printf("  Failed: %d\n", tests_failed);
    printf("========================================\n");
    
    return (tests_failed == 0) ? 0 : 1;
}
