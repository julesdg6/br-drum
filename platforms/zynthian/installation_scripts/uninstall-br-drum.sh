#!/bin/bash
#
# BR-DRUM Uninstallation Script for Zynthian
#
# Removes BR-DRUM LV2 plugin and presets from Zynthian system.
#
# Usage: ./uninstall-br-drum.sh [--keep-presets]
#   --keep-presets: Preserve user presets (default: remove all)
#

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Zynthian directories
ZYNTHIAN_PLUGIN_DIR="/zynthian/zynthian-plugins/lv2"
ZYNTHIAN_PRESET_DIR="/zynthian/zynthian-data/presets/lv2/br-drum"
ZYNTHIAN_CONFIG_DIR="/zynthian/config"

# Parse arguments
KEEP_PRESETS=false
for arg in "$@"; do
    case $arg in
        --keep-presets)
            KEEP_PRESETS=true
            shift
            ;;
    esac
done

# Check if BR-DRUM is installed
check_installed() {
    if [ ! -d "$ZYNTHIAN_PLUGIN_DIR/br-drum.lv2" ]; then
        echo -e "${YELLOW}BR-DRUM is not currently installed.${NC}"
        exit 0
    fi
}

# Remove LV2 plugin
remove_lv2_plugin() {
    echo "Removing LV2 plugin bundle..."
    
    if [ -d "$ZYNTHIAN_PLUGIN_DIR/br-drum.lv2" ]; then
        rm -rf "$ZYNTHIAN_PLUGIN_DIR/br-drum.lv2"
        echo -e "${GREEN}✓ LV2 plugin removed${NC}"
    else
        echo -e "${YELLOW}LV2 plugin not found (already removed?)${NC}"
    fi
}

# Remove presets
remove_presets() {
    if [ "$KEEP_PRESETS" = true ]; then
        echo "Preserving user presets (--keep-presets specified)"
        return
    fi
    
    echo "Removing presets..."
    
    if [ -d "$ZYNTHIAN_PRESET_DIR" ]; then
        # Ask for confirmation if user presets exist
        if [ -d "$ZYNTHIAN_PRESET_DIR/user" ] && [ -n "$(ls -A $ZYNTHIAN_PRESET_DIR/user 2>/dev/null)" ]; then
            echo -e "${YELLOW}Warning: User presets exist in $ZYNTHIAN_PRESET_DIR/user${NC}"
            echo "Use --keep-presets to preserve them, or they will be deleted."
        fi
        
        rm -rf "$ZYNTHIAN_PRESET_DIR"
        echo -e "${GREEN}✓ Presets removed${NC}"
    else
        echo -e "${YELLOW}No presets found${NC}"
    fi
}

# Trigger LV2 reload
trigger_reload() {
    echo "Triggering LV2 plugin reload..."
    
    # Create stamp file to trigger reload
    touch "$ZYNTHIAN_CONFIG_DIR/lv2.stamp"
    
    echo -e "${GREEN}✓ LV2 reload triggered${NC}"
}

# Main uninstallation
main() {
    echo "========================================"
    echo "BR-DRUM Uninstallation for Zynthian"
    echo "========================================"
    echo ""
    
    # Check if installed
    check_installed
    
    # Remove plugin
    remove_lv2_plugin
    
    # Remove presets
    remove_presets
    
    # Trigger reload
    trigger_reload
    
    echo ""
    echo "========================================"
    echo -e "${GREEN}Uninstallation complete!${NC}"
    echo "========================================"
    echo ""
    echo "BR-DRUM has been removed from your Zynthian system."
    echo ""
}

# Run main function
main "$@"
