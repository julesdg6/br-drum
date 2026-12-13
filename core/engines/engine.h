/**
 * BR-DRUM Engine - Main drum engine interface
 * 
 * Platform-independent drum synthesis engine with fixed voice pool.
 * No dynamic allocation during audio processing (FM-1 constraint).
 */

#ifndef BR_DRUM_ENGINE_H
#define BR_DRUM_ENGINE_H

#include <stdint.h>
#include "../dsp/drum_synth.h"

// Engine configuration constants
#define BR_DRUM_NUM_VOICES 16
#define BR_DRUM_DEFAULT_SAMPLE_RATE 44100

/**
 * Voice state for one drum voice
 * 
 * Each voice contains an oscillator and envelope for synthesis.
 * Voices are managed in a fixed pool - no heap allocation.
 */
typedef struct {
    int active;                     ///< Voice is currently playing
    int midi_note;                  ///< MIDI note number (35-81 for GM drums)
    float velocity;                 ///< Note velocity (0.0-1.0)
    uint32_t trigger_sample;        ///< Sample when note was triggered
    uint32_t phase_accumulator;     ///< Phase accumulator for oscillator
    uint32_t frequency_increment;   ///< Frequency increment per sample
    int16_t envelope_level;         ///< Current envelope level (Q15)
    int16_t envelope_increment;     ///< Envelope increment per sample (Q15)
    int envelope_stage;             ///< 0=attack, 1=decay, 2=sustain, 3=release, 4=off
    uint32_t envelope_counter;      ///< Counter for envelope timing
    br_drum_synth_voice_t enhanced_voice; ///< Optional multi-layer voice
} br_drum_voice_t;

typedef enum {
    BR_DRUM_SYNTH_LEGACY = 0,
    BR_DRUM_SYNTH_ENHANCED = 1
} br_drum_synthesis_mode_t;

/**
 * Engine state
 * 
 * Contains fixed voice pool and global settings.
 * All memory is allocated at engine creation - no dynamic allocation later.
 */
typedef struct {
    br_drum_voice_t voice_pool[BR_DRUM_NUM_VOICES];  ///< Fixed voice pool
    int num_voices;                                  ///< Number of voices in pool
    uint32_t sample_rate;                           ///< Audio sample rate (Hz)
    uint32_t current_sample;                        ///< Current sample counter
    int master_volume;                              ///< Master volume (Q15)
    int profile;                                    ///< Platform profile (embedded/native)
    br_drum_synthesis_mode_t synthesis_mode;       ///< Legacy or multi-layer synthesis
} br_drum_engine_t;

/**
 * Engine error codes
 */
typedef enum {
    BR_DRUM_SUCCESS = 0,
    BR_DRUM_ERROR_INVALID_PARAM,
    BR_DRUM_ERROR_OUT_OF_MEMORY,
    BR_DRUM_ERROR_VOICE_STEAL,
    BR_DRUM_ERROR_INVALID_VOICE
} br_drum_error_t;

/**
 * Platform capability profiles
 */
typedef enum {
    BR_DRUM_PROFILE_EMBEDDED = 0,   ///< FM-1: limited resources
    BR_DRUM_PROFILE_NATIVE = 1      ///< Linux/Zynthian: more resources
} br_drum_profile_t;

/**
 * Create drum engine
 * 
 * Allocates engine state and initializes voice pool.
 * Must be called before any audio processing.
 * 
 * @return Engine handle, or NULL on failure
 */
br_drum_engine_t* br_drum_engine_create(void);

/**
 * Destroy drum engine
 * 
 * Frees all engine resources.
 * Must be called when engine is no longer needed.
 * 
 * @param engine Engine handle
 */
void br_drum_engine_destroy(br_drum_engine_t* engine);

/**
 * Process audio block
 * 
 * Generates audio samples for all active voices.
 * Output is written to provided buffers in Q15 format.
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must complete within audio callback deadline
 * - Must be deterministic and fast
 * 
 * @param engine Engine handle
 * @param outputs Array of output buffers (stereo = 2 buffers)
 * @param num_samples Number of samples to process
 */
void br_drum_engine_process(br_drum_engine_t* engine, float** outputs, int num_samples);

/**
 * Trigger a MIDI note
 * 
 * Allocates a voice for the note and starts synthesis.
 * If all voices are busy, steals the oldest voice.
 * 
 * GM Drum Mapping:
 * - Note 35: Acoustic Bass Drum
 * - Note 36: Bass Drum 1 (808 kick)
 * - Note 37: Side Stick
 * - Note 38: Acoustic Snare
 * - Note 40: Electric Snare
 * - Note 42: Closed Hi-Hat
 * - ... (full GM drum kit)
 * 
 * @param engine Engine handle
 * @param note MIDI note number (35-81 for GM drums)
 * @param velocity Note velocity (0.0-1.0)
 */
void br_drum_trigger_note(br_drum_engine_t* engine, int note, float velocity);

/**
 * Reset engine state
 * 
 * Deactivates all voices and resets sample counter.
 * Useful for restarting playback or clearing stuck notes.
 * 
 * @param engine Engine handle
 */
void br_drum_engine_reset(br_drum_engine_t* engine);

/**
 * Set engine profile
 * 
 * Configures engine for platform-specific capabilities.
 * Must be called before audio processing starts.
 * 
 * @param engine Engine handle
 * @param profile Profile to use (EMBEDDED or NATIVE)
 */
void br_drum_engine_set_profile(br_drum_engine_t* engine, br_drum_profile_t profile);

/**
 * Select the synthesis implementation used for newly triggered voices.
 * Legacy mode is the default and preserves existing engine behavior.
 */
void br_drum_engine_set_synthesis_mode(br_drum_engine_t* engine,
                                        br_drum_synthesis_mode_t mode);

/**
 * Get voice count
 * 
 * Returns number of voices currently active.
 * 
 * @param engine Engine handle
 * @return Number of active voices
 */
int br_drum_engine_get_active_voice_count(br_drum_engine_t* engine);

#endif // BR_DRUM_ENGINE_H