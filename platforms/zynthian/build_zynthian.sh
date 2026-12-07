#!/bin/bash
#
# Build BR-DRUM Zynthian Integration Layer
#
# Compiles the Zynthian-specific integration components.
#

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")/.."

echo "========================================"
echo "BR-DRUM Zynthian Integration Build"
echo "========================================"
echo ""

# Check for core engine
CORE_DIR="$PROJECT_ROOT/core/engines"
if [ ! -f "$CORE_DIR/engine.h" ]; then
    echo -e "${RED}Error: Core engine not found${NC}"
    echo "Expected: $CORE_DIR/engine.h"
    exit 1
fi

# Create build directory
BUILD_DIR="$SCRIPT_DIR/build"
mkdir -p "$BUILD_DIR"

echo "Build directory: $BUILD_DIR"
echo ""

# Compile Zynthian integration library
echo "Compiling Zynthian integration library..."

CFLAGS="-Wall -Wextra -O2 -I$PROJECT_ROOT -I$SCRIPT_DIR"

# Compile each component
gcc $CFLAGS -c "$SCRIPT_DIR/zynthian_engine.c" -o "$BUILD_DIR/zynthian_engine.o"
echo -e "${GREEN}✓${NC} zynthian_engine.o"

gcc $CFLAGS -c "$SCRIPT_DIR/controller_mappings.c" -o "$BUILD_DIR/controller_mappings.o"
echo -e "${GREEN}✓${NC} controller_mappings.o"

gcc $CFLAGS -c "$SCRIPT_DIR/preset_manager.c" -o "$BUILD_DIR/preset_manager.o"
echo -e "${GREEN}✓${NC} preset_manager.o"

# Create static library
echo ""
echo "Creating static library..."
ar rcs "$BUILD_DIR/libbr_drum_zynthian.a" \
    "$BUILD_DIR/zynthian_engine.o" \
    "$BUILD_DIR/controller_mappings.o" \
    "$BUILD_DIR/preset_manager.o"
echo -e "${GREEN}✓${NC} libbr_drum_zynthian.a"

# Compile test suite
echo ""
echo "Compiling test suite..."
gcc $CFLAGS "$SCRIPT_DIR/test_zynthian_integration.c" \
    "$BUILD_DIR/zynthian_engine.o" \
    "$BUILD_DIR/controller_mappings.o" \
    "$BUILD_DIR/preset_manager.o" \
    "$PROJECT_ROOT/core/engines/engine.c" \
    -lm \
    -o "$BUILD_DIR/test_zynthian_integration"
echo -e "${GREEN}✓${NC} test_zynthian_integration"

echo ""
echo "========================================"
echo -e "${GREEN}Build complete!${NC}"
echo "========================================"
echo ""
echo "Artifacts:"
echo "  - $BUILD_DIR/libbr_drum_zynthian.a"
echo "  - $BUILD_DIR/test_zynthian_integration"
echo ""
echo "To run tests:"
echo "  $BUILD_DIR/test_zynthian_integration"
echo ""

# Run tests if requested
if [ "$1" = "--test" ] || [ "$1" = "-t" ]; then
    echo "Running tests..."
    echo ""
    "$BUILD_DIR/test_zynthian_integration"
    exit $?
fi
