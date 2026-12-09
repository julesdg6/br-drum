#!/bin/bash
# Take screenshots of the BR-DRUM emulator

SCREENSHOT_DIR="/home/julesd/Work/BR-Drum/docs/screenshots"
mkdir -p "$SCREENSHOT_DIR"

# Open the emulator in Chrome
google-chrome "file:///home/julesd/Work/BR-Drum/webapp/emulator/index.html" &
CHROME_PID=$!

# Wait for it to load
sleep 3

# Take screenshot using import (ImageMagick) or scrot
if command -v scrot &> /dev/null; then
    scrot "$SCREENSHOT_DIR/01-emulator-launch.png"
elif command -v import &> /dev/null; then
    import -window root "$SCREENSHOT_DIR/01-emulator-launch.png"
else
    echo "No screenshot tool found (scrot or ImageMagick)"
    exit 1
fi

echo "Screenshot saved to $SCREENSHOT_DIR/01-emulator-launch.png"
