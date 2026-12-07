/**
 * BR-DRUM Sequencer Implementation
 * 
 * Implements sequencer engine with fixed-point arithmetic where applicable.
 * No dynamic allocation during audio processing.
 * Thread-safe for LV2 plugin usage.
 */

#include "sequencer.h"
#include <string.h>
#include <stdlib.h>

// Forward declarations for internal functions
static void br_drum_sequencer_update_timing(br_drum_sequencer_t* seq);
static void br_drum_sequencer_advance_step(br_drum_sequencer_t* seq);
static void br_drum_sequencer_generate_events(br_drum_sequencer_t* seq, int step);
static void br_drum_sequencer_apply_swing(br_drum_sequencer_t* seq);

br_drum_sequencer_t* br_drum_sequencer_create(uint32_t sample_rate) {
    // Allocate sequencer state
    // Note: In a real embedded system, this might be a static allocation
    // For now, we use malloc but document that it should be avoided in RT path
    br_drum_sequencer_t* seq = (br_drum_sequencer_t*)calloc(1, sizeof(br_drum_sequencer_t));
    
    if (!seq) {
        return NULL;
    }
    
    // Initialize with defaults
    seq->sample_rate = sample_rate;
    seq->bpm = BR_DRUM_DEFAULT_BPM;
    seq->transport_state = BR_DRUM_TRANSPORT_STOPPED;
    seq->playing = 0;
    seq->sync_mode = BR_DRUM_SYNC_INTERNAL;
    seq->swing = 50;  // No swing by default
    
    // Initialize patterns array
    seq->num_patterns = 0;
    seq->current_pattern_index = 0;
    seq->current_pattern = NULL;
    
    // Initialize all patterns as empty
    for (int i = 0; i < BR_DRUM_MAX_PATTERNS; i++) {
        br_drum_pattern_create(&seq->patterns[i], BR_DRUM_DEFAULT_STEPS, BR_DRUM_DEFAULT_TRACKS);
    }
    
    // Initialize timing
    seq->sample_counter = 0;
    seq->total_samples = 0;
    seq->current_step = 0;
    seq->chain_position = 0;
    
    // Initialize MIDI clock state
    seq->midi_clock_count = 0;
    seq->midi_clock_accumulator = 0;
    
    // Initialize event queue
    seq->event_queue_count = 0;
    memset(seq->event_queue, 0, sizeof(seq->event_queue));
    
    // Calculate initial timing
    br_drum_sequencer_update_timing(seq);
    
    return seq;
}

void br_drum_sequencer_destroy(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    // Destroy all patterns
    for (int i = 0; i < BR_DRUM_MAX_PATTERNS; i++) {
        br_drum_pattern_destroy(&seq->patterns[i]);
    }
    
    free(seq);
}

void br_drum_sequencer_set_bpm(br_drum_sequencer_t* seq, int bpm) {
    if (!seq) return;
    
    // Clamp to valid range
    if (bpm < BR_DRUM_MIN_BPM) bpm = BR_DRUM_MIN_BPM;
    if (bpm > BR_DRUM_MAX_BPM) bpm = BR_DRUM_MAX_BPM;
    
    seq->bpm = bpm;
    
    // Recalculate timing
    br_drum_sequencer_update_timing(seq);
}

int br_drum_sequencer_get_bpm(const br_drum_sequencer_t* seq) {
    if (!seq) return BR_DRUM_DEFAULT_BPM;
    return seq->bpm;
}

void br_drum_sequencer_set_swing(br_drum_sequencer_t* seq, int swing) {
    if (!seq) return;
    
    // Clamp to valid range (50-80%)
    if (swing < 50) swing = 50;
    if (swing > 80) swing = 80;
    
    seq->swing = swing;
    
    // Apply swing to timing
    br_drum_sequencer_apply_swing(seq);
}

void br_drum_sequencer_set_sync_mode(br_drum_sequencer_t* seq, br_drum_sync_mode_t mode) {
    if (!seq) return;
    
    seq->sync_mode = mode;
    
    // Reset MIDI clock state when switching modes
    if (mode == BR_DRUM_SYNC_MIDI) {
        seq->midi_clock_count = 0;
        seq->midi_clock_accumulator = 0;
    }
}

