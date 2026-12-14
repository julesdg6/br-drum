/**
 * BR-DRUM Kit Interchange Format
 * 
 * Versioned JSON-based kit definition format with compact binary representation.
 * Supports factory kits, user kits, patterns, and songs.
 */

#ifndef BR_DRUM_KIT_FORMAT_H
#define BR_DRUM_KIT_FORMAT_H

#include <stdint.h>
#include <stddef.h>
#include "parameter_metadata.h"

// ============================================================================
// Constants and Definitions
// ============================================================================

#define BR_DRUM_KIT_NAME_MAX_LEN 64
#define BR_DRUM_KIT_DESC_MAX_LEN 256
#define BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN 64
#define BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN 64
#define BR_DRUM_KIT_SAMPLE_ID_MAX_LEN 64
#define BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN 256
#define BR_DRUM_KIT_STYLE_NAME_MAX_LEN 16
#define BR_DRUM_KIT_MAX_INSTRUMENTS 32
#define BR_DRUM_KIT_MAX_SAMPLES 64
#define BR_DRUM_KIT_MAX_PARAMS_PER_INST 16

#define BR_DRUM_PATTERN_NAME_MAX_LEN 64
#define BR_DRUM_SONG_NAME_MAX_LEN 64
#define BR_DRUM_SONG_MAX_PATTERNS 32
#define BR_DRUM_SONG_MAX_SEQUENCE 256

// Binary format magic number and version
#define BR_DRUM_KIT_BINARY_MAGIC 0x42524B54  // "BRKT" in ASCII
#define BR_DRUM_KIT_FORMAT_VERSION 1

// Kit types
typedef enum {
    BR_DRUM_KIT_FACTORY = 0,    ///< Factory preset (read-only)
    BR_DRUM_KIT_USER = 1        ///< User-created kit
} br_drum_kit_type_t;

// Engine type enumeration
typedef enum {
    BR_DRUM_ENGINE_ANALOGUE = 0,
    BR_DRUM_ENGINE_TR808 = 1,
    BR_DRUM_ENGINE_TR909 = 2,
    BR_DRUM_ENGINE_LINNDROME = 3,
    BR_DRUM_ENGINE_PCM = 4,
    BR_DRUM_ENGINE_FM = 5
} br_drum_engine_type_t;

// Error codes
#define BR_DRUM_ERROR_DUPLICATE_INSTRUMENT -10
#define BR_DRUM_ERROR_INVALID_KIT -11
#define BR_DRUM_ERROR_SAMPLE_NOT_FOUND -12

// ============================================================================
// Data Structures
// ============================================================================

/**
 * Instrument definition within a kit
 */
typedef struct {
    char id[BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN];           ///< Stable instrument ID
    char name[BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN];       ///< Display name
    int midi_note;                                         ///< MIDI note number (35-81)
    br_drum_engine_type_t engine_type;                    ///< Synthesis engine type
    
    // Sample reference (for PCM engines)
    char sample_id[BR_DRUM_KIT_SAMPLE_ID_MAX_LEN];        ///< Sample identifier
    uint32_t sample_checksum;                             ///< Checksum for validation
    
    // Parameters (stored as key-value pairs)
    int num_params;                                        ///< Number of parameters
    br_drum_param_value_t params[BR_DRUM_KIT_MAX_PARAMS_PER_INST];
} br_drum_instrument_def_t;

/**
 * Sample reference (by ID and checksum, not embedded data)
 */
typedef struct {
    char sample_id[BR_DRUM_KIT_SAMPLE_ID_MAX_LEN];        ///< Unique sample identifier
    uint32_t checksum;                                     ///< Content checksum
    char file_path[BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN];      ///< Relative path to sample file
} br_drum_sample_ref_t;

/**
 * Complete kit definition
 */
typedef struct {
    // Metadata
    char name[BR_DRUM_KIT_NAME_MAX_LEN];                  ///< Kit name
    char description[BR_DRUM_KIT_DESC_MAX_LEN];           ///< Kit description
    int version_major;                                     ///< Format version major
    int version_minor;                                     ///< Format version minor
    br_drum_kit_type_t kit_type;                          ///< Factory or user kit

    // Kit-level character processing
    uint8_t crush_bits;                                   ///< Effective bit depth (4-16)
    uint8_t crush_snh;                                    ///< Sample-and-hold amount (0-127)
    uint8_t drive;                                        ///< Saturation amount (0-127)
    char style_name[BR_DRUM_KIT_STYLE_NAME_MAX_LEN];      ///< Style preset name
    
    // Instruments
    int num_instruments;                                   ///< Number of instruments
    br_drum_instrument_def_t instruments[BR_DRUM_KIT_MAX_INSTRUMENTS];
    
    // Sample references
    int num_samples;                                       ///< Number of sample references
    br_drum_sample_ref_t samples[BR_DRUM_KIT_MAX_SAMPLES];
} br_drum_kit_t;

/**
 * Pattern definition (for serialization)
 */
typedef struct {
    char name[BR_DRUM_PATTERN_NAME_MAX_LEN];              ///< Pattern name
    int bpm;                                               ///< Tempo in BPM
    int step_count;                                        ///< Number of steps
    int num_tracks;                                        ///< Number of tracks
    
    // Step data (simplified for serialization)
    // Full pattern data is in sequencer/pattern.h
    struct {
        int note;
        int velocity;
    } steps[64][16];  // Max 64 steps, 16 tracks
} br_drum_pattern_serial_t;

/**
 * Song structure (multiple patterns with sequence)
 */
