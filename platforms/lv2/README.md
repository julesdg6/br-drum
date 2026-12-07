# BR-DRUM LV2 Plugin

Cross-platform drum machine LV2 plugin using the shared BR-DRUM core DSP engine.

## Features

- **Atom MIDI Input**: Modern LV2 atom-based MIDI event handling
- **Real-time Safe**: No dynamic allocation in audio callback
- **State Persistence**: Save/restore kit parameters via LV2 state interface
- **Transport Sync**: Host tempo synchronization support (time extension)
- **808 Kick Synthesis**: Classic TR-808 style drum sounds from shared core

## Building

### Prerequisites

- LV2 SDK headers (`lv2 >= 1.18`)
- C99 compatible compiler (GCC or Clang)
- BR-DRUM core library built (`libbr-drum-core.a`)

### Build Steps

1. **Build the core library first:**
   ```bash
   cd /home/julesd/Work/BR-Drum
   mkdir -p build && cd build
   cmake .. && make -j$(nproc)
   ```

2. **Build the LV2 plugin:**
   ```bash
   cd /home/julesd/Work/BR-Drum/platforms/lv2
   make
   ```

   Or using CMake:
   ```bash
   mkdir -p build && cd build
   cmake .. && make
   ```

3. **Install (optional):**
   ```bash
   make install  # Installs to ~/.lv2/
   ```

## Plugin Structure

```
br-drum.lv2/
├── manifest.ttl      # LV2 plugin description
└── br-drum.so        # Shared library with plugin code
```

## Ports

### Input Ports
- **MIDI Input** (atom:Sequence): MIDI note events for triggering drums
- **Transport** (atom:Sequence): Host transport position and tempo
- **Master Volume** (control): Overall output level (0.0 - 1.0)
- **Operating Mode** (control): 0 = Drum Module, 1 = Drum Machine

### Output Ports
- **Left Output**: Stereo left channel
- **Right Output**: Stereo right channel

## MIDI Mapping

Standard GM drum mapping (notes 35-81):
- Note 36: Bass Drum 1 (808 kick)
- Note 38: Acoustic Snare
- Note 42: Closed Hi-Hat
- etc.

All notes currently use the 808 kick synthesis model from the shared core.

## State Persistence

The plugin implements the LV2 state interface for saving:
- Master volume level
- Operating mode selection

Future versions will include:
- Kit configurations
- Pattern data
- Per-drum parameters

## Real-Time Safety

The audio callback (`run()`) adheres to strict real-time constraints:
- ✅ No dynamic memory allocation
- ✅ No file I/O operations
- ✅ No blocking synchronization
- ✅ Pre-allocated voice pool (16 voices)
- ✅ Fixed-size data structures only

## Architecture

```
LV2 Plugin (plugin.c)
    ↓
BR-DRUM Core Engine (core/engines/engine.c)
    ↓
DSP Components (oscillators, envelopes, filters)
```

The plugin acts as a thin adapter layer, delegating all audio synthesis to the shared core engine. This ensures:
- Code reuse across platforms (FM-1, LV2, Zynthian)
- Consistent sound quality
- Easier maintenance and testing

## Testing

### Manual Testing

1. Install the plugin to `~/.lv2/`
2. Load in an LV2 host (Ardour, Carla, Jalv, etc.)
3. Connect MIDI input and test note triggering
4. Adjust master volume parameter
5. Save and restore plugin state

### Validation

```bash
# Check bundle structure
ls -la br-drum.lv2/

# Verify shared library
file br-drum.lv2/br-drum.so

# Check exported symbols
nm -D br-drum.lv2/br-drum.so | grep lv2_descriptor
```

## Future Enhancements

- [ ] Full kit management system
- [ ] Internal sequencer with pattern support
- [ ] Worker extension for background sample loading
- [ ] Multiple drum synthesis models (snare, hi-hat, toms, etc.)
- [ ] Per-drum parameter controls
- [ ] MIDI CC mapping for real-time control
- [ ] Effects chain (reverb, delay, compression)
- [ ] GUI for parameter editing

## Compatibility

- **Linux DAWs**: Ardour, Reaper, Qtractor, Carla
- **Zynthian**: Via JALV host (ARM compilation required)
- **Standalone**: Can be adapted for standalone use with JACK/ALSA

## License

GPL-3.0-or-later

## References

- [LV2 Specification](http://lv2plug.in/ns/lv2core)
- [LV2 Atom Extension](http://lv2plug.in/ns/ext/atom)
- [BR-DRUM Core Documentation](../../docs/)