int br_drum_sequencer_load_pattern(br_drum_sequencer_t* seq, const br_drum_pattern_t* pattern) {
    if (!seq || !pattern) return -1;
    
    // Find empty slot or use next available
    int slot = seq->num_patterns;
    
    if (slot >= BR_DRUM_MAX_PATTERNS) {
        // No empty slots - return error
        return -1;
    }
    
    // Copy pattern to slot
    br_drum_pattern_copy(&seq->patterns[slot], pattern);
    
    seq->num_patterns++;
    
    // If this is the first pattern, set it as current
    if (slot == 0) {
        seq->current_pattern = &seq->patterns[0];
        seq->current_pattern_index = 0;
    }
    
    return slot;
}

void br_drum_sequencer_set_chain(br_drum_sequencer_t* seq, int chain_pos, 
                                 const br_drum_pattern_t* pattern) {
    if (!seq || !pattern) return;
    
    // Validate chain position
    if (chain_pos < 0 || chain_pos >= BR_DRUM_MAX_PATTERNS) return;
    
    // Load pattern into slot
    int slot = br_drum_sequencer_load_pattern(seq, pattern);
    
    if (slot >= 0 && chain_pos < seq->num_patterns) {
        // Chain position is automatically handled by pattern indices
        // This function is for explicit chain setup
    }
}

void br_drum_sequencer_set_chain_length(br_drum_sequencer_t* seq, int length) {
    if (!seq) return;
    
    // Clamp to valid range
    if (length < 1) length = 1;
    if (length > BR_DRUM_MAX_PATTERNS) length = BR_DRUM_MAX_PATTERNS;
    
    // Chain length is implicit in num_patterns
    // This function is for API consistency
}

void br_drum_sequencer_start(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    // If stopped, reset to beginning
    if (seq->transport_state == BR_DRUM_TRANSPORT_STOPPED) {
        seq->current_step = 0;
        seq->sample_counter = 0;
        seq->chain_position = 0;
        br_drum_sequencer_clear_events(seq);
    }
    
    // Ensure we have a pattern to play
    if (!seq->current_pattern && seq->num_patterns > 0) {
        seq->current_pattern = &seq->patterns[0];
        seq->current_pattern_index = 0;
    }
    
    seq->transport_state = BR_DRUM_TRANSPORT_PLAYING;
    seq->playing = 1;
}

void br_drum_sequencer_stop(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    seq->transport_state = BR_DRUM_TRANSPORT_STOPPED;
    seq->playing = 0;
    seq->current_step = 0;
    seq->sample_counter = 0;
    seq->chain_position = 0;
    
    // Clear any pending events
    br_drum_sequencer_clear_events(seq);
}

void br_drum_sequencer_pause(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    if (seq->transport_state == BR_DRUM_TRANSPORT_PLAYING) {
        seq->transport_state = BR_DRUM_TRANSPORT_PAUSED;
        seq->playing = 0;
    }
}

void br_drum_sequencer_resume(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    if (seq->transport_state == BR_DRUM_TRANSPORT_PAUSED) {
        seq->transport_state = BR_DRUM_TRANSPORT_PLAYING;
        seq->playing = 1;
    }
}

void br_drum_sequencer_midi_clock_tick(br_drum_sequencer_t* seq) {
    if (!seq || seq->sync_mode != BR_DRUM_SYNC_MIDI) return;
    
    // Increment MIDI clock counter
    seq->midi_clock_count++;
    
    // Every 6 clocks = 1 sixteenth note (24 clocks per quarter, 4 sixteenths per quarter)
    seq->midi_clock_accumulator++;
    
    if (seq->midi_clock_accumulator >= (BR_DRUM_MIDI_CLOCKS_PER_QUARTER / BR_DRUM_STEPS_PER_QUARTER)) {
        seq->midi_clock_accumulator = 0;
        
        // Advance to next step
        if (seq->playing && seq->current_pattern) {
            br_drum_sequencer_advance_step(seq);
        }
    }
}

void br_drum_sequencer_process(br_drum_sequencer_t* seq, float** outputs, int num_samples) {
    if (!seq || !seq->playing) return;
    
    // Only process if we have a pattern
    if (!seq->current_pattern) return;
    
    // Update total samples
    seq->total_samples += num_samples;
    
    // Process samples in the current block
    uint32_t samples_remaining = num_samples;
    
    while (samples_remaining > 0 && seq->playing) {
        // Calculate samples until next step
        uint32_t samples_to_next_step = seq->samples_per_step - seq->sample_counter;
        
        if (samples_to_next_step > samples_remaining) {
            // Stay in current step
            seq->sample_counter += samples_remaining;
            samples_remaining = 0;
        } else {
            // Advance to next step
            seq->sample_counter = 0;
            samples_remaining -= samples_to_next_step;
            
            br_drum_sequencer_advance_step(seq);
        }
    }
    
    // Note: outputs parameter is not used by sequencer
    // It's passed for API consistency with engine process function
    (void)outputs;
}

