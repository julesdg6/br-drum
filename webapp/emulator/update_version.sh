#!/usr/bin/env bash
# Backward-compatible wrapper for the central version metadata updater.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

"$REPO_ROOT/tools/update_version.sh" "$(tr -d '[:space:]' < "$REPO_ROOT/VERSION")"
