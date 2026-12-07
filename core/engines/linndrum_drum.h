/**
 * BR-DRUM LinnDrum Style Models - Header
 * 
 * Classic LinnDrum drum synthesis: kick, snare, clap, toms, cowbell
 * Warmer, more organic sound than TR-808/909
 * Fixed-point Q15 arithmetic throughout
 * No dynamic allocation in audio path
 */

#ifndef BR_DRUM_LINNRUM_H
#define BR_DRUM_LINNRUM_H

#include <stdint.h>

/**
 * LinnDrum Note Types
 * 
 * Maps to GM drum notes for LinnDrum-style sounds
 */
typedef enum {
    BR_DRUM_LINNRUM_NONE = 0,        ///< Not a LinnDrum sound
    BR_DRUM_LINNRUM_KICK_MAIN,       ///< Note 36: Bass Drum 1 (main kick)
    BR_DRUM_LINNRUM_KICK_ALT,        ///< Note 35: Bass Drum 2 (alternative kick)
    BR_DRUM_LINNRUM_SNARE,           ///< Note 38: Acoustic Snare
    BR_DRUM_LINNRUM_CLAP,            ///< Note 39: Hand Clap
    BR_DRUM_LINNRUM_TOM,             ///< Notes 41-48: Toms (floor to high)
    BR_DRUM_LINNRUM_COWBELL          ///< Note 56: Cowbell
} br_drum_linndrum_note_type_t;

/**
 * LinnDrum Kick Drum Parameters
 * 
 * Deep sine with long decay (~600ms), subtle pitch drop, very punchy
 */
typedef struct {
    float start_frequency;           ///< Starting frequency (Hz) - typically 45-55 Hz
    float end_frequency;             ///< Ending frequency (Hz) - typically 30-40 Hz
    float pitch_decay_time_ms;       ///< Pitch envelope decay time (ms) - typically 50-80 ms
    float amplitude_decay_time_ms;   ///< Amplitude envelope decay (ms) - typically 500-700 ms
    float punch_amount;              ///< Punch/transient amount (0.0-1.0)
} br_drum_linndrum_kick_params_t;

/**
 * LinnDrum Kick Drum State
 */
typedef struct {
    uint32_t phase;                  ///< Oscillator phase accumulator
    uint32_t phase_increment;        ///< Current phase increment
    int16_t amplitude_level;         ///< Current amplitude (Q15)
    int16_t amplitude_increment;     ///< Amplitude decay rate (Q15)
    int active;                      ///< Voice is active
    uint32_t sample_counter;         ///< Samples since trigger
    
    // Pitch envelope state
    uint32_t pitch_counter;          ///< Counter for pitch envelope timing
    float current_frequency;         ///< Current frequency during pitch sweep
} br_drum_linndrum_kick_t;

/**
 * LinnDrum Snare Parameters
 * 
 * Tuned membrane + noise, distinctive 'crack', medium decay
 */
typedef struct {
    float membrane_frequency;        ///< Membrane resonance frequency (Hz) - typically 150-200 Hz
    float noise_amount;              ///< Noise component amount (0.0-1.0)
    float crack_amount;              ///< Crack transient amount (0.0-1.0)
    float amplitude_decay_time_ms;   ///< Amplitude decay time (ms) - typically 150-250 ms
} br_drum_linndrum_snare_params_t;

/**
 * LinnDrum Snare State
 */
typedef struct {
    uint32_t membrane_phase;         ///< Membrane oscillator phase
    uint32_t noise_state;            ///< Noise generator state
    int16_t amplitude_level;         ///< Current amplitude (Q15)
    int16_t crack_level;             ///< Crack transient level (decays fast)
    int active;                      ///< Voice is active
    uint32_t sample_counter;         ///< Samples since trigger
} br_drum_linndrum_snare_t;

/**
 * LinnDrum Clap Parameters
 * 
 * Layered noise bursts with comb filtering effect
 */
