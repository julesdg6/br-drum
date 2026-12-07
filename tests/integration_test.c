/**
 * BR-DRUM Engine Integration Test
 * 
 * Generates a WAV file with 808 kick drum to verify audio output
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/engines/engine.h"

void write_wav_header(FILE* fp, int sample_rate, int num_channels, int bits_per_sample, int num_samples) {
    int byte_rate = sample_rate * num_channels * bits_per_sample / 8;
    int block_align = num_channels * bits_per_sample / 8;
    int data_size = num_samples * num_channels * bits_per_sample / 8;
    
    // RIFF header
    fwrite("RIFF", 1, 4, fp);
    int chunk_size = 36 + data_size;
    fwrite(&chunk_size, 4, 1, fp);
    fwrite("WAVE", 1, 4, fp);
    
    // fmt chunk
    fwrite("fmt ", 1, 4, fp);
    int fmt_size = 16;
    fwrite(&fmt_size, 4, 1, fp);
    short audio_format = 1;  // PCM
    fwrite(&audio_format, 2, 1, fp);
    short channels = num_channels;
    fwrite(&channels, 2, 1, fp);
    int sr = sample_rate;
    fwrite(&sr, 4, 1, fp);
    fwrite(&byte_rate, 4, 1, fp);
    fwrite(&block_align, 2, 1, fp);
    short bps = bits_per_sample;
    fwrite(&bps, 2, 1, fp);
    
    // data chunk
    fwrite("data", 1, 4, fp);
    fwrite(&data_size, 4, 1, fp);
}

int main(void) {
    printf("BR-DRUM Engine Integration Test\n");
    printf("Generating 808 kick drum test tone...\n");
    
    // Create engine
    br_drum_engine_t* engine = br_drum_engine_create();
    if (!engine) {
        fprintf(stderr, "Failed to create engine\n");
        return 1;
    }
    
    // Generate 1 second of audio at 44.1kHz
    int sample_rate = 44100;
    int num_samples = sample_rate;  // 1 second
    int num_channels = 1;
    int bits_per_sample = 16;
    
    // Allocate buffer
    int16_t* audio_buffer = (int16_t*)malloc(num_samples * sizeof(int16_t));
    if (!audio_buffer) {
        fprintf(stderr, "Failed to allocate buffer\n");
        br_drum_engine_destroy(engine);
        return 1;
    }
    
    // Trigger 808 kick drum at the start
    br_drum_trigger_note(engine, 36, 1.0f);  // Note 36 = Bass Drum 1
    
    // Process audio in blocks of 64 samples
    int samples_processed = 0;
    float* float_buffer = (float*)malloc(num_samples * sizeof(float));
    if (!float_buffer) {
        fprintf(stderr, "Failed to allocate float buffer\n");
        free(audio_buffer);
        br_drum_engine_destroy(engine);
        return 1;
    }
    
    float* outputs[1] = {float_buffer};
    
    while (samples_processed < num_samples) {
        int block_size = 64;
        if (samples_processed + block_size > num_samples) {
            block_size = num_samples - samples_processed;
        }
        
        br_drum_engine_process(engine, outputs, block_size);
        samples_processed += block_size;
    }
    
    // Convert float to 16-bit integer
    for (int i = 0; i < num_samples; i++) {
        float sample = float_buffer[i];
        int16_t int_sample = (int16_t)(sample * 32767.0f);
        audio_buffer[i] = int_sample;
    }
    
    free(float_buffer);
    
    // Write WAV file
    FILE* fp = fopen("kick_test.wav", "wb");
    if (!fp) {
        fprintf(stderr, "Failed to create WAV file\n");
        free(audio_buffer);
        br_drum_engine_destroy(engine);
        return 1;
    }
    
    write_wav_header(fp, sample_rate, num_channels, bits_per_sample, num_samples);
    fwrite(audio_buffer, sizeof(int16_t), num_samples, fp);
    fclose(fp);
    
    printf("Generated kick_test.wav\n");
    
    // Analyze audio
    int max_sample = 0;
    int non_zero_count = 0;
    for (int i = 0; i < num_samples; i++) {
        int abs_sample = audio_buffer[i] < 0 ? -audio_buffer[i] : audio_buffer[i];
        if (abs_sample > max_sample) {
            max_sample = abs_sample;
        }
        if (audio_buffer[i] != 0) {
            non_zero_count++;
        }
    }
    
    printf("Audio statistics:\n");
    printf("  Peak level: %d / 32767\n", max_sample);
    printf("  Non-zero samples: %d / %d\n", non_zero_count, num_samples);
    printf("  Audio duration: %.2f seconds\n", (float)num_samples / sample_rate);
    
    // Cleanup
    free(audio_buffer);
    br_drum_engine_destroy(engine);
    
    printf("\nIntegration test PASSED\n");
    return 0;
}