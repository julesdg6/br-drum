/**
 * BR-DRUM Kit Format Test Suite
 * 
 * Tests for versioned JSON kit format, binary representation, and sample references.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Kit format headers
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

#define ASSERT_STR_EQ(a, b, msg) do { \
    if (strcmp((a), (b)) != 0) { \
        printf("FAIL: %s (line %d): expected '%s', got '%s'\n", msg, __LINE__, (b), (a)); \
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
 * Test: Kit creation and initialization
 */
void test_kit_create(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "A test drum kit");
    
    ASSERT(kit != NULL, "Kit creation failed");
    ASSERT_STR_EQ(kit->name, "Test Kit", "Kit name mismatch");
    ASSERT_STR_EQ(kit->description, "A test drum kit", "Description mismatch");
    ASSERT_EQ(kit->version_major, 1, "Version should be 1.x");
    ASSERT_EQ(kit->num_instruments, 0, "Kit should start empty");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Add instrument to kit
 */
void test_add_instrument(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "");
    
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "kick_808");
    strcpy(inst.name, "808 Kick");
    inst.midi_note = 36;
    inst.engine_type = BR_DRUM_ENGINE_ANALOGUE;
    
    // Add some parameters
    br_drum_param_value_t params[2];
    strcpy(params[0].param_id, "kick_808.decay");
    params[0].value = 400.0f;
    strcpy(params[1].param_id, "kick_808.start_freq");
    params[1].value = 60.0f;
    
    int result = br_drum_kit_add_instrument(kit, &inst, params, 2);
    
    ASSERT_EQ(result, 0, "Adding instrument should succeed");
    ASSERT_EQ(kit->num_instruments, 1, "Kit should have one instrument");
    
    const br_drum_instrument_def_t* retrieved = br_drum_kit_get_instrument(kit, 0);
    ASSERT(retrieved != NULL, "Instrument not found");
    ASSERT_STR_EQ(retrieved->id, "kick_808", "Instrument ID mismatch");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Duplicate instrument IDs are rejected
 */
void test_duplicate_instrument(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "");
    
    br_drum_instrument_def_t inst1, inst2;
    memset(&inst1, 0, sizeof(inst1));
    memset(&inst2, 0, sizeof(inst2));
    strcpy(inst1.id, "snare_909");
    strcpy(inst2.id, "snare_909");  // Same ID
    
    br_drum_kit_add_instrument(kit, &inst1, NULL, 0);
    int result = br_drum_kit_add_instrument(kit, &inst2, NULL, 0);
    
    ASSERT_EQ(result, BR_DRUM_ERROR_DUPLICATE_INSTRUMENT, "Duplicate should be rejected");
    ASSERT_EQ(kit->num_instruments, 1, "Should still have one instrument");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Find instrument by ID
 */
void test_find_instrument(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "");
    
    // Add multiple instruments
    for (int i = 0; i < 5; i++) {
        br_drum_instrument_def_t inst;
        memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
        sprintf(inst.id, "instrument_%d", i);
        sprintf(inst.name, "Instrument %d", i);
        inst.midi_note = 36 + i;
        br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    }
    
    const br_drum_instrument_def_t* inst = br_drum_kit_find_instrument(kit, "instrument_3");
    ASSERT(inst != NULL, "Instrument not found");
    ASSERT_EQ(inst->midi_note, 39, "Wrong MIDI note");
    
    inst = br_drum_kit_find_instrument(kit, "nonexistent");
    ASSERT(inst == NULL, "Nonexistent instrument should return NULL");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Sample reference by ID and checksum
 */
