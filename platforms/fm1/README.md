# FM-1 Platform Adapter for BR-DRUM

This directory contains the M-VAVE FM-1 hardware adapter for BR-DRUM, implementing a bridge between the shared DSP core and the Dinghy framework.

## UI Screenshots

![Boot](../../docs/screenshots/fm1-ui/ui_tour-500.png)
![Kit Select](../../docs/screenshots/fm1-ui/ui_tour-1000.png)
![Drum Editor](../../docs/screenshots/fm1-ui/ui_tour-1500.png)
![Sequencer](../../docs/screenshots/fm1-ui/ui_tour-3000.png)
![Effects](../../docs/screenshots/fm1-ui/ui_tour-4500.png)
![Settings](../../docs/screenshots/fm1-ui/ui_tour-6000.png)

## Overview

The FM-1 target runs on JieLi AC791N (pi32v2) with severe constraints:
- **No FPU**: All DSP must be fixed-point (Q15/Q12)
- **Audio ISR budget**: 5.8ms per 256-frame block @ 44.1kHz
- **RAM**: 96KB .data/.bss + 336KB pool
- **No dynamic allocation** in audio path

The shared BR-DRUM core already satisfies these constraints:
- Q15 fixed-point arithmetic throughout
- No malloc/free in DSP code
- Fixed 16-voice pool

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    FM-1 Hardware                            │
│  (JieLi AC791N, Dinghy Framework)                          │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│              platform.c (Dinghy API)                        │
│  • app_audio(int32_t *out, uint32_t n)                     │
│  • app_main(void)                                           │
│  • MIDI, keys, knobs, LEDs, screen                         │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│           fm1_adapter.c (BR-DRUM FM-1 Adapter)              │
│  • Bridges Dinghy to br_drum_engine_process()               │
│  • MIDI input handling (USB + TRS)                         │
│  • Control mapping (keys, knobs, pads → drum params)       │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│              BR-DRUM Shared DSP Core                        │
│  • br_drum_engine_t (16 voices, Q15)                       │
│  • br_drum_trigger_note()                                  │
│  • br_drum_engine_process()                                │
└─────────────────────────────────────────────────────────────┘
```

## File Structure

```
platforms/fm1/
├── README.md                    # This file
├── fm1_adapter.c                # Main adapter implementation
├── fm1_adapter.h                # Adapter API
├── fm1_control_map.h            # Control mapping definitions
├── build_fm1.sh                 # Build script for FM-1 target
├── host_test.sh                 # Host-mode testing script
└── BUILD.md                     # Detailed build instructions
```

## Key Components

### 1. Audio Callback (`app_audio`)

The audio ISR calls `br_drum_engine_process()` to generate drum samples:

```c
static void app_audio(int32_t *out, uint32_t n)
{
    // Process BR-DRUM engine (generates Q15 samples)
    br_drum_engine_process(&engine, &out_buffer, n);
    
    // Copy to output buffer (L R L R interleaved)
    for (uint32_t i = 0; i < n; i++) {
        out[2*i]     = out_buffer[i];  // Left
        out[2*i + 1] = out_buffer[i];  // Right
    }
}
```

**Constraints:**
- Must complete within 5.8ms (target <2.9ms)
- No flash access, no screen drawing, no waiting
- Output is Q15 (±32767), already zeroed by platform

### 2. MIDI Input Handling

Two MIDI inputs are supported:
- **USB MIDI**: Class-compliant, polled at 2kHz
- **TRS MIDI IN**: 31250 baud, polled at 2kHz

```c
static void handle_midi_input(void)
{
    uint8_t status, d1, d2;
    int source;
    
    while ((source = midi_get(&status, &d1, &d2)) != 0) {
        if (status & 0xF0) == 0x90) {  // Note on
            int note = d1;
            float velocity = d2 / 127.0f;
            br_drum_trigger_note(&engine, note, velocity);
        }
    }
}
```

### 3. Control Mapping

FM-1 controls map to drum parameters:

**Keys (27 keys, F3-G5):**
- Each key triggers a drum sound (GM drum kit mapping)
- Default: Key 0 = C3 (note 36), Key 26 = E5 (note 81)

**Encoders (7 encoders):**
- ENC_SELECT: Navigate menus
- ENC_ALGORITHM: Select drum synthesis algorithm
- ENC_KNOB1-4: Adjust parameters (volume, decay, tone, etc.)
- **KNOB1/KNOB2: Grids XY position control (in GRIDS mode)**
- ENC_PRESETS: Select preset/pattern

**Buttons (14 buttons):**
- BTN_OCT_DOWN/UP: Octave shift
- BTN_PLAY: Start/stop sequencer
- BTN_REC: Record pattern
- **BTN_SEQ: Cycle through sequencing modes for selected row**
- **BTN_SEL: Select which drum row to edit**
- BTN_FX: Effects page
- BTN_ENV: Envelope controls
- BTN_LFO: LFO controls

### 5. Multi-Mode Row Sequencer

The FM-1 firmware includes a sophisticated multi-mode row sequencer where each of the 10 drum rows can be set independently to one of five sequencing modes:

#### Sequencing Modes

**RANDOM Mode**
- Stochastic triggering with configurable probability (0-127)
- Higher probability = more frequent triggers
- Accents on high random values (>100)
- Good for generative/ambient patterns

**EUCLIDEAN Mode**
- Bjorklund algorithm for even pulse distribution
- Configurable number of pulses (1-32) across 32 steps
- Creates musically interesting rhythmic patterns
- Accents on first pulse of each cycle

**GRIDS Mode**
- Inspired by Mutable Instruments Grids
- 5x5 XY map of pattern nodes with bilinear interpolation
- KNOB1 controls X position, KNOB2 controls Y position
- Morphs smoothly between different rhythmic patterns
- 3 parts: BD (bass drum), SD (snare), HH (hi-hat)

**MIDI Mode**
- External MIDI input passthrough
- Notes from USB or TRS MIDI trigger drums directly
- Useful for live performance with external controllers

**TURING Mode**
- Cellular automaton evolution from seed
- Generates complex, evolving patterns
- Configurable seed length (4-16 bits) and mutation rate
- Pattern evolves over 3 generations for complexity

#### Row Selection

Each drum row can be configured independently:
- Row 0: KICK (bass drum)
- Row 1: SNARE
- Row 2: HH CL (closed hi-hat)
- Row 3: HH OP (open hi-hat)
- Row 4: CLAP
- Row 5: TOM LO (low tom)
- Row 6: TOM MD (mid tom)
- Row 7: TOM HI (high tom)
- Row 8: RIM (rimshot)
- Row 9: COWB (cowbell)

Use **SEL** button to cycle through rows, **SEQ** button to change the mode for the selected row.

#### Implementation Details

The row sequencer is implemented in `core/sequencer/row_sequencer.c` and uses fixed-point arithmetic only (no float, no malloc). The Grids pattern generator (`core/sequencer/grids.c`) provides the XY map interpolation with bilinear filtering between the 25 pattern nodes.

All sequencing modes share a common 32-step clock at the current BPM (default 120). The sequencer advances one step per eighth note, generating trigger and accent flags for each row based on its mode.

### 4. Engine Initialization

```c
static void init_engine(void)
{
    engine = br_drum_engine_create();
    if (!engine) {
        // Error: out of memory (should not happen on FM-1)
        while (1);
    }
    
    br_drum_engine_set_profile(engine, BR_DRUM_PROFILE_EMBEDDED);
    engine->sample_rate = 44100;
    engine->master_volume = 32767;  // Q15 full scale
}
```

## Build Process

### Prerequisites

1. **JieLi Toolchain**: pi32v2 clang compiler
   - Location: `~/.jieli/toolchain` (or set `JIELI_TOOLCHAIN`)
   - Install: `tools/get_toolchain.sh` from Dinghy repo

2. **JieLi AC79 SDK**: Version 1.2.1_2023-12-13
   - Location: `~/fw-AC79_AIoT_SDK` (or set `AC79_SDK`)
   - Download from Gitee

3. **Python 3**: With Pillow, mido, python-rtmidi

### Building for FM-1

```bash
cd platforms/fm1
./build_fm1.sh
```

This will:
1. Compile the adapter with Dinghy's platform.c
2. Link against BR-DRUM core library
3. Generate `build/brdrum.fwsc` (installable package)

### Host-Mode Testing

Test without hardware using Dinghy's host mode:

```bash
cd platforms/fm1
./host_test.sh
```

This compiles with `-DDINGHY_HOST` and runs on Linux, producing:
- `build/host/brdrum.wav`: Audio output
- `build/host/brdrum-*.png`: Screen captures

### Installing to FM-1

```bash
# Connect FM-1 via USB
python3 tools/fm1_install.py build/brdrum.fwsc

