# BR-DRUM User Manual

## Quick Start (5-Minute Setup)

1. **Power On**: Connect FM-1 via USB or power adapter. Boot screen displays Mr Broccoli character.
2. **Select Kit**: Press `SEL` button to enter KIT_SELECT page. Use encoder KNOB1 to scroll through kits, press again to confirm.
3. **Enter Pattern**: Press `SEQ` button for SEQUENCER page. Each row represents a drum type (KICK, SNARE, etc.).
4. **Edit Steps**: Use encoders to adjust Euclidean pulses, random probability, or Turing settings per row.
5. **Play**: Press `PLAY` button to start sequencer. Adjust tempo with MASTER knob if needed.

---

## Button Reference

### Transport Controls
| Button | Function |
|--------|----------|
| `PLAY` | Start/stop sequencer |
| `REC` | Record mode (placeholder) |
| `HOME` | Return to PERFORMANCE page from any sub-page |

### Page Navigation
| Button | Target Page |
|--------|-------------|
| `SEL` | KIT_SELECT — choose drum kit style |
| `EDIT` | DRUM_EDITOR — fine-tune individual drum parameters |
| `SEQ` | SEQUENCER — configure pattern generation per row |
| `FX` | EFFECTS — add reverb, delay, compression |
| `GLO` | SETTINGS — global parameters (volume, MIDI config) |

### Octave Shift
| Button | Function |
|--------|----------|
| `OCT-` | Shift key range down one octave |
| `OCT+` | Shift key range up one octave |

### Other Controls
| Control | Function |
|---------|----------|
| `MASTER` knob | Output volume |
| `KNOB1-4` | Context-sensitive parameter adjustment (varies by page) |
| Keys F3-G5 | Trigger drums manually (GM drum map, notes 35-61) |

---

## Kit Selection Guide

BR-DRUM offers 8 kit styles, each with distinct synthesis characteristics:

### Acoustic Kits (0-4)
- **ACOUSTIC**: Embedded sample playback for kick, snare and closed hi-hat;
  other drums use synthesis. The embedded samples are synthesized placeholders,
  not acoustic recordings.
- **DEEP HOUSE**: Warm, punchy electronic drums
- **TIGHT**: Precise, controlled hits with fast decay
- **BRIGHT**: Crisp, high-frequency emphasis
- **DUST**: Lo-fi character with subtle noise

### Classic Drum Machine Emulations (5-7)
- **808**: Roland TR-808 style — deep sine sweep kicks, metallic snares
- **909**: Roland TR-909 style — tighter kicks, brighter snares
- **606**: Roland TR-606 style — rawer, simpler character

**To Switch Kits:**
1. Press `SEL` to enter KIT_SELECT
2. Rotate KNOB1 to highlight desired kit
3. Press `SEL` again to confirm
4. Kit change applies immediately (no need to restart)

---

## Sequencing Basics

Each drum row can operate in one of 5 modes:

### RANDOM Mode
- Triggers based on probability (0-127)
- Higher values = more frequent triggers
- Good for generative/ambient patterns

**Adjust:** Use KNOB1 in SEQUENCER page while row is selected

### EUCLIDEAN Mode
- Generates mathematically distributed rhythms using Bjorklund algorithm
- Set "pulses" (number of hits) and "steps" (total pattern length)
- Creates evenly spaced rhythmic patterns

**Adjust:** KNOB1 = pulses, KNOB2 = step count

### GRIDS Mode
- XY map interpolation from Grids pattern generator
- Use KNOB1/KNOB2 to control X/Y position on the grid
- Useful for complex, evolving patterns

**Adjust:** KNOB1 = X axis, KNOB2 = Y axis

### MIDI Mode
- Passes through external MIDI note input
- Each row listens for specific GM drum notes
- Real-time playing from keyboard or DAW

**Note:** No adjustment needed — responds to incoming MIDI automatically

### TURING Mode
- Cellular automaton-based pattern evolution
- Seed length (4-16 bits) controls pattern complexity
- Mutation rate adds stochastic variation over time

**Adjust:** KNOB1 = seed length, KNOB2 = mutation rate

---

## MIDI Configuration

### Input Sources
BR-DRUM accepts MIDI from two sources:
1. **USB MIDI**: Standard class-compliant USB device
2. **TRS MIDI**: 3.5mm jack on front panel (Tip=Ring=Signal, Sleeve=Ground)

### Clock Sync
- Send MIDI clock (24 PPQN) from external source
- PERFORMANCE page shows blinking amber dot when synced
- Internal clock stops when external clock detected

### Note Mapping
Default GM drum map (notes 35-61):
```
35: BASS DRUM 1    42: CLOSED HI-HAT
36: BASS DRUM 2    44: PEDAL HI-HAT
37: SIDE STICK     46: OPEN HI-HAT
38: ACOUSTIC SNARE 48: TOM LOW
...
```

### Panic Button
Send MIDI CC#123 (All Notes Off) or Program Change to silence all voices.

