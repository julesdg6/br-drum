#!/bin/bash
# Build BR-DRUM for M-VAVE FM-1 using the Dinghy framework
#
# Prerequisites:
#   - JieLi toolchain at ~/.jieli/toolchain (or set JIELI_TOOLCHAIN)
#   - JieLi AC79 SDK at ~/fw-AC79_AIoT_SDK (or set AC79_SDK)
#   - Python 3 with Pillow
#   - Dinghy framework cloned (git clone https://github.com/zvenson/dinghy.git ~/dinghy)
#
# Usage:
#   ./build_firmware.sh [--release X.Y]
#
# Output:
#   build/brdrum.fwsc - Installable firmware package

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
DINGHY="${DINGHY:-$HOME/dinghy}"

# Configuration
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PYTHON="${PYTHON:-python3}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}BR-DRUM FM-1 Firmware Build${NC}"
echo "==============================="

# Check prerequisites
echo "Checking prerequisites..."

if [ ! -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ]; then
    echo -e "${RED}Error: JieLi toolchain not found at $JIELI_TOOLCHAIN${NC}"
    echo "Install with: cd ~/dinghy && ./tools/get_toolchain.sh"
    exit 1
fi

if [ ! -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ]; then
    echo -e "${RED}Error: JieLi AC79 SDK not found at $AC79_SDK${NC}"
    echo "Download AC79NN_SDK_V1.2.1_2023-12-13 from Gitee"
    exit 1
fi

if [ ! -d "$DINGHY" ]; then
    echo -e "${RED}Error: Dinghy framework not found at $DINGHY${NC}"
    echo "Clone with: git clone https://github.com/zvenson/dinghy.git ~/dinghy"
    exit 1
fi

if ! command -v $PYTHON &> /dev/null; then
    echo -e "${RED}Error: Python 3 not found${NC}"
    exit 1
fi

if ! $PYTHON -c 'import PIL' 2>/dev/null; then
    echo -e "${YELLOW}Warning: Pillow not installed. Install with: pip3 install Pillow${NC}"
fi

echo -e "${GREEN}✓ Prerequisites OK${NC}"

# Parse arguments
RELEASE_ARG=""
if [ "$1" == "--release" ] && [ -n "$2" ]; then
    RELEASE_ARG="--release $2"
    echo "Building release version: $2"
fi

# Create build directory
BUILD_DIR="$PROJECT_ROOT/build/fm1"
mkdir -p "$BUILD_DIR"

echo ""
echo "Building BR-DRUM for FM-1..."
echo "  Project root: $PROJECT_ROOT"
echo "  Dinghy:       $DINGHY"
echo "  Build dir:    $BUILD_DIR"
echo ""

# Validate includes before building
echo "Validating source files..."
if ! "$PYTHON" "$SCRIPT_DIR/validate_includes.py" "$PROJECT_ROOT/platforms/fm1/firmware"; then
    echo -e "${RED}Error: Source file validation failed${NC}"
    exit 1
fi
echo -e "${GREEN}✓ Source validation passed${NC}"

# Copy BR-DRUM files into Dinghy structure
echo "Preparing Dinghy build tree..."
cd "$DINGHY"

# Backup original dinghy.c if it exists
if [ -f firmware/src/dinghy.c ] && [ ! -f firmware/src/dinghy_backup.c ]; then
    cp firmware/src/dinghy.c firmware/src/dinghy_backup.c
fi

# Copy all BR-DRUM source files using wildcards
cp "$PROJECT_ROOT/platforms/fm1/firmware/"*.h firmware/src/
cp "$PROJECT_ROOT/platforms/fm1/firmware/"*.c firmware/src/

# platform.c lives in Dinghy itself — ensure it's available (it may have been
# removed from the BR-DRUM tree where it existed only as a convenience symlink)
if [ ! -f firmware/src/platform.c ] && [ -f "$DINGHY/firmware/src/platform.c" ]; then
    cp "$DINGHY/firmware/src/platform.c" firmware/src/
fi

# Update build.py to compile brdrum_fm1.c instead of dinghy.c
if grep -q "brdrum_fm1.c" tools/build.py; then
    echo "build.py already configured for BR-DRUM"
else
    echo "Configuring build.py for BR-DRUM..."
    # Change the source file from dinghy.c to brdrum_fm1.c
    sed -i 's|FW / "src" / "dinghy.c"|FW / "src" / "brdrum_fm1.c"|g' tools/build.py
    sed -i 's|"dinghy.elf"|"brdrum.elf"|g' tools/build.py
    sed -i 's|"dinghy.bin"|"brdrum.bin"|g' tools/build.py
    sed -i 's|"dinghy.dis"|"brdrum.dis"|g' tools/build.py
    sed -i 's|OUT / "dinghy.o"|OUT / "brdrum.o"|g' tools/build.py
    
    # Update product identity (FM-1_990 -> FM-1_980 for BR-DRUM)
    sed -i 's|PRODUCT = "FM-1_990"|PRODUCT = "FM-1_980"|' tools/build.py
    sed -i 's|SCREEN_NAME = "DINGHY"|SCREEN_NAME = "BR-DRUM"|' tools/build.py
    sed -i 's|SCREEN_COLOUR = 0xB47F|SCREEN_COLOUR = 0x07E0|' tools/build.py  # Green
    
    # Update package name
    sed -i 's|name = f"dinghy{suffix}.fwsc"|name = f"brdrum{suffix}.fwsc"|g' tools/build.py
    sed -i 's|name = f"dinghy-{a.release}{suffix}.fwsc"|name = f"brdrum-{a.release}{suffix}.fwsc"|g' tools/build.py
fi

# Build
echo ""
echo "Running Dinghy build..."
if [ -n "$RELEASE_ARG" ]; then
    ./build.sh $RELEASE_ARG
else
    ./build.sh
fi

# Copy outputs to BR-DRUM build directory
echo ""
echo "Copying build outputs..."
cp build/brdrum.bin "$BUILD_DIR/" 2>/dev/null || true
cp build/brdrum.fwsc "$BUILD_DIR/" 2>/dev/null || cp build/dinghy.fwsc "$BUILD_DIR/brdrum.fwsc" 2>/dev/null || true
cp build/brdrum.dis "$BUILD_DIR/" 2>/dev/null || true
cp build/loader/ota.bin "$BUILD_DIR/" 2>/dev/null || true

echo -e "${GREEN}✓ Build complete!${NC}"
echo ""
echo "Outputs:"
ls -lh "$BUILD_DIR"/*.bin "$BUILD_DIR"/*.fwsc "$BUILD_DIR"/*.dis 2>/dev/null || echo "  (check $BUILD_DIR)"

# Auto-update emulator firmware and version
if [ -d "$PROJECT_ROOT/webapp/emulator" ]; then
    echo ""
    echo "Updating web emulator..."
    cp "$BUILD_DIR/brdrum.fwsc" "$PROJECT_ROOT/webapp/emulator/brdrum.fwsc"
    
    echo -e "${GREEN}✓ Emulator firmware updated${NC}"
fi

echo ""
echo "Next steps:"
echo "  1. Test in host mode: cd $DINGHY && tests/run_host.sh"
echo "  2. Install to FM-1: python3 tools/fm1_install.py build/brdrum.fwsc"
echo "  3. Or use the web installer at https://julesdg6.github.io/br-drum/webapp/installer/"
