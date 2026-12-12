#!/bin/bash
# Auto-increment version and update all references
# Called by CI on every merge to master

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
VERSION_FILE="$PROJECT_ROOT/VERSION"

# Read current version
if [ -f "$VERSION_FILE" ]; then
    CURRENT_VERSION=$(cat "$VERSION_FILE")
else
    CURRENT_VERSION="0.2.5"
fi

# Parse version (assume semantic versioning: MAJOR.MINOR.PATCH)
IFS='.' read -r MAJOR MINOR PATCH <<< "$CURRENT_VERSION"

# Auto-increment patch version
PATCH=$((PATCH + 1))
NEW_VERSION="$MAJOR.$MINOR.$PATCH"

echo "Current version: $CURRENT_VERSION"
echo "New version: $NEW_VERSION"

# Update VERSION file
echo "$NEW_VERSION" > "$VERSION_FILE"

# Get short commit hash
COMMIT_HASH=$(git rev-parse --short HEAD)
BUILD_VERSION="v${NEW_VERSION}-${COMMIT_HASH}"

echo "Build version: $BUILD_VERSION"

# Update emulator page
if [ -f "$PROJECT_ROOT/webapp/emulator/index.html" ]; then
    sed -i "s/const FIRMWARE_VERSION = '[^']*';/const FIRMWARE_VERSION = '${BUILD_VERSION}';/" \
        "$PROJECT_ROOT/webapp/emulator/index.html"
    echo "Updated webapp/emulator/index.html"
fi

# Update splash screen version in firmware
if [ -f "$PROJECT_ROOT/platforms/fm1/firmware/brdrum_fm1.c" ]; then
    # Replace the hardcoded version string with the build version
    sed -i "s/draw_text_box(80, 220, 80, \&FONT_S, \"v[^\"]*\", C_AMB, 1);/draw_text_box(80, 220, 80, \&FONT_S, \"${BUILD_VERSION}\", C_AMB, 1);/" \
        "$PROJECT_ROOT/platforms/fm1/firmware/brdrum_fm1.c"
    echo "Updated platforms/fm1/firmware/brdrum_fm1.c"
fi

echo "Version update complete: $BUILD_VERSION"