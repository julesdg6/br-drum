/**
 * BR-DRUM Compatibility Report Test Suite
 * 
 * Tests for kit compatibility checking across platforms.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Compatibility report headers
#include "../core/state/compatibility_report.h"
#include "../core/state/kit_format.h"
#include "../core/state/parameter_metadata.h"
#include "../core/sequencer/pattern.h"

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
 * Test: Compatibility report creation
 */
void test_report_create(void) {
    br_drum_compat_report_t* report = br_drum_compat_report_create(
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    ASSERT(report != NULL, "Report creation failed");
    ASSERT_EQ(report->source_profile, BR_DRUM_PROFILE_NATIVE, "Source profile mismatch");
    ASSERT_EQ(report->dest_profile, BR_DRUM_PROFILE_EMBEDDED, "Dest profile mismatch");
    ASSERT_EQ(report->num_issues, 0, "Should start with no issues");
    
    br_drum_compat_report_destroy(report);
}

/**
 * Test: Check kit compatibility - fully compatible
 */
void test_compatible_kit(void) {
    // Create a simple kit that should work on both platforms
    br_drum_kit_t* kit = br_drum_kit_create("Compatible Kit", "");
    
    br_drum_instrument_def_t inst;
   memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    memset(&inst, 0, sizeof(inst));  // Initialize to zero to avoid garbage
    strcpy(inst.id, "simple_kick");
    strcpy(inst.name, "Simple Kick");
    inst.midi_note = 36;
    inst.engine_type = BR_DRUM_ENGINE_ANALOGUE;
    
    br_drum_param_value_t params[1];
    strcpy(params[0].param_id, "simple_kick.decay");
    params[0].value = 400.0f;
    
    br_drum_kit_add_instrument(kit, &inst, params, 1);
    
    // Check compatibility
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    ASSERT(report != NULL, "Compatibility check failed");
    
    // Debug output
    printf("  Debug: Kit has %d instruments\n", kit->num_instruments);
    printf("  Debug: Report status = %d, issues = %d\n", report->overall_status, report->num_issues);
    for (int i = 0; i < report->num_issues; i++) {
        printf("  Debug: Issue %d: type=%d, sev=%d, desc='%s'\n", 
               i, report->issues[i].type, report->issues[i].severity,
               report->issues[i].description);
    }
    
    ASSERT_EQ(report->overall_status, BR_DRUM_COMPAT_FULL, "Kit should be fully compatible");
    ASSERT_EQ(report->num_issues, 0, "Should have no issues");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Detect excessive polyphony
 */
void test_excessive_polyphony(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Polyphony Test", "");
    
    // Add more instruments than embedded platform supports
    for (int i = 0; i < 20; i++) {
        br_drum_instrument_def_t inst;
       memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
        memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
        sprintf(inst.id, "inst_%d", i);
        sprintf(inst.name, "Instrument %d", i);
        inst.midi_note = 36 + i;
        br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    }
    
    // Embedded profile typically supports 8-12 voices
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    ASSERT_EQ(report->overall_status, BR_DRUM_COMPAT_WARNING, "Should warn about polyphony");
    ASSERT(report->num_issues > 0, "Should report polyphony issue");
    
    // Check that issue mentions polyphony
    int found_polyphony_issue = 0;
    for (int i = 0; i < report->num_issues; i++) {
        if (strstr(report->issues[i].description, "polyphony") ||
            strstr(report->issues[i].description, "voices")) {
            found_polyphony_issue = 1;
            break;
        }
    }
    ASSERT(found_polyphony_issue, "Should report polyphony issue");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Detect missing samples
 */
void test_missing_samples(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Sample Test", "");
    
    // Add instrument that references a sample
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "sampled_kick");
    strcpy(inst.name, "Sampled Kick");
    inst.midi_note = 36;
    inst.engine_type = BR_DRUM_ENGINE_PCM;
    strcpy(inst.sample_id, "missing_sample.wav");
    
    br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    
    // Don't add the sample reference - it's missing
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    ASSERT_EQ(report->overall_status, BR_DRUM_COMPAT_ERROR, "Should error on missing sample");
    
    // Check that issue mentions missing sample
    int found_missing_sample = 0;
    for (int i = 0; i < report->num_issues; i++) {
        if (strstr(report->issues[i].description, "sample") &&
            strstr(report->issues[i].description, "missing")) {
            found_missing_sample = 1;
            break;
        }
    }
    ASSERT(found_missing_sample, "Should report missing sample");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Detect unsupported parameters
 */
void test_unsupported_parameters(void) {
    br_drum_param_registry_t* registry = br_drum_param_registry_create();
    br_drum_param_load_defaults(registry);
    
    br_drum_kit_t* kit = br_drum_kit_create("Param Test", "");
    
    // Add instrument with parameter not supported on embedded
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "fancy_kick");
    strcpy(inst.name, "Fancy Kick");
    inst.midi_note = 36;
    
    br_drum_param_value_t params[1];
    strcpy(params[0].param_id, "kick_808.multi_output");  // May not be on embedded
    params[0].value = 1.0f;
    
    br_drum_kit_add_instrument(kit, &inst, params, 1);
    
    br_drum_compat_report_t* report = br_drum_compat_check_kit_with_registry(kit, registry,
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    // Should either warn or error about unsupported parameter
    ASSERT(report->overall_status != BR_DRUM_COMPAT_FULL, 
           "Should detect unsupported parameter");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
    br_drum_param_registry_destroy(registry);
}

/**
 * Test: Pattern truncation detection
 */
void test_pattern_truncation(void) {
    // Create pattern with more steps than embedded supports
    br_drum_pattern_t pattern;
    br_drum_pattern_create(&pattern, 64, 8);  // Max steps
    
    for (int i = 0; i < 64; i++) {
        br_drum_pattern_set_note(&pattern, i, 0, 36, 100);
    }
    
    // Embedded might support only 32 or 16 steps
    br_drum_compat_report_t* report = br_drum_compat_check_pattern(&pattern,
        BR_DRUM_PROFILE_NATIVE,
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    if (report->overall_status != BR_DRUM_COMPAT_FULL) {
        // Should mention truncation or step limit
        int found_truncation = 0;
        for (int i = 0; i < report->num_issues; i++) {
            if (strstr(report->issues[i].description, "step") ||
                strstr(report->issues[i].description, "truncat")) {
                found_truncation = 1;
                break;
            }
        }
        ASSERT(found_truncation, "Should report pattern truncation");
    }
    
    br_drum_compat_report_destroy(report);
    br_drum_pattern_destroy(&pattern);
}

/**
 * Test: Never silently discard instruments
 */
void test_no_silent_discard(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Large Kit", "");
    
    // Add many instruments (more than embedded limit of 12)
    for (int i = 0; i < 16; i++) {
        br_drum_instrument_def_t inst;
        memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
        sprintf(inst.id, "inst_%02d", i);
        sprintf(inst.name, "Instrument %02d", i);
        inst.midi_note = 36 + i;
        br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    }
    
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    // All instruments should be listed in the report, even if incompatible
    ASSERT_EQ(report->instruments_checked, 16, "Should check all instruments");
    
    // Report should explicitly state which instruments are incompatible
    // For polyphony issues, we expect a warning (not error) since it's a capacity issue
    int has_polyphony_warning = 0;
    for (int i = 0; i < report->num_issues; i++) {
        if (report->issues[i].type == BR_DRUM_ISSUE_POLYPHONY &&
            report->issues[i].severity == BR_DRUM_SEVERITY_WARNING) {
            has_polyphony_warning = 1;
            break;
        }
    }
    
    ASSERT(has_polyphony_warning, "Should warn about polyphony limit");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Generate human-readable compatibility report
 */
void test_report_formatting(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "");
    
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "test_kick");
    strcpy(inst.name, "Test Kick");
    inst.midi_note = 36;
    br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    char buffer[2048];
    int len = br_drum_compat_format_report(report, buffer, sizeof(buffer));
    
    ASSERT(len > 0, "Formatting should produce output");
    ASSERT(strstr(buffer, "Native") != NULL || strstr(buffer, "native") != NULL,
           "Should mention source profile");
    ASSERT(strstr(buffer, "Embedded") != NULL || strstr(buffer, "embedded") != NULL,
           "Should mention destination profile");
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Suggested fixes for compatibility issues
 */
void test_suggested_fixes(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Fixable Kit", "");
    
    // Add instrument that might need simplification
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "complex_kick");
    strcpy(inst.name, "Complex Kick");
    inst.midi_note = 36;
    inst.engine_type = BR_DRUM_ENGINE_ANALOGUE;
    
    // Add many parameters (might exceed embedded limits)
    br_drum_param_value_t params[10];
    for (int i = 0; i < 10; i++) {
        sprintf(params[i].param_id, "complex_kick.param%d", i);
        params[i].value = (float)i * 10.0f;
    }
    
    br_drum_kit_add_instrument(kit, &inst, params, 10);
    
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, 
        BR_DRUM_PROFILE_NATIVE, 
        BR_DRUM_PROFILE_EMBEDDED
    );
    
    // If there are issues, check for suggestions
    if (report->num_issues > 0) {
        int has_suggestions = 0;
        for (int i = 0; i < report->num_issues; i++) {
            if (strlen(report->issues[i].suggestion) > 0) {
                has_suggestions = 1;
                break;
            }
        }
        // Not all issues need suggestions, but some should have them
        ASSERT(has_suggestions || report->num_issues == 0, 
               "Some issues should have suggestions");
    }
    
    br_drum_compat_report_destroy(report);
    br_drum_kit_destroy(kit);
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM Compatibility Report Test Suite ===\n\n");
    
    RUN_TEST(test_report_create);
    RUN_TEST(test_compatible_kit);
    RUN_TEST(test_excessive_polyphony);
    RUN_TEST(test_missing_samples);
    RUN_TEST(test_unsupported_parameters);
    RUN_TEST(test_pattern_truncation);
    RUN_TEST(test_no_silent_discard);
    RUN_TEST(test_report_formatting);
    RUN_TEST(test_suggested_fixes);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}