/**
 * Zynthian Engine Wrapper Header
 * 
 * Provides integration between BR-DRUM LV2 plugin and Zynthian's JALV host.
 * Handles engine lifecycle, parameter mapping, and preset management.
 */

#ifndef BR_DRUM_ZYNTHIAN_ENGINE_H
#define BR_DRUM_ZYNTHIAN_ENGINE_H

#include <stdint.h>
#include <stdbool.h>

// Zynthian-specific configuration paths
#define ZYNTHIAN_CONFIG_DIR "/zynthian/config"
#define ZYNTHIAN_DATA_DIR "/zynthian/zynthian-data"
#define ZYNTHIAN_PRESET_DIR ZYNTHIAN_DATA_DIR "/presets/lv2/br-drum"
#define ZYNTHIAN_PLUGIN_DIR "/zynthian/zynthian-plugins/lv2"

/**
 * Zynthian engine state
 * 
 * Wraps the BR-DRUM core engine with Zynthian-specific metadata
 * and preset management capabilities.
 */
typedef struct {
    void* engine;                     ///< Core BR-DRUM engine handle
    char preset_name[64];             ///< Current preset name
    char kit_name[64];                ///< Current kit name
    int current_kit;                  ///< Current kit index (0-127)
    bool is_initialized;              ///< Engine initialization status
    float master_volume;              ///< Master volume (0.0-1.0)
    int operating_mode;               ///< 0=Drum Module, 1=Drum Machine
} br_drum_zynthian_engine_t;

/**
 * Initialize Zynthian engine wrapper
 * 
 * Creates a new engine instance configured for Zynthian environment.
 * Must be called before any other engine operations.
 * 
 * @return Engine handle, or NULL on failure
 */
br_drum_zynthian_engine_t* br_drum_zynthian_engine_create(void);

/**
 * Destroy Zynthian engine wrapper
 * 
 * Frees all resources associated with the engine.
 * 
 * @param engine Engine handle
 */
void br_drum_zynthian_engine_destroy(br_drum_zynthian_engine_t* engine);

/**
 * Initialize engine for Zynthian operation
 * 
 * Sets up the engine with Zynthian-specific defaults and loads
 * initial preset if available.
 * 
 * @param engine Engine handle
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_engine_init(br_drum_zynthian_engine_t* engine);

/**
 * Set engine sample rate
 * 
 * Configures the engine for the host sample rate.
 * Called by Zynthian during engine initialization.
 * 
 * @param engine Engine handle
 * @param sample_rate Sample rate in Hz (typically 44100 or 48000)
 */
void br_drum_zynthian_set_sample_rate(br_drum_zynthian_engine_t* engine, uint32_t sample_rate);

/**
 * Process audio block
 * 
 * Processes audio through the drum engine.
 * Called from JALV host audio callback.
 * 
 * CONSTRAINTS:
 * - Must not allocate memory
 * - Must complete within audio callback deadline (<10ms for 128 samples @ 48kHz)
 * 
 * @param engine Engine handle
 * @param outputs Array of output buffers (stereo = 2 buffers)
 * @param num_samples Number of samples to process
 */
void br_drum_zynthian_process(br_drum_zynthian_engine_t* engine, float** outputs, int num_samples);

/**
 * Trigger MIDI note
 * 
 * Triggers a drum voice at the specified MIDI note.
 * 
 * @param engine Engine handle
 * @param note MIDI note number (35-81 for GM drums)
 * @param velocity Velocity (0.0-1.0)
 */
void br_drum_zynthian_trigger_note(br_drum_zynthian_engine_t* engine, int note, float velocity);

/**
 * Set master volume
 * 
 * @param engine Engine handle
 * @param volume Volume level (0.0-1.0)
 */
void br_drum_zynthian_set_volume(br_drum_zynthian_engine_t* engine, float volume);

/**
 * Set operating mode
 * 
 * @param engine Engine handle
 * @param mode 0=Drum Module (external MIDI), 1=Drum Machine (internal sequencer)
 */
void br_drum_zynthian_set_mode(br_drum_zynthian_engine_t* engine, int mode);

/**
 * Load preset by name
 * 
 * Loads a preset from Zynthian's preset directory.
 * 
 * @param engine Engine handle
 * @param preset_name Preset name (without .json extension)
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_load_preset(br_drum_zynthian_engine_t* engine, const char* preset_name);

/**
 * Save current state to preset
 * 
 * Saves current engine state to a preset file.
 * 
 * @param engine Engine handle
 * @param preset_name Preset name (without .json extension)
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_save_preset(br_drum_zynthian_engine_t* engine, const char* preset_name);

/**
 * List available presets
 * 
 * Returns array of preset names from Zynthian preset directory.
 * 
 * @param engine Engine handle
 * @param presets Output array of preset name pointers (caller must free)
 * @param max_count Maximum number of presets to return
 * @return Number of presets found
 */
int br_drum_zynthian_list_presets(br_drum_zynthian_engine_t* engine, 
                                   const char*** presets, 
                                   int max_count);

/**
 * Get current preset name
 * 
 * @param engine Engine handle
 * @return Preset name (static buffer, do not free)
 */
const char* br_drum_zynthian_get_preset_name(br_drum_zynthian_engine_t* engine);

/**
 * Set kit selection
 * 
 * Changes the active drum kit.
 * 
 * @param engine Engine handle
 * @param kit_index Kit index (0-127)
 */
void br_drum_zynthian_set_kit(br_drum_zynthian_engine_t* engine, int kit_index);

/**
 * Get current kit index
 * 
 * @param engine Engine handle
 * @return Current kit index
 */
int br_drum_zynthian_get_kit(br_drum_zynthian_engine_t* engine);

/**
 * Reset engine state
 * 
 * Stops all voices and resets engine to initial state.
 * 
 * @param engine Engine handle
 */
void br_drum_zynthian_reset(br_drum_zynthian_engine_t* engine);

/**
 * Get engine information string
 * 
 * Returns human-readable engine description for Zynthian UI.
 * 
 * @return Static string with engine info
 */
const char* br_drum_zynthian_get_engine_info(void);

#endif // BR_DRUM_ZYNTHIAN_ENGINE_H
