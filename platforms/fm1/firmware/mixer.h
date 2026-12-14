/* SPDX-License-Identifier: GPL-3.0-only */
/**
 * BR-DRUM FM-1 Mixer Controls - Issue #196
 * 
 * ATM Jumble Henge-style mixer controls:
 * - Tighten macro: shortens drum tails, tightens envelopes (0-127)
 * - Sidechain/kick compression: ducking amount (0-127)
 * - 16-drum mute view with individual toggles
 * 
 * Fixed-point Q15 arithmetic throughout (no FPU on FM-1).
 */

#ifndef BRDRUM_FM1_MIXER_H
#define BRDRUM_FM1_MIXER_H

#include <stdint.h>

/* Number of drums in the mute grid */
#define MIXER_DRUM_COUNT 16

/* Parameter bounds */
#define MIXER_PARAM_MIN 0
#define MIXER_PARAM_MAX 127

/* Q15 constant for 1.0 (no effect) */
#define MIXER_Q15_ONE 32768

/**
 * Mixer state structure
 * 
 * Holds all mixer control values and mute flags.
 * This state is preserved when navigating away from mixer pages.
 */
typedef struct {
    /* Macro controls */
    uint8_t tighten_amount;       ///< Tighten macro (0-127): 0=off, 127=maximum tightening
    uint8_t sidechain_amount;     ///< Sidechain amount (0-127): 0=off, 127=maximum ducking
    
    /* Per-drum mute flags */
    uint8_t drum_mute[MIXER_DRUM_COUNT];  ///< Mute state for each drum (0=unmuted, 1=muted)
    
    /* UI state for mute view */
    uint8_t selected_drum;        ///< Currently selected drum in mute view (0-15)
} mixer_state_t;

/**
 * Initialize mixer state with default values
 * 
 * @param state Pointer to mixer state to initialize
 */
void mixer_init(mixer_state_t* state);

/**
 * Set tighten amount (clamped to 0-127)
 * 
 * @param state Pointer to mixer state
 * @param value New tighten value (will be clamped)
 */
void mixer_set_tighten(mixer_state_t* state, int value);

/**
 * Adjust tighten amount by delta (clamped to 0-127)
 * 
 * @param state Pointer to mixer state
 * @param delta Amount to adjust (positive=increase, negative=decrease)
 */
void mixer_adjust_tighten(mixer_state_t* state, int delta);

/**
 * Get tighten amount
 * 
 * @param state Pointer to mixer state
 * @return Current tighten value (0-127)
 */
uint8_t mixer_get_tighten(const mixer_state_t* state);

/**
 * Set sidechain amount (clamped to 0-127)
 * 
 * @param state Pointer to mixer state
 * @param value New sidechain value (will be clamped)
 */
void mixer_set_sidechain(mixer_state_t* state, int value);

/**
 * Adjust sidechain amount by delta (clamped to 0-127)
 * 
 * @param state Pointer to mixer state
 * @param delta Amount to adjust (positive=increase, negative=decrease)
 */
void mixer_adjust_sidechain(mixer_state_t* state, int delta);

/**
 * Get sidechain amount
 * 
 * @param state Pointer to mixer state
 * @return Current sidechain value (0-127)
 */
uint8_t mixer_get_sidechain(const mixer_state_t* state);

/**
 * Toggle mute state for a drum
 * 
 * @param state Pointer to mixer state
 * @param drum Drum index (0-15). Invalid indices are ignored.
 */
void mixer_toggle_mute(mixer_state_t* state, int drum);

/**
 * Get mute state for a drum
 * 
 * @param state Pointer to mixer state
 * @param drum Drum index (0-15)
 * @return 1 if muted, 0 if unmuted. Returns 0 for invalid indices.
 */
uint8_t mixer_get_mute(const mixer_state_t* state, int drum);

/**
 * Set mute state for a drum directly
 * 
 * @param state Pointer to mixer state
 * @param drum Drum index (0-15)
 * @param mute Mute value (0 or 1)
 */
void mixer_set_mute(mixer_state_t* state, int drum, uint8_t mute);

/**
 * Get the currently selected drum in mute view
 * 
 * @param state Pointer to mixer state
 * @return Selected drum index (0-15)
 */
uint8_t mixer_get_selected_drum(const mixer_state_t* state);

/**
 * Set the currently selected drum in mute view
 * 
 * @param state Pointer to mixer state
 * @param drum Drum index (0-15, will be wrapped if out of range)
 */
void mixer_set_selected_drum(mixer_state_t* state, int drum);

/**
 * Calculate tighten factor for envelope scaling
 * 
 * Returns a Q15 multiplier to apply to envelope durations.
 * At tighten=0, returns 32768 (1.0, no change).
 * At tighten=127, returns ~16384 (0.5, half duration).
 * 
 * @param state Pointer to mixer state
 * @return Q15 factor (16384-32768)
 */
int32_t mixer_get_tighten_factor(const mixer_state_t* state);

/**
 * Calculate sidechain duck gain
 * 
 * Returns a Q15 multiplier to apply to non-kick drums when kick triggers.
 * At sidechain=0, returns 32768 (1.0, no ducking).
 * At sidechain=127, returns ~6554 (0.2, heavy ducking).
 * 
 * @param state Pointer to mixer state
 * @return Q15 gain factor (6554-32768)
 */
int32_t mixer_get_sidechain_duck(const mixer_state_t* state);

/**
 * Apply tighten effect to a sample count
 * 
 * Scales an envelope duration by the tighten factor.
 * 
 * @param state Pointer to mixer state
 * @param samples Original sample count
 * @return Scaled sample count (minimum 1)
 */
uint32_t mixer_apply_tighten(const mixer_state_t* state, uint32_t samples);

/**
 * Apply sidechain ducking to a sample
 * 
 * Reduces the amplitude of a non-kick drum sample when kick is active.
 * 
 * @param state Pointer to mixer state
 * @param sample Input sample (Q15)
 * @param kick_active Whether kick is currently triggering
 * @return Duck-processed sample (Q15)
 */
int32_t mixer_apply_sidechain(const mixer_state_t* state, int32_t sample, uint8_t kick_active);

#endif /* BRDRUM_FM1_MIXER_H */
