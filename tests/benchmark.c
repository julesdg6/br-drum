/**
 * BR-DRUM Engine Performance Benchmark
 * 
 * Measures audio processing speed and memory usage
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../core/engines/engine.h"

#define BENCHMARK_SAMPLES 44100  // 1 second at 44.1kHz
#define BLOCK_SIZE 64

int main(void) {
    printf("=== BR-DRUM Engine Performance Benchmark ===\n\n");
    
    // Create engine
    clock_t start = clock();
    br_drum_engine_t* engine = br_drum_engine_create();
    clock_t end = clock();
    double create_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    printf("Engine creation time: %.6f seconds\n", create_time);
    printf("Memory usage: ~%zu bytes\n", sizeof(br_drum_engine_t));
    printf("Voice pool: %d voices x %zu bytes = %zu bytes\n", 
           BR_DRUM_NUM_VOICES, 
           sizeof(br_drum_voice_t),
           BR_DRUM_NUM_VOICES * sizeof(br_drum_voice_t));
    
    // Allocate buffers
    float* float_buffer = (float*)malloc(BENCHMARK_SAMPLES * sizeof(float));
    if (!float_buffer) {
        fprintf(stderr, "Failed to allocate buffer\n");
        br_drum_engine_destroy(engine);
        return 1;
    }
    
    // Trigger multiple voices
    start = clock();
    for (int i = 0; i < 16; i++) {
        br_drum_trigger_note(engine, 36, 1.0f);
    }
    end = clock();
    double trigger_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    printf("\nTriggering 16 voices: %.6f seconds\n", trigger_time);
    printf("Average per trigger: %.6f seconds\n", trigger_time / 16.0);
    
    // Process 1 second of audio
    printf("\nProcessing %d samples (%.2f seconds of audio)...\n", 
           BENCHMARK_SAMPLES, (float)BENCHMARK_SAMPLES / 44100.0);
    
    float* outputs[1] = {float_buffer};
    int samples_processed = 0;
    int block_count = 0;
    
    start = clock();
    
    while (samples_processed < BENCHMARK_SAMPLES) {
        br_drum_engine_process(engine, outputs, BLOCK_SIZE);
        samples_processed += BLOCK_SIZE;
        block_count++;
    }
    
    end = clock();
    double process_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    printf("\n=== Performance Results ===\n");
    printf("Total processing time: %.6f seconds\n", process_time);
    printf("Audio duration: %.6f seconds\n", (float)BENCHMARK_SAMPLES / 44100.0);
    printf("Real-time factor: %.2fx\n", (float)BENCHMARK_SAMPLES / 44100.0 / process_time);
    printf("Blocks processed: %d\n", block_count);
    printf("Average time per block (%d samples): %.6f seconds\n", 
           BLOCK_SIZE, process_time / block_count);
    printf("Average time per sample: %.9f seconds\n", 
           process_time / BENCHMARK_SAMPLES);
    
    // Calculate operations per sample (approximate)
    printf("\nEstimated operations per sample:\n");
    printf("  Oscillator: ~20 ops\n");
    printf("  Envelope: ~10 ops\n");
    printf("  Mixing: ~10 ops\n");
    printf("  Total: ~40 ops\n");
    
    // Cleanup
    free(float_buffer);
    br_drum_engine_destroy(engine);
    
    printf("\n=== Benchmark Complete ===\n");
    return 0;
}