/**
 * BR-DRUM Engine - Implementation
 * 
 * Main drum engine with fixed voice pool and 808-style kick synthesis.
 * No dynamic allocation in audio processing path.
 */

#include "engine.h"
#include "linndrum_drum.h"
#include "../dsp/oscillator.h"
#include <stdlib.h>
#include <string.h>

// GM Drum Note Definitions
#define GM_BASS_DRUM_1 36
#define GM_ACOUSTIC_BASS_DRUM 35
#define GM_SIDE_STICK 37
#define GM_ACOUSTIC_SNARE 38
#define GM_ELECTRIC_SNARE 40
#define GM_CLOSED_HI_HAT 42

// LinnDrum supported notes
#define LINNRUM_NOTE_KICK_ALT 35
#define LINNRUM_NOTE_KICK_MAIN 36
#define LINNRUM_NOTE_SNARE 38
#define LINNRUM_NOTE_CLAP 39
#define LINNRUM_NOTE_TOM_LOW 41
#define LINNRUM_NOTE_TOM_HIGH 48
#define LINNRUM_NOTE_COWBELL 56

// Forward declarations for internal functions
static int find_free_voice(br_drum_engine_t* engine);
static uint32_t calc_freq_increment(float frequency, uint32_t sample_rate);
static int16_t calc_envelope_increment(int16_t level_start, int16_t level_end,
                                       float time_ms, uint32_t sample_rate);
static void init_kick_voice(br_drum_voice_t* voice, int midi_note, 
                            float velocity, uint32_t sample_rate);
static const br_drum_synth_sound_t *enhanced_sound_for_note(int note);

// Envelope stages
#define ENV_STAGE_OFF 0
#define ENV_STAGE_ATTACK 1
#define ENV_STAGE_DECAY 2
#define ENV_STAGE_SUSTAIN 3
#define ENV_STAGE_RELEASE 4

// 808 Kick Drum Parameters (tuned for classic TR-808 sound)
#define KICK_START_FREQ 60.0f      // Starting frequency (Hz)
#define KICK_END_FREQ 40.0f        // Ending frequency after pitch drop
#define KICK_PITCH_DECAY_MS 50.0f  // Pitch envelope decay time (ms)
#define KICK_AMPLITUDE_DECAY_MS 400.0f  // Amplitude envelope decay (ms)

/**
 * Check if a MIDI note maps to a LinnDrum sound
 * 
 * @param note MIDI note number
 * @return 1 if note is a LinnDrum sound, 0 otherwise
 */
static int is_linndrum_note(int note) {
    switch (note) {
        case LINNRUM_NOTE_KICK_ALT:   // 35
        case LINNRUM_NOTE_KICK_MAIN:  // 36
        case LINNRUM_NOTE_SNARE:      // 38
        case LINNRUM_NOTE_CLAP:       // 39
        case LINNRUM_NOTE_COWBELL:    // 56
            return 1;
        default:
            // Toms: notes 41-48 (GM mapped toms)
            return (note >= LINNRUM_NOTE_TOM_LOW && note <= LINNRUM_NOTE_TOM_HIGH);
    }
}

/**
 * Trigger a LinnDrum sound for a note
 * 
 * Routes the note to the appropriate LinnDrum model and stores
 * the synthesis state in the voice for processing.
 * 
 * @param voice Voice to initialize
 * @param note MIDI note number
 * @param velocity Velocity (0.0-1.0)
 * @param sample_rate Sample rate in Hz
 */
