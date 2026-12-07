/**
 * BR-DRUM LV2 Plugin
 * 
 * Main plugin implementation using shared core DSP engine.
 * Supports atom MIDI input, state persistence, and real-time safe audio processing.
 */

#include <lv2/core/lv2.h>
#include <lv2/atom/atom.h>
#include <lv2/atom/util.h>
#include <lv2/urid/urid.h>
#include <lv2/midi/midi.h>
#include <lv2/state/state.h>
#include <lv2/time/time.h>
#include <string.h>
#include <stdlib.h>

// Core engine interface
#include "engines/engine.h"

#define BR_DRUM_URI "http://br-drum.org/lv2/plugin"

// Port indices (must match manifest.ttl)
enum {
    MIDI_IN_PORT = 0,
    TRANSPORT_PORT = 1,
    OUT_L_PORT = 2,
    OUT_R_PORT = 3,
    MASTER_VOLUME_PORT = 4,
    MODE_PORT = 5,
    NUM_PORTS = 6
};

/**
 * Plugin instance state
 */
typedef struct {
    // Port pointers (set by connect_port)
    float* out_l;
    float* out_r;
    const LV2_Atom_Sequence* midi_in;
    const LV2_Atom_Sequence* transport;
    const float* master_volume;
    const float* mode;
    
    // Audio configuration
    uint32_t sample_rate;
    uint32_t max_block_length;
    
    // URID map for atom processing
    const LV2_URID_Map* urid_map;
    LV2_URID midi_event_urid;
    LV2_URID time_position_urid;
    
    // Core drum engine
    br_drum_engine_t* engine;
    
    // State interface (if available)
    const LV2_State_Interface* state_iface;
    LV2_State_Handle state_handle;
} BRDrumPlugin;

/**
 * Instantiate plugin instance
 */
static LV2_Handle
br_drum_instantiate(const LV2_Descriptor* descriptor,
                    double rate,
                    const char* bundle_path,
                    const LV2_Feature* const* features) {
    (void)descriptor;  // Unused
    (void)bundle_path;  // Unused
    
    BRDrumPlugin* plugin = (BRDrumPlugin*)calloc(1, sizeof(BRDrumPlugin));
    if (!plugin) {
        return NULL;
    }
    
    plugin->sample_rate = (uint32_t)rate;
    plugin->max_block_length = 2048;  // Default, will be updated by connect_port
    
    // Parse features
    for (int i = 0; features[i]; ++i) {
        const LV2_Feature* feature = features[i];
        
        if (strcmp(feature->URI, LV2_URID__map) == 0) {
            plugin->urid_map = (const LV2_URID_Map*)feature->data;
        } else if (strcmp(feature->URI, LV2_STATE__interface) == 0) {
            plugin->state_iface = (const LV2_State_Interface*)feature->data;
        }
    }
    
    // Map URIDs for atom processing
    if (plugin->urid_map) {
        plugin->midi_event_urid = plugin->urid_map->map(
            plugin->urid_map->handle, 
            LV2_MIDI__MidiEvent
        );
        plugin->time_position_urid = plugin->urid_map->map(
            plugin->urid_map->handle,
            LV2_TIME__Position
        );
    }
    
    // Create core drum engine
    plugin->engine = br_drum_engine_create();
    if (!plugin->engine) {
        free(plugin);
        return NULL;
    }
    
    // Set engine sample rate and profile
    br_drum_engine_set_profile(plugin->engine, BR_DRUM_PROFILE_NATIVE);
    
    return (LV2_Handle)plugin;
}

/**
 * Connect port to instance
 */
static void
br_drum_connect_port(LV2_Handle instance, uint32_t port, void* data_location) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    switch (port) {
        case MIDI_IN_PORT:
            plugin->midi_in = (const LV2_Atom_Sequence*)data_location;
            break;
        case TRANSPORT_PORT:
            plugin->transport = (const LV2_Atom_Sequence*)data_location;
            break;
        case OUT_L_PORT:
            plugin->out_l = (float*)data_location;
            break;
        case OUT_R_PORT:
            plugin->out_r = (float*)data_location;
            break;
        case MASTER_VOLUME_PORT:
            plugin->master_volume = (const float*)data_location;
            break;
        case MODE_PORT:
            plugin->mode = (const float*)data_location;
            break;
    }
}

/**
 * Process atom sequence for MIDI events
 */
static void
process_midi_events(BRDrumPlugin* plugin, const LV2_Atom_Sequence* sequence) {
    if (!sequence || !plugin->engine) {
        return;
    }
    
    // Iterate through atom sequence using LV2 utility macros
    LV2_ATOM_SEQUENCE_FOREACH(sequence, ev) {
        // Check if this is a MIDI event
        if (ev->body.type == plugin->midi_event_urid) {
            // Extract MIDI data from atom body
            const uint8_t* midi_data = (const uint8_t*)LV2_ATOM_BODY_CONST(&ev->body);
            
            // Parse MIDI message (assume 3-byte format: status, data1, data2)
            if (midi_data[0] & 0xF0) {  // Status byte check
                uint8_t status = midi_data[0] & 0xF0;
                uint8_t note = midi_data[1];
                uint8_t velocity = midi_data[2];
                
                // Handle Note On (0x90) with velocity > 0
                if (status == 0x90 && velocity > 0) {
                    float vel_float = velocity / 127.0f;
                    br_drum_trigger_note(plugin->engine, note, vel_float);
                }
            }
        }
    }
}

