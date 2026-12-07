/**
 * Zynthian Controller Mappings Implementation
 * 
 * Implements mapping from Zynthian hardware controls to BR-DRUM parameters.
 */

#include "controller_mappings.h"
#include "zynthian_engine.h"
#include <string.h>
#include <stdlib.h>

// ============================================================================
// Parameter Definitions
// ============================================================================

/**
 * Parameter metadata: name, min, max, default, step
 */
typedef struct {
    const char* name;
    float min_value;
    float max_value;
    float default_value;
    float step;
} param_info_t;

static const param_info_t param_table[] = {
    // Global parameters (0-9)
    [BR_PARAM_MASTER_VOLUME] = {"Master Volume", 0.0f, 1.0f, 0.8f, 0.01f},
    [BR_PARAM_TEMPO] = {"Tempo", 40.0f, 300.0f, 120.0f, 1.0f},
    [BR_PARAM_SWING] = {"Swing", 0.0f, 100.0f, 0.0f, 1.0f},
    [BR_PARAM_MODE] = {"Mode", 0.0f, 1.0f, 0.0f, 1.0f},
    [BR_PARAM_KIT_SELECT] = {"Kit Select", 0.0f, 127.0f, 0.0f, 1.0f},
    [BR_PARAM_MIDI_CHANNEL] = {"MIDI Channel", 0.0f, 16.0f, 0.0f, 1.0f},
    
    // Per-drum parameters (10-19)
    [BR_PARAM_DRUM_VOLUME] = {"Drum Volume", 0.0f, 1.0f, 0.8f, 0.01f},
    [BR_PARAM_DRUM_PAN] = {"Drum Pan", -1.0f, 1.0f, 0.0f, 0.01f},
    [BR_PARAM_DRUM_TUNE] = {"Tune", 20.0f, 2000.0f, 100.0f, 1.0f},
    [BR_PARAM_DRUM_DECAY] = {"Decay", 10.0f, 5000.0f, 500.0f, 10.0f},
    [BR_PARAM_DRUM_TONE] = {"Tone", 100.0f, 20000.0f, 8000.0f, 100.0f},
    [BR_PARAM_DRUM_ATTACK] = {"Attack", 0.1f, 1000.0f, 1.0f, 0.1f},
    [BR_PARAM_DRUM_RELEASE] = {"Release", 10.0f, 5000.0f, 200.0f, 10.0f},
    [BR_PARAM_DRUM_SEND_FX] = {"FX Send", 0.0f, 1.0f, 0.0f, 0.01f},
    
    // Effects parameters (20-29)
    [BR_PARAM_FX_REVERB_MIX] = {"Reverb Mix", 0.0f, 1.0f, 0.3f, 0.01f},
    [BR_PARAM_FX_REVERB_DECAY] = {"Reverb Decay", 0.1f, 10.0f, 2.0f, 0.1f},
    [BR_PARAM_FX_DELAY_MIX] = {"Delay Mix", 0.0f, 1.0f, 0.0f, 0.01f},
    [BR_PARAM_FX_DELAY_TIME] = {"Delay Time", 10.0f, 2000.0f, 250.0f, 10.0f},
    [BR_PARAM_FX_COMP_THRESHOLD] = {"Comp Threshold", -60.0f, 0.0f, -20.0f, 1.0f},
    [BR_PARAM_FX_COMP_RATIO] = {"Comp Ratio", 1.0f, 20.0f, 4.0f, 0.1f},
    
    // Sequencer parameters (30-39)
    [BR_PARAM_SEQ_STEP_LENGTH] = {"Step Length", 1.0f, 16.0f, 16.0f, 1.0f},
    [BR_PARAM_SEQ_PATTERN_LEN] = {"Pattern Length", 1.0f, 64.0f, 16.0f, 1.0f},
    [BR_PARAM_SEQ_QUANTIZE] = {"Quantize", 0.0f, 100.0f, 100.0f, 1.0f},
    [BR_PARAM_SEQ_HUMANIZE] = {"Humanize", 0.0f, 100.0f, 0.0f, 1.0f}
};

#define NUM_PARAMS (sizeof(param_table) / sizeof(param_table[0]))

// ============================================================================
// Page Encoder Bindings
// ============================================================================

/**
 * Default encoder-to-parameter mappings for each page
 * 
 * Format: [page][encoder_index] = parameter_id
 */