static void init_linndrum_voice(br_drum_voice_t* voice, int note, 
                                 float velocity, uint32_t sample_rate) {
    br_drum_linndrum_note_t linndrum_note = br_drum_linndrum_get_note(note);
    
    voice->active = 1;
    voice->midi_note = note;
    voice->velocity = velocity;
    voice->envelope_stage = ENV_STAGE_ATTACK;
    voice->envelope_counter = 0;
    voice->phase_accumulator = 0;
    
    // Set up synthesis based on LinnDrum note type
    switch (linndrum_note.type) {
        case BR_DRUM_LINNRUM_KICK_MAIN:
        case BR_DRUM_LINNRUM_KICK_ALT:
            // Use kick parameters from mapping
            voice->frequency_increment = calc_freq_increment(
                linndrum_note.params.kick.start_frequency, sample_rate);
            voice->envelope_level = (int16_t)(32767 * velocity);
            voice->envelope_increment = calc_envelope_increment(
                voice->envelope_level, 0, 
                linndrum_note.params.kick.amplitude_decay_time_ms, sample_rate);
            break;
            
        case BR_DRUM_LINNRUM_SNARE:
            // Snare uses membrane frequency with noise
            voice->frequency_increment = calc_freq_increment(
                linndrum_note.params.snare.membrane_frequency, sample_rate);
            voice->envelope_level = (int16_t)(32767 * velocity);
            voice->envelope_increment = calc_envelope_increment(
                voice->envelope_level, 0, 
                linndrum_note.params.snare.amplitude_decay_time_ms, sample_rate);
            break;
            
        case BR_DRUM_LINNRUM_CLAP:
            // Clap uses noise-based synthesis
            voice->frequency_increment = calc_freq_increment(1000.0f, sample_rate);
            voice->envelope_level = (int16_t)(32767 * velocity);
            voice->envelope_increment = calc_envelope_increment(
                voice->envelope_level, 0, 
                linndrum_note.params.clap.amplitude_decay_time_ms, sample_rate);
            break;
            
        case BR_DRUM_LINNRUM_TOM:
            // Tom uses pitched synthesis
            float tom_freq = linndrum_note.params.tom.base_frequency * 
                           linndrum_note.params.tom.pitch_ratio;
            voice->frequency_increment = calc_freq_increment(tom_freq, sample_rate);
            voice->envelope_level = (int16_t)(32767 * velocity);
            voice->envelope_increment = calc_envelope_increment(
                voice->envelope_level, 0, 
                linndrum_note.params.tom.amplitude_decay_time_ms, sample_rate);
            break;
            
        case BR_DRUM_LINNRUM_COWBELL:
            // Cowbell uses dual square waves - use average frequency for engine voice
            float cowbell_freq = (linndrum_note.params.cowbell.frequency_low + 
                                 linndrum_note.params.cowbell.frequency_high) / 2.0f;
            voice->frequency_increment = calc_freq_increment(cowbell_freq, sample_rate);
            voice->envelope_level = (int16_t)(32767 * velocity);
            voice->envelope_increment = calc_envelope_increment(
                voice->envelope_level, 0, 
                linndrum_note.params.cowbell.amplitude_decay_time_ms, sample_rate);
            break;
            
        default:
            // Fallback to kick
            init_kick_voice(voice, note, velocity, sample_rate);
            return;
    }
}

/**
 * Find a free voice in the pool
 * 
 * @param engine Engine handle
 * @return Voice index, or -1 if pool is full
 */
static int find_free_voice(br_drum_engine_t* engine) {
    // Look for inactive voice
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (!engine->voice_pool[i].active) {
            return i;
        }
    }
    
    // Pool is full - steal oldest voice
    int oldest_index = 0;
    uint32_t oldest_sample = engine->voice_pool[0].trigger_sample;
    
    for (int i = 1; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].trigger_sample < oldest_sample) {
            oldest_sample = engine->voice_pool[i].trigger_sample;
            oldest_index = i;
        }
    }
    
    return oldest_index;
}

/**
 * Calculate frequency increment for phase accumulator
 * 
 * inc = (frequency * 2^32) / sample_rate
 * 
 * @param frequency Frequency in Hz
 * @param sample_rate Sample rate in Hz
 * @return Phase increment value
 */
static uint32_t calc_freq_increment(float frequency, uint32_t sample_rate) {
    // Use 64-bit intermediate to avoid overflow
    double inc = (double)frequency * 4294967296.0 / (double)sample_rate;
    return (uint32_t)inc;
}

/**
 * Calculate envelope increment for a given time period
 * 
 * @param level_start Starting level (Q15)
 * @param level_end Ending level (Q15)
 * @param time_ms Duration in milliseconds
 * @param sample_rate Sample rate in Hz
 * @return Increment per sample (Q15)
 */
