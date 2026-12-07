/**
 * BR-DRUM Sample Loader Utility
 * 
 * Command-line tool to inspect and validate WAV files.
 * Useful for debugging sample loading issues.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core/engines/sample_loader.h"

void print_usage(const char* program_name) {
    printf("Usage: %s <wav_file>\n", program_name);
    printf("\n");
    printf("Inspects a WAV file and prints its properties.\n");
    printf("\n");
    printf("Example:\n");
    printf("  %s kick_drum.wav\n", program_name);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    const char* filename = argv[1];
    
    printf("Loading WAV file: %s\n", filename);
    printf("\n");
    
    br_drum_sample_t* sample = NULL;
    int result = br_drum_load_wav(filename, &sample);
    
    if (result != 0) {
        fprintf(stderr, "Error: Failed to load WAV file (error code %d)\n", result);
        
        switch (result) {
            case -1:
                fprintf(stderr, "  - File not found or cannot be opened\n");
                break;
            case -2:
                fprintf(stderr, "  - Invalid WAV header or data\n");
                break;
            case -3:
                fprintf(stderr, "  - Unsupported format (must be 16-bit PCM)\n");
                break;
            case -4:
                fprintf(stderr, "  - Memory allocation failed\n");
                break;
        }
        
        return 1;
    }
    
    // Print sample properties
    printf("Sample Properties:\n");
    printf("  Name:          %s\n", sample->name);
    printf("  Duration:      %u ms\n", sample->duration_ms);
    printf("  Sample Rate:   %u Hz\n", sample->sample_rate);
    printf("  Channels:      %u\n", sample->num_channels);
    printf("  Frames:        %u\n", sample->num_frames);
    printf("  Loop Start:    %d\n", sample->loop_start);
    printf("  Loop End:      %d\n", sample->loop_end);
    printf("\n");
    
    // Print some statistics about the audio data
    if (sample->data != NULL && sample->num_frames > 0) {
        int16_t min_val = 32767;
        int16_t max_val = -32768;
        double sum = 0.0;
        
        for (uint32_t i = 0; i < sample->num_frames; i++) {
            int16_t val = sample->data[i];  // Read first channel only
            if (val < min_val) min_val = val;
            if (val > max_val) max_val = val;
            sum += (double)val * val;
        }
        
        double rms = sqrt(sum / sample->num_frames);
        
        printf("Audio Statistics:\n");
        printf("  Min Value:     %d\n", min_val);
        printf("  Max Value:     %d\n", max_val);
        printf("  RMS Level:     %.1f\n", rms);
        printf("  Peak Level:    %.1f%%\n", (max_val / 32767.0) * 100.0);
        printf("\n");
    }
    
    // Clean up
    br_drum_sample_free(sample);
    
    printf("Sample loaded successfully.\n");
    return 0;
}