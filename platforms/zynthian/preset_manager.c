/**
 * Zynthian Preset Manager Implementation
 * 
 * Implements preset management for BR-DRUM on Zynthian.
 */

#include "preset_manager.h"
#include "zynthian_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

// Factory preset directory (read-only, shipped with plugin)
#define FACTORY_PRESET_DIR ZYNTHIAN_DATA_DIR "/presets/lv2/br-drum/factory"

// User preset directory (writable, user-created presets)
#define USER_PRESET_DIR ZYNTHIAN_DATA_DIR "/presets/lv2/br-drum/user"

/**
 * Initialize preset browser
 */
void br_drum_zynthian_init_preset_browser(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return;
    }
    
    memset(browser, 0, sizeof(*browser));
    browser->preset_count = 0;
    browser->selected_index = -1;
    browser->show_factory_only = false;
    browser->show_user_only = false;
    browser->filter_string[0] = '\0';
}

/**
 * Free preset browser resources
 */
void br_drum_zynthian_free_preset_browser(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return;
    }
    
    // Note: Preset info structures are statically allocated,
    // so no dynamic memory to free here.
    // This function is a placeholder for future dynamic allocation.
}

/**
 * Get preset directory path
 */
const char* br_drum_zynthian_get_preset_dir(bool factory) {
    return factory ? FACTORY_PRESET_DIR : USER_PRESET_DIR;
}

/**
 * Check if preset file exists
 */
bool br_drum_zynthian_preset_exists(const char* preset_path) {
    if (!preset_path) {
        return false;
    }
    
    struct stat st;
    return (stat(preset_path, &st) == 0);
}

/**
 * Validate preset file
 * 
 * Basic validation: checks if file exists and has .json extension.
 * Full validation would parse JSON and check required fields.
 */
bool br_drum_zynthian_validate_preset(const char* preset_path) {
    if (!preset_path) {
        return false;
    }
    
    // Check file exists
    if (!br_drum_zynthian_preset_exists(preset_path)) {
        return false;
    }
    
    // Check extension
    size_t len = strlen(preset_path);
    if (len < 6 || strcmp(preset_path + len - 5, ".json") != 0) {
        return false;
    }
    
    // TODO: Add JSON validation in future
    // For now, assume .json files are valid
    
    return true;
}

/**
 * Scan preset directory and load preset information
 */
int br_drum_zynthian_scan_presets(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return 0;
    }
    
    browser->preset_count = 0;
    
    // Scan factory presets
    DIR* factory_dir = opendir(FACTORY_PRESET_DIR);
    if (factory_dir) {
        struct dirent* entry;
        while ((entry = readdir(factory_dir)) != NULL) {
            size_t len = strlen(entry->d_name);
            
            // Look for .json files
            if (len > 5 && strcmp(entry->d_name + len - 5, ".json") == 0) {
                if (browser->preset_count < BR_ZYNTHIAN_MAX_PRESETS) {
                    br_drum_preset_info_t* info = 
                        &browser->presets[browser->preset_count];
                    
                    // Remove .json extension for name
                    strncpy(info->name, entry->d_name, len - 5);
                    info->name[len - 5] = '\0';
                    
                    // Build full path
                    snprintf(info->path, sizeof(info->path),
                             "%s/%s", FACTORY_PRESET_DIR, entry->d_name);
                    
                    strncpy(info->kit_name, "Standard Kit", 
                            sizeof(info->kit_name) - 1);
                    info->kit_index = 0;
                    info->is_factory = true;
                    
                    // Get file info
                    struct stat st;
                    if (stat(info->path, &st) == 0) {
                        info->file_size = st.st_size;
                        info->modified_time = st.st_mtime;
                    }
                    
                    browser->preset_count++;
                }
            }
        }
        closedir(factory_dir);
    }
    
    // Scan user presets
    DIR* user_dir = opendir(USER_PRESET_DIR);
    if (user_dir) {
        struct dirent* entry;
        while ((entry = readdir(user_dir)) != NULL) {
            size_t len = strlen(entry->d_name);
            
            // Look for .json files
            if (len > 5 && strcmp(entry->d_name + len - 5, ".json") == 0) {
                if (browser->preset_count < BR_ZYNTHIAN_MAX_PRESETS) {
                    br_drum_preset_info_t* info = 
                        &browser->presets[browser->preset_count];
                    
                    // Remove .json extension for name
                    strncpy(info->name, entry->d_name, len - 5);
                    info->name[len - 5] = '\0';
                    
                    // Build full path
                    snprintf(info->path, sizeof(info->path),
                             "%s/%s", USER_PRESET_DIR, entry->d_name);
                    
                    strncpy(info->kit_name, "Standard Kit", 
                            sizeof(info->kit_name) - 1);
                    info->kit_index = 0;
                    info->is_factory = false;
                    
                    // Get file info
                    struct stat st;
                    if (stat(info->path, &st) == 0) {
                        info->file_size = st.st_size;
                        info->modified_time = st.st_mtime;
                    }
                    
                    browser->preset_count++;
                }
            }
        }
        closedir(user_dir);
    }
    
    return browser->preset_count;
}

