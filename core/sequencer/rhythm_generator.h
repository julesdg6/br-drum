/**
 * BR-DRUM Rhythm Generator
 * 
 * Algorithmic rhythm generation with musical constraints, probability-based
 * note generation, humanization, and genre presets.
 * Uses deterministic PRNG for reproducible patterns.
 */

#ifndef BR_DRUM_RHYTHM_GENERATOR_H
#define BR_DRUM_RHYTHM_GENERATOR_H

#include <stdint.h>
#include "pattern.h"

/**
 * Rhythm generator configuration constants
 */
#define BR_DRUM_GEN_MAX_TRACKS 16
#define BR_DRUM_HUMANIZATION_MAX 50  // Maximum humanization percentage

/**
 * Genre presets for rhythm generation
 */
typedef enum {
    BR_DRUM_GENROCK = 0,        ///< Rock: strong backbeat, steady kick
    BR_DRUM_GENFUNK,            ///< Funk: syncopated, high hat emphasis
    BR_DRUM_GENELECTRO,         ///< Electronic: 4/4 kick, sparse snare
    BR_DRUM_GENJAZZ,            ///< Jazz: swing feel, complex hi-hat
    BR_DRUM_GENLATIN,           ///< Latin: clave patterns, percussive
    BR_DRUM_GENPRESET_COUNT
} br_drum_genre_t;

/**
 * Track roles for musical constraints
 */
typedef enum {
    BR_DRUM_TRACK_KICK = 0,     ///< Bass drum (note 36)
    BR_DRUM_TRACK_SNARE,        ///< Snare drum (note 38)
    BR_DRUM_TRACK_HIHAT,        ///< Closed hi-hat (note 42)
    BR_DRUM_TRACK_OPENHAT,      ///< Open hi-hat (note 46)
    BR_DRUM_TRACK_TOM,          ///< Tom-tom (notes 45-48)
    BR_DRUM_TRACK_RIDE,         ///< Ride cymbal (note 51)
    BR_DRUM_TRACK_CRASH,        ///< Crash cymbal (note 49)
    BR_DRUM_TRACK_PERC,         ///< Percussion (various)
    BR_DRUM_TRACK_ROLE_COUNT
} br_drum_track_role_t;

/**
 * Probability settings for each track
 */
typedef struct {
    int probability[BR_DRUM_GEN_MAX_TRACKS];  ///< Note probability (0-100%)
    int velocity_min[BR_DRUM_GEN_MAX_TRACKS]; ///< Minimum velocity (0-127)
    int velocity_max[BR_DRUM_GEN_MAX_TRACKS]; ///< Maximum velocity (0-127)
} br_drum_rhythm_probabilities_t;

/**
 * Rhythm generator state
 * 
 * Contains PRNG state, probability settings, and genre configuration.
 * No dynamic allocation - all state is contained in this structure.
 */
typedef struct {
    // Pseudo-random number generator state
    uint32_t prng_state;         ///< PRNG state (for deterministic generation)
    int prng_seed;               ///< Original seed for reproducibility
    
    // Probability settings
    br_drum_rhythm_probabilities_t probabilities;
    
    // Humanization settings
    int humanization_enabled;    ///< Enable/disable humanization
    int velocity_humanization;   ///< Velocity randomization amount (0-50%)
    int timing_humanization;     ///< Timing randomization amount (0-50%)
    
    // Musical constraints
    int constraints_enabled;     ///< Enable musical constraint checking
    int avoid_overlapping;       ///< Avoid overlapping notes on same track
    
    // Genre preset
    br_drum_genre_t current_genre;
    
} br_drum_rhythm_generator_t;

/**
 * Create rhythm generator instance
 * 
 * Initializes generator with default settings.
 * 
 * @return Generator handle, or NULL on failure
 */
br_drum_rhythm_generator_t* br_drum_rhythm_generator_create(void);

/**
 * Destroy rhythm generator instance
 * 
 * Frees generator resources.
 * 
 * @param gen Generator handle
 */
void br_drum_rhythm_generator_destroy(br_drum_rhythm_generator_t* gen);

/**
 * Set PRNG seed
 * 
 * Sets the random number generator seed for deterministic generation.
 * Same seed will always produce the same pattern.
 * 
 * @param gen Generator handle
 * @param seed Seed value (any integer)
 */
void br_drum_rhythm_generator_set_seed(br_drum_rhythm_generator_t* gen, int seed);

