#!/bin/bash
# Test BR-DRUM FM-1 adapter in host mode (without hardware)
# 
# This compiles the adapter with Dinghy's host.c fake hardware and runs it,
# producing WAV audio output and PNG screen captures.
#
# Usage:
#   ./host_test.sh [script_file]
#
# Output:
#   build/host/brdrum.wav - Audio output
#   build/host/brdrum-*.png - Screen captures

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}BR-DRUM FM-1 Host Test${NC}"
echo "====================="

# Check for Dinghy repository
DINGHY_DIR="${DINGHY_DIR:-$HOME/dinghy}"

if [ ! -d "$DINGHY_DIR" ]; then
    echo -e "${RED}Error: Dinghy repository not found at $DINGHY_DIR${NC}"
    echo "Clone it with:"
    echo "  git clone https://github.com/zvenson/dinghy.git ~/dinghy"
    exit 1
fi

if [ ! -f "$DINGHY_DIR/tests/host.c" ]; then
    echo -e "${RED}Error: Dinghy tests/host.c not found${NC}"
    echo "Make sure you have the full Dinghy repository"
    exit 1
fi

echo -e "${GREEN}✓ Found Dinghy at $DINGHY_DIR${NC}"

# Create build directory
BUILD_DIR="$PROJECT_ROOT/build/host"
mkdir -p "$BUILD_DIR"

# Compile with host mode
echo ""
echo "Compiling BR-DRUM FM-1 adapter in host mode..."

cd "$DINGHY_DIR"

# Compile command (adapted from Dinghy's run_host.sh)
cc -O2 -Wall -Wno-unused-function \
   -DDINGHY_HOST \
   -DAPP_NAME=\"BR-DRUM\" \
   -DAPP_VER=\"0.1-dev\" \
   -I"$DINGHY_DIR/firmware/hal" \
   -I"$DINGHY_DIR/firmware/src" \
   -I"$DINGHY_DIR/firmware/gen" \
   -I"$PROJECT_ROOT/core/engines" \
   -I"$PROJECT_ROOT/platforms/fm1" \
   -o "$BUILD_DIR/brdrum" \
   "$SCRIPT_DIR/fm1_adapter.c" \
   "$PROJECT_ROOT/core/engines/engine.c" \
   "$PROJECT_ROOT/core/dsp/oscillator.c" \
   2>&1 | tee "$BUILD_DIR/compile.log"

if [ ! -f "$BUILD_DIR/brdrum" ]; then
    echo -e "${RED}Error: Compilation failed${NC}"
    echo "Check $BUILD_DIR/compile.log for details"
    exit 1
fi

echo -e "${GREEN}✓ Compilation successful${NC}"

# Run the host test
echo ""
echo "Running host test..."

SCRIPT_ARG="${1:-}"
if [ -n "$SCRIPT_ARG" ]; then
    echo "Using script: $SCRIPT_ARG"
    "$BUILD_DIR/brdrum" "$BUILD_DIR/brdrum" "$SCRIPT_ARG"
else
    echo "Using default script (built-in)"
    "$BUILD_DIR/brdrum" "$BUILD_DIR/brdrum"
fi

echo -e "${GREEN}✓ Host test complete${NC}"

# Convert PPM screens to PNG if PIL is available
if python3 -c 'import PIL' 2>/dev/null; then
    echo ""
    echo "Converting screen captures to PNG..."
    
    python3 << PYEOF
import sys
from pathlib import Path
try:
    from PIL import Image
    build_dir = Path("$BUILD_DIR")
    for p in sorted(build_dir.glob("brdrum-*.ppm")):
        try:
            img = Image.open(p)
            img = img.resize((480, 480), Image.NEAREST)
            png_path = p.with_suffix(".png")
            img.save(png_path)
            p.unlink()  # Remove PPM
            print(f"  Screen -> {png_path}")
        except Exception as e:
            print(f"  Warning: Could not convert {p}: {e}", file=sys.stderr)
except ImportError:
    print("  Install Pillow for PNG conversion: pip3 install Pillow", file=sys.stderr)
PYEOF
    
    echo -e "${GREEN}✓ Screen captures converted${NC}"
fi

echo ""
echo "Output files:"
ls -lh "$BUILD_DIR"/brdrum* 2>/dev/null || echo "  (no output files found)"

echo ""
echo -e "${GREEN}Host test complete!${NC}"
echo ""
echo "To analyze the results:"
echo "  - Listen to audio: aplay $BUILD_DIR/brdrum.wav"
echo "  - View screens:   eog $BUILD_DIR/brdrum-*.png"