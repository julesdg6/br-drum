#!/bin/bash
# BR-DRUM Release Package Builder
# Creates complete release artifacts for GitHub Releases

set -e

VERSION="${1:-v0.1.0}"
BUILD_TYPE="Release"
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RELEASE_DIR="$PROJECT_ROOT/release"

echo "=========================================="
echo "BR-DRUM Release Package Builder"
echo "=========================================="
echo "Version: $VERSION"
echo "Project: $PROJECT_ROOT"
echo "Output:  $RELEASE_DIR"
echo ""

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Function to print status
print_status() {
    echo -e "${GREEN}✓${NC} $1"
}

print_error() {
    echo -e "${RED}✗${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}⚠${NC} $1"
}

# Step 1: Verify build exists
echo "Step 1: Verifying build artifacts..."
cd "$PROJECT_ROOT"

if [ ! -f "build/bin/br-standalone" ]; then
    print_error "Standalone binary not found. Building..."
    mkdir -p build && cd build
    cmake .. -DCMAKE_BUILD_TYPE=$BUILD_TYPE
    make -j$(nproc)
    cd "$PROJECT_ROOT"
fi

if [ ! -f "platforms/lv2/br-drum.lv2/br-drum.so" ]; then
    print_error "LV2 plugin not found. Building..."
    cd platforms/lv2
    make
    cd "$PROJECT_ROOT"
fi

print_status "Build artifacts verified"

# Step 2: Create release directory structure
echo ""
echo "Step 2: Creating release directory structure..."
rm -rf "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64"
mkdir -p "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64"/{bin,lv2,assets/kits,assets/samples,docs}

print_status "Directory structure created"

# Step 3: Copy binaries
echo ""
echo "Step 3: Copying binaries..."
cp build/bin/br-standalone "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/bin/"
chmod +x "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/bin/br-standalone"

print_status "Standalone utility copied"

# Step 4: Copy LV2 plugin
echo ""
echo "Step 4: Copying LV2 plugin..."
cp -r platforms/lv2/br-drum.lv2 "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/lv2/"

print_status "LV2 plugin copied"