typedef struct {
    char name[BR_DRUM_SONG_NAME_MAX_LEN];                 ///< Song name
    int bpm;                                               ///< Global BPM
    
    // Patterns
    int num_patterns;                                      ///< Number of patterns
    br_drum_pattern_serial_t patterns[BR_DRUM_SONG_MAX_PATTERNS];
    
    // Sequence (pattern indices)
    int sequence_length;                                   ///< Length of sequence
    int sequence[BR_DRUM_SONG_MAX_SEQUENCE];              ///< Pattern index sequence
} br_drum_song_t;

// ============================================================================
// API Functions - Kit Management
// ============================================================================

/**
 * Create a new empty kit
 * 
 * @param name Kit name
 * @param description Kit description
 * @return Kit handle, or NULL on failure
 */
br_drum_kit_t* br_drum_kit_create(const char* name, const char* description);

/**
 * Create a factory kit
 * 
 * @param name Kit name
 * @param description Kit description
 * @return Kit handle, or NULL on failure
 */
br_drum_kit_t* br_drum_kit_create_factory(const char* name, const char* description);

/**
 * Create a user kit
 * 
 * @param name Kit name
 * @param description Kit description
 * @return Kit handle, or NULL on failure
 */
br_drum_kit_t* br_drum_kit_create_user(const char* name, const char* description);

/**
 * Destroy a kit
 * 
 * @param kit Kit to destroy
 */
void br_drum_kit_destroy(br_drum_kit_t* kit);

/**
 * Add an instrument to the kit
 * 
 * @param kit Kit to add to
 * @param inst Instrument definition
 * @param params Array of parameter values (can be NULL)
 * @param num_params Number of parameters
 * @return 0 on success, negative error code on failure
 */
int br_drum_kit_add_instrument(br_drum_kit_t* kit, 
                                const br_drum_instrument_def_t* inst,
                                const br_drum_param_value_t* params,
                                int num_params);

/**
 * Get instrument by index
 * 
 * @param kit Kit to search
 * @param index Instrument index (0-based)
 * @return Pointer to instrument definition, or NULL if out of range
 */
const br_drum_instrument_def_t* br_drum_kit_get_instrument(const br_drum_kit_t* kit, int index);

/**
 * Find instrument by ID
 * 
 * @param kit Kit to search
 * @param id Instrument ID
 * @return Pointer to instrument definition, or NULL if not found
 */
const br_drum_instrument_def_t* br_drum_kit_find_instrument(const br_drum_kit_t* kit, const char* id);

/**
 * Add a sample reference to the kit
 * 
 * @param kit Kit to add to
 * @param ref Sample reference
 * @return 0 on success, negative error code on failure
 */
int br_drum_kit_add_sample_reference(br_drum_kit_t* kit, const br_drum_sample_ref_t* ref);

/**
 * Find sample reference by ID
 * 
 * @param kit Kit to search
 * @param sample_id Sample ID
 * @return Pointer to sample reference, or NULL if not found
 */
const br_drum_sample_ref_t* br_drum_kit_find_sample(const br_drum_kit_t* kit, const char* sample_id);

// ============================================================================
// API Functions - Serialization
// ============================================================================

/**
 * Serialize kit to JSON format
 * 
 * Caller must free the returned string with free().
 * 
 * @param kit Kit to serialize
 * @return malloc'd JSON string, or NULL on failure
 */
char* br_drum_kit_serialize_json(const br_drum_kit_t* kit);

/**
 * Deserialize kit from JSON format
 * 
 * @param json Input JSON string
 * @return Kit handle, or NULL on failure
 */
br_drum_kit_t* br_drum_kit_deserialize_json(const char* json);

/**
 * Get binary representation size
 * 
 * @param kit Kit to measure
 * @return Size in bytes needed for binary representation
 */
size_t br_drum_kit_get_binary_size(const br_drum_kit_t* kit);

/**
 * Serialize kit to compact binary format (for embedded systems)
 * 
 * @param kit Kit to serialize
 * @param buffer Output buffer
 * @param buffer_size Size of output buffer
 * @return 0 on success, negative error code on failure
 */
int br_drum_kit_serialize_binary(const br_drum_kit_t* kit, uint8_t* buffer, size_t buffer_size);

/**
 * Deserialize kit from compact binary format
 * 
 * @param buffer Input buffer
 * @param buffer_size Size of input buffer
 * @return Kit handle, or NULL on failure
 */
br_drum_kit_t* br_drum_kit_deserialize_binary(const uint8_t* buffer, size_t buffer_size);

// ============================================================================
// API Functions - Pattern and Song Serialization
// ============================================================================

/**
 * Serialize pattern to JSON format
 * 
 * Caller must free the returned string with free().
 * 
 * @param pattern Pattern structure (from sequencer/pattern.h)
 * @param name Pattern name
 * @param bpm Pattern BPM
 * @return malloc'd JSON string, or NULL on failure
 */
char* br_drum_pattern_serialize_json(const void* pattern, const char* name, int bpm);

/**
 * Create a new song
 * 
 * @param name Song name
 * @param bpm Global BPM
 * @return Song handle, or NULL on failure
 */
br_drum_song_t* br_drum_song_create(const char* name, int bpm);

/**
 * Destroy a song
 * 
 * @param song Song to destroy
 */
void br_drum_song_destroy(br_drum_song_t* song);

/**
 * Add a pattern to the song
 * 
 * @param song Song to add to
 * @param pattern Pattern structure
 * @param name Pattern name
 * @return 0 on success, negative error code on failure
 */
int br_drum_song_add_pattern(br_drum_song_t* song, const void* pattern, const char* name);

/**
 * Set the playback sequence for the song
 * 
 * @param song Song to modify
 * @param sequence Array of pattern indices
 * @param length Sequence length
 * @return 0 on success, negative error code on failure
 */
int br_drum_song_set_sequence(br_drum_song_t* song, const int* sequence, int length);

#endif // BR_DRUM_KIT_FORMAT_H