/**
 * Zynthian Controller Mappings Header
 * 
 * Maps Zynthian's hardware controls (encoders, touchscreen, buttons)
 * to BR-DRUM parameters and UI pages.
 */

#ifndef BR_DRUM_ZYNTHIAN_CONTROLLER_MAP_H
#define BR_DRUM_ZYNTHIAN_CONTROLLER_MAP_H

#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// Zynthian Hardware Control IDs
// ============================================================================

/**
 * Encoder IDs (context-sensitive rotary encoders)
 * 
 * Zynthian typically provides 4-8 rotary encoders.
 * These are mapped context-sensitively based on active UI page.
 */
typedef enum {
    ZYNTHIAN_ENC_SELECT = 0,    ///< Navigation / parameter select
    ZYNTHIAN_ENC_KNOB1 = 1,     ///< Primary parameter control
    ZYNTHIAN_ENC_KNOB2 = 2,     ///< Secondary parameter control
    ZYNTHIAN_ENC_KNOB3 = 3,     ///< Tertiary parameter control
    ZYNTHIAN_ENC_KNOB4 = 4,     ///< Quaternary parameter control
    ZYNTHIAN_ENC_PRESET = 5     ///< Preset navigation
} zynthian_encoder_t;

/**
 * Button IDs (transport and mode controls)
 */
typedef enum {
    ZYNTHIAN_BTN_PLAY = 0,      ///< Start/stop transport
    ZYNTHIAN_BTN_RECORD = 1,    ///< Record mode
    ZYNTHIAN_BTN_SHIFT = 2,     ///< Shift modifier for secondary functions
    ZYNTHIAN_BTN_MENU = 3,      ///< Menu navigation
    ZYNTHIAN_BTN_BACK = 4,      ///< Back/cancel
    ZYNTHIAN_BTN_CONFIRM = 5,   ///< Confirm/enter
    ZYNTHIAN_BTN_TAP = 6        ///< Tap tempo
} zynthian_button_t;

// ============================================================================
// BR-DRUM Parameter IDs
// ============================================================================

/**
 * Global parameters (accessible from any page)
 */
typedef enum {
    BR_PARAM_MASTER_VOLUME = 0,     ///< Master output volume
    BR_PARAM_TEMPO = 1,             ///< Tempo in BPM
    BR_PARAM_SWING = 2,             ///< Swing amount (0-100%)
    BR_PARAM_MODE = 3,              ///< Operating mode (0=module, 1=machine)
    BR_PARAM_KIT_SELECT = 4,        ///< Current kit index
    BR_PARAM_MIDI_CHANNEL = 5       ///< MIDI input channel (0=omni, 1-16)
} br_drum_param_t;

/**
 * Per-drum parameters (page-specific)
 * 
 * These parameters are accessed when editing individual drum voices.
 */
typedef enum {
    BR_PARAM_DRUM_VOLUME = 10,      ///< Individual drum volume
    BR_PARAM_DRUM_PAN = 11,         ///< Individual drum pan (-1 to +1)
    BR_PARAM_DRUM_TUNE = 12,        ///< Drum tuning frequency
    BR_PARAM_DRUM_DECAY = 13,       ///< Envelope decay time
    BR_PARAM_DRUM_TONE = 14,        ///< Tone/filter cutoff
    BR_PARAM_DRUM_ATTACK = 15,      ///< Envelope attack time
    BR_PARAM_DRUM_RELEASE = 16,     ///< Envelope release time
    BR_PARAM_DRUM_SEND_FX = 17      ///< FX send level
} br_drum_drum_param_t;

/**
 * Effects parameters
 */
typedef enum {
    BR_PARAM_FX_REVERB_MIX = 20,    ///< Reverb wet/dry mix
    BR_PARAM_FX_REVERB_DECAY = 21,  ///< Reverb decay time
    BR_PARAM_FX_DELAY_MIX = 22,     ///< Delay wet/dry mix
    BR_PARAM_FX_DELAY_TIME = 23,    ///< Delay time
    BR_PARAM_FX_COMP_THRESHOLD = 24, ///< Compressor threshold
    BR_PARAM_FX_COMP_RATIO = 25     ///< Compressor ratio
} br_drum_fx_param_t;

/**
 * Sequencer parameters (when in Drum Machine mode)
 */
