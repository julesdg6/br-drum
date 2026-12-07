/**
 * BR-DRUM PCM Player - Sample Playback Engine
 * 
 * Plays back loaded PCM samples with pitch shifting and looping.
 * Supports one-shot and looped samples, velocity-sensitive playback.
 * Voice management with fixed pool (no dynamic allocation during processing).
 */

#ifndef BR_DRUM_PCM_PLAYER_H
#define BR_DRUM_PCM_PLAYER_H

#include <stdint.h>
#include "sample_loader.h"

/**
 * PCM player configuration constants
 */
#define BR_DRUM_PCM_NUM_VOICES 16
#define BR_DRUM_PCM_MAX_SAMPLES 32

/**
 * Voice state for one PCM playback voice
 * 
 * Each voice plays back one sample with independent pitch and position.
 * Voices are managed in a fixed pool - no heap allocation.
 */
typedef struct {
    int active;                     ///< Voice is currently playing
    const br_drum_sample_t* sample; ///< Sample being played (pointer to pre-loaded data)
    
    // Playback position (fixed-point for pitch shifting)
    uint32_t position_fixed;        ///< Current playback position (Q16 fixed-point)
    uint32_t position_increment;    ///< Position increment per output sample (Q16)
    
    // Amplitude envelope (for velocity sensitivity and release)
    int16_t amplitude;              ///< Current amplitude (Q15)
    int16_t amplitude_increment;    ///< Amplitude change per sample (Q15)
    
    // Velocity and pitch control
    float velocity;                 ///< Note velocity (0.0-1.0)
    float pitch_ratio;              ///< Pitch ratio (1.0 = original, 2.0 = octave up)
    
    // Looping
    int looping;                    ///< Enable looping for this voice
    uint32_t loop_start_frame;      ///< Loop start frame
    uint32_t loop_end_frame;        ///< Loop end frame
    
    // Metadata
    uint32_t trigger_sample;        ///< Global sample counter when triggered
    int midi_note;                  ///< MIDI note number (for tracking)
} br_drum_pcm_voice_t;

/**
 * PCM player state
 * 
 * Contains fixed voice pool and sample registry.
 * All memory is allocated at creation - no dynamic allocation later.
 */
typedef struct {
    br_drum_pcm_voice_t voice_pool[BR_DRUM_PCM_NUM_VOICES];  ///< Fixed voice pool
    const br_drum_sample_t* samples[BR_DRUM_PCM_MAX_SAMPLES]; ///< Registered samples
    int num_samples;                ///< Number of registered samples
    uint32_t sample_rate;           ///< Engine sample rate (Hz)
    uint32_t current_sample;        ///< Global sample counter
    int master_volume;              ///< Master volume (Q15)
} br_drum_pcm_player_t;

/**
 * PCM player error codes
 */
typedef enum {
    BR_DRUM_PCM_SUCCESS = 0,
    BR_DRUM_PCM_ERROR_INVALID_PARAM,
    BR_DRUM_PCM_ERROR_VOICE_STEAL,
    BR_DRUM_PCM_ERROR_SAMPLE_NOT_FOUND,
    BR_DRUM_PCM_ERROR_POOL_FULL
} br_drum_pcm_error_t;

/**
 * Create PCM player
 * 
 * Allocates player state and initializes voice pool.
 * Must be called before any audio processing.
 * 
 * @return Player handle, or NULL on failure
 */
br_drum_pcm_player_t* br_drum_pcm_create(void);

/**
 * Destroy PCM player
 * 
 * Frees all player resources (but not samples - those are managed separately).
 * Must be called when player is no longer needed.
 * 
 * @param player Player handle
 */
void br_drum_pcm_destroy(br_drum_pcm_player_t* player);

/**
 * Register a sample with the player
 * 
 * Adds sample to the player's registry so it can be triggered by index.
 * Sample must remain valid for the lifetime of the player.
 * 
 * @param player Player handle
 * @param sample Sample to register
 * @return Sample index (0-based), or negative error code on failure
 */
int br_drum_pcm_register_sample(br_drum_pcm_player_t* player, const br_drum_sample_t* sample);

/**
 * Trigger a sample by index
 * 
 * Allocates a voice for the sample and starts playback.
 * If all voices are busy, steals the oldest voice.
 * 
 * @param player Player handle
 * @param sample_index Index of registered sample to play
 * @param velocity Note velocity (0.0-1.0)
 * @param pitch_ratio Pitch ratio (1.0 = original pitch, 2.0 = octave up)
 * @return Voice index that was allocated, or negative error code
 */
int br_drum_pcm_trigger(br_drum_pcm_player_t* player, int sample_index, 
                        float velocity, float pitch_ratio);

/**
 * Trigger a sample by MIDI note
 * 
 * Maps MIDI note to sample index and triggers playback.
 * Currently uses simple mapping: note % num_samples.
 * Future: proper MIDI note to sample mapping.
 * 
 * @param player Player handle
 * @param midi_note MIDI note number (0-127)
 * @param velocity Note velocity (0.0-1.0)
 */
void br_drum_pcm_trigger_note(br_drum_pcm_player_t* player, int midi_note, float velocity);

/**
 * Process audio block
 * 
 * Generates audio samples for all active voices.
 * Output is written to provided buffers in float format (-1.0 to 1.0).
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must complete within audio callback deadline
 * - Must be deterministic and fast
 * 
 * @param player Player handle
 * @param outputs Array of output buffers (stereo = 2 buffers, mono = 1 buffer)
 * @param num_samples Number of samples to process
 */
void br_drum_pcm_process(br_drum_pcm_player_t* player, float** outputs, int num_samples);

/**
 * Stop a specific voice
 * 
 * Deactivates the voice immediately.
 * 
 * @param player Player handle
 * @param voice_index Voice to stop
 */
void br_drum_pcm_stop_voice(br_drum_pcm_player_t* player, int voice_index);

/**
 * Stop all voices
 * 
 * Deactivates all voices immediately.
 * 
 * @param player Player handle
 */
void br_drum_pcm_stop_all(br_drum_pcm_player_t* player);

/**
 * Reset player state
 * 
 * Deactivates all voices and resets sample counter.
 * Useful for restarting playback or clearing stuck notes.
 * 
 * @param player Player handle
 */
void br_drum_pcm_reset(br_drum_pcm_player_t* player);

/**
 * Get voice count
 * 
 * Returns number of voices currently active.
 * 
 * @param player Player handle
 * @return Number of active voices
 */
int br_drum_pcm_get_active_voice_count(br_drum_pcm_player_t* player);

/**
 * Set master volume
 * 
 * @param player Player handle
 * @param volume Master volume (0.0 to 1.0)
 */
void br_drum_pcm_set_master_volume(br_drum_pcm_player_t* player, float volume);

/**
 * Set engine sample rate
 * 
 * Must be called before audio processing starts.
 * Samples will be resampled if their rate differs from engine rate.
 * 
 * @param player Player handle
 * @param sample_rate Engine sample rate (Hz)
 */
void br_drum_pcm_set_sample_rate(br_drum_pcm_player_t* player, uint32_t sample_rate);

#endif // BR_DRUM_PCM_PLAYER_H