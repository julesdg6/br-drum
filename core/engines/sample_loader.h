/**
 * BR-DRUM PCM Sample Loader
 * 
 * Loads WAV files into memory buffers for PCM playback.
 * Supports 16-bit PCM, mono or stereo, any sample rate.
 */

#ifndef BR_DRUM_SAMPLE_LOADER_H
#define BR_DRUM_SAMPLE_LOADER_H

#include <stdint.h>

/**
 * WAV file format constants
 */
#define WAV_RIFF_MARKER 0x57415645  // "WAVE" in little-endian
#define WAV_FMT_MARKER 0x20746D66  // "fmt " in little-endian
#define WAV_DATA_MARKER 0x61746164 // "data" in little-endian

/**
 * WAV header structure (12 bytes + format chunk)
 */
typedef struct {
    char riff_id[4];          // "RIFF"
    uint32_t chunk_size;     // File size - 8
    char wave_id[4];         // "WAVE"
    char fmt_id[4];          // "fmt "
    uint32_t fmt_size;       // Format chunk size (16 for PCM)
    uint16_t audio_format;   // Audio format (1 = PCM)
    uint16_t num_channels;   // Number of channels (1 = mono, 2 = stereo)
    uint32_t sample_rate;    // Sample rate (Hz)
    uint32_t byte_rate;      // Sample rate * channels * bits_per_sample / 8
    uint16_t block_align;    // Channels * bits_per_sample / 8
    uint16_t bits_per_sample; // Bits per sample (16)
} wav_header_t;

/**
 * Loaded sample data
 * 
 * Contains pointer to PCM data and metadata.
 * Data is interleaved for stereo, sequential for mono.
 */
typedef struct {
    int16_t* data;              // PCM sample data (int16_t, interleaved for stereo)
    uint32_t num_frames;        // Number of frames (samples per channel)
    uint32_t num_channels;      // 1 = mono, 2 = stereo
    uint32_t sample_rate;       // Sample rate in Hz
    uint32_t duration_ms;       // Duration in milliseconds
    int loop_start;             // Loop start frame (-1 for no loop)
    int loop_end;               // Loop end frame (exclusive)
    char name[64];              // Sample name (from filename)
} br_drum_sample_t;

/**
 * Load a WAV file into memory
 * 
 * Allocates buffer and loads PCM data. Caller must free with br_drum_sample_free().
 * 
 * @param filename Path to WAV file
 * @param sample Output sample structure (allocated by function)
 * @return 0 on success, negative error code on failure
 * 
 * Error codes:
 * - -1: File not found or cannot be opened
 * - -2: Invalid WAV header
 * - -3: Unsupported format (not 16-bit PCM)
 * - -4: Memory allocation failed
 */
int br_drum_load_wav(const char* filename, br_drum_sample_t** sample);

/**
 * Free a loaded sample
 * 
 * @param sample Sample to free
 */
void br_drum_sample_free(br_drum_sample_t* sample);

/**
 * Set loop points for a sample
 * 
 * @param sample Sample to modify
 * @param loop_start Loop start frame (0-based)
 * @param loop_end Loop end frame (exclusive)
 */
void br_drum_sample_set_loop(br_drum_sample_t* sample, int loop_start, int loop_end);

/**
 * Get sample duration in milliseconds
 * 
 * @param sample Sample to query
 * @return Duration in milliseconds
 */
uint32_t br_drum_sample_get_duration_ms(const br_drum_sample_t* sample);

#endif // BR_DRUM_SAMPLE_LOADER_H