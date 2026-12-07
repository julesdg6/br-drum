/**
 * Zynthian Integration - Compilation Check
 * 
 * Simple compilation test to verify headers and basic functionality.
 */

#include "zynthian_engine.h"
#include "controller_mappings.h"
#include "preset_manager.h"
#include <stdio.h>

int main(void) {
    printf("Zynthian Integration Layer - Compilation Check\n");
    printf("================================================\n\n");
    
    // Test engine creation (will fail without core engine, but that's OK for compile check)
    printf("Testing engine wrapper API...\n");
    br_drum_zynthian_engine_t* engine = NULL;  // Don't actually create - would need core engine
    
    // Test controller mappings
    printf("Testing controller mappings API...\n");
    zynthian_controller_state_t state;
    br_drum_zynthian_init_controllers(&state);
    printf("  - Controller state initialized\n");
    printf("  - Current page: %d\n", state.current_page);
    
    // Test preset manager
    printf("Testing preset manager API...\n");
    br_drum_preset_browser_t browser;
    br_drum_zynthian_init_preset_browser(&browser);
    printf("  - Preset browser initialized\n");
    printf("  - Preset count: %d\n", browser.preset_count);
    
    // Test parameter names
    printf("Testing parameter metadata...\n");
    const char* param_name = br_drum_zynthian_get_param_name(BR_PARAM_MASTER_VOLUME);
    printf("  - Master volume parameter: %s\n", param_name);
    
    float min_val, max_val;
    if (br_drum_zynthian_get_param_range(BR_PARAM_TEMPO, &min_val, &max_val)) {
        printf("  - Tempo range: %.1f - %.1f BPM\n", min_val, max_val);
    }
    
    printf("\n================================================\n");
    printf("Compilation check PASSED\n");
    printf("All APIs are accessible and headers are correct.\n");
    printf("================================================\n");
    
    return 0;
}
