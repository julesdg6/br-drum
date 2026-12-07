# BR-DRUM FM-1 Firmware: Build and Testing Guide

Complete guide for building, testing, and deploying BR-DRUM firmware for the M-VAVE FM-1.

## Table of Contents

1. [Overview](#overview)
2. [Prerequisites](#prerequisites)
3. [Building the Firmware](#building-the-firmware)
4. [Testing Without Hardware](#testing-without-hardware)
5. [Testing with fm1-emu](#testing-with-fm1-emu)
6. [Installing on FM-1 Hardware](#installing-on-fm1-hardware)
7. [Troubleshooting](#troubleshooting)
8. [Development Workflow](#development-workflow)

## Overview

BR-DRUM for FM-1 is a drum machine firmware built on the [Dinghy framework](https://github.com/zvenson/dinghy). The firmware runs on the M-VAVE FM-1, a pocket synthesizer with a JieLi AC791N chip.

### Key Features

- **TR-808/908-style drums**: Kick, snare, hi-hat, clap, toms, rimshot, cowbell
- **Fixed-point synthesis**: Q15/Q12 arithmetic (no FPU required)
- **MIDI support**: USB and TRS jack input
- **Panel control**: 27 keys, buttons, encoders
- **Web installer**: Install firmware via browser
- **Emulator testing**: Run in WebAssembly emulator without hardware

### Architecture

```
BR-DRUM Repository
├── core/                    # Shared DSP engine (float-based, for desktop)
├── platforms/
│   └── fm1/
│       ├── firmware/
│       │   └── brdrum_fm1.c    # FM-1 app (fixed-point, self-contained)
│       ├── build_firmware.sh   # Build script
│       └── README_BUILD.md     # Build documentation
├── webapp/
│   ├── installer/            # Web installer (WebMIDI)
│   └── emulator/             # fm1-emu integration
└── docs/
    └── fm1-constraints.md   # Hardware constraints
```

## Prerequisites

### Required Software

1. **JieLi Toolchain** (pi32v2 clang compiler)
   ```bash
   cd ~/dinghy
   ./tools/get_toolchain.sh
   ```
   Installs to `~/.jieli/toolchain`

2. **JieLi AC79 SDK**
   - Download `AC79NN_SDK_V1.2.1_2023-12-13` from Gitee
   - Extract to `~/fw-AC79_AIoT_SDK`
   - Verify: `ls ~/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot`

3. **Dinghy Framework**
   ```bash
   git clone https://github.com/zvenson/dinghy.git ~/dinghy
   ```

4. **Python 3** with Pillow
   ```bash
   pip3 install Pillow
   ```

### Optional Software

- **Rust** (for building fm1-emu's wasm module)
- **Node.js** (for fm1-emu tooling)
- **fm1-live** (desktop emulator for headless testing)

## Building the Firmware

### Quick Build

```bash
cd /home/julesd/Work/BR-Drum/platforms/fm1
./build_firmware.sh
```

**Output:** `build/fm1/brdrum.fwsc`

### Release Build

```bash
./build_firmware.sh --release 1.0
```

**Output:** `build/fm1/brdrum-1.0.fwsc`

### What the Build Does

1. **Prepares Dinghy build tree:**
   - Copies `brdrum_fm1.c` into `~/dinghy/firmware/src/`
   - Modifies `tools/build.py` to compile BR-DRUM instead of the sine synth
   - Sets product identity to `FM-1_980` (BR-DRUM's identity)

2. **Runs Dinghy build:**
   - Compiles with JieLi toolchain (`pi32v2/bin/clang`)
   - Links with Dinghy's platform code
   - Generates update loader (`ota.bin`)
   - Packages as `.fwsc` (installable firmware package)

3. **Checks constraints:**
   - Image size ≤ 568 KB (flash code space)
   - RAM (.data + .bss) ≤ 96 KB
   - Pool memory ≤ 336 KB
   - No float/double in audio path
   - No hardware register access outside `hal/`

4. **Copies outputs:**
   - `brdrum.bin` - App binary
   - `brdrum.fwsc` - Installable package
   - `brdrum.dis` - Disassembly (for debugging)
   - `ota.bin` - Update loader

### Build Outputs

```
build/fm1/
├── brdrum.bin          # App binary (runs on FM-1)
├── brdrum.fwsc         # Installable package
├── brdrum.dis          # Disassembly
└── ota.bin             # Update loader
```

## Testing Without Hardware

### Host Mode (Fastest)

Test the firmware on your computer without any emulator:

```bash
cd ~/dinghy
cc -O2 -Wall -Wno-unused-function -DDINGHY_HOST    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen    -o build/host/brdrum firmware/src/brdrum_fm1.c

./build/host/brdrum build/host/brdrum
```

**Outputs:**
- `build/host/brdrum.wav` - Audio output (WAV file)
- `build/host/brdrum-*.ppm` - Screen captures at 1000 ms and 3000 ms

**Convert PPM to PNG:**
```python
from PIL import Image
Image.open('build/host/brdrum-1000.ppm').save('build/host/brdrum-1000.png')
```

### Host Mode with Scripted Input

Create a script file (`test_script.txt`):
```
200 keys 0x80          # Key at 200 ms (bit 7 = C4)
700 keys 0xC400        # Chord at 700 ms (+ E4, G4)
1500 keys 0            # Release at 1500 ms
1700 midi 0x90 60 100  # MIDI note on at 1700 ms (C4, velocity 100)
2300 midi 0x80 60 0    # MIDI note off at 2300 ms
```

Run with script:
```bash
./build/host/brdrum build/host/brdrum test_script.txt
```

## Testing with fm1-emu

### Option 1: Web Emulator (Easiest)

1. **Open fm1-emu:**
   https://joakimeriksson.github.io/fm1-emu/

2. **Load BR-DRUM:**
   - Click "Open .fwsc..."
   - Select `build/fm1/brdrum.fwsc`
   - Click "Start"

3. **Play:**
   - Use computer keyboard (keys map to FM-1 keys)
   - Connect MIDI keyboard (USB or Bluetooth)
   - Screen shows BR-DRUM's output

### Option 2: Desktop Emulator (fm1-live)

Download `fm1-live` from [fm1-emu releases](https://github.com/joakimeriksson/fm1-emu/releases).

**Run with GUI:**
```bash
./fm1-live --fwsc /home/julesd/Work/BR-Drum/build/fm1/brdrum.fwsc
```

**Headless testing:**
```bash
# Run for 5 seconds, capture screen
FM1_BENCH_KEYS='500:C4,500:E4,500:G4'   ./fm1-live --fwsc build/fm1/brdrum.fwsc --shot 5000

# Outputs: work/panel.ppm (screen at 5000 ms)
```

**Record audio:**
```bash
./fm1-live --fwsc build/fm1/brdrum.fwsc --record work/ --shot 5000

# Outputs:
# - work/000000.ppm, work/000016.ppm, ... (frames every 16 ms)
# - work/audio.raw (44.1 kHz stereo s16le)
```

### Option 3: Build fm1-emu from Source

For full integration or custom testing:

```bash
git clone https://github.com/joakimeriksson/fm1-emu.git
cd fm1-emu

# Install Rust and wasm32 target
rustup target add wasm32-unknown-unknown

# Build web module
./web/build.sh

# Outputs: web/dist/fm1_web.wasm and supporting files
```

Copy to BR-DRUM's emulator directory:
```bash
cp -r fm1-emu/web/dist/* /home/julesd/Work/BR-Drum/webapp/emulator/
```

See `webapp/emulator/README_EMULATOR.md` for integration details.

## Installing on FM-1 Hardware

### Method 1: Web Installer (Recommended)

1. **Connect FM-1** via USB-C
2. **Open web installer:**
   https://julesdg6.github.io/br-drum/webapp/installer/
3. **Select firmware:**
   - Click "Choose File"
   - Select `build/fm1/brdrum.fwsc`
4. **Install:**
   - Click "Install"
   - Wait for completion (don't disconnect)
5. **Verify:**
   - FM-1 restarts automatically
   - Screen shows "BR-DRUM"

### Method 2: Command Line

```bash
cd ~/dinghy
python3 tools/fm1_install.py /home/julesd/Work/BR-Drum/build/fm1/brdrum.fwsc
```

**Options:**
- `--port NAME` - Specify USB port (if multiple FM-1s connected)
- `--yes` - Skip confirmation prompts
- `--force` - Force install even if identity doesn't match

### Method 3: Manual USB Mass Storage (Rescue Mode)

If the firmware crashes and enters rescue mode:

1. **Enter rescue mode:**
   - Hold OCT- button while powering on
   - FM-1 appears as "WL82 UBOOT1.00" USB mass storage

2. **Copy firmware:**
   ```bash
   cp build/fm1/brdrum.bin /media/USBDRIVE/
   ```

3. **Eject and power cycle:**
   - Safely eject the device
   - Power off, then power on

## Troubleshooting

### Build Failures

**"JieLi toolchain not found"**
```bash
cd ~/dinghy
./tools/get_toolchain.sh
```

**"AC79 SDK not found"**
- Download AC79NN_SDK_V1.2.1_2023-12-13 from Gitee
- Extract to `~/fw-AC79_AIoT_SDK`
- Verify: `ls ~/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot`

**"Image too big"**
- Check code size: `size build/fm1/brdrum.bin`
- The FM-1 has 568 KB of flash for code
- Remove unused features if needed

**"RAM too big"**
- Move large arrays to `.pool` section:
  ```c
  static int16_t buffer[65536] __attribute__((section(".pool")));
  ```

### Runtime Issues

**FM-1 doesn't boot (black screen)**
- Enter rescue mode: Hold OCT- while powering on
- Reinstall firmware via web installer

**Audio crackles or drops out**
- Check ISR timing: Add `fm1_ticks()` measurements
- Reduce voice count or simplify DSP
- Ensure no flash access in audio path

**MIDI not working**
- Check USB cable (data, not charge-only)
- Verify MIDI channel settings
- Test with different MIDI controller

**Screen stays black**
- Check backlight: Should be controlled by platform.c
- Verify LCD init in boot sequence
- Check for crash screen (red with hex codes)

### Debugging

**Crash screen shows PC address:**
1. Look up PC in `build/fm1/brdrum.dis`
2. Find the function and line number
3. Check for null pointers, array bounds, division by zero

**Performance profiling:**
```c
uint32_t t0 = fm1_ticks();
// ... code to measure ...
uint32_t elapsed = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
printf("Elapsed: %u µs\n", elapsed);
```

**Audio ISR timing:**
- Budget: 5.8 ms per 256-frame block
- Target: <2.9 ms (leaves headroom)
- Measure in `app_audio()`:
  ```c
  static void app_audio(int32_t *out, uint32_t n) {
      uint32_t t0 = fm1_ticks();
      // ... processing ...
      uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
      if (us > 2900) {
          // Warning: ISR running slow
      }
  }
  ```

## Development Workflow

### Iterative Development

1. **Edit firmware:**
   ```bash
   vim platforms/fm1/firmware/brdrum_fm1.c
   ```

2. **Test in host mode (fast):**
   ```bash
   cd ~/dinghy
   cc -O2 -Wall -DDINGHY_HOST ... -o build/host/brdrum firmware/src/brdrum_fm1.c
   ./build/host/brdrum build/host/brdrum
   # Check build/host/brdrum.wav and *.ppm
   ```

3. **Build for FM-1:**
   ```bash
   cd platforms/fm1
   ./build_firmware.sh
   ```

4. **Test in emulator:**
   - Load `build/fm1/brdrum.fwsc` in fm1-emu
   - Test keyboard and MIDI input
   - Verify audio and screen

5. **Install on hardware:**
   - Use web installer or `fm1_install.py`
   - Test on actual FM-1

### Continuous Integration

For automated testing:

```bash
# Build firmware
./build_firmware.sh

# Host tests
cd ~/dinghy
tests/run_host.sh

# Emulator tests (if fm1-live is available)
fm1-live --fwsc build/fm1/brdrum.fwsc --bench 5000

# Check outputs for correctness
```

### Version Control

- Commit firmware changes to git
- Tag releases: `git tag v1.0 && git push --tags`
- Attach `.fwsc` to GitHub release
- Update web installer to point to new version

## References

- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **Dinghy API Docs**: `docs/API.md` in Dinghy repo
- **fm1-emu**: https://github.com/joakimeriksson/fm1-emu
- **FM-1 Constraints**: `/home/julesd/Work/BR-Drum/docs/fm1-constraints.md`
- **JieLi AC79 SDK**: Gitee (requires account)

## License

This firmware is provided as-is for the BR-DRUM project.
The Dinghy framework is GPL-3.0-only licensed.
fm1-emu is MIT licensed.
