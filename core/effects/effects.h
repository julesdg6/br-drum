/**
 * BR-DRUM Effects - Reverb, Delay, Compression
 * 
 * All effects use Q15 fixed-point arithmetic (no FPU on FM-1).
 * No dynamic allocation in audio path.
 * All effects can be bypassed for performance.
 */

#ifndef BR_DRUM_EFFECTS_H
#define BR_DRUM_EFFECTS_H

#include <stdint.h>

// Effects configuration constants
#define BR_DRUM_REVERB_COMB_FILTERS 4      // Number of comb filters
#define BR_DRUM_REVERB_ALLPASS_FILTERS 2   // Number of allpass filters
#define BR_DRUM_DELAY_MAX_LENGTH 44100     // Max delay time in samples (1 second)

/**
 * Comb filter state for reverb
 */
typedef struct {
    int16_t* buffer;          ///< Delay line buffer (pre-allocated)
    uint32_t buffer_size;     ///< Buffer size in samples
    uint32_t write_pos;       ///< Current write position
    int32_t feedback;         ///< Feedback coefficient (Q15)
} br_drum_comb_filter_t;

/**
 * Allpass filter state for reverb
 */
typedef struct {
    int16_t* buffer;          ///< Delay line buffer (pre-allocated)
    uint32_t buffer_size;     ///< Buffer size in samples
    uint32_t write_pos;       ///< Current write position
    int32_t feedback;         ///< Feedback coefficient (Q15)
} br_drum_allpass_filter_t;

/**
 * Schroeder reverb state
 */
typedef struct {
    br_drum_comb_filter_t combs[BR_DRUM_REVERB_COMB_FILTERS];     ///< Parallel comb filters
    br_drum_allpass_filter_t allpasses[BR_DRUM_REVERB_ALLPASS_FILTERS];  ///< Series allpass filters
    int32_t input_gain;       ///< Input gain (Q15)
    int32_t output_gain;      ///< Output gain (Q15)
    uint8_t bypass;           ///< Bypass flag (0 or 1)
} br_drum_reverb_t;

/**
 * Single-tap delay with feedback and filter
 */
typedef struct {
    int16_t* buffer;          ///< Delay line buffer (pre-allocated)
    uint32_t buffer_size;     ///< Buffer size in samples
    uint32_t write_pos;       ///< Current write position
    uint32_t delay_time;      ///< Delay time in samples
    int32_t feedback;         ///< Feedback coefficient (Q15, 0-32768)
    int32_t filter_coeff;     ///< One-pole filter coefficient (Q15)
    int32_t filter_state;     ///< Filter state (low-pass in feedback path)
    int32_t dry_wet;          ///< Dry/wet mix (0 = all dry, 32768 = all wet)
    uint8_t bypass;           ///< Bypass flag (0 or 1)
} br_drum_delay_t;

/**
 * Basic compressor with threshold/ratio/attack/release
 */
typedef struct {
    int32_t threshold;        ///< Threshold level (Q15)
    int32_t ratio;            ///< Compression ratio (Q12, e.g., 4 = 4:1)
    uint32_t attack_time;     ///< Attack time in samples
    uint32_t release_time;    ///< Release time in samples
    int32_t makeup_gain;      ///< Makeup gain (Q15)
    int32_t envelope;         ///< Envelope follower state (Q15)
    int32_t current_gain;     ///< Current gain reduction (Q15)
    uint8_t bypass;           ///< Bypass flag (0 or 1)
} br_drum_compressor_t;

/**
 * Initialize reverb with pre-allocated buffers
 * 
 * @param reverb Reverb state to initialize
 * @param buffer_pool Pre-allocated buffer pool (must be large enough)
 * @param sample_rate Audio sample rate (Hz)
 * @return 0 on success, -1 if buffer too small
 */
int br_drum_reverb_init(br_drum_reverb_t* reverb, int16_t* buffer_pool, uint32_t sample_rate);

/**
 * Process one sample through reverb
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must be fast (called per-sample)
 * - Uses Q15 arithmetic
 * 
 * @param reverb Reverb state
 * @param input Input sample (Q15)
 * @return Processed sample (Q15)
 */
