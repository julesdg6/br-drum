/**
 * BR-DRUM Rhythm Generator Implementation
 * 
 * Implements algorithmic rhythm generation with deterministic PRNG,
 * probability-based note generation, humanization, and genre presets.
 */

#include "rhythm_generator.h"
#include <string.h>
#include <stdlib.h>

// Internal PRNG functions (linear congruential generator)
static uint32_t br_drum_prng_next(br_drum_rhythm_generator_t* gen);
static int br_drum_prng_range(br_drum_rhythm_generator_t* gen, int min, int max);
static void br_drum_apply_genre_preset(br_drum_rhythm_generator_t* gen, br_drum_genre_t genre);

br_drum_rhythm_generator_t* br_drum_rhythm_generator_create(void) {
    br_drum_rhythm_generator_t* gen = (br_drum_rhythm_generator_t*)calloc(1, sizeof(br_drum_rhythm_generator_t));
    
    if (!gen) {
        return NULL;
    }
    
    // Initialize PRNG with default seed
    gen->prng_seed = 12345;
    gen->prng_state = gen->prng_seed;
    
    // Initialize probabilities to 50% for all tracks
    for (int i = 0; i < BR_DRUM_GEN_MAX_TRACKS; i++) {
        gen->probabilities.probability[i] = 50;
        gen->probabilities.velocity_min[i] = 64;
        gen->probabilities.velocity_max[i] = 127;
    }
    
    // Initialize humanization
    gen->humanization_enabled = 0;
    gen->velocity_humanization = 0;
    gen->timing_humanization = 0;
    
    // Initialize constraints
    gen->constraints_enabled = 1;
    gen->avoid_overlapping = 1;
    
    // Set default genre
    gen->current_genre = BR_DRUM_GENROCK;
    
    return gen;
}

void br_drum_rhythm_generator_destroy(br_drum_rhythm_generator_t* gen) {
    if (!gen) return;
    free(gen);
}

void br_drum_rhythm_generator_set_seed(br_drum_rhythm_generator_t* gen, int seed) {
    if (!gen) return;
    
    gen->prng_seed = seed;
    gen->prng_state = seed;
}

void br_drum_rhythm_generator_set_probability(br_drum_rhythm_generator_t* gen, 
                                              int track, int probability) {
    if (!gen) return;
    
    // Validate track index
    if (track < 0 || track >= BR_DRUM_GEN_MAX_TRACKS) return;
    
    // Clamp probability to valid range
    if (probability < 0) probability = 0;
    if (probability > 100) probability = 100;
    
    gen->probabilities.probability[track] = probability;
}

void br_drum_rhythm_generator_set_velocity_range(br_drum_rhythm_generator_t* gen,
                                                 int track, int min_vel, int max_vel) {
    if (!gen) return;
    
    // Validate track index
    if (track < 0 || track >= BR_DRUM_GEN_MAX_TRACKS) return;
    
    // Clamp velocities to valid range
    if (min_vel < 0) min_vel = 0;
    if (min_vel > 127) min_vel = 127;
    if (max_vel < 0) max_vel = 0;
    if (max_vel > 127) max_vel = 127;
    
    // Ensure min <= max
    if (min_vel > max_vel) {
        int temp = min_vel;
        min_vel = max_vel;
        max_vel = temp;
    }
    
    gen->probabilities.velocity_min[track] = min_vel;
    gen->probabilities.velocity_max[track] = max_vel;
}

void br_drum_rhythm_generator_set_humanization(br_drum_rhythm_generator_t* gen,
                                               int enabled, int amount) {
    if (!gen) return;
    
    gen->humanization_enabled = enabled;
    
    // Clamp amount to valid range
    if (amount < 0) amount = 0;
    if (amount > BR_DRUM_HUMANIZATION_MAX) amount = BR_DRUM_HUMANIZATION_MAX;
    
    gen->velocity_humanization = amount;
    gen->timing_humanization = amount;
}

void br_drum_rhythm_generator_set_constraints(br_drum_rhythm_generator_t* gen,
                                              int enabled, int avoid_overlap) {
    if (!gen) return;
    
    gen->constraints_enabled = enabled;
    gen->avoid_overlapping = avoid_overlap;
}

void br_drum_rhythm_generator_load_preset(br_drum_rhythm_generator_t* gen,
                                          br_drum_genre_t genre) {
    if (!gen) return;
    
    // Validate genre
    if (genre < 0 || genre >= BR_DRUM_GENPRESET_COUNT) {
        genre = BR_DRUM_GENROCK;  // Default to rock
    }
    
    gen->current_genre = genre;
    br_drum_apply_genre_preset(gen, genre);
}