/**
 * Get preset at index
 */
const br_drum_preset_info_t* br_drum_zynthian_get_preset(
    const br_drum_preset_browser_t* browser, 
    int index) {
    
    if (!browser || index < 0 || index >= browser->preset_count) {
        return NULL;
    }
    
    return &browser->presets[index];
}

/**
 * Select preset by index
 */
int br_drum_zynthian_select_preset(br_drum_preset_browser_t* browser, int index) {
    if (!browser || index < 0 || index >= browser->preset_count) {
        return -1;
    }
    
    browser->selected_index = index;
    return 0;
}

/**
 * Get currently selected preset
 */
const br_drum_preset_info_t* br_drum_zynthian_get_selected_preset(
    const br_drum_preset_browser_t* browser) {
    
    if (!browser || browser->selected_index < 0 || 
        browser->selected_index >= browser->preset_count) {
        return NULL;
    }
    
    return &browser->presets[browser->selected_index];
}

/**
 * Filter presets by name
 */
int br_drum_zynthian_filter_presets(br_drum_preset_browser_t* browser, 
                                    const char* filter) {
    if (!browser || !filter) {
        return 0;
    }
    
    // For simplicity, this implementation just stores the filter string.
    // A full implementation would rebuild the preset list with filtered entries.
    // This is a placeholder for future implementation.
    
    strncpy(browser->filter_string, filter, 
            sizeof(browser->filter_string) - 1);
    browser->filter_string[sizeof(browser->filter_string) - 1] = '\0';
    
    // TODO: Implement actual filtering
    // For now, return current count
    return browser->preset_count;
}

/**
 * Set filter to show factory presets only
 */
void br_drum_zynthian_filter_factory(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return;
    }
    
    browser->show_factory_only = true;
    browser->show_user_only = false;
    
    // TODO: Implement actual filtering
}

/**
 * Set filter to show user presets only
 */
void br_drum_zynthian_filter_user(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return;
    }
    
    browser->show_factory_only = false;
    browser->show_user_only = true;
    
    // TODO: Implement actual filtering
}

/**
 * Clear all filters
 */
void br_drum_zynthian_clear_filters(br_drum_preset_browser_t* browser) {
    if (!browser) {
        return;
    }
    
    browser->show_factory_only = false;
    browser->show_user_only = false;
    browser->filter_string[0] = '\0';
    
    // TODO: Rescan to show all presets
}

/**
 * Load preset from file
 * 
 * Basic JSON parsing for preset data.
 * Format: {"kit": 0, "volume": 0.8, "mode": 0, ...}
 */
int br_drum_zynthian_load_preset_file(const char* preset_path, void* engine) {
    if (!preset_path || !engine) {
        return -1;
    }
    
    if (!br_drum_zynthian_validate_preset(preset_path)) {
        return -2;
    }
    
    FILE* fp = fopen(preset_path, "r");
    if (!fp) {
        return -3;
    }
    
    // Read entire file
    char buffer[4096];
    size_t bytes_read = fread(buffer, 1, sizeof(buffer) - 1, fp);
    fclose(fp);
    
    if (bytes_read == 0) {
        return -4;  // Empty file
    }
    
    buffer[bytes_read] = '\0';
    
    // Parse JSON (basic key-value extraction)
    // Note: This is a simplified parser. A production implementation
    // should use a proper JSON library like cJSON or jansson.
    
    br_drum_zynthian_engine_t* zengine = (br_drum_zynthian_engine_t*)engine;
    
    // Extract kit index
    char* kit_ptr = strstr(buffer, "\"kit\"");
    if (kit_ptr) {
        int kit = 0;
        sscanf(kit_ptr, "\"kit\": %d", &kit);
        br_drum_zynthian_set_kit(zengine, kit);
    }
    
    // Extract volume
    char* vol_ptr = strstr(buffer, "\"volume\"");
    if (vol_ptr) {
        float vol = 0.8f;
        sscanf(vol_ptr, "\"volume\": %f", &vol);
        br_drum_zynthian_set_volume(zengine, vol);
    }
    
    // Extract mode
    char* mode_ptr = strstr(buffer, "\"mode\"");
    if (mode_ptr) {
        int mode = 0;
        sscanf(mode_ptr, "\"mode\": %d", &mode);
        br_drum_zynthian_set_mode(zengine, mode);
    }
    
    return 0;
}

/**
 * Save preset to file
 */
int br_drum_zynthian_save_preset_file(const char* preset_path, void* engine) {
    if (!preset_path || !engine) {
        return -1;
    }
    
    br_drum_zynthian_engine_t* zengine = (br_drum_zynthian_engine_t*)engine;
    
    FILE* fp = fopen(preset_path, "w");
    if (!fp) {
        return -2;
    }
    
    // Write JSON preset
    fprintf(fp, "{\n");
    fprintf(fp, "  \"kit\": %d,\n", br_drum_zynthian_get_kit(zengine));
    fprintf(fp, "  \"mode\": %d,\n", zengine->operating_mode);
    fprintf(fp, "  \"name\": \"%s\"\n", zengine->preset_name);
    fprintf(fp, "}\n");
    
    fclose(fp);
    
    return 0;
}

