/**
 * Zynthian Preset Manager Header
 * 
 * Manages BR-DRUM presets, kits, and user data for Zynthian environment.
 * Handles preset loading, saving, listing, and factory preset management.
 */

#ifndef BR_DRUM_ZYNTHIAN_PRESET_MANAGER_H
#define BR_DRUM_ZYNTHIAN_PRESET_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

// Maximum preset name length
#define BR_ZYNTHIAN_MAX_PRESET_NAME 64

// Maximum number of presets in browser
#define BR_ZYNTHIAN_MAX_PRESETS 256

// Maximum number of kits per preset
#define BR_ZYNTHIAN_MAX_KITS 128

/**
 * Preset metadata structure
 * 
 * Contains information about a preset file without loading it fully.
 */
typedef struct {
    char name[BR_ZYNTHIAN_MAX_PRESET_NAME];     ///< Preset name
    char path[512];                              ///< Full path to preset file
    char kit_name[BR_ZYNTHIAN_MAX_PRESET_NAME]; ///< Kit name within preset
    int kit_index;                               ///< Kit index (0-127)
    bool is_factory;                             ///< Factory or user preset
    int file_size;                               ///< File size in bytes
    uint32_t modified_time;                      ///< Last modification timestamp
} br_drum_preset_info_t;

/**
 * Preset browser state
 * 
 * Maintains state for browsing and selecting presets.
 */
typedef struct {
    br_drum_preset_info_t presets[BR_ZYNTHIAN_MAX_PRESETS]; ///< Preset list
    int preset_count;                                    ///< Number of presets loaded
    int selected_index;                                 ///< Currently selected preset
    char filter_string[BR_ZYNTHIAN_MAX_PRESET_NAME];    ///< Search filter
    bool show_factory_only;                             ///< Filter: factory only
    bool show_user_only;                               ///< Filter: user only
} br_drum_preset_browser_t;

// ============================================================================
// Preset Directory Functions
// ============================================================================

/**
 * Scan preset directory and load preset information
 * 
 * Scans both factory and user preset directories and populates
 * the preset browser with available presets.
 * 
 * @param browser Preset browser to populate
 * @return Number of presets found
 */
int br_drum_zynthian_scan_presets(br_drum_preset_browser_t* browser);

/**
 * Get preset at index
 * 
 * @param browser Preset browser
 * @param index Preset index
 * @return Preset info, or NULL if index out of range
 */
const br_drum_preset_info_t* br_drum_zynthian_get_preset(
    const br_drum_preset_browser_t* browser, 
    int index);

/**
 * Select preset by index
 * 
 * @param browser Preset browser
 * @param index Preset index to select
 * @return 0 on success, -1 if invalid index
 */
int br_drum_zynthian_select_preset(br_drum_preset_browser_t* browser, int index);

/**
 * Get currently selected preset
 * 
 * @param browser Preset browser
 * @return Selected preset info, or NULL if none selected
 */
const br_drum_preset_info_t* br_drum_zynthian_get_selected_preset(
    const br_drum_preset_browser_t* browser);

/**
 * Filter presets by name
 * 
 * Updates the preset list to show only presets matching the filter.
 * 
 * @param browser Preset browser
 * @param filter Filter string (case-insensitive substring match)
 * @return Number of presets matching filter
 */
int br_drum_zynthian_filter_presets(br_drum_preset_browser_t* browser, 
                                    const char* filter);

/**
 * Set filter to show factory presets only
 * 
 * @param browser Preset browser
 */
void br_drum_zynthian_filter_factory(br_drum_preset_browser_t* browser);

/**
 * Set filter to show user presets only
 * 
 * @param browser Preset browser
 */
void br_drum_zynthian_filter_user(br_drum_preset_browser_t* browser);

/**
 * Clear all filters
 * 
 * @param browser Preset browser
 */
void br_drum_zynthian_clear_filters(br_drum_preset_browser_t* browser);