int br_drum_rhythm_generator_generate(br_drum_rhythm_generator_t* gen,
                                      br_drum_pattern_t* pattern,
                                      br_drum_genre_t genre, int seed) {
    if (!gen || !pattern) return -1;
    
    // Override genre if specified
    if (genre >= 0 && genre < BR_DRUM_GENPRESET_COUNT) {
        br_drum_apply_genre_preset(gen, genre);
    }
    
    // Override seed if specified
    if (seed >= 0) {
        br_drum_rhythm_generator_set_seed(gen, seed);
    }
    
    // Clear pattern first
    br_drum_pattern_clear(pattern);
    
    int notes_generated = 0;
    int steps = pattern->step_count;
    int tracks = pattern->num_tracks;
    
    // Generate notes for each step and track
    for (int step = 0; step < steps; step++) {
        for (int track = 0; track < tracks; track++) {
            // Check probability
            int prob = gen->probabilities.probability[track];
            int roll = br_drum_prng_range(gen, 0, 99);
            
            if (roll < prob) {
                // Generate note
                int velocity_min = gen->probabilities.velocity_min[track];
                int velocity_max = gen->probabilities.velocity_max[track];
                int velocity = br_drum_prng_range(gen, velocity_min, velocity_max);
                
                // Apply humanization if enabled
                if (gen->humanization_enabled && gen->velocity_humanization > 0) {
                    int variation = (velocity * gen->velocity_humanization) / 100;
                    int offset = br_drum_prng_range(gen, -variation, variation);
                    velocity += offset;
                    
                    // Clamp to valid range
                    if (velocity < 0) velocity = 0;
                    if (velocity > 127) velocity = 127;
                }
                
                // Assign MIDI note based on track role
                int note = 36;  // Default: kick
                switch (track % BR_DRUM_TRACK_ROLE_COUNT) {
                    case BR_DRUM_TRACK_KICK:    note = 36; break;  // Bass Drum 1
                    case BR_DRUM_TRACK_SNARE:   note = 38; break;  // Acoustic Snare
                    case BR_DRUM_TRACK_HIHAT:   note = 42; break;  // Closed Hi-Hat
                    case BR_DRUM_TRACK_OPENHAT: note = 46; break;  // Open Hi-Hat
                    case BR_DRUM_TRACK_TOM:     note = 45; break;  // Low Tom
                    case BR_DRUM_TRACK_RIDE:    note = 51; break;  // Ride Cymbal
                    case BR_DRUM_TRACK_CRASH:   note = 49; break;  // Crash Cymbal
                    case BR_DRUM_TRACK_PERC:    note = 56; break;  // Cowbell
                }
                
                br_drum_pattern_set_note(pattern, step, track, note, velocity);
                notes_generated++;
            }
        }
    }
    
    return notes_generated;
}

void br_drum_rhythm_generator_generate_kick(br_drum_rhythm_generator_t* gen,
                                            br_drum_pattern_t* pattern,
                                            int steps, int density) {
    if (!gen || !pattern) return;
    
    // Set kick probability based on density
    br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, density);
    
    // Generate only kick track
    for (int step = 0; step < steps && step < pattern->step_count; step++) {
        int prob = gen->probabilities.probability[BR_DRUM_TRACK_KICK];
        int roll = br_drum_prng_range(gen, 0, 99);
        
        if (roll < prob) {
            int velocity = br_drum_prng_range(gen, 100, 127);
            br_drum_pattern_set_note(pattern, step, BR_DRUM_TRACK_KICK, 36, velocity);
        }
    }
}

void br_drum_rhythm_generator_generate_snare(br_drum_rhythm_generator_t* gen,
                                             br_drum_pattern_t* pattern,
                                             int steps, int density) {
    if (!gen || !pattern) return;
    
    // Set snare probability based on density
    br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, density);
    
    // Generate only snare track with backbeat emphasis
    for (int step = 0; step < steps && step < pattern->step_count; step++) {
        int prob = gen->probabilities.probability[BR_DRUM_TRACK_SNARE];
        
        // Emphasize backbeat (steps 4 and 12 in 16-step pattern)
        if (steps == 16 && (step == 4 || step == 12)) {
            prob = 100;  // Always play backbeat
        }
        
        int roll = br_drum_prng_range(gen, 0, 99);
        
        if (roll < prob) {
            int velocity = br_drum_prng_range(gen, 90, 120);
            br_drum_pattern_set_note(pattern, step, BR_DRUM_TRACK_SNARE, 38, velocity);
        }
    }
}