/**
 * Set note probability for a track
 * 
 * Configures the likelihood of a note being generated on this track.
 * 
 * @param gen Generator handle
 * @param track Track index (0-15)
 * @param probability Probability percentage (0-100)
 */
void br_drum_rhythm_generator_set_probability(br_drum_rhythm_generator_t* gen, 
                                              int track, int probability);

/**
 * Set velocity range for a track
 * 
 * Configures the minimum and maximum velocity for generated notes.
 * 
 * @param gen Generator handle
 * @param track Track index (0-15)
 * @param min_vel Minimum velocity (0-127)
 * @param max_vel Maximum velocity (0-127)
 */
void br_drum_rhythm_generator_set_velocity_range(br_drum_rhythm_generator_t* gen,
                                                 int track, int min_vel, int max_vel);

/**
 * Enable/disable humanization
 * 
 * Humanization adds random variation to velocity and timing
 * to create more natural-sounding patterns.
 * 
 * @param gen Generator handle
 * @param enabled 1 to enable, 0 to disable
 * @param amount Humanization amount (0-50%)
 */
void br_drum_rhythm_generator_set_humanization(br_drum_rhythm_generator_t* gen,
                                               int enabled, int amount);

/**
 * Enable/disable musical constraints
 * 
 * Constraints prevent musically inappropriate patterns:
 * - No overlapping notes on same track
 * - Respect genre-specific rules
 * - Maintain rhythmic coherence
 * 
 * @param gen Generator handle
 * @param enabled 1 to enable, 0 to disable
 * @param avoid_overlap 1 to avoid overlaps, 0 to allow
 */
void br_drum_rhythm_generator_set_constraints(br_drum_rhythm_generator_t* gen,
                                              int enabled, int avoid_overlap);

/**
 * Load genre preset
 * 
 * Loads a predefined genre configuration with appropriate
 * probabilities, velocities, and constraints.
 * 
 * @param gen Generator handle
 * @param genre Genre to load (ROCK, FUNK, ELECTRO, etc.)
 */
void br_drum_rhythm_generator_load_preset(br_drum_rhythm_generator_t* gen,
                                          br_drum_genre_t genre);

/**
 * Generate rhythm pattern
 * 
 * Creates a drum pattern based on current settings and genre.
 * Pattern is written to the provided pattern structure.
 * 
 * @param gen Generator handle
 * @param pattern Output pattern (must be initialized)
 * @param genre Genre override (or use current_genre if -1)
 * @param seed Optional seed override (or use current seed if -1)
 * @return Number of notes generated, or -1 on error
 */
int br_drum_rhythm_generator_generate(br_drum_rhythm_generator_t* gen,
                                      br_drum_pattern_t* pattern,
                                      br_drum_genre_t genre, int seed);

/**
 * Generate random kick pattern
 * 
 * Creates a kick drum pattern with musical constraints.
 * Convenience function for common use case.
 * 
 * @param gen Generator handle
 * @param pattern Output pattern
 * @param steps Number of steps (1-64)
 * @param density Pattern density (0-100%)
 */
void br_drum_rhythm_generator_generate_kick(br_drum_rhythm_generator_t* gen,
                                            br_drum_pattern_t* pattern,
                                            int steps, int density);

/**
 * Generate random snare pattern
 * 
 * Creates a snare drum pattern with backbeat emphasis.
 * 
 * @param gen Generator handle
 * @param pattern Output pattern
 * @param steps Number of steps (1-64)
 * @param density Pattern density (0-100%)
 */
void br_drum_rhythm_generator_generate_snare(br_drum_rhythm_generator_t* gen,
                                             br_drum_pattern_t* pattern,
                                             int steps, int density);

/**
 * Generate random hi-hat pattern
 * 
 * Creates a hi-hat pattern with steady timing.
 * 
 * @param gen Generator handle
 * @param pattern Output pattern
 * @param steps Number of steps (1-64)
 * @param density Pattern density (0-100%)
 */
void br_drum_rhythm_generator_generate_hihat(br_drum_rhythm_generator_t* gen,
                                             br_drum_pattern_t* pattern,
                                             int steps, int density);

/**
 * Apply humanization to existing pattern
 * 
 * Adds random velocity and timing variations to an existing pattern.
 * 
 * @param gen Generator handle
 * @param pattern Pattern to humanize
 * @param amount Humanization amount (0-50%)
 */
void br_drum_rhythm_generator_humanize_pattern(br_drum_rhythm_generator_t* gen,
                                               br_drum_pattern_t* pattern,
                                               int amount);

#endif // BR_DRUM_RHYTHM_GENERATOR_H