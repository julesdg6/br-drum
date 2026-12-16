#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run BR-DRUM firmware on this computer: build/host/brdrum.wav and screens as PNG.
#   tests/run_brdrum_host.sh [script]    your own script (tests/host.c says what a line can do)
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host

BRDRUM_FIRMWARE="$(cd "$(dirname "$0")/.." && pwd)/platforms/fm1/firmware"
DINGHY_ROOT="/home/julesd/dinghy"

cc -O2 -Wall -Wno-unused-function \
   -DDINGHY_HOST \
   -DAPP_VER=\"test\" \
   -I"$DINGHY_ROOT/firmware/hal" \
   -I"$DINGHY_ROOT/firmware/src" \
   -I"$DINGHY_ROOT/firmware/gen" \
   -I"$BRDRUM_FIRMWARE" \
   -o build/host/brdrum_test \
   "$BRDRUM_FIRMWARE/brdrum_fm1.c"

build/host/brdrum_test build/host/brdrum_test ${1:+"$1"}

python3 - <<'PY'
import sys
from pathlib import Path
from PIL import Image
for p in sorted(Path("build/host").glob("brdrum_test-*.ppm")):
    Image.open(p).resize((480, 480), Image.NEAREST).save(p.with_suffix(".png"))
    p.unlink()
    print("screen ->", p.with_suffix(".png"))
PY