typedef struct {
    float noise_amount;              ///< Noise amount (0.0-1.0) - typically 0.8-1.0
    float comb_filter_delay_ms;      ///< Comb filter delay (ms) - typically 0.5-2 ms
    float amplitude_decay_time_ms;   ///< Amplitude decay time (ms) - typically 200-300 ms
} br_drum_linndrum_clap_params_t;

/**
 * LinnDrum Clap State
 */
typedef struct {
    uint32_t noise_state[4];         ///< Multiple noise generators for layered bursts
    int16_t comb_buffer[8];          ///< Comb filter delay line (Q15)
    uint32_t comb_index;             ///< Current comb filter position
    int16_t amplitude_level;         ///< Current amplitude (Q15)
    int active;                      ///< Voice is active
    uint32_t sample_counter;         ///< Samples since trigger
    uint32_t burst_counter;          ///< Counter for noise burst timing
} br_drum_linndrum_clap_t;

/**
 * LinnDrum Tom Parameters
 * 
 * Pitched drums with clear tonal character
 */
typedef struct {
    float base_frequency;            ///< Base frequency (Hz) - varies by tom pitch
    float pitch_ratio;               ///< Pitch ratio for tuning (1.0-2.0)
    float amplitude_decay_time_ms;   ///< Amplitude decay time (ms) - typically 300-500 ms
} br_drum_linndrum_tom_params_t;

/**
 * LinnDrum Tom State
 */
typedef struct {
    uint32_t phase;                  ///< Oscillator phase accumulator
    uint32_t phase_increment;        ///< Phase increment for pitch
    int16_t amplitude_level;         ///< Current amplitude (Q15)
    int16_t amplitude_increment;     ///< Amplitude decay rate (Q15)
    int active;                      ///< Voice is active
    uint32_t sample_counter;         ///< Samples since trigger
} br_drum_linndrum_tom_t;

/**
 * LinnDrum Cowbell Parameters
 * 
 * Two square waves (660Hz + 800Hz) through bandpass filter
 */
typedef struct {
    float frequency_low;             ///< Low frequency (Hz) - typically 660 Hz
    float frequency_high;            ///< High frequency (Hz) - typically 800 Hz
    float bandpass_frequency;        ///< Bandpass center frequency (Hz) - typically 2500-2700 Hz
    float amplitude_decay_time_ms;   ///< Amplitude decay time (ms) - typically 250-350 ms
} br_drum_linndrum_cowbell_params_t;

/**
 * LinnDrum Cowbell State
 */
typedef struct {
    uint32_t phase_low;              ///< Low frequency oscillator phase
    uint32_t phase_high;             ///< High frequency oscillator phase
    int32_t filter_state;            ///< Bandpass filter state
    int16_t amplitude_level;         ///< Current amplitude (Q15)
    int active;                      ///< Voice is active
    uint32_t sample_counter;         ///< Samples since trigger
} br_drum_linndrum_cowbell_t;

/**
 * LinnDrum Note Parameters Container
 * 
 * Holds parameters for all drum types, selected by note type
 */
typedef struct {
    br_drum_linndrum_kick_params_t kick;
    br_drum_linndrum_snare_params_t snare;
    br_drum_linndrum_clap_params_t clap;
    br_drum_linndrum_tom_params_t tom;
    br_drum_linndrum_cowbell_params_t cowbell;
} br_drum_linndrum_note_params_t;

/**
 * LinnDrum Note Mapping
 * 
 * Associates MIDI note with drum type and parameters
 */
typedef struct {
    int midi_note;                           ///< MIDI note number (35-81 for GM drums)
    br_drum_linndrum_note_type_t type;       ///< Drum sound type
    br_drum_linndrum_note_params_t params;   ///< Sound parameters
} br_drum_linndrum_note_t;

/**
 * Default LinnDrum Parameters (classic LinnDrum sound)
 */