---

## Troubleshooting FAQ

### Q: No sound when I press PLAY?
**A:** Check:
1. Is MASTER knob turned up?
2. Are any rows enabled in SEQUENCER page?
3. Does the step indicator move? (If not, clock isn't running)
4. Try pressing keys manually to test audio path

### Q: Screen is black/unresponsive?
**A:** This was a known issue fixed in PR #47. If experiencing:
1. Power cycle the device
2. Re-flash latest firmware via web installer
3. Check USB connection if flashing fails

### Q: Kit selection doesn't change sound?
**A:** Verify:
1. You pressed `SEL` twice (once to enter, once to confirm)
2. PERFORMANCE page shows correct kit name
3. Some kits require specific synthesis functions (check Issue #42 status)

### Q: MIDI notes don't trigger drums?
**A:** Check:
1. Correct cable type (USB vs TRS)
2. MIDI channel matches device setting (default: omni)
3. Notes are in range 35-61 (GM drum map)
4. Row is set to MIDI mode in SEQUENCER

### Q: Pattern sounds different after power cycle?
**A:** Patterns are NOT saved automatically. To preserve:
1. Currently implementing pattern save/load (Task 8 complete, UI integration pending)
2. For now, write down your settings or use MIDI mode for live performance

### Q: Audio glitches when switching kits mid-playback?
**A:** Known limitation — kit changes apply immediately which may cause slight timbre shift. Workaround: stop playback before switching kits.

---

## Technical Specifications

- **Sample Rate**: 44.1 kHz
- **Bit Depth**: 16-bit Q15 fixed-point (no FPU)
- **Polyphony**: 6 shared voices (one per drum type); additional simultaneous hits replace the oldest voice.
- **Latency**: < 5ms (audio ISR budget: 2900µs per 256-sample block)
- **Storage**: 8 pattern slots × 16KB each (via Dinghy store.h)
- **Display**: ST7789 240×240, 16-bit color
- **Processor**: JieLi AC791N @ 240 MHz

---

## Enhanced PERFORMANCE Dashboard (New in v0.2.3)

The PERFORMANCE page now serves as a quick-reference dashboard showing critical information at a glance:

![PERFORMANCE Dashboard](screenshots/updated/dinghy-1000_annotated.png)

### Dashboard Elements
- **Step Indicator**: Visual 16-step position tracker (middle, color-coded by active row)
- **Transport Status**: STEP counter and playback state ("PLAY"/"STOP")
- **BPM Display**: Current tempo in beats per minute (bottom left, formatted as "BPM: ###")
- **Pattern Slot**: Active save/load slot indicator (bottom right, "P: 0-7")

### Using the Dashboard
The dashboard eliminates the need to navigate to SETTINGS or SEQUENCER pages just to check tempo or pattern slot. All critical info is visible on the main performance page during playback.

---

## Context-Aware Navigation Hints

Each page displays contextual button hints at the bottom of the screen, eliminating the need to memorize button functions across different modes:

### Example Hints by Page
- **PERFORMANCE**: "PLAY:START/STOP REC:RECORD"
- **KIT_SELECT**: "SEL:SELECT HOME:BACK"  
- **SEQUENCER**: "SEL:ROW SEQ:MODE KNOB3:ADJUST HOME:BACK"
- **DRUM_EDITOR/FX/SETTINGS**: "SEL:EDIT KNOB3:ADJUST HOME:BACK"

These hints update automatically when you navigate between pages, providing immediate guidance without cluttering the interface.

---

## Sound Quality Improvements (v0.2.3)

### Kick Saturation Enhancement
The 808-style kick synthesis now includes soft clipping saturation for analog warmth:
- **Before**: Clean sine sweep with low-pass filter
- **After**: Tanh-like curve approximation adds natural compression feel
- **Result**: Warmer, more "analog" character without harsh digital clipping

This addresses feedback that the kick lacked the saturation characteristic of vintage TR-808 units. The effect is subtle but adds depth and richness to low-end sounds.

### Future Sound Enhancements (Planned)
Based on competitive analysis against Sloop and Felucca firmwares:
- Snare metallic resonance (909-style ping)
- Hi-hat square wave oscillators (more metallic character)
- Clap layering with delayed bursts
- Tom kit-specific tuning per position

---

## Resources

- **Firmware Source**: https://github.com/julesdg6/br-drum
- **Web Emulator**: https://julesdg6.github.io/br-drum/webapp/emulator/
- **Web Installer**: https://julesdg6.github.io/br-drum/webapp/installer/
- **Dinghy Framework**: https://github.com/zvenson/dinghy (GPL-3.0)
- **FM-1 Hardware**: M-VAVE FM-1 groovebox

---

## Support

For issues, feature requests, or contributions:
1. Check existing GitHub issues
2. Create new issue with reproduction steps
3. Include firmware version (shown on boot screen)
4. Attach audio recording if relevant

**License**: GPL-3.0-only (inherited from Dinghy framework)