# Step 5: Copy assets
echo ""
echo "Step 5: Copying assets..."
cp -r assets/kits/* "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/assets/kits/" 2>/dev/null || true
cp -r assets/samples/* "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/assets/samples/" 2>/dev/null || true

print_status "Assets copied"

# Step 6: Copy documentation
echo ""
echo "Step 6: Copying documentation..."
cp docs/INSTALLATION.md "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/docs/" 2>/dev/null || true
cp docs/QUICKSTART.md "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/docs/" 2>/dev/null || true
cp docs/SAMPLE_LICENSES.md "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/docs/" 2>/dev/null || true
cp README.md "$RELEASE_DIR/br-drum-$VERSION-linux-x86_64/" 2>/dev/null || true

print_status "Documentation copied"

# Step 7: Create checksums
echo ""
echo "Step 7: Creating checksums..."
cd "$RELEASE_DIR"
find "br-drum-$VERSION-linux-x86_64" -type f -exec sha256sum {} \; > "br-drum-$VERSION-linux-x86_64-checksums.txt"

print_status "Checksums created"

# Step 8: Create tarball
echo ""
echo "Step 8: Creating tarball..."
tar -czf "br-drum-$VERSION-linux-x86_64.tar.gz" "br-drum-$VERSION-linux-x86_64"

print_status "Tarball created: br-drum-$VERSION-linux-x86_64.tar.gz"

# Step 9: Create zip
echo ""
echo "Step 9: Creating zip archive..."
zip -qr "br-drum-$VERSION-linux-x86_64.zip" "br-drum-$VERSION-linux-x86_64"

print_status "Zip created: br-drum-$VERSION-linux-x86_64.zip"

# Step 10: Create source archive
echo ""
echo "Step 10: Creating source archive..."
cd "$PROJECT_ROOT"
git archive --format=tar.gz --prefix="br-drum-$VERSION/" -o "$RELEASE_DIR/br-drum-$VERSION-source.tar.gz" HEAD
git archive --format=zip --prefix="br-drum-$VERSION/" -o "$RELEASE_DIR/br-drum-$VERSION-source.zip" HEAD

print_status "Source archives created"

# Step 11: Generate release notes
echo ""
echo "Step 11: Generating release notes..."
cat > "$RELEASE_DIR/RELEASE_NOTES_$VERSION.md" << EOF
# BR-DRUM $VERSION Release Notes

**Release Date:** $(date +%Y-%m-%d)  
**Platform Support:** Linux x86-64 (LV2 plugin + standalone utility)  
**License:** Open source (see LICENSE file)

## Overview

BR-DRUM is an open-source, cross-platform, synthesis-first hybrid drum machine. This release provides the core DSP engine and platform implementations for Linux.

## What's Included

### LV2 Plugin (Linux x86-64)
- Native LV2 instrument plugin
- Compatible with major DAWs (Ardour, Qtractor, Renoise, etc.)
- MIDI input support (Atom-based)
- Stereo audio output
- Host tempo synchronization
- Multiple independent instances
- Real-time safe processing

### Standalone Utility
- Command-line drum machine renderer
- WAV file generation from kit definitions
- Pattern rendering support
- Batch processing capability
- Testing and benchmarking tool

### Assets
- **TR-808 Basic Kit**: Classic 808 drum emulation (synthetic engine)
- **Acoustic Basic Kit**: Sample-based acoustic drum kit
- Sample format support for PCM playback

## Installation

### LV2 Plugin
\`\`\`bash
# Extract archive
tar -xzf br-drum-$VERSION-linux-x86_64.tar.gz

# Install to user directory
mkdir -p ~/.lv2
cp -r br-drum-$VERSION-linux-x86_64/lv2/br-drum.lv2 ~/.lv2/
\`\`\`

### Standalone Utility
\`\`\`bash
# Extract archive
tar -xzf br-drum-$VERSION-linux-x86_64.tar.gz

# Make executable
chmod +x br-drum-$VERSION-linux-x86_64/bin/br-standalone

# Test
./br-drum-$VERSION-linux-x86_64/bin/br-standalone --render test.wav
\`\`\`

## Building from Source

\`\`\`bash
git clone https://github.com/julesdg6/br-drum.git
cd br-drum
git checkout $VERSION

mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j\$(nproc)
\`\`\`

**Requirements:**
- CMake 3.16+
- C11-compatible compiler (GCC, Clang)
- LV2 development headers (for plugin builds)

## Known Limitations

- FM-1 firmware not included in this release (coming soon)
- Acoustic samples are synthesized placeholders (replace with CC0 recordings)
- Zynthian integration requires manual setup

## Checksums

All files include SHA256 checksums for verification:
\`\`\`bash
sha256sum -c br-drum-$VERSION-linux-x86_64-checksums.txt
\`\`\`

## Documentation

- **Installation Guide:** docs/INSTALLATION.md
- **Quick Start:** docs/QUICKSTART.md
- **Sample Licenses:** docs/SAMPLE_LICENSES.md

## Future Releases

- FM-1 embedded firmware with web installer
- Additional acoustic drum kits (CC0/public domain)
- Zynthian native integration packages
- Pattern sequencing and algorithmic rhythm generation
- GUI for parameter editing

## Support

- **Issues:** https://github.com/julesdg6/br-drum/issues
- **Documentation:** See docs/ directory
- **License:** Open source (see LICENSE file)

---

**Repository:** https://github.com/julesdg6/br-drum  
**Version:** $VERSION
EOF

print_status "Release notes generated"

# Step 12: Summary
echo ""
echo "=========================================="
echo "Release Package Complete!"
echo "=========================================="
echo ""
echo "Created artifacts:"
ls -lh "$RELEASE_DIR"/br-drum-$VERSION* | awk '{print "  " $9 " (" $5 ")"}'
echo ""
echo "Next steps:"
echo "  1. Review release notes: RELEASE_NOTES_$VERSION.md"
echo "  2. Test artifacts locally"
echo "  3. Create GitHub release with these files"
echo "  4. Tag repository: git tag $VERSION && git push --tags"
echo ""