#define BR_DRUM_LINNRUM_KICK_START_FREQ 50.0f
#define BR_DRUM_LINNRUM_KICK_END_FREQ 35.0f
#define BR_DRUM_LINNRUM_KICK_PITCH_DECAY_MS 60.0f
#define BR_DRUM_LINNRUM_KICK_AMPLITUDE_DECAY_MS 600.0f
#define BR_DRUM_LINNRUM_KICK_PUNCH_AMOUNT 0.7f

#define BR_DRUM_LINNRUM_SNARE_MEMBRANE_FREQ 180.0f
#define BR_DRUM_LINNRUM_SNARE_NOISE_AMOUNT 0.6f
#define BR_DRUM_LINNRUM_SNARE_CRACK_AMOUNT 0.8f
#define BR_DRUM_LINNRUM_SNARE_AMPLITUDE_DECAY_MS 200.0f

#define BR_DRUM_LINNRUM_CLAP_NOISE_AMOUNT 0.9f
#define BR_DRUM_LINNRUM_CLAP_COMB_DELAY_MS 1.0f
#define BR_DRUM_LINNRUM_CLAP_AMPLITUDE_DECAY_MS 250.0f

#define BR_DRUM_LINNRUM_TOM_BASE_FREQ 120.0f
#define BR_DRUM_LINNRUM_TOM_PITCH_RATIO 1.5f
#define BR_DRUM_LINNRUM_TOM_AMPLITUDE_DECAY_MS 400.0f

#define BR_DRUM_LINNRUM_COWBELL_FREQ_LOW 660.0f
#define BR_DRUM_LINNRUM_COWBELL_FREQ_HIGH 800.0f
#define BR_DRUM_LINNRUM_COWBELL_BANDPASS_FREQ 2600.0f
#define BR_DRUM_LINNRUM_COWBELL_AMPLITUDE_DECAY_MS 300.0f

/**
 * Initialize LinnDrum kick drum
 * 
 * @param kick Kick drum state to initialize
 * @param params Parameters for kick sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_kick_init(br_drum_linndrum_kick_t* kick, 
                                 const br_drum_linndrum_kick_params_t* params,
                                 uint32_t sample_rate);

/**
 * Trigger the LinnDrum kick drum
 * 
 * @param kick Kick drum state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_kick_trigger(br_drum_linndrum_kick_t* kick, 
                                    float velocity,
                                    uint32_t sample_rate);

/**
 * Generate one sample of the LinnDrum kick drum
 * 
 * @param kick Kick drum state
 * @return Output sample in Q15 format
 */
int16_t br_drum_linndrum_kick_next(br_drum_linndrum_kick_t* kick);

/**
 * Check if LinnDrum kick is still active
 * 
 * @param kick Kick drum state
 * @return 1 if active, 0 if finished
 */
int br_drum_linndrum_kick_is_active(const br_drum_linndrum_kick_t* kick);

/**
 * Initialize LinnDrum snare
 * 
 * @param snare Snare state to initialize
 * @param params Parameters for snare sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_snare_init(br_drum_linndrum_snare_t* snare, 
                                  const br_drum_linndrum_snare_params_t* params,
                                  uint32_t sample_rate);

/**
 * Trigger the LinnDrum snare
 * 
 * @param snare Snare state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_snare_trigger(br_drum_linndrum_snare_t* snare, 
                                     float velocity,
                                     uint32_t sample_rate);

/**
 * Generate one sample of the LinnDrum snare
 * 
 * @param snare Snare state
 * @return Output sample in Q15 format
 */
int16_t br_drum_linndrum_snare_next(br_drum_linndrum_snare_t* snare);

/**
 * Check if LinnDrum snare is still active
 * 
 * @param snare Snare state
 * @return 1 if active, 0 if finished
 */
int br_drum_linndrum_snare_is_active(const br_drum_linndrum_snare_t* snare);

