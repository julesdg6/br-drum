# BR-DRUM Web Applications

## User Kit Editor

Open `kit-editor/index.html` to create and edit user kits in the browser. It supports WAV
sample loading, waveform preview, trim/fade/gain metadata, MIDI-note mapping, hybrid
sample/synthesis kits, FM-1 sample-size validation, and `.brkit.json` export/import.

## FM-1 Firmware Installer

**Live URL (requires GitHub Pages enabled):** https://julesdg6.github.io/br-drum/webapp/installer/

### Local Testing

If GitHub Pages is not available, run a local server:

```bash
cd /home/julesd/Work/BR-Drum
python3 -m http.server 8080 --directory webapp/installer
```

Then open: http://localhost:8080

### Requirements

- Chrome or Edge (WebMIDI support)
- FM-1 connected via USB (for real installation)
- Or use Test Mode for simulation without hardware

### Features

- **Real Mode**: Install firmware to actual FM-1 hardware via WebMIDI
- **Test Mode**: Simulate installation without hardware (checkbox at bottom)

### Warning

Firmware updates can potentially brick your device if interrupted. Ensure your FM-1 is fully charged before proceeding.
