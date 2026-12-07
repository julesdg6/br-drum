/**
 * BR-DRUM PCM Player - Implementation
 * 
 * Sample playback with pitch shifting, looping, and velocity sensitivity.
 * No dynamic allocation in audio processing path.
 */

#include "pcm_player.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Engine configuration constants (avoid dependency on engine.h)
#define BR_DRUM_DEFAULT_SAMPLE_RATE 44100

// Q16 fixed-point shift amount
#define POSITION_SHIFT 16

/**
 * Find a free voice in the pool
 * 
 * @param player Player handle
 * @return Voice index, or -1 if pool is full
 */
static int find_free_voice(br_drum_pcm_player_t* player) {
    // Look for inactive voice
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        if (!player->voice_pool[i].active) {
            return i;
        }
    }
    
    // Pool is full - steal oldest voice
    int oldest_index = 0;
    uint32_t oldest_sample = player->voice_pool[0].trigger_sample;
    
    for (int i = 1; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        if (player->voice_pool[i].active && 
            player->voice_pool[i].trigger_sample < oldest_sample) {
            oldest_sample = player->voice_pool[i].trigger_sample;
            oldest_index = i;
        }
    }
    
    return oldest_index;
}

/**
 * Calculate position increment for pitch shifting
 * 
 * inc = (sample_rate_ratio * 2^16) where sample_rate_ratio accounts for
 * both the sample's native rate and the desired pitch shift.
 * 
 * @param sample Sample being played
 * @param engine_rate Engine sample rate (Hz)
 * @param pitch_ratio Pitch ratio (1.0 = original, 2.0 = octave up)
 * @return Position increment in Q16 format
 */
static uint32_t calc_position_increment(const br_drum_sample_t* sample, 
                                       uint32_t engine_rate, 
                                       float pitch_ratio) {
    // Account for sample rate difference and pitch shift
    double rate_ratio = (double)sample->sample_rate / (double)engine_rate;
    double increment = rate_ratio * pitch_ratio * 65536.0;  // Q16
    
    return (uint32_t)increment;
}

/**
 * Read sample at fractional position with linear interpolation
 * 
 * @param sample Sample to read from
 * @param position_fixed Position in Q16 fixed-point
 * @param channel Channel index (0 = left/mono, 1 = right)
 * @return Interpolated sample value (Q15)
 */
static int16_t read_sample_interpolated(const br_drum_sample_t* sample, 
                                       uint32_t position_fixed, 
                                       int channel) {
    // Extract integer and fractional parts
    uint32_t pos_int = position_fixed >> POSITION_SHIFT;
    uint32_t frac = position_fixed & 0xFFFF;
    
    // Bounds check
    if (pos_int >= sample->num_frames - 1) {
        return 0;  // Past end of sample
    }
    
    // Calculate buffer offset (accounting for stereo interleaving)
    size_t offset = pos_int * sample->num_channels + channel;
    size_t offset_next = (pos_int + 1) * sample->num_channels + channel;
    
    // Read two samples for interpolation
    int16_t sample0 = sample->data[offset];
    int16_t sample1 = sample->data[offset_next];
    
    // Linear interpolation: out = s0 + (s1 - s0) * frac
    int32_t delta = (int32_t)sample1 - (int32_t)sample0;
    int32_t interpolated = (int32_t)sample0 + ((delta * (int32_t)frac) >> POSITION_SHIFT);
    
    // Clamp to Q15 range
    if (interpolated > 32767) interpolated = 32767;
    if (interpolated < -32768) interpolated = -32768;
    
    return (int16_t)interpolated;
}

/**
 * Process one sample of a voice
 * 
 * @param voice Voice to process
 * @param engine_rate Engine sample rate (Hz)
 * @return Output sample in Q15 format (left channel, or mono)
 */
