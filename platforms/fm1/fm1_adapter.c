/**
 * FM-1 Platform Adapter for BR-DRUM
 * 
 * Bridges the shared BR-DRUM DSP core to the Dinghy framework on M-VAVE FM-1.
 * Implements app_audio() and app_main() as required by platform.c.
 */

#include <stdint.h>
#include <stddef.h>  // For NULL

// Dinghy platform API (provided by platform.c)
extern void platform_poll(void);
extern int midi_get(uint8_t *status, uint8_t *d1, uint8_t *d2);
extern void midi_send(uint32_t status, uint32_t d1, uint32_t d2);
extern uint32_t fm1_ticks(void);
extern volatile uint32_t fm1_ms;

// FM-1 input API
extern struct {
    uint32_t notes;      // 27 keys held (bit 0 = F3 ... bit 26 = G5)
    uint32_t buttons;    // 14 buttons held
} fm1_in;

extern uint32_t fm1_input_edges(uint32_t *released);
extern int32_t fm1_enc_take(uint32_t enc);
extern void fm1_led_key(uint32_t id, int on);

// BR-DRUM core API
#include "../../core/engines/engine.h"

// Engine instance (static allocation, no malloc in audio path)
static br_drum_engine_t *engine = NULL;

// Audio output buffer for engine processing
// Engine outputs float, but FM-1 expects Q15 int32_t interleaved L R
static float engine_output_buffer[256];  // Max block size
static int32_t audio_buffer[512];        // 256 stereo frames = 512 samples

// Control state
static uint32_t prev_keys = 0;
static uint8_t octave_shift = 0;         // -2 to +2 octaves
static uint8_t midi_channel = 0;         // 0 = OMNI, 1-16 = specific channel
static uint8_t current_preset = 0;

// GM Drum Kit note mapping (keys F3-G5 map to drum notes)
// Key 0 (F3) = Note 36 (Bass Drum 1)
// Key 26 (G5) = Note 81 (High Timbale)
#define BASE_DRUM_NOTE 36

/**
 * Initialize the BR-DRUM engine
 * 
 * Called once at startup from app_main().
 */
static void init_engine(void)
{
    // Create engine (uses malloc, but only at startup - OK for FM-1)
    engine = br_drum_engine_create();
    
    if (!engine) {
        // Out of memory - should not happen on FM-1 with 96KB RAM
        // Enter infinite loop (watchdog will reset)
        while (1) {
            platform_poll();
        }
    }
    
    // Configure for embedded platform
    br_drum_engine_set_profile(engine, BR_DRUM_PROFILE_EMBEDDED);
    
    // FM-1 audio specs
    engine->sample_rate = 44100;
    engine->master_volume = 32767;  // Q15 full scale
    
    // Initialize voice pool
    br_drum_engine_reset(engine);
}

/**
 * Handle MIDI input from USB or TRS jack
 * 
 * Called from main loop. Processes note on/off messages and triggers drum voices.
 */
static void handle_midi_input(void)
{
    uint8_t status, d1, d2;
    int source;
    
    // Process all pending MIDI messages
    while ((source = midi_get(&status, &d1, &d2)) != 0) {
        // Filter by channel if not OMNI
        if (midi_channel && (status & 0x0F) != (midi_channel - 1)) {
            continue;
        }
        
        uint8_t msg_type = status & 0xF0;
        uint8_t channel = status & 0x0F;
        
        switch (msg_type) {
            case 0x90:  // Note on
                if (d2 > 0) {  // Velocity > 0 = note on
                    int note = d1;
                    float velocity = d2 / 127.0f;
                    
                    // Trigger drum voice
                    br_drum_trigger_note(engine, note, velocity);
                    
                    // Light up corresponding key LED if in range
                    if (note >= BASE_DRUM_NOTE && note < BASE_DRUM_NOTE + 27) {
                        int key_idx = note - BASE_DRUM_NOTE;
                        fm1_led_key(14 + key_idx, 1);  // Key LEDs start at id 14
                    }
                } else {  // Velocity = 0 = note off
                    // Note off handled by envelope decay in engine
                }
                break;
                
            case 0x80:  // Note off
                // Engine handles note-off via envelope release
                break;
                
            case 0xB0:  // Control change
                // Handle common CCs
                if (d1 == 7) {  // CC 7 = Master volume
                    int32_t vol_q15 = (d2 * 32767) / 127;
                    engine->master_volume = vol_q15;
                }
                break;
                
            case 0xF8:  // MIDI Clock (timing)
                // Could be used for sequencer sync in future
                break;
                
            default:
                // Ignore other messages for now
                break;
        }
    }
}

/**
 * Handle FM-1 panel controls (keys, buttons, encoders)
 * 
 * Called from main loop. Maps hardware controls to drum parameters.
 */