static const br_drum_param_t page_bindings[7][6] = {
    // PAGE_MAIN: Kit navigation and transport
    [ZYNTHIAN_PAGE_MAIN] = {
        BR_PARAM_KIT_SELECT,    // ENC_SELECT: Kit navigation
        BR_PARAM_MASTER_VOLUME, // ENC_KNOB1: Volume
        BR_PARAM_TEMPO,         // ENC_KNOB2: Tempo
        BR_PARAM_SWING,         // ENC_KNOB3: Swing
        -1,                     // ENC_KNOB4: Unused
        BR_PARAM_KIT_SELECT     // ENC_PRESET: Kit browse
    },
    
    // PAGE_MIXER: Per-drum mixer controls
    [ZYNTHIAN_PAGE_MIXER] = {
        BR_PARAM_DRUM_VOLUME,   // ENC_SELECT: Select drum
        BR_PARAM_DRUM_VOLUME,   // ENC_KNOB1: Volume
        BR_PARAM_DRUM_PAN,      // ENC_KNOB2: Pan
        BR_PARAM_DRUM_SEND_FX,  // ENC_KNOB3: FX send
        -1,                     // ENC_KNOB4: Unused
        BR_PARAM_MASTER_VOLUME  // ENC_PRESET: Master volume
    },
    
    // PAGE_DRUM_EDIT: Synthesis parameters
    [ZYNTHIAN_PAGE_DRUM_EDIT] = {
        BR_PARAM_DRUM_VOLUME,   // ENC_SELECT: Select drum
        BR_PARAM_DRUM_TUNE,     // ENC_KNOB1: Tune
        BR_PARAM_DRUM_DECAY,    // ENC_KNOB2: Decay
        BR_PARAM_DRUM_TONE,     // ENC_KNOB3: Tone
        BR_PARAM_DRUM_ATTACK,   // ENC_KNOB4: Attack
        BR_PARAM_DRUM_VOLUME    // ENC_PRESET: Volume
    },
    
    // PAGE_FX: Effects controls
    [ZYNTHIAN_PAGE_FX] = {
        BR_PARAM_FX_REVERB_MIX, // ENC_SELECT: Select FX
        BR_PARAM_FX_REVERB_MIX, // ENC_KNOB1: Reverb mix
        BR_PARAM_FX_REVERB_DECAY, // ENC_KNOB2: Reverb decay
        BR_PARAM_FX_DELAY_MIX,  // ENC_KNOB3: Delay mix
        BR_PARAM_FX_DELAY_TIME, // ENC_KNOB4: Delay time
        BR_PARAM_FX_REVERB_MIX  // ENC_PRESET: Reverb mix
    },
    
    // PAGE_SEQUENCER: Sequencer controls
    [ZYNTHIAN_PAGE_SEQUENCER] = {
        BR_PARAM_SEQ_STEP_LENGTH, // ENC_SELECT: Step navigation
        BR_PARAM_TEMPO,           // ENC_KNOB1: Tempo
        BR_PARAM_SEQ_PATTERN_LEN, // ENC_KNOB2: Pattern length
        BR_PARAM_SEQ_QUANTIZE,    // ENC_KNOB3: Quantize
        BR_PARAM_SEQ_HUMANIZE,    // ENC_KNOB4: Humanize
        BR_PARAM_TEMPO            // ENC_PRESET: Tempo
    },
    
    // PAGE_PRESETS: Preset browser
    [ZYNTHIAN_PAGE_PRESETS] = {
        BR_PARAM_KIT_SELECT,    // ENC_SELECT: Preset navigation
        BR_PARAM_KIT_SELECT,    // ENC_KNOB1: Preset select
        -1,                     // ENC_KNOB2: Unused
        -1,                     // ENC_KNOB3: Unused
        -1,                     // ENC_KNOB4: Unused
        BR_PARAM_KIT_SELECT     // ENC_PRESET: Quick preset browse
    },
    
    // PAGE_SETTINGS: Global settings
    [ZYNTHIAN_PAGE_SETTINGS] = {
        BR_PARAM_MODE,          // ENC_SELECT: Mode select
        BR_PARAM_MIDI_CHANNEL,  // ENC_KNOB1: MIDI channel
        BR_PARAM_TEMPO,         // ENC_KNOB2: Default tempo
        -1,                     // ENC_KNOB3: Unused
        -1,                     // ENC_KNOB4: Unused
        BR_PARAM_MODE           // ENC_PRESET: Mode toggle
    }
};

// ============================================================================
// Implementation
// ============================================================================

/**
 * Initialize controller mapping state
 */
void br_drum_zynthian_init_controllers(zynthian_controller_state_t* state) {
    if (!state) {
        return;
    }
    
    memset(state, 0, sizeof(*state));
    state->current_page = ZYNTHIAN_PAGE_MAIN;
    state->selected_drum = 0;
    state->shift_active = false;
    
    // Initialize encoder bindings to default page
    for (int i = 0; i < 6; i++) {
        state->enc_bindings[i] = page_bindings[ZYNTHIAN_PAGE_MAIN][i];
    }
}

/**
 * Set active UI page
 */
