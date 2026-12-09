#!/bin/bash
# Auto-update firmware version in emulator page from git tags/commits
# Usage: ./update_version.sh [path-to-index.html]

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
INDEX_HTML="${1:-$SCRIPT_DIR/index.html}"

cd "$REPO_ROOT"

# Get version from git: prefer tags, fall back to commit count
if git describe --tags --abbrev=0 >/dev/null 2>&1; then
    # Use full git describe output (e.g., v0.2.2-11-g37e456b) for precise tracking
    VERSION=$(git describe --tags)
else
    # No tags: use v0.<commit-count> as fallback
    COMMIT_COUNT=$(git rev-list --count HEAD)
    VERSION="v0.${COMMIT_COUNT}"
fi

# Extract just the tag part for display (e.g., v0.2.2 from v0.2.2-11-g37e456b)
TAG_ONLY=$(echo "$VERSION" | sed 's/-.*//')
SHORT_HASH=$(git rev-parse --short HEAD)
FULL_VERSION="${TAG_ONLY}-${SHORT_HASH}"

echo "Updating version to: $FULL_VERSION"

# Update the FIRMWARE_VERSION constant in index.html
if [[ "$OSTYPE" == "darwin"* ]]; then
    # macOS sed
    sed -i '' "s/const FIRMWARE_VERSION = '[^']*';/const FIRMWARE_VERSION = '${FULL_VERSION}';/" "$INDEX_HTML"
else
    # Linux sed
    sed -i "s/const FIRMWARE_VERSION = '[^']*';/const FIRMWARE_VERSION = '${FULL_VERSION}';/" "$INDEX_HTML"
fi

echo "Updated $INDEX_HTML"
grep "FIRMWARE_VERSION" "$INDEX_HTML" | head -1