static void handle_panel_controls(void)
{
    uint32_t keys = fm1_in.notes;
    uint32_t down = keys & ~prev_keys;
    uint32_t up = prev_keys & ~keys;
    uint32_t released;
    uint32_t button_edges;
    
    prev_keys = keys;
    
    // Process key presses (trigger drums)
    for (int k = 0; k < 27; k++) {
        if (down >> k & 1u) {
            // Key pressed: trigger drum note
            int note = BASE_DRUM_NOTE + k + (octave_shift * 12);
            
            // Clamp to valid range
            if (note < 35) note = 35;
            if (note > 81) note = 81;
            
            // Default velocity (FM-1 keys have no velocity sensing)
            float velocity = 0.8f;
            
            br_drum_trigger_note(engine, note, velocity);
        }
        
        if (up >> k & 1u) {
            // Key released: could send note-off if needed
            // For drums, envelope decay handles this naturally
        }
    }
    
    // Process button presses
    button_edges = fm1_input_edges(&released);
    
    if (button_edges & (1u << 0)) {  // BTN_OCT_DOWN
        if (octave_shift > -2) octave_shift--;
    }
    
    if (button_edges & (1u << 1)) {  // BTN_OCT_UP
        if (octave_shift < 2) octave_shift++;
    }
    
    if (button_edges & (1u << 3)) {  // BTN_SEL
        // Cycle through MIDI channels
        midi_channel = (midi_channel + 1) % 17;  // 0=OMNI, 1-16
    }
    
    if (button_edges & (1u << 12)) {  // BTN_PLAY
        // Could start/stop sequencer in future
        // For now, just a placeholder
    }
    
    // Process encoders
    int32_t enc_val;
    
    enc_val = fm1_enc_take(0);  // ENC_SELECT
    if (enc_val != 0) {
        // Navigate menus or adjust parameters
        // Placeholder: adjust master volume
        int32_t new_vol = engine->master_volume + (enc_val * 1000);
        if (new_vol < 0) new_vol = 0;
        if (new_vol > 32767) new_vol = 32767;
        engine->master_volume = new_vol;
    }
    
    enc_val = fm1_enc_take(2);  // ENC_KNOB1
    if (enc_val != 0) {
        // Placeholder: adjust decay time or other parameter
        // Would need engine API extension for this
    }
    
    enc_val = fm1_enc_take(6);  // ENC_PRESETS
    if (enc_val != 0) {
        // Cycle through presets
        int32_t new_preset = current_preset + enc_val;
        if (new_preset < 0) new_preset = 0;
        if (new_preset > 7) new_preset = 7;
        current_preset = new_preset;
        // Would load preset from flash storage in future
    }
}

/**
 * Update LED indicators
 * 
 * Shows which keys are currently playing.
 */
static void update_leds(void)
{
    // Clear all key LEDs
    for (int k = 0; k < 27; k++) {
        fm1_led_key(14 + k, 0);
    }
    
    // Light up active voices
    if (engine) {
        for (int v = 0; v < BR_DRUM_NUM_VOICES; v++) {
            if (engine->voice_pool[v].active) {
                int note = engine->voice_pool[v].midi_note;
                if (note >= BASE_DRUM_NOTE && note < BASE_DRUM_NOTE + 27) {
                    int key_idx = note - BASE_DRUM_NOTE;
                    fm1_led_key(14 + key_idx, 1);
                }
            }
        }
    }
    
    // Show octave shift on OCT buttons
    fm1_led_key(0, octave_shift < 0);   // BTN_OCT_DOWN
    fm1_led_key(1, octave_shift > 0);   // BTN_OCT_UP
}

/**
 * Audio ISR callback
 * 
 * Called every 5.8ms with 256 frames to fill.
 * MUST complete within budget (target <2.9ms).
 * 
 * @param out Output buffer (L R L R interleaved, Q15, already zeroed)
 * @param n Number of stereo frames to generate (typically 256)
 */
static void app_audio(int32_t *out, uint32_t n)
{
    if (!engine || n > 256) {
        return;  // Safety check
    }
    
    // Process BR-DRUM engine
    // Engine outputs float in engine_output_buffer[0..n-1]
    float *outputs[1] = { engine_output_buffer };
    br_drum_engine_process(engine, outputs, n);
    
    // Convert from float to Q15 and interleave L R
    for (uint32_t i = 0; i < n; i++) {
        // Clamp float to [-1.0, 1.0] and convert to Q15
        float sample_f = engine_output_buffer[i];
        
        // Simple clamp
        if (sample_f > 1.0f) sample_f = 1.0f;
        if (sample_f < -1.0f) sample_f = -1.0f;
        
        // Convert to Q15 (int32_t)
        int32_t sample_q15 = (int32_t)(sample_f * 32767.0f);
        
        // Write to interleaved output (L R L R ...)
        out[2 * i]     = sample_q15;  // Left
        out[2 * i + 1] = sample_q15;  // Right (mono for now)
    }
}

/**
 * Main application loop
 * 
 * Never returns. Calls platform_poll() regularly to feed watchdog and handle USB/MIDI.
 */
static void app_main(void)
{
    // Initialize engine
    init_engine();
    
    // Main loop
    while (1) {
        // Poll platform (USB, MIDI, watchdog, MASTER knob)
        platform_poll();
        
        // Handle MIDI input
        handle_midi_input();
        
        // Handle panel controls
        handle_panel_controls();
        
        // Update LEDs
        update_leds();
        
        // Small delay to prevent busy-waiting
        // (platform_poll() already handles timing)
    }
}

/**
 * Entry point called by platform.c after hardware initialization
 */
void fm1_cstart(void);  // Provided by platform.c

// The actual entry point is app_main(), which platform.c calls from fm1_cstart()