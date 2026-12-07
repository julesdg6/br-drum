# BR-DRUM Standalone Utility

Command-line drum machine for testing the BR-DRUM core engine without a DAW.

## Features

- **WAV Rendering**: Render patterns to WAV files for offline analysis
- **MIDI Input**: Trigger drums via command-line or stdin
- **Step Sequencer**: Simple pattern-based sequencing with BPM control
- **Debug Visualization**: Voice management inspection
- **Kit Loading**: Load drum kits from JSON (placeholder for future implementation)

## Building

The standalone utility is built as part of the main BR-DRUM project:

```bash
cd /home/julesd/Work/BR-Drum
mkdir -p build && cd build
cmake ..
make -j4
```

The binary will be created at `build/bin/br-standalone`.

## Usage

### Render Pattern to WAV

```bash
./br-standalone --render output.wav --bpm 120 --debug
```

This renders the default pattern (kick-snare-hihat) to a WAV file.

### MIDI Input Mode

```bash
./br-standalone --midi-input
```

Interactive mode where you can:
- Enter `<note> <velocity>` to trigger drums (e.g., `36 1.0` for kick)
- Type `play` to start pattern playback
- Type `stop` to stop playback
- Type `quit` to exit

### Live Mode (Future)

```bash
./br-standalone --live
```

Real-time audio output via ALSA or JACK (currently falls back to rendering).

## Command-Line Options

| Option | Description | Default |
|--------|-------------|---------|
| `--render <file.wav>` | Render pattern to WAV file | - |
| `--bpm <number>` | Set tempo (1-300) | 120 |
| `--kit <name>` | Load kit from assets/kits/<name>.json | - |
| `--pattern <file>` | Load pattern from JSON file | - |
| `--midi-input` | Enable MIDI input from stdin | - |
| `--live` | Real-time mode (requires audio device) | - |
| `--debug` | Show voice management visualization | - |
| `--volume <0.0-1.0>` | Set master volume | 0.8 |
| `--help` | Show help message | - |

## Examples

### Basic Rendering

```bash
./br-standalone --render kick_pattern.wav --bpm 120
```

### With Debug Output

```bash
./br-standalone --render demo.wav --debug
```

Shows voice allocation and envelope states during rendering.

### Custom BPM

```bash
./br-standalone --render fast_track.wav --bpm 140
```

## GM Drum Note Mapping

The standalone utility uses General MIDI drum note numbers:

- **35**: Acoustic Bass Drum
- **36**: Bass Drum 1 (808 kick)
- **37**: Side Stick
- **38**: Acoustic Snare
- **40**: Electric Snare
- **42**: Closed Hi-Hat
- **46**: Open Hi-Hat
- **41**: Low Floor Tom
- **45**: High Floor Tom
- **43**: Low Tom
- **47**: Mid Tom
- **48**: High Tom
- **51**: Ride Cymbal
- **49**: Crash Cymbal

## Default Pattern

When no pattern is loaded, the utility uses a basic 16-step pattern:
- Kick (note 36) on steps 0, 4, 8, 12
- Snare (note 38) on steps 4, 12
- Closed Hi-Hat (note 42) on all other steps

## Audio Format

Rendered WAV files use:
- **Sample Rate**: 44100 Hz
- **Bit Depth**: 16-bit PCM
- **Channels**: Mono
- **Format**: RIFF WAVE

## Architecture

The standalone utility links against the `br-drum-core` static library and provides:

- Command-line argument parsing
- WAV file writing (PCM format)
- Simple step sequencer logic
- MIDI input handling (line-based protocol)
- Voice management visualization

All audio synthesis is handled by the core engine, ensuring consistency with other BR-DRUM platforms.

## Future Enhancements

- JSON kit loading from `assets/kits/*.json`
- JSON pattern loading from `assets/patterns/*.json`
- Real-time ALSA/JACK audio output
- MIDI file input support
- Pattern editing and saving
- Multiple pattern support
- Effects processing

## Testing

The standalone utility can be used to validate the core engine:

```bash
# Render a test pattern
./br-standalone --render test.wav --bpm 120 --debug

# Verify output
file test.wav
# Should show: RIFF (little-endian) data, WAVE audio, Microsoft PCM, 16 bit, mono 44100 Hz
```

## Troubleshooting

### No Audio Output in Live Mode

Live mode requires ALSA or JACK to be properly configured. Check:
- ALSA: `aplay -l` (list audio devices)
- JACK: `jack_lsp` (list JACK ports)

If neither is available, the utility falls back to rendering mode.

### Build Errors

Ensure all dependencies are installed:
```bash
# Ubuntu/Debian
sudo apt install build-essential cmake libasound2-dev libjack-jackd2-dev

# Fedora/RHEL
sudo dnf install gcc make cmake alsa-lib-devel jack-audio-connection-kit-devel
```

## License

Part of the BR-DRUM project. See LICENSE file for details.