void test_sample_reference(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Test Kit", "");
    
    br_drum_sample_ref_t ref;
    strcpy(ref.sample_id, "kick_808_sample");
    ref.checksum = 0x12345678;
    strcpy(ref.file_path, "samples/kick_808.wav");
    
    int result = br_drum_kit_add_sample_reference(kit, &ref);
    
    ASSERT_EQ(result, 0, "Adding sample reference should succeed");
    ASSERT_EQ(kit->num_samples, 1, "Kit should have one sample reference");
    
    const br_drum_sample_ref_t* retrieved = br_drum_kit_find_sample(kit, "kick_808_sample");
    ASSERT(retrieved != NULL, "Sample not found");
    ASSERT_EQ(retrieved->checksum, 0x12345678, "Checksum mismatch");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Kit serialization to JSON
 */
void test_kit_serialize_json(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Serialized Kit", "For testing JSON output");
    kit->crush_bits = 8;
    kit->crush_snh = 32;
    kit->drive = 64;
    strcpy(kit->style_name, "DUSTY");
    
    // Add an instrument
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "test_kick");
    strcpy(inst.name, "Test Kick");
    inst.midi_note = 36;
    
    br_drum_param_value_t params[1];
    strcpy(params[0].param_id, "test_kick.decay");
    params[0].value = 500.0f;
    
    br_drum_kit_add_instrument(kit, &inst, params, 1);
    
    char* json = br_drum_kit_serialize_json(kit);
    ASSERT(json != NULL, "Serialization should produce output");
    
    // Verify JSON structure
    ASSERT(strstr(json, "\"format_version\": 1") != NULL, "Should have format version");
    ASSERT(strstr(json, "\"name\": \"Serialized Kit\"") != NULL, "Should have kit name");
    ASSERT(strstr(json, "\"crush_bits\": 8") != NULL, "Should serialize crush bits");
    ASSERT(strstr(json, "\"style_name\": \"DUSTY\"") != NULL, "Should serialize style name");
    ASSERT(strstr(json, "\"test_kick\"") != NULL, "Should contain instrument ID");
    
    free(json);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Kit deserialization from JSON
 */
void test_kit_deserialize_json(void) {
    const char* json = "{\n"
        "  \"format_version\": 1,\n"
        "  \"name\": \"Deserialized Kit\",\n"
        "  \"description\": \"Loaded from JSON\",\n"
        "  \"processing\": {\n"
        "    \"crush_bits\": 8,\n"
        "    \"crush_snh\": 32,\n"
        "    \"drive\": 64,\n"
        "    \"style_name\": \"DUSTY\"\n"
        "  },\n"
        "  \"instruments\": [\n"
        "    {\n"
        "      \"id\": \"loaded_kick\",\n"
        "      \"name\": \"Loaded Kick\",\n"
        "      \"midi_note\": 36,\n"
        "      \"engine\": \"analogue\",\n"
        "      \"parameters\": {\n"
        "        \"loaded_kick.decay\": 450.0\n"
        "      }\n"
        "    }\n"
        "  ]\n"
        "}";
    
    br_drum_kit_t* kit = br_drum_kit_deserialize_json(json);
    
    ASSERT(kit != NULL, "Deserialization should succeed");
    ASSERT_STR_EQ(kit->name, "Deserialized Kit", "Name mismatch");
    ASSERT_EQ(kit->crush_bits, 8, "Crush bits mismatch");
    ASSERT_EQ(kit->crush_snh, 32, "Crush sample-and-hold mismatch");
    ASSERT_EQ(kit->drive, 64, "Drive mismatch");
    ASSERT_STR_EQ(kit->style_name, "DUSTY", "Style name mismatch");
    ASSERT_EQ(kit->num_instruments, 1, "Should have one instrument");
    
    const br_drum_instrument_def_t* inst = br_drum_kit_find_instrument(kit, "loaded_kick");
    ASSERT(inst != NULL, "Instrument not found after deserialization");
    
    br_drum_kit_destroy(kit);
}

/**
 * Test: Compact binary representation for embedded systems
 */
void test_binary_representation(void) {
    br_drum_kit_t* kit = br_drum_kit_create("Binary Kit", "For FM-1");
    
    // Add instrument with parameters
    br_drum_instrument_def_t inst;
    memset(&inst, 0, sizeof(inst));  // Initialize to avoid garbage
    strcpy(inst.id, "fm1_kick");
    strcpy(inst.name, "FM-1 Kick");
    inst.midi_note = 36;
    
    br_drum_param_value_t params[2];
    strcpy(params[0].param_id, "fm1_kick.decay");
    params[0].value = 400.0f;
    strcpy(params[1].param_id, "fm1_kick.freq");
    params[1].value = 60.0f;
    
    br_drum_kit_add_instrument(kit, &inst, params, 2);
    
    // Serialize to binary
    size_t binary_size = br_drum_kit_get_binary_size(kit);
    ASSERT(binary_size > 0, "Binary size should be positive");
    
    uint8_t* buffer = (uint8_t*)malloc(binary_size);
    int result = br_drum_kit_serialize_binary(kit, buffer, binary_size);
    
    ASSERT_EQ(result, 0, "Binary serialization should succeed");
    
    // Verify magic number and version
    uint32_t magic = *(uint32_t*)buffer;
    ASSERT_EQ(magic, BR_DRUM_KIT_BINARY_MAGIC, "Magic number mismatch");

    kit->crush_bits = 8;
    kit->crush_snh = 24;
    kit->drive = 48;
    strcpy(kit->style_name, "DUSTY");
    binary_size = br_drum_kit_get_binary_size(kit);
    buffer = (uint8_t*)realloc(buffer, binary_size);
    result = br_drum_kit_serialize_binary(kit, buffer, binary_size);
    ASSERT_EQ(result, 0, "Binary serialization with processing should succeed");

    br_drum_kit_t* restored = br_drum_kit_deserialize_binary(buffer, binary_size);
    ASSERT(restored != NULL, "Binary deserialization should succeed");
    ASSERT_EQ(restored->crush_bits, 8, "Binary crush bits mismatch");
    ASSERT_EQ(restored->crush_snh, 24, "Binary crush sample-and-hold mismatch");
    ASSERT_EQ(restored->drive, 48, "Binary drive mismatch");
    ASSERT_STR_EQ(restored->style_name, "DUSTY", "Binary style name mismatch");
    br_drum_kit_destroy(restored);
    
    free(buffer);
    br_drum_kit_destroy(kit);
}

/**
 * Test: Pattern serialization
 */
void test_pattern_serialization(void) {
    // Create a simple pattern
    br_drum_pattern_t pattern;
    br_drum_pattern_create(&pattern, 16, 8);
    br_drum_pattern_set_note(&pattern, 0, 0, 36, 100);  // Kick on step 0
    br_drum_pattern_set_note(&pattern, 4, 1, 38, 90);   // Snare on step 4
    
    char* json = br_drum_pattern_serialize_json(&pattern, "Test Pattern", 120);
    
    ASSERT(json != NULL, "Pattern serialization should succeed");
    ASSERT(strstr(json, "\"name\": \"Test Pattern\"") != NULL, "Should have pattern name");
    ASSERT(strstr(json, "\"bpm\": 120") != NULL, "Should have BPM");
    ASSERT(strstr(json, "\"note\": 36") != NULL, "Should contain note data");
    
    free(json);
    br_drum_pattern_destroy(&pattern);
}

/**
 * Test: Song structure with multiple patterns
 */
void test_song_structure(void) {
    br_drum_song_t* song = br_drum_song_create("Test Song", 120);
    
    ASSERT(song != NULL, "Song creation failed");
    ASSERT_STR_EQ(song->name, "Test Song", "Song name mismatch");
    ASSERT_EQ(song->bpm, 120, "BPM mismatch");
    ASSERT_EQ(song->num_patterns, 0, "Should start with no patterns");
    
    // Add patterns
    br_drum_pattern_t pattern1, pattern2;
    br_drum_pattern_create(&pattern1, 16, 8);
    br_drum_pattern_create(&pattern2, 16, 8);
    
    br_drum_song_add_pattern(song, &pattern1, "Verse");
    br_drum_song_add_pattern(song, &pattern2, "Chorus");
    
    ASSERT_EQ(song->num_patterns, 2, "Should have two patterns");
    
    // Add pattern to sequence
    int sequence[4] = {0, 1, 0, 1};  // Verse-Chorus-Verse-Chorus
    br_drum_song_set_sequence(song, sequence, 4);
    
    ASSERT_EQ(song->sequence_length, 4, "Sequence length mismatch");
    
    br_drum_song_destroy(song);
    br_drum_pattern_destroy(&pattern1);
    br_drum_pattern_destroy(&pattern2);
}

/**
 * Test: Factory kit vs user kit distinction
 */
void test_kit_types(void) {
    br_drum_kit_t* factory_kit = br_drum_kit_create_factory("TR-808 Factory", "Official 808 emulation");
    br_drum_kit_t* user_kit = br_drum_kit_create_user("My Custom Kit", "User-created kit");
    
    ASSERT_EQ(factory_kit->kit_type, BR_DRUM_KIT_FACTORY, "Should be factory type");
    ASSERT_EQ(user_kit->kit_type, BR_DRUM_KIT_USER, "Should be user type");
    
    br_drum_kit_destroy(factory_kit);
    br_drum_kit_destroy(user_kit);
}

/**
 * Main test runner
 */
int main(void) {
    printf("=== BR-DRUM Kit Format Test Suite ===\n\n");
    
    RUN_TEST(test_kit_create);
    RUN_TEST(test_add_instrument);
    RUN_TEST(test_duplicate_instrument);
    RUN_TEST(test_find_instrument);
    RUN_TEST(test_sample_reference);
    RUN_TEST(test_kit_serialize_json);
    RUN_TEST(test_kit_deserialize_json);
    RUN_TEST(test_binary_representation);
    RUN_TEST(test_pattern_serialization);
    RUN_TEST(test_song_structure);
    RUN_TEST(test_kit_types);
    
    printf("\n=== Test Summary ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}