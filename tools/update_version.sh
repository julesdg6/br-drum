#!/usr/bin/env bash
# Update the version shown by the firmware and all shipped web pages.

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${1:-}"

if [[ ! "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Usage: $0 X.Y.Z" >&2
    exit 2
fi

DISPLAY_VERSION="v${VERSION}"

printf '%s\n' "$VERSION" > "$PROJECT_ROOT/VERSION"

python3 - "$PROJECT_ROOT" "$DISPLAY_VERSION" <<'PY'
from pathlib import Path
import re
import sys

root = Path(sys.argv[1])
version = sys.argv[2]

def replace(path: Path, pattern: str, replacement: str, description: str) -> None:
    text = path.read_text()
    updated, count = re.subn(pattern, replacement, text, count=1, flags=re.MULTILINE)
    if count != 1:
        raise SystemExit(f"Could not update {description} in {path}")
    path.write_text(updated)

replace(
    root / "platforms/fm1/firmware/brdrum_fm1.c",
    r'(draw_text_box\(80, 220, 80, &FONT_S, )"v[^"]+"(, C_AMB, 1\);)',
    rf'\1"{version}"\2',
    "firmware splash version",
)
replace(
    root / "webapp/emulator/index.html",
    r"(const FIRMWARE_VERSION = ')[^']*(';)",
    rf"\1{version}\2",
    "emulator version",
)

for relative in ("webapp/installer/index.html", "platforms/fm1/web_installer/index.html"):
    path = root / relative
    text = path.read_text()
    text = re.sub(r" · Latest firmware: v[0-9]+\.[0-9]+\.[0-9]+", "", text)
    text, count = re.subn(
        r"(<p class=\"subtitle\">[^<]*)(</p>)",
        rf"\1 · Latest firmware: {version}\2",
        text,
        count=1,
    )
    if count != 1:
        raise SystemExit(f"Could not update installer version in {path}")
    path.write_text(text)

readme = root / "README.md"
text = readme.read_text()
text, count = re.subn(
    r"(\*\*Status\*\*:\s*)[0-9]+\.[0-9]+\.[0-9]+",
    rf"\g<1>{version.removeprefix('v')}",
    text,
    count=1,
)
if count != 1:
    raise SystemExit(f"Could not update status version in {readme}")
text, count = re.subn(
    r"(\*Boot splash — BR-DRUM )v[^*]+(\*)",
    rf"\1{version}\2",
    text,
    count=1,
)
if count != 1:
    raise SystemExit(f"Could not update splash version in {readme}")
readme.write_text(text)
PY

echo "Updated firmware and web metadata to ${DISPLAY_VERSION}"
