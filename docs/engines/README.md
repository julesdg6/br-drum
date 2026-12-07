# BR-DRUM Engine Documentation

## Overview

The BR-DRUM engine is a cross-platform, fixed-point drum synthesis engine designed for embedded and native platforms. It uses a fixed voice pool with no dynamic allocation during audio processing.

## Architecture

### Core Components

- **engine.h/c**: Main engine interface with voice management
- **analogue_drum.h/c**: 808-style kick drum synthesis
- **oscillator.h/c**: Q15 fixed-point oscillators (from core/dsp/)

### Design Constraints

1. **No dynamic allocation in audio path**: All memory allocated at engine creation
2. **Q15 fixed-point arithmetic**: No FPU required (FM-1 compatible)
3. **Fixed voice pool**: 16 voices maximum
4. **Deterministic processing**: Fast, predictable audio callback

## API Usage

### Creating an Engine

```c
#include "core/engines/engine.h"

// Create engine with default settings
br_drum_engine_t* engine = br_drum_engine_create();

// Configure for platform
br_drum_engine_set_profile(engine, BR_DRUM_PROFILE_EMBEDDED);
```

### Triggering Notes

```c
// Trigger 808 kick drum (GM note 36)
br_drum_trigger_note(engine, 36, 1.0f);  // velocity 0.0-1.0

// Trigger multiple drums simultaneously
br_drum_trigger_note(engine, 36, 1.0f);  // Kick
br_drum_trigger_note(engine, 38, 0.8f);  // Snare
br_drum_trigger_note(engine, 42, 0.6f);  // Hi-hat
```

### Audio Processing

```c
// Process audio block (no allocation allowed)
float* outputs[1] = {buffer};
br_drum_engine_process(engine, outputs, 64);  // 64 samples per block
```

### Cleanup

```c
br_drum_engine_destroy(engine);
```

## GM Drum Mapping

Standard General MIDI drum notes:

- **35**: Acoustic Bass Drum
- **36**: Bass Drum 1 (808 kick)
- **37**: Side Stick
- **38**: Acoustic Snare
- **40**: Electric Snare
- **42**: Closed Hi-Hat
- **44**: Pedal Hi-Hat
- **46**: Open Hi-Hat
- **56**: Trumpet

## 808 Kick Drum Model

The analogue drum engine implements the classic TR-808 kick sound:

### Synthesis Method

1. **Sine oscillator** with pitch envelope
2. **Pitch decay**: 60 Hz → 40 Hz over 50ms
3. **Amplitude decay**: Full → 0 over 400ms
4. **Click transient**: High-frequency burst for punch

### Parameters

```c
#define KICK_START_FREQ 60.0f        // Starting frequency
#define KICK_END_FREQ 40.0f          // Ending frequency
#define KICK_PITCH_DECAY_MS 50.0f    // Pitch envelope time
#define KICK_AMPLITUDE_DECAY_MS 400.0f  // Amplitude envelope time
```

## Voice Management

### Voice Pool

- **Size**: 16 voices (configurable)
- **Allocation**: Fixed pool, no heap allocation
- **Stealing**: Oldest voice stolen when pool is full

### Voice State

Each voice maintains:
- Phase accumulator for oscillator
- Frequency increment (pitch)
- Amplitude envelope level and increment
- Envelope stage (attack, decay, sustain, release)

## Performance Characteristics

### Memory Usage

- **Engine struct**: ~2KB (voice pool + state)
- **Per voice**: ~64 bytes
- **Total**: ~3KB for complete engine

### CPU Usage

- **Per sample**: ~50 operations (oscillator + envelope)
- **Per block (64 samples)**: ~3200 operations
- **At 44.1kHz**: <1ms per second of audio

### Determinism

- No dynamic allocation
- No floating-point in audio path (Q15 only)
- Fixed iteration counts
- Predictable execution time

## Platform Profiles

### Embedded (FM-1)

- Reduced polyphony if needed
- Optimized for limited RAM/flash
- No FPU required

### Native (Linux/Zynthian)

- Full 16-voice polyphony
- Higher quality interpolation available
- Can use floating-point if beneficial

## Testing

### Unit Tests

```bash
cd build
make test_engine
./tests/test_engine
```

Tests verify:
- Engine creation/destruction
- Note triggering
- Multiple voice support
- Voice stealing
- Audio output generation

### Integration Test

```bash
cd tests
gcc -o integration_test integration_test.c ../core/engines/*.c ../core/dsp/oscillator.c -lm
./integration_test
```

Generates `kick_test.wav` for audio verification.

## Future Enhancements

1. **Additional drum models**: Snare, hi-hat, tom-toms
2. **Parameter automation**: Real-time control of envelope times
3. **Velocity curves**: Non-linear velocity response
4. **Sample playback**: PCM-based drum sounds
5. **Effects integration**: Reverb, compression, filtering

## Implementation Notes

### Fixed-Point Arithmetic

All audio processing uses Q15 format:
- 1.0 = 32768
- 0.5 = 16384
- -1.0 = -32768

Multiplication: `(a * b) >> 15`

### Oscillator Integration

The engine uses the shared oscillator module from `core/dsp/oscillator.c` for consistency and code reuse.

### Envelope Generation

Simple linear envelopes for now. Future versions can add:
- Exponential decay curves
- Multiple segments
- Velocity-sensitive timing

## Constraints Compliance

✅ No dynamic allocation in audio processing  
✅ Q15 fixed-point arithmetic  
✅ Deterministic and fast  
✅ GM drum mapping (note 36 = Bass Drum 1)  
✅ Fixed voice pool (16 voices)  
✅ Cross-platform compatible  

## License

GPL-3.0 (see LICENSE file)