void br_drum_rhythm_generator_generate_hihat(br_drum_rhythm_generator_t* gen,
                                             br_drum_pattern_t* pattern,
                                             int steps, int density) {
    if (!gen || !pattern) return;
    
    // Set hi-hat probability based on density
    br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, density);
    
    // Generate hi-hat track with steady timing
    for (int step = 0; step < steps && step < pattern->step_count; step++) {
        int prob = gen->probabilities.probability[BR_DRUM_TRACK_HIHAT];
        
        // Emphasize every other step for steady 8th notes
        if (step % 2 == 0) {
            prob = (prob + 100) / 2;  // Increase probability for even steps
        }
        
        int roll = br_drum_prng_range(gen, 0, 99);
        
        if (roll < prob) {
            int velocity = br_drum_prng_range(gen, 70, 110);
            br_drum_pattern_set_note(pattern, step, BR_DRUM_TRACK_HIHAT, 42, velocity);
        }
    }
}

void br_drum_rhythm_generator_humanize_pattern(br_drum_rhythm_generator_t* gen,
                                               br_drum_pattern_t* pattern,
                                               int amount) {
    if (!gen || !pattern) return;
    
    // Clamp amount to valid range
    if (amount < 0) amount = 0;
    if (amount > BR_DRUM_HUMANIZATION_MAX) amount = BR_DRUM_HUMANIZATION_MAX;
    
    int steps = pattern->step_count;
    int tracks = pattern->num_tracks;
    
    // Apply velocity humanization to all active notes
    for (int step = 0; step < steps; step++) {
        for (int track = 0; track < tracks; track++) {
            int note, velocity, tie_length;
            
            if (br_drum_pattern_get_note(pattern, step, track, &note, &velocity, &tie_length)) {
                // Add random variation to velocity
                int variation = (velocity * amount) / 100;
                int offset = br_drum_prng_range(gen, -variation, variation);
                velocity += offset;
                
                // Clamp to valid range
                if (velocity < 0) velocity = 0;
                if (velocity > 127) velocity = 127;
                
                br_drum_pattern_set_note(pattern, step, track, note, velocity);
            }
        }
    }
}

// ============================================================================
// INTERNAL FUNCTIONS
// ============================================================================

static uint32_t br_drum_prng_next(br_drum_rhythm_generator_t* gen) {
    if (!gen) return 0;
    
    // Linear congruential generator
    // Using constants from Numerical Recipes
    gen->prng_state = gen->prng_state * 1664525 + 1013904223;
    
    return gen->prng_state;
}

static int br_drum_prng_range(br_drum_rhythm_generator_t* gen, int min, int max) {
    if (!gen || min >= max) return min;
    
    uint32_t random = br_drum_prng_next(gen);
    int range = max - min + 1;
    
    return min + (random % range);
}

static void br_drum_apply_genre_preset(br_drum_rhythm_generator_t* gen, br_drum_genre_t genre) {
    if (!gen) return;
    
    // Reset all probabilities to default
    for (int i = 0; i < BR_DRUM_GEN_MAX_TRACKS; i++) {
        gen->probabilities.probability[i] = 50;
        gen->probabilities.velocity_min[i] = 64;
        gen->probabilities.velocity_max[i] = 127;
    }
    
    switch (genre) {
        case BR_DRUM_GENROCK:
            // Rock: strong kick on 1 and 3, snare on 2 and 4, steady hi-hat
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, 70);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, 80);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, 90);
            
            // High velocities for rock
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_KICK, 100, 127);
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_SNARE, 95, 120);
            break;
            
        case BR_DRUM_GENFUNK:
            // Funk: syncopated kick, snare ghosts, busy hi-hat
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, 60);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, 50);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, 95);
            
            // Medium velocities with variation
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_KICK, 80, 120);
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_SNARE, 60, 110);
            break;
            
        case BR_DRUM_GENELECTRO:
            // Electronic: steady 4/4 kick, sparse snare, mechanical hi-hat
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, 100);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, 40);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, 85);
            
            // Consistent velocities
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_KICK, 110, 127);
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_SNARE, 90, 110);
            break;
            
        case BR_DRUM_GENJAZZ:
            // Jazz: swing feel, complex hi-hat, light snare
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, 40);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, 30);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, 70);
            
            // Low velocities for jazz
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_KICK, 50, 90);
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_SNARE, 40, 80);
            break;
            
        case BR_DRUM_GENLATIN:
            // Latin: clave patterns, percussive emphasis
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_KICK, 50);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_SNARE, 45);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_HIHAT, 75);
            br_drum_rhythm_generator_set_probability(gen, BR_DRUM_TRACK_PERC, 80);
            
            // Bright velocities
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_KICK, 90, 120);
            br_drum_rhythm_generator_set_velocity_range(gen, BR_DRUM_TRACK_PERC, 100, 127);
            break;
            
        default:
            // Default to rock settings
            br_drum_apply_genre_preset(gen, BR_DRUM_GENROCK);
            break;
    }
}