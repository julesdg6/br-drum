/**
 * BR-DRUM Parameter Metadata Test Suite
 * 
 * Tests for stable parameter identifiers, shared definitions, and platform mappings.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Parameter metadata headers
#include "../core/state/parameter_metadata.h"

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

#define ASSERT_STR_EQ(a, b, msg) do { \
    if (strcmp((a), (b)) != 0) { \
        printf("FAIL: %s (line %d): expected '%s', got '%s'\n", msg, __LINE__, (b), (a)); \
        tests_failed++; \
        return; \
    } \
} while(0)

#define ASSERT_FLOAT_EQ(a, b, eps, msg) do { \
    if (((a) - (b)) > (eps) || ((b) - (a)) > (eps)) { \
        printf("FAIL: %s (line %d): expected %.3f, got %.3f\n", msg, __LINE__, (double)(b), (double)(a)); \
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
 * Test: Parameter registry initialization
 */
void test_parameter_registry_init(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    
    ASSERT(registry != NULL, "Registry creation failed");
    ASSERT_EQ(registry->num_params, 0, "Registry should start empty");
    
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Register a parameter with stable ID
 */
void test_register_parameter(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    
    br_drum_param_def_t param;
    strcpy(param.id, "kick_808.decay");
    strcpy(param.display_name, "Decay");
    strcpy(param.description, "Decay time for 808 kick drum");
    param.min_value = 10.0f;
    param.max_value = 2000.0f;
    param.default_value = 400.0f;
    strcpy(param.unit, "ms");
    param.scaling_curve = BR_DRUM_SCALING_LINEAR;
    param.step_size = 1.0f;
    param.automation_support = 1;
    param.engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808;
    
    int result = br_drum_param_registry_register(registry, &param);
    
    ASSERT_EQ(result, 0, "Registration should succeed");
    ASSERT_EQ(registry->num_params, 1, "Registry should have one parameter");
    
    // Verify parameter can be retrieved by ID
    const br_drum_param_def_t* retrieved = br_drum_param_registry_find_by_id(registry, "kick_808.decay");
    ASSERT(retrieved != NULL, "Parameter not found by ID");
    ASSERT_STR_EQ(retrieved->id, "kick_808.decay", "ID mismatch");
    ASSERT_FLOAT_EQ(retrieved->default_value, 400.0f, 0.01f, "Default value mismatch");
    
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Duplicate parameter IDs are rejected
 */
void test_duplicate_parameter_id(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    
    br_drum_param_def_t param1, param2;
    strcpy(param1.id, "snare_909.tone");
    strcpy(param2.id, "snare_909.tone");  // Same ID
    
    br_drum_param_registry_register(registry, &param1);
    int result = br_drum_param_registry_register(registry, &param2);
    
    ASSERT_EQ(result, BR_DRUM_ERROR_DUPLICATE_PARAM, "Duplicate ID should be rejected");
    ASSERT_EQ(registry->num_params, 1, "Should still have only one parameter");
    
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Parameter lookup by index
 */
void test_parameter_by_index(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    
    // Register multiple parameters
    for (int i = 0; i < 5; i++) {
        br_drum_param_def_t param;
        sprintf(param.id, "test.param%d", i);
        strcpy(param.display_name, "Test Parameter");
        param.min_value = 0.0f;
        param.max_value = 100.0f;
        param.default_value = 50.0f;
        br_drum_param_registry_register(registry, &param);
    }
    
    const br_drum_param_def_t* param = br_drum_param_registry_get_by_index(registry, 2);
    ASSERT(param != NULL, "Parameter at index 2 not found");
    ASSERT_STR_EQ(param->id, "test.param2", "Wrong parameter at index 2");
    
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Parameter scaling curves
 */
void test_scaling_curves(void) {
    // Linear scaling: value = min + (max - min) * normalized
    float linear_result = br_drum_param_apply_scaling(0.5f, 0.0f, 100.0f, BR_DRUM_SCALING_LINEAR);
    ASSERT_FLOAT_EQ(linear_result, 50.0f, 0.01f, "Linear scaling incorrect");
    
    // Exponential scaling: value = min * (max/min)^normalized
    float exp_result = br_drum_param_apply_scaling(0.5f, 1.0f, 1000.0f, BR_DRUM_SCALING_EXPONENTIAL);
    ASSERT(exp_result > 30.0f && exp_result < 32.0f, "Exponential scaling incorrect");
    
    // Logarithmic scaling: value = min * exp(normalized * ln(max/min))
    float log_result = br_drum_param_apply_scaling(0.5f, 1.0f, 1000.0f, BR_DRUM_SCALING_LOGARITHMIC);
    ASSERT(log_result > 30.0f && log_result < 32.0f, "Logarithmic scaling incorrect");
    
    // S-curve: smooth transition at endpoints
    float scurve_result = br_drum_param_apply_scaling(0.5f, 0.0f, 1.0f, BR_DRUM_SCALING_S_CURVE);
    ASSERT_FLOAT_EQ(scurve_result, 0.5f, 0.01f, "S-curve at midpoint should be 0.5");
}

/**
 * Test: Parameter value clamping
 */
void test_value_clamping(void) {
    br_drum_param_def_t param;
    strcpy(param.id, "test.clamp");
    param.min_value = 10.0f;
    param.max_value = 100.0f;
    
    float clamped = br_drum_param_clamp(&param, 5.0f);
    ASSERT_FLOAT_EQ(clamped, 10.0f, 0.01f, "Value below min should clamp to min");
    
    clamped = br_drum_param_clamp(&param, 150.0f);
    ASSERT_FLOAT_EQ(clamped, 100.0f, 0.01f, "Value above max should clamp to max");
    
    clamped = br_drum_param_clamp(&param, 50.0f);
    ASSERT_FLOAT_EQ(clamped, 50.0f, 0.01f, "Value in range should not change");
}

/**
 * Test: Engine applicability mask
 */
void test_engine_applicability(void) {
    br_drum_param_def_t param;
    strcpy(param.id, "test.engine");
    param.engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR909;
    
    ASSERT(br_drum_param_is_applicable(&param, BR_DRUM_ENGINE_MASK_ANALOGUE), 
           "Should be applicable to analogue engine");
    ASSERT(br_drum_param_is_applicable(&param, BR_DRUM_ENGINE_MASK_TR909), 
           "Should be applicable to TR-909 engine");
    ASSERT(!br_drum_param_is_applicable(&param, BR_DRUM_ENGINE_MASK_TR808), 
           "Should not be applicable to TR-808 engine");
}

/**
 * Test: Automation support flag
 */
void test_automation_support(void) {
    br_drum_param_def_t param;
    strcpy(param.id, "test.automation");
    param.automation_support = 1;
    
    ASSERT(br_drum_param_supports_automation(&param), 
           "Parameter should support automation");
    
    param.automation_support = 0;
    ASSERT(!br_drum_param_supports_automation(&param), 
           "Parameter should not support automation");
}

/**
 * Test: Parameter metadata for common drum parameters
 */
void test_common_parameters(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    
    // Load built-in parameter definitions
    int result = br_drum_param_load_defaults(registry);
    ASSERT_EQ(result, 0, "Loading defaults should succeed");
    ASSERT(registry->num_params > 0, "Should have loaded some parameters");
    
    // Check for common 808 kick parameters
    const br_drum_param_def_t* decay = br_drum_param_registry_find_by_id(registry, "kick_808.decay");
    ASSERT(decay != NULL, "808 kick decay parameter not found");
    ASSERT_STR_EQ(decay->unit, "ms", "Decay should be in milliseconds");
    
    const br_drum_param_def_t* pitch = br_drum_param_registry_find_by_id(registry, "kick_808.start_freq");
    ASSERT(pitch != NULL, "808 kick start frequency parameter not found");
    ASSERT_STR_EQ(pitch->unit, "Hz", "Frequency should be in Hz");
    
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Parameter serialization to JSON-like format
 */
void test_parameter_serialization(void) {
    br_drum_param_def_t param;
    strcpy(param.id, "test.serialize");
    strcpy(param.display_name, "Test Parameter");
    strcpy(param.description, "A test parameter for serialization");
    param.min_value = 0.0f;
    param.max_value = 100.0f;
    param.default_value = 50.0f;
    strcpy(param.unit, "%");
    param.scaling_curve = BR_DRUM_SCALING_LINEAR;
    param.step_size = 1.0f;
    param.automation_support = 1;
    param.engine_mask = 0xFFFFFFFF;
    
    char buffer[512];
    int len = br_drum_param_serialize(&param, buffer, sizeof(buffer));
    
    ASSERT(len > 0, "Serialization should produce output");
    ASSERT(strstr(buffer, "\"id\": \"test.serialize\"") != NULL, 
           "Serialized output should contain ID");
    ASSERT(strstr(buffer, "\"default_value\": 50.0") != NULL, 
           "Serialized output should contain default value");
}

/**
 * Test: Parameter deserialization from JSON-like format
 */
void test_parameter_deserialization(void) {
    const char* json = "{\n"
        "  \"id\": \"test.deserialize\",\n"
        "  \"display_name\": \"Deserialized Param\",\n"
        "  \"min_value\": 10.0,\n"
        "  \"max_value\": 200.0,\n"
        "  \"default_value\": 100.0,\n"
        "  \"unit\": \"Hz\",\n"
        "  \"scaling_curve\": \"linear\",\n"
        "  \"step_size\": 0.5,\n"
        "  \"automation_support\": true\n"
        "}";
    
    br_drum_param_def_t param;
    int result = br_drum_param_deserialize(json, &param);
    
    ASSERT_EQ(result, 0, "Deserialization should succeed");
    ASSERT_STR_EQ(param.id, "test.deserialize", "ID mismatch");
    ASSERT_FLOAT_EQ(param.default_value, 100.0f, 0.01f, "Default value mismatch");
    ASSERT_STR_EQ(param.unit, "Hz", "Unit mismatch");
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM Parameter Metadata Test Suite ===\n\n");
    
    RUN_TEST(test_parameter_registry_init);
    RUN_TEST(test_register_parameter);
    RUN_TEST(test_duplicate_parameter_id);
    RUN_TEST(test_parameter_by_index);
    RUN_TEST(test_scaling_curves);
    RUN_TEST(test_value_clamping);
    RUN_TEST(test_engine_applicability);
    RUN_TEST(test_automation_support);
    RUN_TEST(test_common_parameters);
    RUN_TEST(test_parameter_serialization);
    RUN_TEST(test_parameter_deserialization);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}