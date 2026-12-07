# BR-DRUM Quick Start Guide

Get started with BR-DRUM in 5 minutes!

## What is BR-DRUM?

BR-DRUM is an open-source, synthesis-first hybrid drum machine that works across multiple platforms:
- **LV2 Plugin** for Linux DAWs
- **Standalone utility** for command-line rendering
- **FM-1 hardware** (firmware coming soon)

## Quick Installation

### Option 1: LV2 Plugin (For DAW Users)

```bash
# Install to your user LV2 directory
mkdir -p ~/.lv2
cp -r br-drum.lv2 ~/.lv2/
```

Then load "BR-DRUM" in your DAW as an instrument plugin.

### Option 2: Standalone Utility (For Testing)

```bash
# Generate a test WAV file
./bin/br-standalone --kit assets/kits/tr808_basic.json --output demo.wav
```

## Your First Drum Pattern

### Using the Standalone Renderer

```bash
# Create a simple beat
./bin/br-standalone \
  --kit assets/kits/acoustic_basic.json \
  --pattern "kick:1 snare:2 hihat_closed:1 hihat_closed:1" \
  --bpm 120 \
  --duration 4.0 \
  --output my_first_beat.wav
```

**Pattern Notation:**
- `kick:1` = kick drum on beat 1
- `snare:2` = snare on beat 2
- Numbers represent subdivisions (1 = quarter note, 2 = eighth note)

### Using the LV2 Plugin in Your DAW

1. **Add BR-DRUM** as an instrument track
2. **Enable MIDI input** from your keyboard or DAW piano roll
3. **Play drum notes:**
   - C1 (MIDI 36) = Kick
   - D1 (MIDI 38) = Snare
   - F#1 (MIDI 42) = Closed Hi-Hat
   - A#1 (MIDI 46) = Open Hi-Hat

4. **Adjust parameters** using the plugin UI or MIDI CC messages

## Available Kits

### TR-808 Basic (`assets/kits/tr808_basic.json`)
Classic Roland TR-808 emulation with synthetic engine:
- Kick, Snare, Closed Hi-Hat
- Fully parameterized (frequency, decay, brightness)

### Acoustic Basic (`assets/kits/acoustic_basic.json`)
Acoustic drum kit with PCM samples:
- Full kit: Kick, Snare, Hi-Hats, Toms, Cymbals
- Realistic acoustic character
- 10 pieces total

## Creating Custom Kits

Kit definitions are JSON files. Here's a minimal example:

```json
{
  "name": "My Kit",
  "version": "1.0",
  "pieces": [
    {
      "id": 0,
      "name": "Kick",
      "midi_note": 36,
      "engine": "analogue_drum",
      "parameters": {
        "start_freq": 60.0,
        "end_freq": 40.0,
        "pitch_decay_ms": 50.0,
        "amplitude_decay_ms": 400.0
      }
    }
  ]
}
```

**Engines:**
- `analogue_drum`: Synthetic drum synthesis (808/909 style)
- `pcm_playback`: Sample-based playback
- `fm_percussion`: FM synthesis percussion

## Common Workflows

### Batch Rendering Multiple Patterns

```bash
#!/bin/bash
for bpm in 90 120 140; do
  ./bin/br-standalone \
    --kit assets/kits/acoustic_basic.json \
    --bpm $bpm \
    --output "beat_${bpm}bpm.wav"
done
```

### Testing Different Kits

```bash
# Compare TR-808 vs Acoustic
./bin/br-standalone --kit assets/kits/tr808_basic.json --output tr808_test.wav
./bin/br-standalone --kit assets/kits/acoustic_basic.json --output acoustic_test.wav

# Listen and compare!
aplay tr808_test.wav
aplay acoustic_test.wav
```

### MIDI Integration in DAW

1. Create a MIDI track with BR-DRUM as instrument
2. Record or program MIDI notes
3. Use velocity for dynamic expression
4. Route audio to your mixer/recording bus

## Tips & Tricks

### Best Practices

- **Start simple:** Begin with kick, snare, and hi-hat
- **Use velocity:** Vary note velocity for realistic dynamics
- **Layer sounds:** Combine synthetic and acoustic kits
- **Experiment with parameters:** Decay times and frequencies dramatically change character

### Performance Tips

- **LV2 Plugin:** Use buffer size 256-512 samples for low latency
- **Standalone:** Adjust `--duration` for longer renders
- **FM-1:** Firmware optimizes for real-time performance

### Troubleshooting

**No Sound in DAW:**
- Check MIDI input routing
- Verify plugin is loaded and enabled
- Check output levels in mixer

**Distorted Audio:**
- Reduce velocity or gain parameters
- Check for clipping in master output
- Try lower buffer sizes

**Kit Not Loading:**
- Verify JSON syntax (use `python -m json.tool kit.json`)
- Check file paths are relative to BR-DRUM directory
- Ensure sample files exist for PCM kits

## Next Steps

- **Explore Parameters:** Read the kit JSON files to understand available controls
- **Create Patterns:** Build complex rhythms with subdivisions and accents
- **Design Kits:** Modify existing kits or create new ones from scratch
- **Join Community:** Share your kits and patterns (GitHub coming soon)

## Getting Help

- **Full Documentation:** See `docs/INSTALLATION.md`
- **API Reference:** Check `core/` source code
- **Examples:** Look in `examples/` directory
- **Issues:** https://github.com/julesdg6/br-drum/issues

---

**Happy drumming!** 🥁

*BR-DRUM v0.1.0 - December 2026*
