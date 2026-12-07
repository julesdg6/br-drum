/**
 * BR-DRUM Pattern Data Structure
 * 
 * Core pattern representation for drum sequencing.
 * Supports up to 64 steps, multiple tracks, velocities, and ties.
 * No dynamic allocation - all memory is caller-provided or static.
 */

#ifndef BR_DRUM_PATTERN_H
#define BR_DRUM_PATTERN_H

#include <stdint.h>

// Pattern configuration constants
#define BR_DRUM_MAX_STEPS 64
#define BR_DRUM_MAX_TRACKS 16
#define BR_DRUM_DEFAULT_STEPS 16
#define BR_DRUM_DEFAULT_TRACKS 8

/**
 * Single step data for one track
 * 
 * Each step can hold a note, velocity, and tie information.
 * Ties allow notes to sustain across multiple steps without retriggering.
 */
typedef struct {
    int active;                     ///< Step is active (has a note)
    int note;                       ///< MIDI note number (35-81 for GM drums)
    int velocity;                   ///< Note velocity (0-127)
    int tie_length;                 ///< Number of steps to hold (0 = no tie)
    int accent;                     ///< Accent flag (velocity boost)
} br_drum_pattern_step_t;

/**
 * Complete pattern step containing all tracks
 * 
 * A step contains data for all tracks at that position.
 * Multiple tracks can be active simultaneously (chords).
 */
typedef struct {
    br_drum_pattern_step_t tracks[BR_DRUM_MAX_TRACKS];  ///< Track data for this step
} br_drum_pattern_full_step_t;

/**
 * Pattern data structure
 * 
 * Contains all steps and track information.
 * Supports chaining via pattern indices in the chain array.
 */
typedef struct {
    int step_count;                                     ///< Number of steps (1-64)
    int num_tracks;                                    ///< Number of tracks (1-16)
    int active;                                        ///< Pattern is active/valid
    
    br_drum_pattern_full_step_t steps[BR_DRUM_MAX_STEPS];  ///< All pattern steps
    
    // Chaining support: each step can reference a different pattern
    // chain[step] = pattern_index (0 = use current pattern, >0 = switch)
    int chain[BR_DRUM_MAX_STEPS];                      ///< Pattern chain indices
    
    // Metadata
    char name[32];                                     ///< Pattern name
    int bpm;                                           ///< Pattern-specific BPM (0 = use global)
} br_drum_pattern_t;

/**
 * Create and initialize a pattern
 * 
 * Initializes all steps to empty state.
 * Step count is clamped to BR_DRUM_MAX_STEPS.
 * 
 * @param pattern Pattern structure to initialize
 * @param step_count Number of steps (1-64, clamped)
 * @param num_tracks Number of tracks (1-16, clamped)
 */
void br_drum_pattern_create(br_drum_pattern_t* pattern, int step_count, int num_tracks);

/**
 * Destroy pattern and free resources
 * 
 * Currently a no-op since pattern uses static allocation.
 * Provided for API consistency and future expansion.
 * 
 * @param pattern Pattern to destroy
 */
void br_drum_pattern_destroy(br_drum_pattern_t* pattern);

/**
 * Set a note in the pattern
 * 
 * Places a note with specified velocity at the given step and track.
 * 
 * @param pattern Pattern to modify
 * @param step Step index (0 to step_count-1)
 * @param track Track index (0 to num_tracks-1)
 * @param note MIDI note number (35-81 for GM drums)
 * @param velocity Note velocity (0-127)
 */
void br_drum_pattern_set_note(br_drum_pattern_t* pattern, int step, int track, 
                              int note, int velocity);

/**
 * Clear a note from the pattern
 * 
 * Removes the note at the specified step and track.
 * 
 * @param pattern Pattern to modify
 * @param step Step index
 * @param track Track index
 */
void br_drum_pattern_clear_note(br_drum_pattern_t* pattern, int step, int track);

/**
 * Set a tie/hold across multiple steps
 * 
 * Extends the note at the given step for the specified number of steps.
 * The note will sustain without retriggering during the tie duration.
 * 
 * @param pattern Pattern to modify
 * @param step Step index where note starts
 * @param track Track index
 * @param length Number of steps to hold (1-8)
 */
void br_drum_pattern_set_tie(br_drum_pattern_t* pattern, int step, int track, int length);

/**
 * Set pattern chain index for a step
 * 
 * Specifies which pattern to play at this step in the chain.
 * Used for A-B-A-C-D style pattern sequencing.
 * 
 * @param pattern Pattern to modify
 * @param step Step index
 * @param chain_index Pattern index (0 = current, >0 = switch to that pattern)
 */
void br_drum_pattern_set_chain(br_drum_pattern_t* pattern, int step, int chain_index);

/**
 * Get note information from pattern
 * 
 * Retrieves the note, velocity, and tie status for a step/track.
 * 
 * @param pattern Pattern to read
 * @param step Step index
 * @param track Track index
 * @param note Output: MIDI note number
 * @param velocity Output: velocity (0-127)
 * @param tie_length Output: tie length in steps
 * @return 1 if note is active, 0 otherwise
 */
int br_drum_pattern_get_note(const br_drum_pattern_t* pattern, int step, int track,
                             int* note, int* velocity, int* tie_length);

/**
 * Check if a step has any active notes
 * 
 * @param pattern Pattern to check
 * @param step Step index
 * @return 1 if any track is active, 0 otherwise
 */
int br_drum_pattern_step_is_active(const br_drum_pattern_t* pattern, int step);

/**
 * Clear entire pattern
 * 
 * Resets all steps to empty state without destroying the pattern structure.
 * 
 * @param pattern Pattern to clear
 */
void br_drum_pattern_clear(br_drum_pattern_t* pattern);

/**
 * Copy pattern data
 * 
 * Copies source pattern to destination pattern.
 * Destination must be initialized with br_drum_pattern_create first.
 * 
 * @param dest Destination pattern
 * @param src Source pattern
 */
void br_drum_pattern_copy(br_drum_pattern_t* dest, const br_drum_pattern_t* src);

#endif // BR_DRUM_PATTERN_H