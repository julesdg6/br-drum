#!/usr/bin/env bash
# Backward-compatible wrapper for the central version metadata updater.

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION_FILE="$PROJECT_ROOT/VERSION"
CURRENT_VERSION="$(tr -d '[:space:]' < "$VERSION_FILE")"
IFS=. read -r major minor patch <<< "$CURRENT_VERSION"
NEXT_VERSION="${major}.${minor}.$((patch + 1))"

"$PROJECT_ROOT/tools/update_version.sh" "$NEXT_VERSION"