/**
 * Initialize LinnDrum clap
 * 
 * @param clap Clap state to initialize
 * @param params Parameters for clap sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_clap_init(br_drum_linndrum_clap_t* clap, 
                                 const br_drum_linndrum_clap_params_t* params,
                                 uint32_t sample_rate);

/**
 * Trigger the LinnDrum clap
 * 
 * @param clap Clap state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_clap_trigger(br_drum_linndrum_clap_t* clap, 
                                    float velocity,
                                    uint32_t sample_rate);

/**
 * Generate one sample of the LinnDrum clap
 * 
 * @param clap Clap state
 * @return Output sample in Q15 format
 */
int16_t br_drum_linndrum_clap_next(br_drum_linndrum_clap_t* clap);

/**
 * Check if LinnDrum clap is still active
 * 
 * @param clap Clap state
 * @return 1 if active, 0 if finished
 */
int br_drum_linndrum_clap_is_active(const br_drum_linndrum_clap_t* clap);

/**
 * Initialize LinnDrum tom
 * 
 * @param tom Tom state to initialize
 * @param params Parameters for tom sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_tom_init(br_drum_linndrum_tom_t* tom, 
                                const br_drum_linndrum_tom_params_t* params,
                                uint32_t sample_rate);

/**
 * Trigger the LinnDrum tom
 * 
 * @param tom Tom state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_tom_trigger(br_drum_linndrum_tom_t* tom, 
                                   float velocity,
                                   uint32_t sample_rate);

/**
 * Generate one sample of the LinnDrum tom
 * 
 * @param tom Tom state
 * @return Output sample in Q15 format
 */
int16_t br_drum_linndrum_tom_next(br_drum_linndrum_tom_t* tom);

/**
 * Check if LinnDrum tom is still active
 * 
 * @param tom Tom state
 * @return 1 if active, 0 if finished
 */
int br_drum_linndrum_tom_is_active(const br_drum_linndrum_tom_t* tom);

/**
 * Initialize LinnDrum cowbell
 * 
 * @param cowbell Cowbell state to initialize
 * @param params Parameters for cowbell sound
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_cowbell_init(br_drum_linndrum_cowbell_t* cowbell, 
                                    const br_drum_linndrum_cowbell_params_t* params,
                                    uint32_t sample_rate);

/**
 * Trigger the LinnDrum cowbell
 * 
 * @param cowbell Cowbell state
 * @param velocity Trigger velocity (0.0-1.0)
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_linndrum_cowbell_trigger(br_drum_linndrum_cowbell_t* cowbell, 
                                       float velocity,
                                       uint32_t sample_rate);

/**
 * Generate one sample of the LinnDrum cowbell
 * 
 * @param cowbell Cowbell state
 * @return Output sample in Q15 format
 */
int16_t br_drum_linndrum_cowbell_next(br_drum_linndrum_cowbell_t* cowbell);

/**
 * Check if LinnDrum cowbell is still active
 * 
 * @param cowbell Cowbell state
 * @return 1 if active, 0 if finished
 */
int br_drum_linndrum_cowbell_is_active(const br_drum_linndrum_cowbell_t* cowbell);

/**
 * Get LinnDrum note mapping for a MIDI note
 * 
 * Returns the drum type and parameters for a given GM drum note.
 * 
 * GM Drum Mapping for LinnDrum:
 * - Note 35: Bass Drum 2 (alternative kick)
 * - Note 36: Bass Drum 1 (main kick)
 * - Note 38: Acoustic Snare
 * - Note 39: Hand Clap
 * - Note 56: Cowbell
 * - Notes 41-48: Toms (floor to high)
 * 
 * @param midi_note MIDI note number (35-81 for GM drums)
 * @return Note mapping with type and parameters
 */
br_drum_linndrum_note_t br_drum_linndrum_get_note(int midi_note);

#endif // BR_DRUM_LINNRUM_H