void br_drum_zynthian_set_page(zynthian_controller_state_t* state, 
                                zynthian_page_t page) {
    if (!state) {
        return;
    }
    
    if (page < 0 || page > ZYNTHIAN_PAGE_SETTINGS) {
        return;  // Invalid page
    }
    
    state->current_page = page;
    
    // Update encoder bindings for new page
    for (int i = 0; i < 6; i++) {
        state->enc_bindings[i] = page_bindings[page][i];
    }
}

/**
 * Get current page
 */
zynthian_page_t br_drum_zynthian_get_page(const zynthian_controller_state_t* state) {
    if (!state) {
        return ZYNTHIAN_PAGE_MAIN;
    }
    return state->current_page;
}

/**
 * Process encoder input
 */
bool br_drum_zynthian_process_encoder(zynthian_controller_state_t* state,
                                      zynthian_encoder_t encoder,
                                      int delta,
                                      br_drum_param_t* param_id,
                                      float* value) {
    if (!state || encoder < 0 || encoder > ZYNTHIAN_ENC_PRESET) {
        return false;
    }
    
    // Get parameter bound to this encoder
    br_drum_param_t bound_param = state->enc_bindings[encoder];
    
    if (bound_param < 0 || bound_param >= NUM_PARAMS) {
        return false;  // Encoder not bound
    }
    
    // Check shift modifier for fine adjustment
    float step = param_table[bound_param].step;
    if (state->shift_active) {
        step *= 0.1f;  // Fine adjustment when shift is held
    }
    
    // Calculate new value
    float current = (value && *value >= param_table[bound_param].min_value && 
                     *value <= param_table[bound_param].max_value) ? *value : 
                     param_table[bound_param].default_value;
    
    float new_value = current + (delta * step);
    
    // Clamp to valid range
    if (new_value < param_table[bound_param].min_value) {
        new_value = param_table[bound_param].min_value;
    }
    if (new_value > param_table[bound_param].max_value) {
        new_value = param_table[bound_param].max_value;
    }
    
    // Return results
    if (param_id) *param_id = bound_param;
    if (value) *value = new_value;
    
    return true;
}

/**
 * Process button press
 */
int br_drum_zynthian_process_button(zynthian_controller_state_t* state,
                                    zynthian_button_t button,
                                    bool pressed) {
    if (!state) {
        return 0;
    }
    
    switch (button) {
        case ZYNTHIAN_BTN_PLAY:
            // Transport control: start/stop
            return pressed ? 1 : 0;  // 1=start, 0=stop
            
        case ZYNTHIAN_BTN_RECORD:
            // Record mode toggle
            return pressed ? 2 : 0;
            
        case ZYNTHIAN_BTN_SHIFT:
            // Shift modifier for fine control
            state->shift_active = pressed;
            return 0;
            
        case ZYNTHIAN_BTN_MENU:
            // Cycle to next page
            if (pressed) {
                int next_page = (state->current_page + 1) % 7;
                br_drum_zynthian_set_page(state, (zynthian_page_t)next_page);
            }
            return 0;
            
        case ZYNTHIAN_BTN_BACK:
            // Go to previous page
            if (pressed) {
                int prev_page = (state->current_page - 1 + 7) % 7;
                br_drum_zynthian_set_page(state, (zynthian_page_t)prev_page);
            }
            return 0;
            
        case ZYNTHIAN_BTN_CONFIRM:
            // Confirm selection (e.g., load preset)
            return pressed ? 3 : 0;
            
        case ZYNTHIAN_BTN_TAP:
            // Tap tempo
            return pressed ? 4 : 0;
            
        default:
            return 0;
    }
}

/**
 * Get parameter name
 */
const char* br_drum_zynthian_get_param_name(br_drum_param_t param_id) {
    if (param_id < 0 || param_id >= NUM_PARAMS) {
        return "Unknown";
    }
    return param_table[param_id].name;
}

/**
 * Get parameter value range
 */
bool br_drum_zynthian_get_param_range(br_drum_param_t param_id, 
                                      float* min, 
                                      float* max) {
    if (param_id < 0 || param_id >= NUM_PARAMS) {
        return false;
    }
    
    if (min) *min = param_table[param_id].min_value;
    if (max) *max = param_table[param_id].max_value;
    
    return true;
}

/**
 * Apply parameter value to engine
 * 
 * This is a placeholder implementation.
 * Actual implementation would call into the core engine API
 * to set synthesis parameters.
 */
void br_drum_zynthian_apply_parameter(void* engine, 
                                      br_drum_param_t param_id, 
                                      float value) {
    (void)engine;  // Suppress unused warning
    (void)param_id;
    (void)value;
    
    // TODO: Implement actual parameter application to core engine
    // This would require extending the core engine API to support
    // per-drum parameters, effects, and sequencer controls.
    // For now, this is a placeholder for future implementation.
}
