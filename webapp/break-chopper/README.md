# BR-DRUM Break Chopper

Browser-based break sample chopper for creating sliceable drum kits.

## Overview

The Break Chopper tool allows you to:
- Upload break samples (WAV, MP3, etc.)
- Automatically detect transients or create uniform slices
- Adjust slice boundaries by clicking on the waveform
- Map slices to MIDI notes/drum pads
- Export as portable kit JSON compatible with BR-DRUM

## Usage

1. Open `webapp/break-chopper/index.html` in a modern browser
2. Click "Upload Break Sample" and select an audio file
3. Choose slicing method:
   - **Auto-Detect Slices**: Analyzes waveform for transient peaks
   - **Uniform Slices**: Divides sample into equal segments
4. Adjust slice count (4-32, default 16)
5. Click on waveform to fine-tune boundaries
6. Preview individual slices
7. Add kit metadata (name, author, license, source)
8. Click "Export Kit JSON" to download

## FM-1 Hardware Limits

When exporting kits for use on M-VAVE FM-1 hardware:

### Sample Format
- **Sample rate**: 22kHz mono (FM-1 internal format)
- **Bit depth**: 16-bit
- **Max duration per slice**: ~7.4 seconds (344KB limit per sample)
- **Max slices per kit**: 16 WAV files

### Storage Constraints
- Total kit size: ~344KB of sample data
- Each slice must fit within FM-1's sample slot
- Longer breaks should be chopped into smaller segments

### Recommended Workflow
1. Keep source break under 10 seconds for best results
2. Use 16 slices maximum for FM-1 compatibility
3. Ensure each slice is under 7.4 seconds
4. Verify total sample size stays under 344KB

## Licensing & Provenance

When creating kits from third-party samples:

### Required Metadata
- **Source**: Original recording or library source
- **License**: CC0, Personal Use, Commercial License, etc.
- **Author**: Original creator if different from kit author

### Licensing Guidelines
- **CC0/Public Domain**: No restrictions, attribution appreciated
- **Creative Commons**: Check specific license terms (BY, NC, SA, etc.)
- **Personal Use**: Limited to non-commercial projects
- **Commercial License**: Verify redistribution rights

### Best Practices
- Always credit original sample sources
- Respect sample licenses and terms
- Document provenance in kit metadata
- Avoid redistributing copyrighted samples without permission

## Technical Details

### Slice Detection Algorithm
The auto-detect feature uses:
1. Energy-based transient detection (10ms windows)
2. Peak finding with adaptive threshold
3. Fallback to uniform slicing if peaks are too few/many
4. Boundary adjustment to ensure minimum slice size

### MIDI Mapping
Slices are mapped to General MIDI percussion notes starting at C2 (MIDI 36):
- Slice 1 → MIDI 36 (Bass Drum 1)
- Slice 2 → MIDI 37 (Side Stick)
- ...and so on through the GM percussion map

### Export Format
Kits are exported as JSON matching the BR-DRUM kit schema:
```json
{
  "name": "Kit Name",
  "version": "1.0",
  "pieces": [
    {
      "id": 0,
      "name": "Slice 1",
      "midi_note": 36,
      "engine": "pcm_playback",
      "sample_data": "data:audio/wav;base64,...",
      "duration": 0.5,
      "trim_start": 0,
      "trim_end": 0.5
    }
  ]
}
```

## Browser Compatibility

Requires modern browser with:
- Web Audio API support
- ES6 modules
- Canvas 2D rendering
- File API

Tested on:
- Chrome 90+
- Firefox 88+
- Safari 14+
- Edge 90+

## Development

### File Structure
```
webapp/break-chopper/
├── index.html          # Main UI
├── break-chopper.js    # UI orchestration
├── slicer.mjs          # Core slicing logic (testable)
└── README.md           # This file
```

### Testing
Run unit tests for slicing logic:
```bash
node --test tests/test_break_chopper.mjs
```

### Future Enhancements
- Actual WAV encoding for slices (currently placeholder)
- Drag-and-drop boundary adjustment
- Slice loop/reorder functionality
- Batch processing for multiple breaks
- Direct FM-1 upload via WebUSB

## Credits

Break Chopper concept inspired by:
- [fm1-break-choppah](https://github.com/profikid/fm1-break-choppah) - CHOPPAH firmware
- Classic drum machine workflows (SP-1200, MPC, ASR-10)
- Breakbeat production techniques

## License

This tool is part of the BR-DRUM project. See main project LICENSE for details.