# Get device info
python3 tools/fm1_install.py --info
```

## Performance Considerations

### Audio ISR Budget

At 44.1kHz with 256-frame blocks:
- **Budget**: 5.8ms per block
- **Target**: <2.9ms (leaves headroom for USB/key scan interrupts)
- **Per-frame**: ~22.7µs available

### Optimization Strategies

1. **Block-based processing**: Update envelopes/filters every 16-32 frames, not per-sample
2. **Fixed-point math**: All operations in Q15/Q12 (no float/double)
3. **Precomputed constants**: Calculate values on host, embed as literals
4. **Voice stealing**: Fixed 16-voice pool, no dynamic allocation
5. **Measure with `fm1_ticks()`**: Profile hot paths

### Memory Layout

```
Flash (1 MiB):
  - App code + constants: 568 KB (XIP from flash)
  - Update staging: ~128 KB
  - Storage regions: ~300 KB

RAM:
  .data + .bss: 96 KB (globals, statics)
  Pool: 336 KB (large buffers, zeroed at boot)
  Stack: 24 KB (keep arrays off stack!)
```

## MIDI Implementation

### GM Drum Kit Mapping

Standard General MIDI drum notes (35-81):
- 35-36: Bass drums
- 37-40: Side stick, snare
- 41-43: Tom-toms
- 42, 44, 46: Hi-hats
- 49-57: Cymbals, ride
- 54-57: Tambourine, bells

### MIDI Clock Sync

Use Dinghy's `kit_clock.h` for tempo synchronization:

```c
#define CLOCK_TICK(tick, ofs) my_tick(tick, ofs)
#include "kit_clock.h"

