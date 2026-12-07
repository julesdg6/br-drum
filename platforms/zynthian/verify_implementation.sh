#!/bin/bash
#
# Verify Zynthian Integration Implementation
#
# Checks that all required files are present and properly structured.
#

set -e

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

echo "========================================"
echo "Zynthian Integration Verification"
echo "========================================"
echo ""

# Check for required files
REQUIRED_FILES=(
    "zynthian_engine.h"
    "zynthian_engine.c"
    "controller_mappings.h"
    "controller_mappings.c"
    "preset_manager.h"
    "preset_manager.c"
    "CMakeLists.txt"
    "README.md"
    "installation_scripts/install-br-drum.sh"
    "installation_scripts/uninstall-br-drum.sh"
)

echo "Checking required files..."
ALL_PRESENT=true
for file in "${REQUIRED_FILES[@]}"; do
    if [ -f "$SCRIPT_DIR/$file" ]; then
        echo -e "  ${GREEN}✓${NC} $file"
    else
        echo -e "  ${RED}✗${NC} $file (MISSING)"
        ALL_PRESENT=false
    fi
done

echo ""

# Check installation scripts are executable
echo "Checking script permissions..."
for script in "$SCRIPT_DIR"/installation_scripts/*.sh; do
    if [ -x "$script" ]; then
        echo -e "  ${GREEN}✓${NC} $(basename $script) is executable"
    else
        echo -e "  ${YELLOW}⚠${NC} $(basename $script) is not executable"
    fi
done

echo ""

# Count lines of code
echo "Code Statistics:"
if command -v wc &> /dev/null; then
    HEADER_LINES=$(wc -l "$SCRIPT_DIR"/*.h 2>/dev/null | tail -1 | awk '{print $1}')
    SOURCE_LINES=$(wc -l "$SCRIPT_DIR"/*.c 2>/dev/null | tail -1 | awk '{print $1}')
    SCRIPT_LINES=$(wc -l "$SCRIPT_DIR"/installation_scripts/*.sh 2>/dev/null | tail -1 | awk '{print $1}')
    
    echo "  Header files: ${HEADER_LINES:-0} lines"
    echo "  Source files: ${SOURCE_LINES:-0} lines"
    echo "  Scripts: ${SCRIPT_LINES:-0} lines"
fi

echo ""

# Check for key APIs
echo "Checking key APIs..."
if grep -q "br_drum_zynthian_engine_create" "$SCRIPT_DIR/zynthian_engine.h"; then
    echo -e "  ${GREEN}✓${NC} Engine creation API"
fi

if grep -q "br_drum_zynthian_process" "$SCRIPT_DIR/zynthian_engine.h"; then
    echo -e "  ${GREEN}✓${NC} Audio processing API"
fi

if grep -q "br_drum_zynthian_init_controllers" "$SCRIPT_DIR/controller_mappings.h"; then
    echo -e "  ${GREEN}✓${NC} Controller mapping API"
fi

if grep -q "br_drum_zynthian_scan_presets" "$SCRIPT_DIR/preset_manager.h"; then
    echo -e "  ${GREEN}✓${NC} Preset management API"
fi

echo ""

# Check documentation
echo "Checking documentation..."
if [ -f "$SCRIPT_DIR/README.md" ]; then
    README_SIZE=$(wc -c < "$SCRIPT_DIR/README.md")
    echo -e "  ${GREEN}✓${NC} README.md (${README_SIZE} bytes)"
fi

if [ -f "$SCRIPT_DIR/IMPLEMENTATION_SUMMARY.md" ]; then
    SUMMARY_SIZE=$(wc -c < "$SCRIPT_DIR/IMPLEMENTATION_SUMMARY.md")
    echo -e "  ${GREEN}✓${NC} IMPLEMENTATION_SUMMARY.md (${SUMMARY_SIZE} bytes)"
fi

echo ""

# Final status
if [ "$ALL_PRESENT" = true ]; then
    echo "========================================"
    echo -e "${GREEN}Verification PASSED${NC}"
    echo "========================================"
    echo ""
    echo "All required components are present."
    echo "Ready for integration testing on Zynthian hardware."
    exit 0
else
    echo "========================================"
    echo -e "${RED}Verification FAILED${NC}"
    echo "========================================"
    echo ""
    echo "Some required files are missing."
    exit 1
fi