/**
 * Process atom sequence for transport events
 */
static void
process_transport_events(BRDrumPlugin* plugin, const LV2_Atom_Sequence* sequence) {
    (void)plugin;  // Suppress unused warning
    
    if (!sequence) {
        return;
    }
    
    // Iterate through atom sequence looking for time:Position
    LV2_ATOM_SEQUENCE_FOREACH(sequence, ev) {
        if (ev->body.type == plugin->time_position_urid) {
            // Extract time position data
            // For now, just acknowledge the transport update
            // Future: sync internal sequencer to host tempo
        }
    }
}

/**
 * Run audio callback
 * 
 * CONSTRAINTS: No dynamic allocation, no file I/O, no blocking operations
 */
static void
br_drum_run(LV2_Handle instance, uint32_t n_samples) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    if (!plugin->engine || !plugin->out_l || !plugin->out_r) {
        return;
    }
    
    // Process MIDI input events
    if (plugin->midi_in && plugin->midi_in->atom.size > 0) {
        process_midi_events(plugin, plugin->midi_in);
    }
    
    // Process transport events
    if (plugin->transport && plugin->transport->atom.size > 0) {
        process_transport_events(plugin, plugin->transport);
    }
    
    // Update master volume from control port
    if (plugin->master_volume) {
        float vol = *plugin->master_volume;
        int q15_volume = (int)(vol * 32767.0f);
        plugin->engine->master_volume = q15_volume;
    }
    
    // Generate audio using core engine
    float* outputs[2] = { plugin->out_l, plugin->out_r };
    br_drum_engine_process(plugin->engine, outputs, (int)n_samples);
}

/**
 * Activate plugin (start processing)
 */
static void
br_drum_activate(LV2_Handle instance) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    // Reset engine state for fresh start
    if (plugin->engine) {
        br_drum_engine_reset(plugin->engine);
    }
}

/**
 * Deactivate plugin (stop processing)
 */
static void
br_drum_deactivate(LV2_Handle instance) {
    (void)instance;  // Nothing to do for now
}

/**
 * Cleanup plugin instance
 */
static void
br_drum_cleanup(LV2_Handle instance) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    if (plugin->engine) {
        br_drum_engine_destroy(plugin->engine);
        plugin->engine = NULL;
    }
    
    free(plugin);
}

/**
 * State save callback
 */
static LV2_State_Status
br_drum_state_save(LV2_Handle instance,
                   LV2_State_Store_Function store,
                   LV2_State_Handle handle,
                   uint32_t flags,
                   const LV2_Feature* const* features) {
    (void)flags;
    (void)features;  // Unused
    
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    // Save master volume
    if (plugin->master_volume) {
        store(handle,
              1,  // Key for master_volume
              plugin->master_volume,
              sizeof(float),
              0,  // Type URI (0 = raw data)
              0);
    }
    
    // Save mode
    if (plugin->mode) {
        store(handle,
              2,  // Key for mode
              plugin->mode,
              sizeof(float),
              0,  // Type URI (0 = raw data)
              0);
    }
    
    return LV2_STATE_SUCCESS;
}

/**
 * State restore callback
 */
static LV2_State_Status
br_drum_state_restore(LV2_Handle instance,
                      LV2_State_Retrieve_Function retrieve,
                      LV2_State_Handle handle,
                      uint32_t flags,
                      const LV2_Feature* const* features) {
    (void)flags;
    (void)features;  // Unused
    
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    (void)plugin;  // Suppress unused warning
    
    size_t size;
    uint32_t type;
    uint32_t state_flags;
    
    // Restore master volume
    const float* vol = (const float*)retrieve(
        handle,
        1,  // Key for master_volume
        &size,
        &type,
        &state_flags
    );
    if (vol && size == sizeof(float)) {
        // Volume will be picked up from control port in next run()
    }
    
    // Restore mode
    const float* mode = (const float*)retrieve(
        handle,
        2,  // Key for mode
        &size,
        &type,
        &state_flags
    );
    if (mode && size == sizeof(float)) {
        // Mode restoration would update internal state
    }
    
    return LV2_STATE_SUCCESS;
}

/**
 * State interface
 */
static const LV2_State_Interface br_drum_state_interface = {
    .save = br_drum_state_save,
    .restore = br_drum_state_restore
};

/**
 * Get extension data (for state interface)
 */
static const void*
br_drum_extension_data(const char* uri) {
    if (strcmp(uri, LV2_STATE__interface) == 0) {
        return (const void*)&br_drum_state_interface;
    }
    return NULL;
}

/**
 * LV2 Descriptor
 */
static const LV2_Descriptor br_drum_descriptor = {
    BR_DRUM_URI,
    br_drum_instantiate,
    br_drum_connect_port,
    br_drum_activate,
    br_drum_run,
    br_drum_deactivate,
    br_drum_cleanup,
    br_drum_extension_data
};

/**
 * LV2 entry point
 */
LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index) {
    return (index == 0) ? &br_drum_descriptor : NULL;
}