// ============================================================================
// Preset Loading/Saving Functions
// ============================================================================

/**
 * Load preset from file
 * 
 * Loads a complete preset from a JSON file.
 * 
 * @param preset_path Full path to preset file
 * @param engine Engine to apply preset to (from zynthian_engine.h)
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_load_preset_file(const char* preset_path, void* engine);

/**
 * Save preset to file
 * 
 * Saves current engine state to a preset file.
 * 
 * @param preset_path Full path to preset file
 * @param engine Engine to save (from zynthian_engine.h)
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_save_preset_file(const char* preset_path, void* engine);

/**
 * Delete preset file
 * 
 * Removes a user preset file.
 * Factory presets cannot be deleted.
 * 
 * @param preset_path Full path to preset file
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_delete_preset(const char* preset_path);

/**
 * Rename preset
 * 
 * Renames a user preset file.
 * 
 * @param old_path Current preset path
 * @param new_name New preset name (without path)
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_rename_preset(const char* old_path, const char* new_name);

// ============================================================================
// Factory Preset Management
// ============================================================================

/**
 * Install factory preset
 * 
 * Copies a factory preset to the user preset directory.
 * Useful for creating editable copies of factory presets.
 * 
 * @param factory_path Source factory preset path
 * @param user_name Name for user copy
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_install_factory_preset(const char* factory_path, 
                                           const char* user_name);

/**
 * List factory presets
 * 
 * @param presets Output array of factory preset info
 * @param max_count Maximum number to return
 * @return Number of factory presets found
 */
int br_drum_zynthian_list_factory_presets(br_drum_preset_info_t* presets, 
                                         int max_count);

// ============================================================================
// Kit Management
// ============================================================================

/**
 * List kits in preset
 * 
 * Enumerates all drum kits contained in a preset file.
 * 
 * @param preset_path Preset file path
 * @param kits Output array of kit names
 * @param max_count Maximum number of kits to return
 * @return Number of kits found
 */
int br_drum_zynthian_list_kits(const char* preset_path, 
                               const char*** kits, 
                               int max_count);

/**
 * Load specific kit from preset
 * 
 * Loads a specific drum kit from a multi-kit preset.
 * 
 * @param preset_path Preset file path
 * @param kit_index Kit index to load (0-based)
 * @param engine Engine to apply kit to
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_load_kit(const char* preset_path, 
                              int kit_index, 
                              void* engine);

/**
 * Save current kit to preset
 * 
 * Saves the current kit configuration to a preset file.
 * 
 * @param preset_path Preset file path
 * @param engine Engine containing current kit
 * @return 0 on success, negative on error
 */
int br_drum_zynthian_save_kit(const char* preset_path, void* engine);

// ============================================================================
// Utility Functions
// ============================================================================

/**
 * Initialize preset browser
 * 
 * @param browser Browser to initialize
 */
void br_drum_zynthian_init_preset_browser(br_drum_preset_browser_t* browser);

/**
 * Free preset browser resources
 * 
 * @param browser Browser to free
 */
void br_drum_zynthian_free_preset_browser(br_drum_preset_browser_t* browser);

/**
 * Get preset directory path
 * 
 * @param factory true for factory directory, false for user directory
 * @return Static string with directory path
 */
const char* br_drum_zynthian_get_preset_dir(bool factory);

/**
 * Check if preset file exists
 * 
 * @param preset_path Preset file path
 * @return true if file exists, false otherwise
 */
bool br_drum_zynthian_preset_exists(const char* preset_path);

/**
 * Validate preset file
 * 
 * Checks if preset file is valid and can be loaded.
 * 
 * @param preset_path Preset file path
 * @return true if valid, false otherwise
 */
bool br_drum_zynthian_validate_preset(const char* preset_path);

#endif // BR_DRUM_ZYNTHIAN_PRESET_MANAGER_H