typedef enum {
    BR_PARAM_SEQ_STEP_LENGTH = 30,  ///< Step length (1/16, 1/8, etc.)
    BR_PARAM_SEQ_PATTERN_LEN = 31,  ///< Pattern length in steps
    BR_PARAM_SEQ_QUANTIZE = 32,     ///< Quantization strength
    BR_PARAM_SEQ_HUMANIZE = 33      ///< Humanize amount
} br_drum_seq_param_t;

// ============================================================================
// UI Page Definitions
// ============================================================================

/**
 * UI pages for context-sensitive control mapping
 * 
 * Each page maps encoders to different parameter sets.
 * Touchscreen provides direct access to all parameters.
 */
typedef enum {
    ZYNTHIAN_PAGE_MAIN = 0,         ///< Main page: kit select, transport
    ZYNTHIAN_PAGE_MIXER = 1,        ///< Mixer: per-drum volumes, pan
    ZYNTHIAN_PAGE_DRUM_EDIT = 2,    ///< Drum editor: synthesis parameters
    ZYNTHIAN_PAGE_FX = 3,           ///< Effects: reverb, delay, compression
    ZYNTHIAN_PAGE_SEQUENCER = 4,    ///< Sequencer: pattern editing
    ZYNTHIAN_PAGE_PRESETS = 5,      ///< Preset browser
    ZYNTHIAN_PAGE_SETTINGS = 6      ///< Global settings
} zynthian_page_t;

// ============================================================================
// Controller Mapping State
// ============================================================================

/**
 * Encoder assignment for current page
 */
typedef struct {
    zynthian_page_t current_page;           ///< Currently active page
    br_drum_param_t enc_bindings[6];        ///< Encoder-to-parameter mappings
    int selected_drum;                      ///< Currently selected drum (0-15)
    bool shift_active;                      ///< Shift key state
} zynthian_controller_state_t;

// ============================================================================
// Function Prototypes
// ============================================================================

/**
 * Initialize controller mapping state
 * 
 * @param state Controller state to initialize
 */
void br_drum_zynthian_init_controllers(zynthian_controller_state_t* state);

/**
 * Set active UI page
 * 
 * Changes the page and updates encoder bindings.
 * 
 * @param state Controller state
 * @param page New page to activate
 */
void br_drum_zynthian_set_page(zynthian_controller_state_t* state, 
                                zynthian_page_t page);

/**
 * Get current page
 * 
 * @param state Controller state
 * @return Current active page
 */
zynthian_page_t br_drum_zynthian_get_page(const zynthian_controller_state_t* state);

/**
 * Map encoder input to parameter adjustment
 * 
 * Processes encoder rotation and returns parameter change.
 * 
 * @param state Controller state
 * @param encoder Encoder ID
 * @param delta Encoder delta (positive=CW, negative=CCW)
 * @param param_id Output: parameter being adjusted
 * @param value Output: new parameter value
 * @return true if parameter was updated
 */
bool br_drum_zynthian_process_encoder(zynthian_controller_state_t* state,
                                      zynthian_encoder_t encoder,
                                      int delta,
                                      br_drum_param_t* param_id,
                                      float* value);

/**
 * Map button press to action
 * 
 * Processes button press and returns action code.
 * 
 * @param state Controller state
 * @param button Button ID
 * @param pressed true if button pressed, false if released
 * @return Action code (0 = no action)
 */
int br_drum_zynthian_process_button(zynthian_controller_state_t* state,
                                    zynthian_button_t button,
                                    bool pressed);

/**
 * Get parameter name for UI display
 * 
 * @param param_id Parameter ID
 * @return Static string with parameter name
 */
const char* br_drum_zynthian_get_param_name(br_drum_param_t param_id);

/**
 * Get parameter value range
 * 
 * @param param_id Parameter ID
 * @param min Output: minimum value
 * @param max Output: maximum value
 * @return true if parameter has valid range
 */
bool br_drum_zynthian_get_param_range(br_drum_param_t param_id, 
                                      float* min, 
                                      float* max);

/**
 * Apply parameter value to engine
 * 
 * Sets the parameter value in the drum engine.
 * 
 * @param engine Engine handle (from zynthian_engine.h)
 * @param param_id Parameter to set
 * @param value New value
 */
void br_drum_zynthian_apply_parameter(void* engine, 
                                      br_drum_param_t param_id, 
                                      float value);

#endif // BR_DRUM_ZYNTHIAN_CONTROLLER_MAP_H
