/**
 * BR-DRUM PCM Sample Loader - Implementation
 * 
 * Loads 16-bit PCM WAV files into memory buffers.
 * Simple implementation for foundational PCM playback.
 */

#include "sample_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Read a little-endian 32-bit integer from file
 */
static int read_uint32_le(FILE* f, uint32_t* value) {
    unsigned char bytes[4];
    if (fread(bytes, 1, 4, f) != 4) {
        return -1;
    }
    *value = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
    return 0;
}

/**
 * Read a little-endian 16-bit integer from file
 */
static int read_uint16_le(FILE* f, uint16_t* value) {
    unsigned char bytes[2];
    if (fread(bytes, 1, 2, f) != 2) {
        return -1;
    }
    *value = bytes[0] | (bytes[1] << 8);
    return 0;
}

/**
 * Read a string from file
 */
static int read_string(FILE* f, char* str, size_t len) {
    if (fread(str, 1, len, f) != len) {
        return -1;
    }
    str[len] = '\0';
    return 0;
}

/**
 * Load a WAV file into memory
 */
int br_drum_load_wav(const char* filename, br_drum_sample_t** sample) {
    FILE* f = NULL;
    br_drum_sample_t* s = NULL;
    wav_header_t header;
    int result = -1;
    
    if (filename == NULL || sample == NULL) {
        return -1;
    }
    
    // Open file
    f = fopen(filename, "rb");
    if (f == NULL) {
        return -1;
    }
    
    // Read RIFF header
    if (read_string(f, header.riff_id, 4) != 0 || 
        read_uint32_le(f, &header.chunk_size) != 0 ||
        read_string(f, header.wave_id, 4) != 0) {
        goto cleanup;
    }
    
    // Verify RIFF/WAVE markers
    if (memcmp(header.riff_id, "RIFF", 4) != 0 || 
        memcmp(header.wave_id, "WAVE", 4) != 0) {
        result = -2;  // Invalid WAV header
        goto cleanup;
    }
    
    // Read format chunk
    if (read_string(f, header.fmt_id, 4) != 0 ||
        read_uint32_le(f, &header.fmt_size) != 0 ||
        read_uint16_le(f, &header.audio_format) != 0 ||
        read_uint16_le(f, &header.num_channels) != 0 ||
        read_uint32_le(f, &header.sample_rate) != 0 ||
        read_uint32_le(f, &header.byte_rate) != 0 ||
        read_uint16_le(f, &header.block_align) != 0 ||
        read_uint16_le(f, &header.bits_per_sample) != 0) {
        goto cleanup;
    }
    
    // Verify format is PCM (1) and 16-bit
    if (header.audio_format != 1 || header.bits_per_sample != 16) {
        result = -3;  // Unsupported format
        goto cleanup;
    }
    
    // Skip any extra format bytes (fmt_size > 16)
    if (header.fmt_size > 16) {
        fseek(f, header.fmt_size - 16, SEEK_CUR);
    }
    
    // Find data chunk
    char chunk_id[4];
    uint32_t chunk_size;
    int found_data = 0;
    
    while (!found_data) {
        if (read_string(f, chunk_id, 4) != 0 ||
            read_uint32_le(f, &chunk_size) != 0) {
            goto cleanup;
        }
        
        if (memcmp(chunk_id, "data", 4) == 0) {
            found_data = 1;
            
            // Allocate sample structure
            s = (br_drum_sample_t*)calloc(1, sizeof(br_drum_sample_t));
            if (s == NULL) {
                result = -4;  // Memory allocation failed
                goto cleanup;
            }
            
            // Calculate number of frames
            uint32_t total_bytes = chunk_size;
            uint32_t frame_size = header.block_align;
            s->num_frames = total_bytes / frame_size;
            s->num_channels = header.num_channels;
            s->sample_rate = header.sample_rate;
            s->duration_ms = (s->num_frames * 1000) / s->sample_rate;
            
            // Allocate PCM data buffer
            s->data = (int16_t*)malloc(total_bytes);
            if (s->data == NULL) {
                free(s);
                result = -4;  // Memory allocation failed
                goto cleanup;
            }
            
            // Read PCM data
            if (fread(s->data, 1, total_bytes, f) != total_bytes) {
                free(s->data);
                free(s);
                result = -2;  // Failed to read data
                goto cleanup;
            }
            
            // Initialize loop points (no loop by default)
            s->loop_start = -1;
            s->loop_end = -1;
            
            // Set sample name from filename
            const char* basename = strrchr(filename, '/');
            if (basename == NULL) {
                basename = filename;
            } else {
                basename++;  // Skip the '/'
            }
            
            // Remove .wav extension if present
            size_t name_len = strlen(basename);
            if (name_len > 4 && strcmp(basename + name_len - 4, ".wav") == 0) {
                name_len -= 4;
            }
            
            if (name_len >= sizeof(s->name)) {
                name_len = sizeof(s->name) - 1;
            }
            
            strncpy(s->name, basename, name_len);
            s->name[name_len] = '\0';
            
            result = 0;  // Success
            goto cleanup;
        } else {
            // Skip this chunk
            fseek(f, chunk_size, SEEK_CUR);
        }
    }
    
cleanup:
    if (f != NULL) {
        fclose(f);
    }
    
    if (result != 0 && s != NULL) {
        if (s->data != NULL) {
            free(s->data);
        }
        free(s);
    }
    
    *sample = (result == 0) ? s : NULL;
    return result;
}

/**
 * Free a loaded sample
 */
void br_drum_sample_free(br_drum_sample_t* sample) {
    if (sample != NULL) {
        if (sample->data != NULL) {
            free(sample->data);
        }
        free(sample);
    }
}

/**
 * Set loop points for a sample
 */
void br_drum_sample_set_loop(br_drum_sample_t* sample, int loop_start, int loop_end) {
    if (sample == NULL) {
        return;
    }
    
    // Validate loop points
    if (loop_start < 0 || loop_end <= loop_start) {
        sample->loop_start = -1;
        sample->loop_end = -1;
        return;
    }
    
    if (loop_end > (int)sample->num_frames) {
        loop_end = (int)sample->num_frames;
    }
    
    sample->loop_start = loop_start;
    sample->loop_end = loop_end;
}

/**
 * Get sample duration in milliseconds
 */
uint32_t br_drum_sample_get_duration_ms(const br_drum_sample_t* sample) {
    if (sample == NULL) {
        return 0;
    }
    return sample->duration_ms;
}