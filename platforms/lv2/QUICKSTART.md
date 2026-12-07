# LV2 Plugin Implementation - Quick Start

## Build & Test

```bash
# 1. Build core library
cd /home/julesd/Work/BR-Drum
mkdir -p build && cd build
cmake .. && make -j$(nproc)

# 2. Build LV2 plugin
cd ../platforms/lv2
make

# 3. Test plugin
./test_load br-drum.lv2/br-drum.so
./test_audio br-drum.lv2/br-drum.so

# 4. Install (optional)
make install
```

## What Was Implemented

✅ **LV2 Plugin** (`plugin.c`)
- Atom MIDI input processing
- Real-time safe audio callback
- State save/restore interface
- Integration with core DSP engine

✅ **Manifest** (`manifest.ttl`)
- Plugin description in Turtle/RDF
- Port definitions (MIDI, audio, controls)
- Feature requirements (URID map, state, worker)

✅ **Build System** (`Makefile`, `CMakeLists.txt`)
- Standalone Makefile build
- CMake integration option
- Automatic bundle creation

✅ **Tests**
- `test_load.c`: Plugin loading and instantiation
- `test_audio.c`: MIDI processing and audio generation

## Plugin Features

- **MIDI Input**: Atom-based Note On events trigger drums
- **Stereo Output**: Left/Right channels
- **Controls**: Master volume, operating mode
- **State**: Session persistence via LV2 state interface
- **Real-Time Safe**: No malloc in audio callback

## Testing Results

```
✓ Plugin loads successfully
✓ Instantiates with URID map
✓ Processes MIDI events
✓ Generates audio output (808 kick synthesis)
✓ Real-time safe (no allocations in run())
```

## Files

```
platforms/lv2/
├── plugin.c              # Main implementation (10.4KB)
├── manifest.ttl          # Plugin description (2.9KB)
├── Makefile              # Build system (663B)
├── CMakeLists.txt        # CMake integration (1.6KB)
├── README.md             # Documentation (3.9KB)
├── BUILD_SUMMARY.md      # Detailed summary (6.0KB)
├── test_load.c           # Loading test
├── test_audio.c          # Audio test
└── br-drum.lv2/          # Built bundle
    ├── br-drum.so        # Shared library (21K)
    └── manifest.ttl      # Plugin description
```

## Next Steps

1. **Test in DAW**: Load in Ardour, Carla, or Jalv
2. **MIDI Routing**: Connect MIDI controller or DAW track
3. **Parameter Testing**: Adjust volume and mode controls
4. **State Testing**: Save and restore plugin state
5. **ARM Build**: Cross-compile for Zynthian (Raspberry Pi)

## Architecture

```
LV2 Host (Ardour/Carla/Jalv)
    ↓
LV2 Plugin (plugin.c)
    ↓
Core Engine (core/engines/engine.c)
    ↓
DSP (oscillators, envelopes, filters)
```

The plugin is a thin adapter that delegates all synthesis to the shared core, ensuring consistency across platforms (FM-1, LV2, Zynthian).

## License

GPL-3.0-or-later