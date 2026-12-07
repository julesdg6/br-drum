#!/bin/bash
#
# BR-DRUM Installation Script for Zynthian
# 
# Installs BR-DRUM LV2 plugin and presets on Zynthian system.
# Supports Raspberry Pi 3B+, 4B, and 5 (AArch64 and ARMv7).
#
# Usage: ./install-br-drum.sh [arch]
#   arch: Optional. 'aarch64' or 'armv7l'. Auto-detected if not specified.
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

# Script directory (where this script is located)
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
SOURCE_DIR="$(dirname "$SCRIPT_DIR")"

# Architecture detection
detect_arch() {
    local arch=$(uname -m)
    case $arch in
        aarch64)
            echo "aarch64"
            ;;
        armv7l)
            echo "armv7l"
            ;;
        *)
            echo "unknown"
            ;;
    esac
}

# Check if running on Zynthian
check_zynthian() {
    if [ ! -d "$ZYNTHIAN_PLUGIN_DIR" ]; then
        echo -e "${RED}Error: Zynthian plugin directory not found${NC}"
        echo "This script must be run on a Zynthian system."
        exit 1
    fi
}

# Check if LV2 bundle exists
check_lv2_bundle() {
    local arch=$1
    local bundle_dir="$SOURCE_DIR/../../build/platforms/lv2/br-drum.lv2"
    
    if [ ! -d "$bundle_dir" ]; then
        echo -e "${YELLOW}Warning: LV2 bundle not found at $bundle_dir${NC}"
        echo "Please build BR-DRUM first using CMake."
        exit 1
    fi
    
    echo "$bundle_dir"
}

# Install LV2 plugin
install_lv2_plugin() {
    local bundle_dir=$1
    
    echo "Installing LV2 plugin bundle..."
    
    # Create plugin directory if it doesn't exist
    mkdir -p "$ZYNTHIAN_PLUGIN_DIR"
    
    # Remove old installation if exists
    if [ -d "$ZYNTHIAN_PLUGIN_DIR/br-drum.lv2" ]; then
        echo -e "${YELLOW}Removing old BR-DRUM installation...${NC}"
        rm -rf "$ZYNTHIAN_PLUGIN_DIR/br-drum.lv2"
    fi
    
    # Copy new bundle
    cp -r "$bundle_dir" "$ZYNTHIAN_PLUGIN_DIR/"
    
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✓ LV2 plugin installed successfully${NC}"
    else
        echo -e "${RED}✗ Failed to install LV2 plugin${NC}"
        exit 1
    fi
}

# Install presets
install_presets() {
    echo "Installing presets..."
    
    # Create preset directories
    mkdir -p "$ZYNTHIAN_PRESET_DIR/factory"
    mkdir -p "$ZYNTHIAN_PRESET_DIR/user"
    
    # Copy factory presets if they exist
    local preset_source="$SOURCE_DIR/presets"
    if [ -d "$preset_source" ]; then
        cp -r "$preset_source"/*.json "$ZYNTHIAN_PRESET_DIR/factory/" 2>/dev/null || true
        echo -e "${GREEN}✓ Factory presets installed${NC}"
    else
        echo -e "${YELLOW}Warning: No factory presets found${NC}"
    fi
}

# Trigger LV2 reload
trigger_reload() {
    echo "Triggering LV2 plugin reload..."
    
    # Create stamp file to trigger reload
    touch "$ZYNTHIAN_CONFIG_DIR/lv2.stamp"
    
    echo -e "${GREEN}✓ LV2 reload triggered${NC}"
}

# Update engine registry (optional)
update_engine_registry() {
    echo "Note: BR-DRUM should be auto-detected by Zynthian."
    echo "To enable manually:"
    echo "  1. Open Zynthian web interface (http://zynthian.local)"
    echo "  2. Navigate to: Software -> LV2 plugins"
    echo "  3. Find 'BR-DRUM' and enable it"
    echo "  4. Save configuration"
}

# Main installation
main() {
    echo "========================================"
    echo "BR-DRUM Installation for Zynthian"
    echo "========================================"
    echo ""
    
    # Check if running on Zynthian
    check_zynthian
    
    # Detect architecture
    local arch=$1
    if [ -z "$arch" ]; then
        arch=$(detect_arch)
    fi
    
    echo "Detected architecture: $arch"
    
    if [ "$arch" = "unknown" ]; then
        echo -e "${RED}Error: Unsupported architecture${NC}"
        echo "BR-DRUM supports: aarch64 (Pi 5), armv7l (Pi 3/4)"
        exit 1
    fi
    
    # Check for LV2 bundle
    local bundle_dir=$(check_lv2_bundle "$arch")
    echo "Found LV2 bundle: $bundle_dir"
    
    # Install plugin
    install_lv2_plugin "$bundle_dir"
    
    # Install presets
    install_presets
    
    # Trigger reload
    trigger_reload
    
    # Update registry info
    update_engine_registry
    
    echo ""
    echo "========================================"
    echo -e "${GREEN}Installation complete!${NC}"
    echo "========================================"
    echo ""
    echo "Next steps:"
    echo "  1. Enable BR-DRUM via Zynthian web interface"
    echo "  2. Add BR-DRUM to a synth chain or FX chain"
    echo "  3. Configure MIDI input and audio output"
    echo "  4. Start making beats!"
    echo ""
}

# Run main function
main "$@"
