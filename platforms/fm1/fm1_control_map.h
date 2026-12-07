/**
 * FM-1 Control Mapping Definitions
 * 
 * Maps FM-1 hardware controls to BR-DRUM parameters.
 */

#ifndef BR_DRUM_FM1_CONTROL_MAP_H
#define BR_DRUM_FM1_CONTROL_MAP_H

#include <stdint.h>

// ============================================================================
// Button IDs (from Dinghy platform.c)
// ============================================================================

enum {
    BTN_OCT_DOWN = 0,   // Octave down
    BTN_OCT_UP = 1,     // Octave up
    BTN_FX = 2,         // Effects page
    BTN_SEL = 3,        // Select / cycle
    BTN_ENV = 4,        // Envelope controls
    BTN_LFO = 5,        // LFO controls
    BTN_EDIT = 6,       // Edit parameters
    BTN_GLO = 7,        // Global settings
    BTN_HOME = 8,       // Home / main page
    BTN_SAVE = 9,       // Save preset
    BTN_ARP = 10,       // Arpeggiator
    BTN_SEQ = 11,       // Sequencer mode
    BTN_PLAY = 12,      // Play / stop
    BTN_REC = 13        // Record
};

// ============================================================================
// Encoder IDs (from Dinghy platform.c)
// ============================================================================

enum {
    ENC_SELECT = 0,     // Navigation / select
    ENC_ALGORITHM = 1,  // Algorithm selection
    ENC_KNOB1 = 2,      // Parameter knob 1
    ENC_KNOB2 = 3,      // Parameter knob 2
    ENC_KNOB3 = 4,      // Parameter knob 3
    ENC_KNOB4 = 5,      // Parameter knob 4
    ENC_PRESETS = 6     // Preset selection
};

// ============================================================================
// Key to Drum Note Mapping
// ============================================================================

/**
 * GM Drum Kit Note Assignments
 * 
 * The FM-1 has 27 keys (F3 to G5). We map these to General MIDI drum notes.
 * Standard GM drum kit uses notes 35-81.
 * 
 * Key layout (27 keys, F3-G5):
 *   Key 0  (F3)  -> Note 36 (Bass Drum 1)
 *   Key 1  (F#3) -> Note 37 (Side Stick)
 *   Key 2  (G3)  -> Note 38 (Acoustic Snare)
 *   ...
 *   Key 26 (G5)  -> Note 81 (High Timbale)
 */

#define GM_DRUM_BASE_NOTE 36      // Bass Drum 1
#define GM_DRUM_MAX_NOTE 81       // High Timbale
#define FM1_NUM_KEYS 27           // Number of keys on FM-1

/**
 * Convert key index (0-26) to MIDI drum note
 * 
 * @param key_idx Key index (0 = F3, 26 = G5)
 * @param octave_shift Octave shift (-2 to +2)
 * @return MIDI note number (clamped to 35-81)
 */
static inline int fm1_key_to_note(int key_idx, int octave_shift)
{
    int note = GM_DRUM_BASE_NOTE + key_idx + (octave_shift * 12);
    
    // Clamp to valid GM drum range
    if (note < 35) note = 35;
    if (note > GM_DRUM_MAX_NOTE) note = GM_DRUM_MAX_NOTE;
    
    return note;
}

/**
 * Get drum name for a MIDI note (for display)
 * 
 * @param note MIDI note number (35-81)
 * @return Pointer to static string with drum name
 */
static inline const char* fm1_drum_name(int note)
{
    static const char *names[] = {
        [35] = "Acoustic Bass",
        [36] = "Bass Drum 1",
        [37] = "Side Stick",
        [38] = "Acoustic Snare",
        [39] = "Hand Clap",
        [40] = "Electric Snare",
        [41] = "Low Floor Tom",
        [42] = "Closed Hi-Hat",
        [43] = "High Floor Tom",
        [44] = "Pedal Hi-Hat",
        [45] = "Low Tom",
        [46] = "Open Hi-Hat",
        [47] = "Low-Mid Tom",
        [48] = "Hi-Mid Tom",
        [49] = "Crash Cymbal 1",
        [50] = "High Tom",
        [51] = "Ride Cymbal 1",
        [52] = "Chinese Cymbal",
        [53] = "Ride Bell",
        [54] = "Tambourine",
        [55] = "Splash Cymbal",
        [56] = "Cowbell",
        [57] = "Crash Cymbal 2",
        [58] = "Vibraslap",
        [59] = "Ride Cymbal 2",
        [60] = "High Bongo",
        [61] = "Low Bongo",
        [62] = "Mute Hi Conga",
        [63] = "Open Hi Conga",
        [64] = "Low Conga",
        [65] = "High Timbale",
        [66] = "Low Timbale",
        [67] = "High Agogo",
        [68] = "Low Agogo",
        [69] = "Cabasa",
        [70] = "Maracas",
        [71] = "Short Whistle",
        [72] = "Long Whistle",
        [73] = "Short Guiro",
        [74] = "Long Guiro",
        [75] = "Claves",
        [76] = "Hi Wood Block",
        [77] = "Low Wood Block",
        [78] = "Mute Cuica",
        [79] = "Open Cuica",
        [80] = "Mute Triangle",
        [81] = "Open Triangle"
    };
    
    if (note >= 35 && note <= 81 && names[note]) {
        return names[note];
    }
    return "Unknown";
}

// ============================================================================
// Parameter Mappings
// ============================================================================

/**
 * Encoder parameter assignments
 * 
 * These can be customized per-page or per-mode.
 */
enum {
    PARAM_MASTER_VOLUME = 0,     // ENC_KNOB1: Master volume
    PARAM_DECAY_TIME = 1,        // ENC_KNOB2: Decay time
    PARAM_TONE = 2,              // ENC_KNOB3: Tone / filter
    PARAM_MIX = 3,               // ENC_KNOB4: Mix level
    PARAM_TEMPO = 4,             // ENC_ALGORITHM: Tempo (when in sequencer mode)
    PARAM_SWING = 5              // ENC_SELECT: Swing amount
};

/**
 * MIDI CC mappings for external control
 */
#define FM1_MIDI_CC_VOLUME 7     // Master volume
#define FM1_MIDI_CC_BALANCE 8    // Balance
#define FM1_MIDI_CC_pan 10       // Pan
#define FM1_MIDI_CC_EXPRESSION 11 // Expression
#define FM1_MIDI_CC_REVERB 91    // Reverb send
#define FM1_MIDI_CC_CHORUS 93    // Chorus send

#endif // BR_DRUM_FM1_CONTROL_MAP_H