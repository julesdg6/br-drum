/**
 * BR-DRUM Master Bus - Final output processing
 * 
 * Handles stereo mixing, master volume/pan, and optional limiting.
 * Uses Q15 fixed-point arithmetic throughout.
 */

#ifndef BR_DRUM_MASTER_BUS_H
#define BR_DRUM_MASTER_BUS_H

#include <stdint.h>
#include "../mixer/mixer.h"
#include "../effects/effects.h"

// Master bus configuration
#define BR_DRUM_MASTER_LIMITER_THRESHOLD 28000  // Q15 threshold (~0.85 full scale)
#define BR_DRUM_MASTER_LIMITER_RELEASE 1000     // Release time in samples

/**
 * Master bus state
 */
typedef struct {
    br_drum_mixer_t mixer;                    ///< Mixer for all pieces
    br_drum_reverb_t reverb;                  ///< Reverb effect (optional)
    br_drum_delay_t delay;                    ///< Delay effect (optional)
    br_drum_compressor_t compressor;          ///< Master compressor/limiter
    
    int16_t* reverb_buffer;                   ///< Pre-allocated reverb buffer
    uint32_t reverb_buffer_size;              ///< Reverb buffer size in samples
    
    int16_t* delay_buffer;                    ///< Pre-allocated delay buffer
    uint32_t delay_buffer_size;               ///< Delay buffer size in samples
    
    uint8_t limiter_enabled;                  ///< Limiter on/off flag
    uint32_t sample_rate;                     ///< Audio sample rate (Hz)
} br_drum_master_bus_t;

/**
 * Initialize master bus with pre-allocated buffers
 * 
 * @param bus Master bus state to initialize
 * @param reverb_buf Pre-allocated reverb buffer
 * @param reverb_buf_size Reverb buffer size in samples
 * @param delay_buf Pre-allocated delay buffer
 * @param delay_buf_size Delay buffer size in samples
 * @param sample_rate Audio sample rate (Hz)
 * @return 0 on success, -1 on failure
 */
int br_drum_master_bus_init(
    br_drum_master_bus_t* bus,
    int16_t* reverb_buf,
    uint32_t reverb_buf_size,
    int16_t* delay_buf,
    uint32_t delay_buf_size,
    uint32_t sample_rate
);

/**
 * Process one stereo sample through master bus
 * 
 * Takes input from a single drum piece, applies mixer settings,
 * effects sends, and master processing.
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must be fast (called per-sample)
 * - Uses Q15 arithmetic
 * 
 * @param bus Master bus state
 * @param piece Piece index (which drum piece is producing this sample)
 * @param input_left Input left sample (Q15)
 * @param input_right Input right sample (Q15)
 * @param output_left Output left sample (Q15)
 * @param output_right Output right sample (Q15)
 */
void br_drum_master_bus_process_sample(
    br_drum_master_bus_t* bus,
    int piece,
    int16_t input_left,
    int16_t input_right,
    int16_t* output_left,
    int16_t* output_right
);

/**
 * Set master volume
 * 
 * @param bus Master bus state
 * @param volume Master volume (-64 to +63)
 */
void br_drum_master_bus_set_volume(br_drum_master_bus_t* bus, int8_t volume);

/**
 * Get master volume
 * 
 * @param bus Master bus state
 * @return Master volume (-64 to +63)
 */
int8_t br_drum_master_bus_get_volume(const br_drum_master_bus_t* bus);

/**
 * Set master pan
 * 
 * @param bus Master bus state
 * @param pan Master pan (-64 to +63)
 */
void br_drum_master_bus_set_pan(br_drum_master_bus_t* bus, int8_t pan);

/**
 * Get master pan
 * 
 * @param bus Master bus state
 * @return Master pan (-64 to +63)
 */
int8_t br_drum_master_bus_get_pan(const br_drum_master_bus_t* bus);

/**
 * Enable/disable limiter
 * 
 * @param bus Master bus state
 * @param enabled Limiter enabled flag (0 or 1)
 */
void br_drum_master_bus_set_limiter(br_drum_master_bus_t* bus, uint8_t enabled);

/**
 * Check if limiter is enabled
 * 
 * @param bus Master bus state
 * @return Limiter enabled flag (0 or 1)
 */
uint8_t br_drum_master_bus_get_limiter(const br_drum_master_bus_t* bus);

/**
 * Enable/disable reverb
 * 
 * @param bus Master bus state
 * @param enabled Reverb enabled flag (0 or 1)
 */
void br_drum_master_bus_set_reverb_enabled(br_drum_master_bus_t* bus, uint8_t enabled);

/**
 * Enable/disable delay
 * 
 * @param bus Master bus state
 * @param enabled Delay enabled flag (0 or 1)
 */
void br_drum_master_bus_set_delay_enabled(br_drum_master_bus_t* bus, uint8_t enabled);

#endif // BR_DRUM_MASTER_BUS_H