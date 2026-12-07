/**
 * BR-DRUM Pattern Implementation
 * 
 * Implements pattern data structure operations.
 * All operations are allocation-free and thread-safe for reads.
 */

#include "pattern.h"
#include <string.h>

void br_drum_pattern_create(br_drum_pattern_t* pattern, int step_count, int num_tracks) {
    if (!pattern) return;
    
    // Clamp step count to maximum
    if (step_count > BR_DRUM_MAX_STEPS) {
        step_count = BR_DRUM_MAX_STEPS;
    }
    if (step_count < 1) {
        step_count = 1;
    }
    
    // Clamp track count to maximum
    if (num_tracks > BR_DRUM_MAX_TRACKS) {
        num_tracks = BR_DRUM_MAX_TRACKS;
    }
    if (num_tracks < 1) {
        num_tracks = 1;
    }
    
    pattern->step_count = step_count;
    pattern->num_tracks = num_tracks;
    pattern->active = 1;
    pattern->bpm = 0;  // Use global BPM by default
    
    // Initialize name to empty string
    memset(pattern->name, 0, sizeof(pattern->name));
    
    // Clear all steps
    for (int i = 0; i < BR_DRUM_MAX_STEPS; i++) {
        pattern->chain[i] = 0;  // No chain by default
        
        for (int t = 0; t < BR_DRUM_MAX_TRACKS; t++) {
            pattern->steps[i].tracks[t].active = 0;
            pattern->steps[i].tracks[t].note = 0;
            pattern->steps[i].tracks[t].velocity = 0;
            pattern->steps[i].tracks[t].tie_length = 0;
            pattern->steps[i].tracks[t].accent = 0;
        }
    }
}

void br_drum_pattern_destroy(br_drum_pattern_t* pattern) {
    if (!pattern) return;
    
    // Currently a no-op since we use static allocation
    // Provided for API consistency
    pattern->active = 0;
}

void br_drum_pattern_set_note(br_drum_pattern_t* pattern, int step, int track, 
                              int note, int velocity) {
    if (!pattern || !pattern->active) return;
    
    // Validate indices
    if (step < 0 || step >= pattern->step_count) return;
    if (track < 0 || track >= pattern->num_tracks) return;
    
    // Clamp velocity to valid range
    if (velocity < 0) velocity = 0;
    if (velocity > 127) velocity = 127;
    
    br_drum_pattern_step_t* step_data = &pattern->steps[step].tracks[track];
    step_data->active = 1;
    step_data->note = note;
    step_data->velocity = velocity;
}

void br_drum_pattern_clear_note(br_drum_pattern_t* pattern, int step, int track) {
    if (!pattern || !pattern->active) return;
    
    // Validate indices
    if (step < 0 || step >= pattern->step_count) return;
    if (track < 0 || track >= pattern->num_tracks) return;
    
    br_drum_pattern_step_t* step_data = &pattern->steps[step].tracks[track];
    step_data->active = 0;
    step_data->note = 0;
    step_data->velocity = 0;
    step_data->tie_length = 0;
    step_data->accent = 0;
}

void br_drum_pattern_set_tie(br_drum_pattern_t* pattern, int step, int track, int length) {
    if (!pattern || !pattern->active) return;
    
    // Validate indices
    if (step < 0 || step >= pattern->step_count) return;
    if (track < 0 || track >= pattern->num_tracks) return;
    
    // Clamp tie length to reasonable maximum (8 steps)
    if (length > 8) length = 8;
    if (length < 1) length = 1;
    
    pattern->steps[step].tracks[track].tie_length = length;
}

void br_drum_pattern_set_chain(br_drum_pattern_t* pattern, int step, int chain_index) {
    if (!pattern || !pattern->active) return;
    
    // Validate step index
    if (step < 0 || step >= pattern->step_count) return;
    
    pattern->chain[step] = chain_index;
}

int br_drum_pattern_get_note(const br_drum_pattern_t* pattern, int step, int track,
                             int* note, int* velocity, int* tie_length) {
    if (!pattern || !pattern->active) return 0;
    
    // Validate indices
    if (step < 0 || step >= pattern->step_count) return 0;
    if (track < 0 || track >= pattern->num_tracks) return 0;
    
    const br_drum_pattern_step_t* step_data = &pattern->steps[step].tracks[track];
    
    if (note) *note = step_data->note;
    if (velocity) *velocity = step_data->velocity;
    if (tie_length) *tie_length = step_data->tie_length;
    
    return step_data->active;
}

int br_drum_pattern_step_is_active(const br_drum_pattern_t* pattern, int step) {
    if (!pattern || !pattern->active) return 0;
    
    // Validate step index
    if (step < 0 || step >= pattern->step_count) return 0;
    
    // Check all tracks in this step
    for (int t = 0; t < pattern->num_tracks; t++) {
        if (pattern->steps[step].tracks[t].active) {
            return 1;
        }
    }
    
    return 0;
}

void br_drum_pattern_clear(br_drum_pattern_t* pattern) {
    if (!pattern) return;
    
    // Clear all steps but keep pattern structure intact
    for (int i = 0; i < BR_DRUM_MAX_STEPS; i++) {
        pattern->chain[i] = 0;
        
        for (int t = 0; t < BR_DRUM_MAX_TRACKS; t++) {
            pattern->steps[i].tracks[t].active = 0;
            pattern->steps[i].tracks[t].note = 0;
            pattern->steps[i].tracks[t].velocity = 0;
            pattern->steps[i].tracks[t].tie_length = 0;
            pattern->steps[i].tracks[t].accent = 0;
        }
    }
}

void br_drum_pattern_copy(br_drum_pattern_t* dest, const br_drum_pattern_t* src) {
    if (!dest || !src) return;
    
    // Copy entire structure
    memcpy(dest, src, sizeof(br_drum_pattern_t));
}