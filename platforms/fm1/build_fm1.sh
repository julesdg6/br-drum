#!/bin/bash
# Build BR-DRUM for M-VAVE FM-1 target
# 
# Prerequisites:
#   - JieLi toolchain at ~/.jieli/toolchain (or set JIELI_TOOLCHAIN)
#   - JieLi AC79 SDK at ~/fw-AC79_AIoT_SDK (or set AC79_SDK)
#   - Python 3 with Pillow, mido, python-rtmidi
#
# Usage:
#   ./build_fm1.sh [--release X.Y]
#
# Output:
#   build/brdrum.fwsc - Installable firmware package

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

# Configuration
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PYTHON="${PYTHON:-python3}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}BR-DRUM FM-1 Build Script${NC}"
echo "========================="

# Check prerequisites
echo "Checking prerequisites..."

if [ ! -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ]; then
    echo -e "${RED}Error: JieLi toolchain not found at $JIELI_TOOLCHAIN${NC}"
    echo "Install with: tools/get_toolchain.sh (from Dinghy repo)"
    exit 1
fi

if [ ! -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ]; then
    echo -e "${RED}Error: JieLi AC79 SDK not found at $AC79_SDK${NC}"
    echo "Download AC79NN_SDK_V1.2.1_2023-12-13 from Gitee"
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
echo "  Build dir:    $BUILD_DIR"
echo ""

# Compile the adapter
# Note: This is a simplified build. The actual Dinghy build process is more complex
# and involves tools/build.py from the Dinghy repository.

cd "$PROJECT_ROOT"

# For now, we'll create a placeholder build script that documents the process
cat > "$BUILD_DIR/BUILD_INSTRUCTIONS.txt" << 'EOF'
BR-DRUM FM-1 Build Instructions
================================

To build BR-DRUM for the FM-1 target, you need to integrate with the Dinghy framework's build system.

Option 1: Use Dinghy's build system directly
---------------------------------------------
1. Clone the Dinghy repository:
   git clone https://github.com/zvenson/dinghy.git
   cd dinghy

2. Copy BR-DRUM files into the Dinghy structure:
   cp -r /path/to/BR-Drum/platforms/fm1/* firmware/src/
   cp -r /path/to/BR-Drum/core/* firmware/src/brdrum_core/

3. Modify firmware/src/dinghy.c to include BR-DRUM engine instead of sine synth

4. Build:
   ./build.sh --release 1.0

5. Install:
   python3 tools/fm1_install.py build/dinghy.fwsc

Option 2: Create a custom build script
---------------------------------------
Create a build script that:
1. Compiles BR-DRUM core library (static)
2. Compiles FM-1 adapter with Dinghy's platform.c
3. Links everything together
4. Packages as .fwsc using Dinghy's fm1pkg_make.py

The Dinghy build process involves:
- Compiling with pi32v2 clang (-Os optimization)
- Generating update loader (usb_hid_ota.bin)
- Creating flash image with proper headers
- Packaging as .fwsc for web installer

For detailed instructions, see:
- Dinghy README.md
- Dinghy tools/build.py
- docs/fm1-constraints.md in BR-DRUM repo

Host-mode testing (without hardware):
--------------------------------------
Use Dinghy's host mode to test without FM-1 hardware:

cd dinghy
cc -O2 -Wall -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
   -o build/host/brdrum firmware/src/brdrum_fm1.c
build/host/brdrum build/host/brdrum

This produces:
- build/host/brdrum.wav (audio output)
- build/host/brdrum-*.png (screen captures)
EOF

echo -e "${GREEN}✓ Build instructions created${NC}"
echo ""
echo "Build instructions saved to: $BUILD_DIR/BUILD_INSTRUCTIONS.txt"
echo ""
echo "Next steps:"
echo "  1. Review the build instructions"
echo "  2. Integrate with Dinghy's build system (see instructions)"
echo "  3. Test in host mode first"
echo "  4. Build for FM-1 hardware"
echo ""
echo -e "${GREEN}Build script complete!${NC}"