int16_t br_drum_reverb_process(br_drum_reverb_t* reverb, int16_t input);

/**
 * Set reverb parameters
 * 
 * @param reverb Reverb state
 * @param room_size Room size (0-127, affects comb filter lengths)
 * @param damping Damping amount (0-127)
 * @param width Stereo width (0-127)
 */
void br_drum_reverb_set_params(br_drum_reverb_t* reverb, uint8_t room_size, 
                                uint8_t damping, uint8_t width);

/**
 * Set reverb bypass
 * 
 * @param reverb Reverb state
 * @param bypass Bypass flag (0 or 1)
 */
void br_drum_reverb_set_bypass(br_drum_reverb_t* reverb, uint8_t bypass);

/**
 * Initialize delay with pre-allocated buffer
 * 
 * @param delay Delay state to initialize
 * @param buffer Pre-allocated buffer
 * @param buffer_size Buffer size in samples
 * @param sample_rate Audio sample rate (Hz)
 * @return 0 on success, -1 if buffer too small
 */
int br_drum_delay_init(br_drum_delay_t* delay, int16_t* buffer, 
                       uint32_t buffer_size, uint32_t sample_rate);

/**
 * Process one sample through delay
 * 
 * @param delay Delay state
 * @param input Input sample (Q15)
 * @return Processed sample (Q15)
 */
int16_t br_drum_delay_process(br_drum_delay_t* delay, int16_t input);

/**
 * Set delay time
 * 
 * @param delay Delay state
 * @param time_ms Delay time in milliseconds
 */
void br_drum_delay_set_time(br_drum_delay_t* delay, uint32_t time_ms);

/**
 * Set delay feedback
 * 
 * @param delay Delay state
 * @param feedback Feedback amount (0-127)
 */
void br_drum_delay_set_feedback(br_drum_delay_t* delay, uint8_t feedback);

/**
 * Set delay dry/wet mix
 * 
 * @param delay Delay state
 * @param mix Dry/wet mix (0 = all dry, 127 = all wet)
 */
void br_drum_delay_set_mix(br_drum_delay_t* delay, uint8_t mix);

/**
 * Set delay bypass
 * 
 * @param delay Delay state
 * @param bypass Bypass flag (0 or 1)
 */
void br_drum_delay_set_bypass(br_drum_delay_t* delay, uint8_t bypass);

/**
 * Initialize compressor
 * 
 * @param comp Compressor state to initialize
 * @param sample_rate Audio sample rate (Hz)
 */
void br_drum_compressor_init(br_drum_compressor_t* comp, uint32_t sample_rate);

/**
 * Process one sample through compressor
 * 
 * @param comp Compressor state
 * @param input Input sample (Q15)
 * @return Processed sample (Q15)
 */
int16_t br_drum_compressor_process(br_drum_compressor_t* comp, int16_t input);

/**
 * Set compressor threshold
 * 
 * @param comp Compressor state
 * @param threshold Threshold in dBFS (-60 to 0)
 */
void br_drum_compressor_set_threshold(br_drum_compressor_t* comp, int8_t threshold);

/**
 * Set compressor ratio
 * 
 * @param comp Compressor state
 * @param ratio Compression ratio (1-20, e.g., 4 = 4:1)
 */
void br_drum_compressor_set_ratio(br_drum_compressor_t* comp, uint8_t ratio);

/**
 * Set compressor attack time
 * 
 * @param comp Compressor state
 * @param time_ms Attack time in milliseconds (0.1-100)
 */
void br_drum_compressor_set_attack(br_drum_compressor_t* comp, uint32_t time_ms);

/**
 * Set compressor release time
 * 
 * @param comp Compressor state
 * @param time_ms Release time in milliseconds (10-1000)
 */
void br_drum_compressor_set_release(br_drum_compressor_t* comp, uint32_t time_ms);

/**
 * Set compressor bypass
 * 
 * @param comp Compressor state
 * @param bypass Bypass flag (0 or 1)
 */
void br_drum_compressor_set_bypass(br_drum_compressor_t* comp, uint8_t bypass);

#endif // BR_DRUM_EFFECTS_H