static int16_t process_voice_sample(br_drum_pcm_voice_t* voice, uint32_t engine_rate) {
    if (!voice->active || voice->sample == NULL) {
        return 0;
    }
    
    const br_drum_sample_t* sample = voice->sample;
    
    // Read interpolated sample (mono for now - stereo can be added later)
    int16_t output = read_sample_interpolated(sample, voice->position_fixed, 0);
    
    // Apply amplitude envelope (velocity sensitivity)
    int32_t scaled = ((int32_t)output * voice->amplitude) >> 15;
    
    // Clamp to Q15 range
    if (scaled > 32767) scaled = 32767;
    if (scaled < -32768) scaled = -32768;
    
    // Update amplitude envelope (simple decay for now)
    voice->amplitude += voice->amplitude_increment;
    if (voice->amplitude <= 0) {
        voice->amplitude = 0;
        voice->active = 0;  // Voice finished
    }
    
    // Advance playback position
    voice->position_fixed += voice->position_increment;
    
    // Handle looping or end of sample
    uint32_t current_frame = voice->position_fixed >> POSITION_SHIFT;
    
    if (voice->looping && voice->loop_end_frame > 0) {
        // Check if we've reached loop end
        if (current_frame >= (uint32_t)voice->loop_end_frame) {
            // Wrap to loop start
            uint32_t loop_length = voice->loop_end_frame - voice->loop_start_frame;
            voice->position_fixed = ((voice->loop_start_frame << POSITION_SHIFT) + 
                                    ((voice->position_fixed - (voice->loop_end_frame << POSITION_SHIFT)) & 0xFFFF));
        }
    } else {
        // One-shot: check if we've reached end
        if (current_frame >= sample->num_frames) {
            voice->active = 0;  // Voice finished
        }
    }
    
    return (int16_t)scaled;
}

/**
 * Create PCM player
 */
br_drum_pcm_player_t* br_drum_pcm_create(void) {
    br_drum_pcm_player_t* player = (br_drum_pcm_player_t*)malloc(sizeof(br_drum_pcm_player_t));
    
    if (player == NULL) {
        return NULL;
    }
    
    // Initialize player state
    player->num_samples = 0;
    player->sample_rate = BR_DRUM_DEFAULT_SAMPLE_RATE;
    player->current_sample = 0;
    player->master_volume = 32767;  // Full volume (Q15)
    
    // Initialize voice pool
    memset(player->voice_pool, 0, sizeof(player->voice_pool));
    
    // Initialize sample registry
    memset(player->samples, 0, sizeof(player->samples));
    
    return player;
}

/**
 * Destroy PCM player
 */
void br_drum_pcm_destroy(br_drum_pcm_player_t* player) {
    if (player != NULL) {
        free(player);
    }
}

/**
 * Register a sample with the player
 */
int br_drum_pcm_register_sample(br_drum_pcm_player_t* player, const br_drum_sample_t* sample) {
    if (player == NULL || sample == NULL) {
        return -1;
    }
    
    if (player->num_samples >= BR_DRUM_PCM_MAX_SAMPLES) {
        return -2;  // Registry full
    }
    
    int index = player->num_samples;
    player->samples[index] = sample;
    player->num_samples++;
    
    return index;
}

/**
 * Trigger a sample by index
 */
int br_drum_pcm_trigger(br_drum_pcm_player_t* player, int sample_index, 
                        float velocity, float pitch_ratio) {
    if (player == NULL || sample_index < 0 || sample_index >= player->num_samples) {
        return -1;
    }
    
    const br_drum_sample_t* sample = player->samples[sample_index];
    if (sample == NULL) {
        return -2;
    }
    
    // Find a voice for this sample
    int voice_index = find_free_voice(player);
    
    if (voice_index < 0) {
        return -3;  // Pool full (should not happen with steal algorithm)
    }
    
    br_drum_pcm_voice_t* voice = &player->voice_pool[voice_index];
    
    // Initialize voice
    voice->active = 1;
    voice->sample = sample;
    voice->position_fixed = 0;
    voice->velocity = velocity;
    voice->pitch_ratio = pitch_ratio;
    voice->trigger_sample = player->current_sample;
    voice->midi_note = -1;  // Not triggered by MIDI
    
    // Calculate position increment for pitch shifting
    voice->position_increment = calc_position_increment(sample, player->sample_rate, pitch_ratio);
    
    // Set up amplitude envelope (velocity-sensitive)
    // Start at velocity level, decay to zero over sample duration
    int16_t start_amplitude = (int16_t)(32767 * velocity);
    voice->amplitude = start_amplitude;
    
    // Calculate decay rate: reach zero at end of sample
    uint32_t duration_samples = sample->num_frames;
    if (duration_samples > 0) {
        int32_t decay_increment = -(start_amplitude / (int32_t)duration_samples);
        voice->amplitude_increment = (int16_t)decay_increment;
    } else {
        voice->amplitude_increment = -32767;  // Instant decay for zero-length sample
    }
    
    // Set up looping if sample has loop points
    if (sample->loop_start >= 0 && sample->loop_end > sample->loop_start) {
        voice->looping = 1;
        voice->loop_start_frame = sample->loop_start;
        voice->loop_end_frame = sample->loop_end;
    } else {
        voice->looping = 0;
        voice->loop_start_frame = 0;
        voice->loop_end_frame = 0;
    }
    
    return voice_index;
}

