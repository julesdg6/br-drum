/**
 * Zynthian Engine Wrapper Implementation
 * 
 * Implements the BR-DRUM engine wrapper for Zynthian's JALV host environment.
 */

#include "zynthian_engine.h"
#include "../../core/engines/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

/**
 * Create Zynthian engine wrapper
 */
br_drum_zynthian_engine_t* br_drum_zynthian_engine_create(void) {
    br_drum_zynthian_engine_t* zengine = 
        (br_drum_zynthian_engine_t*)calloc(1, sizeof(br_drum_zynthian_engine_t));
    
    if (!zengine) {
        return NULL;
    }
    
    // Create core engine
    zengine->engine = br_drum_engine_create();
    if (!zengine->engine) {
        free(zengine);
        return NULL;
    }
    
    // Set profile for native platform (Zynthian on Raspberry Pi)
    br_drum_engine_set_profile((br_drum_engine_t*)zengine->engine, 
                               BR_DRUM_PROFILE_NATIVE);
    
    // Initialize defaults
    zengine->is_initialized = false;
    zengine->current_kit = 0;
    zengine->master_volume = 0.8f;
    zengine->operating_mode = 0;  // Default to Drum Module mode
    
    strncpy(zengine->preset_name, "Default", sizeof(zengine->preset_name) - 1);
    strncpy(zengine->kit_name, "Standard Kit", sizeof(zengine->kit_name) - 1);
    
    return zengine;
}

/**
 * Destroy Zynthian engine wrapper
 */
void br_drum_zynthian_engine_destroy(br_drum_zynthian_engine_t* engine) {
    if (!engine) {
        return;
    }
    
    if (engine->engine) {
        br_drum_engine_destroy((br_drum_engine_t*)engine->engine);
        engine->engine = NULL;
    }
    
    free(engine);
}

/**
 * Initialize engine for Zynthian operation
 */
int br_drum_zynthian_engine_init(br_drum_zynthian_engine_t* engine) {
    if (!engine || !engine->engine) {
        return -1;
    }
    
    // Reset engine state
    br_drum_engine_reset((br_drum_engine_t*)engine->engine);
    
    // Try to load default preset if it exists
    char default_preset_path[512];
    snprintf(default_preset_path, sizeof(default_preset_path),
             "%s/default.json", ZYNTHIAN_PRESET_DIR);
    
    struct stat st;
    if (stat(default_preset_path, &st) == 0) {
        // Default preset exists, try to load it
        br_drum_zynthian_load_preset(engine, "default");
    }
    
    engine->is_initialized = true;
    return 0;
}

/**
 * Set sample rate
 */
void br_drum_zynthian_set_sample_rate(br_drum_zynthian_engine_t* engine, 
                                      uint32_t sample_rate) {
    if (!engine || !engine->engine) {
        return;
    }
    
    ((br_drum_engine_t*)engine->engine)->sample_rate = sample_rate;
}

/**
 * Process audio block
 */
void br_drum_zynthian_process(br_drum_zynthian_engine_t* engine, 
                              float** outputs, 
                              int num_samples) {
    if (!engine || !engine->engine || !outputs) {
        return;
    }
    
    // Update master volume from wrapper state
    ((br_drum_engine_t*)engine->engine)->master_volume = 
        (int)(engine->master_volume * 32767.0f);
    
    // Process audio through core engine
    br_drum_engine_process((br_drum_engine_t*)engine->engine, outputs, num_samples);
}

/**
 * Trigger MIDI note
 */
void br_drum_zynthian_trigger_note(br_drum_zynthian_engine_t* engine, 
                                   int note, 
                                   float velocity) {
    if (!engine || !engine->engine) {
        return;
    }
    
    br_drum_trigger_note((br_drum_engine_t*)engine->engine, note, velocity);
}

/**
 * Set master volume
 */
void br_drum_zynthian_set_volume(br_drum_zynthian_engine_t* engine, float volume) {
    if (!engine) {
        return;
    }
    
    // Clamp to valid range
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    
    engine->master_volume = volume;
}

/**
 * Set operating mode
 */
void br_drum_zynthian_set_mode(br_drum_zynthian_engine_t* engine, int mode) {
    if (!engine) {
        return;
    }
    
    engine->operating_mode = (mode == 1) ? 1 : 0;
}

/**
 * Load preset by name
 * 
 * Preset files are JSON format in ZYNTHIAN_PRESET_DIR.
 * Format: {"kit": 0, "volume": 0.8, "mode": 0, ...}
 */