static int16_t calc_envelope_increment(int16_t level_start, int16_t level_end,
                                       float time_ms, uint32_t sample_rate) {
    int32_t level_diff = (int32_t)level_end - (int32_t)level_start;
    int32_t num_samples = (int32_t)(time_ms * sample_rate / 1000.0f);
    
    if (num_samples == 0) {
        return 0;
    }
    
    return (int16_t)(level_diff / num_samples);
}

/**
 * Initialize voice for 808 kick drum synthesis
 * 
 * @param voice Voice to initialize
 * @param midi_note MIDI note number
 * @param velocity Velocity (0.0-1.0)
 * @param sample_rate Sample rate in Hz
 */
static void init_kick_voice(br_drum_voice_t* voice, int midi_note, 
                            float velocity, uint32_t sample_rate) {
    voice->active = 1;
    voice->midi_note = midi_note;
    voice->velocity = velocity;
    voice->envelope_stage = ENV_STAGE_ATTACK;
    voice->envelope_counter = 0;
    
    // Set initial oscillator frequency
    float start_freq = KICK_START_FREQ * velocity;
    voice->frequency_increment = calc_freq_increment(start_freq, sample_rate);
    voice->phase_accumulator = 0;
    
    // Start envelope at full level, attack is instant
    voice->envelope_level = (int16_t)(32767 * velocity);
    voice->envelope_increment = 0;
    
    // Set up decay envelope
    int16_t end_level = 0;
    voice->envelope_increment = calc_envelope_increment(
        voice->envelope_level, end_level, 
        KICK_AMPLITUDE_DECAY_MS, sample_rate);
}

/**
 * Process one sample of a voice
 * 
 * @param voice Voice to process
 * @param sample_rate Sample rate in Hz
 * @return Output sample in Q15 format
 */
static int16_t process_voice_sample(br_drum_voice_t* voice, uint32_t sample_rate) {
    if (!voice->active) {
        return 0;
    }

    // Generate oscillator sample (sine wave for 808 kick)
    oscillator_t osc;
    oscillator_init(&osc, OSC_SINE);
    osc.phase = voice->phase_accumulator;
    osc.phase_increment = voice->frequency_increment;
    
    int16_t osc_sample = oscillator_next(&osc);
    voice->phase_accumulator = osc.phase;
    
    // Apply envelope
    int32_t output = ((int32_t)osc_sample * voice->envelope_level) >> 15;
    
    // Clamp to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    // Update envelope
    voice->envelope_counter++;
    voice->envelope_level += voice->envelope_increment;
    
    // Check for envelope completion
    if (voice->envelope_stage == ENV_STAGE_DECAY) {
        if (voice->envelope_level <= 0) {
            voice->envelope_level = 0;
            voice->active = 0;
        }
    }
    
    return (int16_t)output;
}

static const br_drum_synth_sound_t *enhanced_sound_for_note(int note) {
    const br_drum_synth_kit_t *kit = br_drum_synth_default_kit();

    if (note == 38 || note == 40)
        return &kit->sounds[1]; /* snare */
    if (note == 39)
        return &kit->sounds[2]; /* clap */
    if (note == 42)
        return &kit->sounds[3]; /* closed hat */
    if (note == 46)
        return &kit->sounds[4]; /* open hat */
    if (note >= 41 && note <= 45)
        return &kit->sounds[5]; /* low tom */
    if (note >= 47 && note <= 48)
        return &kit->sounds[6]; /* high tom */
    if (note == 49 || note == 51)
        return &kit->sounds[8]; /* cymbal/cowbell */
    return &kit->sounds[0];     /* kick */
}

/**
 * Create drum engine
 */
br_drum_engine_t* br_drum_engine_create(void) {
    br_drum_engine_t* engine = (br_drum_engine_t*)malloc(sizeof(br_drum_engine_t));
    
    if (engine == NULL) {
        return NULL;
    }
    
    // Initialize engine state
    engine->num_voices = BR_DRUM_NUM_VOICES;
    engine->sample_rate = BR_DRUM_DEFAULT_SAMPLE_RATE;
    engine->current_sample = 0;
    engine->master_volume = 32767;  // Full volume (Q15)
    engine->profile = BR_DRUM_PROFILE_NATIVE;
    engine->synthesis_mode = BR_DRUM_SYNTH_LEGACY;
    
    // Initialize voice pool
    memset(engine->voice_pool, 0, sizeof(engine->voice_pool));
    
    return engine;
}