/**
 * Trigger a sample by MIDI note
 */
void br_drum_pcm_trigger_note(br_drum_pcm_player_t* player, int midi_note, float velocity) {
    if (player == NULL || player->num_samples == 0) {
        return;
    }
    
    // Simple mapping: note % num_samples
    // Future: proper MIDI note to sample mapping
    int sample_index = midi_note % player->num_samples;
    
    int voice_index = br_drum_pcm_trigger(player, sample_index, velocity, 1.0f);
    
    if (voice_index >= 0) {
        player->voice_pool[voice_index].midi_note = midi_note;
    }
}

/**
 * Process audio block
 */
void br_drum_pcm_process(br_drum_pcm_player_t* player, float** outputs, int num_samples) {
    if (player == NULL || outputs == NULL) {
        return;
    }
    
    // Process each sample in the block
    for (int i = 0; i < num_samples; i++) {
        int32_t mixed_sample = 0;
        
        // Mix all active voices
        for (int v = 0; v < BR_DRUM_PCM_NUM_VOICES; v++) {
            if (player->voice_pool[v].active) {
                int16_t voice_sample = process_voice_sample(&player->voice_pool[v], 
                                                           player->sample_rate);
                
                // Apply master volume (Q15 multiplication)
                int32_t scaled = ((int32_t)voice_sample * player->master_volume) >> 15;
                mixed_sample += scaled;
            }
        }
        
        // Clamp and convert to float output
        if (mixed_sample > 32767) mixed_sample = 32767;
        if (mixed_sample < -32768) mixed_sample = -32768;
        
        // Convert Q15 to float (-1.0 to 1.0)
        outputs[0][i] = (float)mixed_sample / 32768.0f;
        
        // Update sample counter
        player->current_sample++;
    }
}

/**
 * Stop a specific voice
 */
void br_drum_pcm_stop_voice(br_drum_pcm_player_t* player, int voice_index) {
    if (player == NULL || voice_index < 0 || voice_index >= BR_DRUM_PCM_NUM_VOICES) {
        return;
    }
    
    player->voice_pool[voice_index].active = 0;
}

/**
 * Stop all voices
 */
void br_drum_pcm_stop_all(br_drum_pcm_player_t* player) {
    if (player == NULL) {
        return;
    }
    
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        player->voice_pool[i].active = 0;
    }
}

/**
 * Reset player state
 */
void br_drum_pcm_reset(br_drum_pcm_player_t* player) {
    if (player == NULL) {
        return;
    }
    
    // Deactivate all voices
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        player->voice_pool[i].active = 0;
    }
    
    // Reset sample counter
    player->current_sample = 0;
}

/**
 * Get active voice count
 */
int br_drum_pcm_get_active_voice_count(br_drum_pcm_player_t* player) {
    if (player == NULL) {
        return 0;
    }
    
    int count = 0;
    for (int i = 0; i < BR_DRUM_PCM_NUM_VOICES; i++) {
        if (player->voice_pool[i].active) {
            count++;
        }
    }
    
    return count;
}

/**
 * Set master volume
 */
void br_drum_pcm_set_master_volume(br_drum_pcm_player_t* player, float volume) {
    if (player == NULL) {
        return;
    }
    
    // Clamp volume to 0.0-1.0 and convert to Q15
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    
    player->master_volume = (int)(32767 * volume);
}

/**
 * Set engine sample rate
 */
void br_drum_pcm_set_sample_rate(br_drum_pcm_player_t* player, uint32_t sample_rate) {
    if (player == NULL) {
        return;
    }
    
    player->sample_rate = sample_rate;
}