/**
 * Delete preset file
 */
int br_drum_zynthian_delete_preset(const char* preset_path) {
    if (!preset_path) {
        return -1;
    }
    
    // Check if this is a factory preset (cannot be deleted)
    if (strncmp(preset_path, FACTORY_PRESET_DIR, 
                strlen(FACTORY_PRESET_DIR)) == 0) {
        return -2;  // Cannot delete factory presets
    }
    
    if (!br_drum_zynthian_preset_exists(preset_path)) {
        return -3;  // File doesn't exist
    }
    
    if (unlink(preset_path) != 0) {
        return -4;  // Delete failed
    }
    
    return 0;
}

/**
 * Rename preset
 */
int br_drum_zynthian_rename_preset(const char* old_path, const char* new_name) {
    if (!old_path || !new_name) {
        return -1;
    }
    
    // Extract directory from old path
    char dir_path[512];
    strncpy(dir_path, old_path, sizeof(dir_path) - 1);
    char* last_slash = strrchr(dir_path, '/');
    if (last_slash) {
        *(last_slash + 1) = '\0';
    } else {
        strcpy(dir_path, "./");
    }
    
    // Build new path
    char new_path[512];
    snprintf(new_path, sizeof(new_path), "%s%s.json", dir_path, new_name);
    
    // Check if new path already exists
    if (br_drum_zynthian_preset_exists(new_path)) {
        return -2;  // New name already exists
    }
    
    // Rename file
    if (rename(old_path, new_path) != 0) {
        return -3;  // Rename failed
    }
    
    return 0;
}

/**
 * Install factory preset
 */
int br_drum_zynthian_install_factory_preset(const char* factory_path, 
                                           const char* user_name) {
    if (!factory_path || !user_name) {
        return -1;
    }
    
    // Check if source exists
    if (!br_drum_zynthian_preset_exists(factory_path)) {
        return -2;
    }
    
    // Build user preset path
    char user_path[512];
    snprintf(user_path, sizeof(user_path), "%s/%s.json", 
             USER_PRESET_DIR, user_name);
    
    // Check if user preset already exists
    if (br_drum_zynthian_preset_exists(user_path)) {
        return -3;  // User preset already exists
    }
    
    // Copy file
    FILE* src = fopen(factory_path, "r");
    if (!src) {
        return -4;
    }
    
    FILE* dst = fopen(user_path, "w");
    if (!dst) {
        fclose(src);
        return -5;
    }
    
    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes, dst);
    }
    
    fclose(src);
    fclose(dst);
    
    return 0;
}

/**
 * List factory presets
 */
int br_drum_zynthian_list_factory_presets(br_drum_preset_info_t* presets, 
                                         int max_count) {
    if (!presets || max_count <= 0) {
        return 0;
    }
    
    int count = 0;
    DIR* dir = opendir(FACTORY_PRESET_DIR);
    if (!dir) {
        return 0;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && count < max_count) {
        size_t len = strlen(entry->d_name);
        
        if (len > 5 && strcmp(entry->d_name + len - 5, ".json") == 0) {
            br_drum_preset_info_t* info = &presets[count];
            
            strncpy(info->name, entry->d_name, len - 5);
            info->name[len - 5] = '\0';
            
            snprintf(info->path, sizeof(info->path),
                     "%s/%s", FACTORY_PRESET_DIR, entry->d_name);
            
            strncpy(info->kit_name, "Standard Kit", 
                    sizeof(info->kit_name) - 1);
            info->kit_index = 0;
            info->is_factory = true;
            
            struct stat st;
            if (stat(info->path, &st) == 0) {
                info->file_size = st.st_size;
                info->modified_time = st.st_mtime;
            }
            
            count++;
        }
    }
    
    closedir(dir);
    return count;
}

/**
 * List kits in preset
 * 
 * Placeholder implementation.
 * Multi-kit presets would require a more complex JSON structure.
 */
int br_drum_zynthian_list_kits(const char* preset_path, 
                               const char*** kits, 
                               int max_count) {
    (void)preset_path;
    (void)kits;
    (void)max_count;
    
    // TODO: Implement multi-kit preset support
    // For now, return single kit
    return 0;
}

/**
 * Load specific kit from preset
 */
int br_drum_zynthian_load_kit(const char* preset_path, 
                              int kit_index, 
                              void* engine) {
    (void)preset_path;
    (void)kit_index;
    (void)engine;
    
    // TODO: Implement multi-kit preset support
    return -1;  // Not implemented
}

/**
 * Save current kit to preset
 */
int br_drum_zynthian_save_kit(const char* preset_path, void* engine) {
    return br_drum_zynthian_save_preset_file(preset_path, engine);
}