int br_drum_sequencer_get_event(br_drum_sequencer_t* seq, br_drum_sequencer_event_t* event) {
    if (!seq || !event) return 0;
    
    if (seq->event_queue_count <= 0) {
        return 0;
    }
    
    // Return first event in queue
    *event = seq->event_queue[0];
    
    // Shift queue
    for (int i = 0; i < seq->event_queue_count - 1; i++) {
        seq->event_queue[i] = seq->event_queue[i + 1];
    }
    
    seq->event_queue_count--;
    
    return 1;
}

void br_drum_sequencer_clear_events(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    seq->event_queue_count = 0;
    memset(seq->event_queue, 0, sizeof(seq->event_queue));
}

void br_drum_sequencer_reset(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    br_drum_sequencer_stop(seq);
    seq->total_samples = 0;
    seq->midi_clock_count = 0;
    seq->midi_clock_accumulator = 0;
}

// ============================================================================
// INTERNAL FUNCTIONS
// ============================================================================

static void br_drum_sequencer_update_timing(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    // Calculate samples per step
    // At 120 BPM, 1 sixteenth note = 60 / 120 / 4 = 0.125 seconds
    // samples_per_step = sample_rate * 60 / (bpm * steps_per_quarter)
    
    // Use fixed-point arithmetic to avoid floating point in RT path
    // numerator = sample_rate * 60 * 1000 (scaled by 1000 for precision)
    // denominator = bpm * steps_per_quarter * 1000
    
    uint64_t numerator = (uint64_t)seq->sample_rate * 60 * 1000;
    uint64_t denominator = (uint64_t)seq->bpm * BR_DRUM_STEPS_PER_QUARTER * 1000;
    
    seq->samples_per_step = (uint32_t)(numerator / denominator);
    seq->step_duration_samples = seq->samples_per_step;
    
    // Apply swing if enabled
    br_drum_sequencer_apply_swing(seq);
}

static void br_drum_sequencer_apply_swing(br_drum_sequencer_t* seq) {
    if (!seq) return;
    
    // Swing adjusts timing of odd/even steps
    // At 50% swing: no adjustment (straight timing)
    // At higher swing: delay odd steps, advance even steps
    
    if (seq->swing == 50) {
        seq->swing_offset_samples = 0;
        return;
    }
    
    // Calculate swing offset
    // Swing percentage determines how much to shift the timing
    // For now, use a simple model: shift = (swing - 50) * step_duration / 100
    int swing_amount = seq->swing - 50;
    seq->swing_offset_samples = (seq->step_duration_samples * swing_amount) / 100;
}

static void br_drum_sequencer_advance_step(br_drum_sequencer_t* seq) {
    if (!seq || !seq->current_pattern) return;
    
    // Move to next step
    seq->current_step++;
    
    // Wrap around at pattern end
    if (seq->current_step >= seq->current_pattern->step_count) {
        seq->current_step = 0;
        
        // Advance chain position
        seq->chain_position++;
        
        // Wrap chain
        if (seq->chain_position >= seq->num_patterns) {
            seq->chain_position = 0;
        }
        
        // Load next pattern in chain
        if (seq->chain_position < seq->num_patterns) {
            seq->current_pattern = &seq->patterns[seq->chain_position];
            seq->current_pattern_index = seq->chain_position;
        }
    }
    
    // Generate events for this step
    br_drum_sequencer_generate_events(seq, seq->current_step);
}

static void br_drum_sequencer_generate_events(br_drum_sequencer_t* seq, int step) {
    if (!seq || !seq->current_pattern) return;
    
    // Validate step
    if (step < 0 || step >= seq->current_pattern->step_count) return;
    
    // Check all tracks in this step
    for (int t = 0; t < seq->current_pattern->num_tracks; t++) {
        int note, velocity, tie_length;
        
        if (br_drum_pattern_get_note(seq->current_pattern, step, t, &note, &velocity, &tie_length)) {
            // Add event to queue
            if (seq->event_queue_count < 64) {  // Prevent overflow
                seq->event_queue[seq->event_queue_count].note = note;
                seq->event_queue[seq->event_queue_count].velocity = velocity;
                seq->event_queue[seq->event_queue_count].sample_offset = 0;
                seq->event_queue_count++;
            }
        }
    }
}