/**
 * Destroy drum engine
 */
void br_drum_engine_destroy(br_drum_engine_t* engine) {
    if (engine != NULL) {
        free(engine);
    }
}

/**
 * Process audio block
 */
void br_drum_engine_process(br_drum_engine_t* engine, float** outputs, int num_samples) {
    if (engine == NULL || outputs == NULL) {
        return;
    }
    
    // Process each sample in the block
    for (int i = 0; i < num_samples; i++) {
        int32_t mixed_sample = 0;
        
        // Mix all active voices
        for (int v = 0; v < BR_DRUM_NUM_VOICES; v++) {
            if (engine->voice_pool[v].active) {
                int16_t voice_sample;
                if (engine->synthesis_mode == BR_DRUM_SYNTH_ENHANCED) {
                    br_drum_voice_t *voice = &engine->voice_pool[v];
                    voice_sample = br_drum_synth_voice_next(&voice->enhanced_voice);
                    voice->active = br_drum_synth_voice_is_active(&voice->enhanced_voice);
                } else {
                    voice_sample = process_voice_sample(&engine->voice_pool[v],
                                                        engine->sample_rate);
                }
                
                // Apply master volume (Q15 multiplication)
                int32_t scaled = ((int32_t)voice_sample * engine->master_volume) >> 15;
                mixed_sample += scaled;
            }
        }
        
        // Clamp and convert to float output
        if (mixed_sample > 32767) mixed_sample = 32767;
        if (mixed_sample < -32768) mixed_sample = -32768;
        
        // Convert Q15 to float (-1.0 to 1.0)
        outputs[0][i] = (float)mixed_sample / 32768.0f;
        
        // Update sample counter
        engine->current_sample++;
    }
}

/**
 * Trigger a MIDI note
 * 
 * Routes to LinnDrum models for supported notes, otherwise uses 808 kick.
 */
void br_drum_trigger_note(br_drum_engine_t* engine, int note, float velocity) {
    if (engine == NULL) {
        return;
    }
    
    // Find a voice for this note
    int voice_index = find_free_voice(engine);
    
    if (voice_index < 0) {
        // Should never happen with our steal algorithm
        return;
    }
    
    br_drum_voice_t* voice = &engine->voice_pool[voice_index];
    
    if (engine->synthesis_mode == BR_DRUM_SYNTH_ENHANCED) {
        voice->active = 1;
        voice->midi_note = note;
        voice->velocity = velocity;
        br_drum_synth_voice_trigger(&voice->enhanced_voice,
                                    enhanced_sound_for_note(note),
                                    (uint8_t)note,
                                    (uint8_t)(velocity * 127.0f),
                                    engine->sample_rate);
    } else if (is_linndrum_note(note)) {
        // Use LinnDrum models for supported notes
        init_linndrum_voice(voice, note, velocity, engine->sample_rate);
    } else {
        // Fallback to 808 kick model for other notes
        init_kick_voice(voice, note, velocity, engine->sample_rate);
    }
    
    voice->trigger_sample = engine->current_sample;
}

/**
 * Reset engine state
 */
void br_drum_engine_reset(br_drum_engine_t* engine) {
    if (engine == NULL) {
        return;
    }
    
    // Deactivate all voices
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        engine->voice_pool[i].active = 0;
        engine->voice_pool[i].envelope_stage = ENV_STAGE_OFF;
    }
    
    // Reset sample counter
    engine->current_sample = 0;
}

/**
 * Set engine profile
 */
void br_drum_engine_set_profile(br_drum_engine_t* engine, br_drum_profile_t profile) {
    if (engine == NULL) {
        return;
    }

    engine->profile = profile;
}

void br_drum_engine_set_synthesis_mode(br_drum_engine_t* engine,
                                        br_drum_synthesis_mode_t mode) {
    if (engine == NULL)
        return;
    engine->synthesis_mode = mode;
}

/**
 * Get active voice count
 */
int br_drum_engine_get_active_voice_count(br_drum_engine_t* engine) {
    if (engine == NULL) {
        return 0;
    }
    
    int count = 0;
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        if (engine->voice_pool[i].active) {
            count++;
        }
    }
    
    return count;
}