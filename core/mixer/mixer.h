/**
 * BR-DRUM Mixer - Per-piece volume, pan, sends, mute/solo
 * 
 * Fixed-point Q15 arithmetic throughout (no FPU on FM-1).
 * No dynamic allocation in audio path.
 */

#ifndef BR_DRUM_MIXER_H
#define BR_DRUM_MIXER_H

#include <stdint.h>

// Mixer configuration constants
#define BR_DRUM_MAX_PIECES 16
#define BR_DRUM_VOLUME_MIN 0
#define BR_DRUM_VOLUME_MAX 127
#define BR_DRUM_PAN_CENTER 0
#define BR_DRUM_PAN_LEFT -64
#define BR_DRUM_PAN_RIGHT 63

/**
 * Mixer state for one drum piece
 */
typedef struct {
    uint8_t volume;         ///< Volume (0-127)
    int8_t pan;             ///< Pan (-64 to +63, center = 0)
    uint8_t reverb_send;    ///< Reverb send level (0-127)
    uint8_t delay_send;     ///< Delay send level (0-127)
    uint8_t mute;           ///< Mute flag (0 or 1)
    uint8_t solo;           ///< Solo flag (0 or 1)
} br_drum_piece_mixer_t;

/**
 * Mixer state for entire drum machine
 */
typedef struct {
    br_drum_piece_mixer_t pieces[BR_DRUM_MAX_PIECES];  ///< Per-piece mixer settings
    int8_t master_volume;                               ///< Master volume (-64 to +63)
    int8_t master_pan;                                  ///< Master pan (-64 to +63)
    uint8_t solo_active;                               ///< Any piece is soloed
} br_drum_mixer_t;

/**
 * Initialize mixer with default settings
 * 
 * @param mixer Mixer state to initialize
 */
void br_drum_mixer_init(br_drum_mixer_t* mixer);

/**
 * Set volume for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index (0 to BR_DRUM_MAX_PIECES-1)
 * @param volume Volume level (0-127)
 */
void br_drum_mixer_set_volume(br_drum_mixer_t* mixer, int piece, uint8_t volume);

/**
 * Get volume for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Volume level (0-127)
 */
uint8_t br_drum_mixer_get_volume(const br_drum_mixer_t* mixer, int piece);

/**
 * Set pan for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param pan Pan position (-64 to +63)
 */
void br_drum_mixer_set_pan(br_drum_mixer_t* mixer, int piece, int8_t pan);

/**
 * Get pan for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Pan position (-64 to +63)
 */
int8_t br_drum_mixer_get_pan(const br_drum_mixer_t* mixer, int piece);

/**
 * Set reverb send level for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param send Send level (0-127)
 */
void br_drum_mixer_set_reverb_send(br_drum_mixer_t* mixer, int piece, uint8_t send);

/**
 * Get reverb send level for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Send level (0-127)
 */
uint8_t br_drum_mixer_get_reverb_send(const br_drum_mixer_t* mixer, int piece);

/**
 * Set delay send level for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param send Send level (0-127)
 */
void br_drum_mixer_set_delay_send(br_drum_mixer_t* mixer, int piece, uint8_t send);

/**
 * Get delay send level for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Send level (0-127)
 */
uint8_t br_drum_mixer_get_delay_send(const br_drum_mixer_t* mixer, int piece);

/**
 * Set mute state for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param mute Mute flag (0 or 1)
 */
void br_drum_mixer_set_mute(br_drum_mixer_t* mixer, int piece, uint8_t mute);

/**
 * Get mute state for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Mute flag (0 or 1)
 */
uint8_t br_drum_mixer_get_mute(const br_drum_mixer_t* mixer, int piece);

/**
 * Set solo state for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param solo Solo flag (0 or 1)
 */
void br_drum_mixer_set_solo(br_drum_mixer_t* mixer, int piece, uint8_t solo);

/**
 * Get solo state for a drum piece
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @return Solo flag (0 or 1)
 */
uint8_t br_drum_mixer_get_solo(const br_drum_mixer_t* mixer, int piece);

/**
 * Set master volume
 * 
 * @param mixer Mixer state
 * @param volume Master volume (-64 to +63)
 */
void br_drum_mixer_set_master_volume(br_drum_mixer_t* mixer, int8_t volume);

/**
 * Get master volume
 * 
 * @param mixer Mixer state
 * @return Master volume (-64 to +63)
 */
int8_t br_drum_mixer_get_master_volume(const br_drum_mixer_t* mixer);

/**
 * Set master pan
 * 
 * @param mixer Mixer state
 * @param pan Master pan (-64 to +63)
 */
void br_drum_mixer_set_master_pan(br_drum_mixer_t* mixer, int8_t pan);

/**
 * Get master pan
 * 
 * @param mixer Mixer state
 * @return Master pan (-64 to +63)
 */
int8_t br_drum_mixer_get_master_pan(const br_drum_mixer_t* mixer);

/**
 * Apply mixer settings to a stereo input sample pair
 * 
 * Processes one sample: applies volume, pan, mute/solo logic.
 * Returns processed left and right samples via output parameters.
 * Also outputs reverb and delay send levels.
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must be fast (called per-sample)
 * - Uses Q15 arithmetic
 * 
 * @param mixer Mixer state
 * @param piece Piece index
 * @param input_left Input left sample (Q15)
 * @param input_right Input right sample (Q15)
 * @param output_left Output left sample (Q15)
 * @param output_right Output right sample (Q15)
 * @param reverb_send Reverb send level (Q15, 0-32768)
 * @param delay_send Delay send level (Q15, 0-32768)
 */
void br_drum_mixer_process_sample(
    const br_drum_mixer_t* mixer,
    int piece,
    int16_t input_left,
    int16_t input_right,
    int16_t* output_left,
    int16_t* output_right,
    int16_t* reverb_send,
    int16_t* delay_send
);

/**
 * Check if any piece is soloed
 * 
 * @param mixer Mixer state
 * @return 1 if any piece is soloed, 0 otherwise
 */
uint8_t br_drum_mixer_is_solo_active(const br_drum_mixer_t* mixer);

#endif // BR_DRUM_MIXER_H