static void app_audio(int32_t *out, uint32_t n) {
    clock_audio(n);  // Run transport first
    // ... render audio ...
}
```

## Debugging

### Crash Recovery

If firmware crashes:
1. Red screen shows vector, PC, return address
2. Look up PC in `build/brdrum.dis` (disassembly)
3. FM-1 auto-restarts after 8 seconds

### USB Rescue Mode

Force rescue mode:
- Hold **OCT-** while powering on
- Device appears as "WL82 UBOOT1.00" USB mass storage
- Use `python3 tools/fm1_install.py` to reinstall

### Performance Profiling

Measure audio ISR timing:

```c
uint32_t t0 = fm1_ticks();
// ... audio processing ...
uint32_t elapsed_us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
// Should be < 2900 µs (2.9ms)
```

## Known Issues

1. **No hardware MIDI OUT**: Only USB MIDI output supported
2. **Flash erase stalls audio**: Save settings when silent (2s after last change)
3. **Screen DMA blocks**: Use `LCD_IDLE` hook for MIDI/keys during redraw

## References

- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **API Documentation**: `docs/API.md` in Dinghy repo
- **Chip Rules**: `docs/RULES.md` in Dinghy repo
- **FM-1 Constraints**: `/home/julesd/Work/BR-Drum/docs/fm1-constraints.md`

## License

GPL-3.0-only (inherited from Dinghy framework)