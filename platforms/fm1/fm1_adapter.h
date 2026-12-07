/**
 * FM-1 Platform Adapter Header
 * 
 * Public API for the BR-DRUM FM-1 adapter.
 */

#ifndef BR_DRUM_FM1_ADAPTER_H
#define BR_DRUM_FM1_ADAPTER_H

#include <stdint.h>

/**
 * Initialize the FM-1 platform adapter
 * 
 * Sets up the BR-DRUM engine and hardware interfaces.
 * Called automatically by app_main().
 */
void fm1_adapter_init(void);

/**
 * Process MIDI input from USB or TRS jack
 * 
 * Should be called regularly from main loop.
 */
void fm1_adapter_midi_poll(void);

/**
 * Process panel controls (keys, buttons, encoders)
 * 
 * Maps FM-1 hardware controls to drum parameters.
 */
void fm1_adapter_controls_poll(void);

/**
 * Update LED indicators based on engine state
 */
void fm1_adapter_leds_update(void);

/**
 * Audio callback for Dinghy platform
 * 
 * @param out Output buffer (L R L R interleaved, Q15)
 * @param n Number of stereo frames (typically 256)
 */
void fm1_adapter_audio_callback(int32_t *out, uint32_t n);

#endif // BR_DRUM_FM1_ADAPTER_H