int br_drum_zynthian_load_preset(br_drum_zynthian_engine_t* engine, 
                                 const char* preset_name) {
    if (!engine || !preset_name) {
        return -1;
    }
    
    char preset_path[512];
    snprintf(preset_path, sizeof(preset_path),
             "%s/%s.json", ZYNTHIAN_PRESET_DIR, preset_name);
    
    FILE* fp = fopen(preset_path, "r");
    if (!fp) {
        return -2;  // Preset file not found
    }
    
    // Simple JSON parsing (basic key-value pairs)
    char buffer[1024];
    if (fgets(buffer, sizeof(buffer), fp)) {
        // Parse kit index
        char* kit_ptr = strstr(buffer, "\"kit\"");
        if (kit_ptr) {
            sscanf(kit_ptr, "\"kit\": %d", &engine->current_kit);
        }
        
        // Parse volume
        char* vol_ptr = strstr(buffer, "\"volume\"");
        if (vol_ptr) {
            float vol;
            sscanf(vol_ptr, "\"volume\": %f", &vol);
            engine->master_volume = vol;
        }
        
        // Parse mode
        char* mode_ptr = strstr(buffer, "\"mode\"");
        if (mode_ptr) {
            sscanf(mode_ptr, "\"mode\": %d", &engine->operating_mode);
        }
    }
    
    fclose(fp);
    
    // Update preset name
    strncpy(engine->preset_name, preset_name, sizeof(engine->preset_name) - 1);
    engine->preset_name[sizeof(engine->preset_name) - 1] = '\0';
    
    return 0;
}

/**
 * Save current state to preset
 */
int br_drum_zynthian_save_preset(br_drum_zynthian_engine_t* engine, 
                                 const char* preset_name) {
    if (!engine || !preset_name) {
        return -1;
    }
    
    // Ensure preset directory exists
    mkdir(ZYNTHIAN_PRESET_DIR, 0755);
    
    char preset_path[512];
    snprintf(preset_path, sizeof(preset_path),
             "%s/%s.json", ZYNTHIAN_PRESET_DIR, preset_name);
    
    FILE* fp = fopen(preset_path, "w");
    if (!fp) {
        return -2;  // Cannot create file
    }
    
    // Write JSON preset
    fprintf(fp, "{\n");
    fprintf(fp, "  \"kit\": %d,\n", engine->current_kit);
    fprintf(fp, "  \"volume\": %.3f,\n", engine->master_volume);
    fprintf(fp, "  \"mode\": %d,\n", engine->operating_mode);
    fprintf(fp, "  \"name\": \"%s\"\n", preset_name);
    fprintf(fp, "}\n");
    
    fclose(fp);
    
    // Update engine preset name
    strncpy(engine->preset_name, preset_name, sizeof(engine->preset_name) - 1);
    engine->preset_name[sizeof(engine->preset_name) - 1] = '\0';
    
    return 0;
}

/**
 * List available presets
 */
int br_drum_zynthian_list_presets(br_drum_zynthian_engine_t* engine, 
                                  const char*** presets, 
                                  int max_count) {
    (void)engine;  // Unused
    
    if (!presets || max_count <= 0) {
        return 0;
    }
    
    DIR* dir = opendir(ZYNTHIAN_PRESET_DIR);
    if (!dir) {
        return 0;
    }
    
    int count = 0;
    struct dirent* entry;
    
    while ((entry = readdir(dir)) != NULL && count < max_count) {
        // Look for .json files
        size_t len = strlen(entry->d_name);
        if (len > 5 && strcmp(entry->d_name + len - 5, ".json") == 0) {
            // Remove .json extension and add to list
            char* name = (char*)malloc(len - 4);  // -5 for ".json" +1 for null
            if (name) {
                strncpy(name, entry->d_name, len - 5);
                name[len - 5] = '\0';
                (*presets)[count++] = name;
            }
        }
    }
    
    closedir(dir);
    return count;
}

/**
 * Get current preset name
 */
const char* br_drum_zynthian_get_preset_name(br_drum_zynthian_engine_t* engine) {
    if (!engine) {
        return "Unknown";
    }
    return engine->preset_name;
}

/**
 * Set kit selection
 */
void br_drum_zynthian_set_kit(br_drum_zynthian_engine_t* engine, int kit_index) {
    if (!engine) {
        return;
    }
    
    // Clamp to valid range
    if (kit_index < 0) kit_index = 0;
    if (kit_index > 127) kit_index = 127;
    
    engine->current_kit = kit_index;
}

/**
 * Get current kit index
 */
int br_drum_zynthian_get_kit(br_drum_zynthian_engine_t* engine) {
    if (!engine) {
        return 0;
    }
    return engine->current_kit;
}

/**
 * Reset engine state
 */
void br_drum_zynthian_reset(br_drum_zynthian_engine_t* engine) {
    if (!engine || !engine->engine) {
        return;
    }
    
    br_drum_engine_reset((br_drum_engine_t*)engine->engine);
}

/**
 * Get engine information string
 */
const char* br_drum_zynthian_get_engine_info(void) {
    return "BR-DRUM Hybrid Drum Machine\n"
           "Cross-platform drum synthesis with classic emulation\n"
           "Optimized for Zynthian on Raspberry Pi";
}
