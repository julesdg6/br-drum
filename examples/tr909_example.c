/**
 * BR-DRUM TR-909 Integration Example
 * 
 * Demonstrates how to use TR-909 drum models with GM note mapping
 */

#include <stdio.h>
#include <stdint.h>
#include "core/engines/tr909_drum.h"

/**
 * Example: Using TR-909 drums in a simple drum machine context
 */
void tr909_integration_example(void) {
    // Initialize TR-909 drums with default parameters
    br_drum_tr909_kick_t kick;
    br_drum_tr909_snare_t snare;
    br_drum_tr909_hi_hat_t closed_hat, open_hat;
    br_drum_tr909_tom_t tom;
    br_drum_tr909_clap_t clap;
    
    // Kick: Note 36 (Bass Drum 1)
    br_drum_tr909_kick_params_t kick_params = {
        .start_frequency = 60.0f,
        .end_frequency = 45.0f,
        .pitch_decay_time_ms = 50.0f,
        .amplitude_decay_time_ms = 400.0f,
        .punch_amount = 0.4f
    };
    br_drum_tr909_kick_init(&kick, &kick_params, 44100);
    
    // Snare: Note 38 (Acoustic Snare)
    br_drum_tr909_snare_params_t snare_params = {
        .tone_frequency = 180.0f,
        .noise_bandwidth = 2000.0f,
        .amplitude_decay_time_ms = 200.0f,
        .tone_noise_mix = 0.5f
    };
    br_drum_tr909_snare_init(&snare, &snare_params, 44100);
    
    // Closed Hi-Hat: Note 42
    br_drum_tr909_hi_hat_params_t closed_hat_params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 50.0f,
        .is_open = 0
    };
    br_drum_tr909_hi_hat_init(&closed_hat, &closed_hat_params, 44100);
    
    // Open Hi-Hat: Note 46
    br_drum_tr909_hi_hat_params_t open_hat_params = {
        .noise_bandwidth = 8000.0f,
        .amplitude_decay_time_ms = 400.0f,
        .is_open = 1
    };
    br_drum_tr909_hi_hat_init(&open_hat, &open_hat_params, 44100);
    
    // Tom: Note 45 (Low Tom)
    br_drum_tr909_tom_params_t tom_params = {
        .base_frequency = 120.0f,
        .frequency_ratio = 0.5f,
        .pitch_decay_time_ms = 80.0f,
        .amplitude_decay_time_ms = 300.0f
    };
    br_drum_tr909_tom_init(&tom, &tom_params, 44100);
    
    // Clap: Note 39 (Hand Clap)
    br_drum_tr909_clap_params_t clap_params = {
        .noise_bandwidth = 3000.0f,
        .num_bursts = 3,
        .burst_spacing_ms = 10.0f,
        .amplitude_decay_time_ms = 300.0f,
        .reverb_amount = 0.3f
    };
    br_drum_tr909_clap_init(&clap, &clap_params, 44100);
    
    // Example: Trigger a simple beat pattern
    printf("TR-909 Integration Example\n");
    printf("===========================\n\n");
    
    // Beat: Kick on 1, Snare on 2, Hi-hat on all beats
    printf("Beat pattern: Kick-Snare-Kick-Snare\n\n");
    
    // Trigger kick (note 36)
    br_drum_tr909_kick_trigger(&kick, 0.9f, 44100);
    printf("Triggered: Bass Drum 1 (note 36)\n");
    
    // Process some samples
    for (int i = 0; i < 1000; i++) {
        br_drum_tr909_kick_next(&kick);
    }
    
    // Trigger snare (note 38)
    br_drum_tr909_snare_trigger(&snare, 0.8f, 44100);
    printf("Triggered: Acoustic Snare (note 38)\n");
    
    // Process some samples
    for (int i = 0; i < 1000; i++) {
        br_drum_tr909_snare_next(&snare);
    }
    
    // Use GM note mapping
    printf("\nGM Note Mapping:\n");
    br_drum_tr909_note_mapping_t mapping = br_drum_tr909_map_gm_note(36);
    printf("Note 36 -> drum_type: %d\n", mapping.drum_type);
    
    mapping = br_drum_tr909_map_gm_note(42);
    printf("Note 42 -> drum_type: %d, is_open: %d\n", mapping.drum_type, mapping.is_open);
    
    mapping = br_drum_tr909_map_gm_note(46);
    printf("Note 46 -> drum_type: %d, is_open: %d\n", mapping.drum_type, mapping.is_open);
    
    printf("\nAll TR-909 drums initialized and ready!\n");
}

int main(void) {
    tr909_integration_example();
    return 0;
}