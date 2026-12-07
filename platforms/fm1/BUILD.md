# FM-1 Build Process and Hardware Requirements

## Overview

This document describes how to build BR-DRUM for the M-VAVE FM-1 embedded target using the Dinghy framework.

## Hardware Requirements

### M-VAVE FM-1 Specifications

- **MCU**: JieLi AC791N (pi32v2 architecture, 240 MHz)
- **RAM**: 96KB .data/.bss + 336KB pool (zeroed at boot)
- **Flash**: 1MB SPI NOR (Puya P25Q80H)
- **Display**: 240×240 TFT LCD (ST7789, 16-bit color)
- **Audio**: I2S output, 44.1kHz, Q15 fixed-point
- **Input**: 27 keys, 14 buttons, 7 encoders, MASTER knob
- **MIDI**: USB class-compliant + TRS MIDI IN (31250 baud)
- **Storage**: ~300KB available for user data

### Development Hardware

To develop and test BR-DRUM for FM-1, you need:

1. **M-VAVE FM-1 unit** (the target hardware)
2. **USB-C cable** (for programming and MIDI)
3. **Linux development machine** (x86-64 recommended)
   - Or macOS/Windows with Docker support
4. **Optional**: Logic analyzer for debugging I2S/audio issues

## Software Requirements

### Required Tools

1. **JieLi Toolchain** (pi32v2 clang compiler)
   - Location: `~/.jieli/toolchain` or `$JIELI_TOOLCHAIN`
   - Contains: `pi32v2/bin/clang`, linker, binutils
   - Install script: `tools/get_toolchain.sh` from Dinghy repo

2. **JieLi AC79 SDK**
   - Version: AC79NN_SDK_V1.2.1_2023-12-13 (tested)
   - Location: `~/fw-AC79_AIoT_SDK` or `$AC79_SDK`
   - Download from Gitee (JieLi's official repository)
   - Required files:
     - `cpu/wl82/tools/uboot.boot`
     - `cpu/wl82/tools/cfg_tool.bin`
     - `cpu/wl82/cfg/eq_cfg_hw.bin`

3. **Python 3** (3.7+)
   - Packages: Pillow, mido, python-rtmidi
   - Install: `pip3 install Pillow mido python-rtmidi`

4. **Docker** (optional, for macOS/Windows)
   - Used to run Linux x86-64 toolchain in container
   - Image: `debian:bookworm-slim`

### Optional Tools

- **Ghidra** with ghidra-jieli processor module (for disassembly)
- **FM-1 Mirror** (for screen mirroring to computer)
- **Logic analyzer** (for I2S debugging)

## Build Process

### Step 1: Set Up Environment

```bash
# Set environment variables (add to ~/.bashrc or ~/.zshrc)
export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"
export AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
export PYTHON=python3
```

### Step 2: Obtain Dinghy Framework

The FM-1 adapter integrates with the Dinghy framework, which provides:
- Hardware abstraction layer (platform.c)
- USB MIDI, audio, and storage drivers
- Input scanning (keys, buttons, encoders)
- Screen drawing API
- Flash storage system

```bash
# Clone Dinghy repository
git clone https://github.com/zvenson/dinghy.git ~/dinghy
cd ~/dinghy

# Get the toolchain (if not already installed)
./tools/get_toolchain.sh
```

### Step 3: Integrate BR-DRUM into Dinghy

There are two approaches:

#### Option A: Modify Dinghy Directly (Recommended for Development)

1. **Copy BR-DRUM core files into Dinghy:**
   ```bash
   cd ~/dinghy/firmware/src
   
   # Create BR-DRUM directory
   mkdir -p brdrum_core
   
   # Copy core DSP and engine files
   cp /path/to/BR-Drum/core/dsp/*.c brdrum_core/
   cp /path/to/BR-Drum/core/dsp/*.h brdrum_core/
   cp /path/to/BR-Drum/core/engines/*.c brdrum_core/
   cp /path/to/BR-Drum/core/engines/*.h brdrum_core/
   ```

2. **Replace dinghy.c with BR-DRUM adapter:**
   ```bash
   # Backup original
   mv firmware/src/dinghy.c firmware/src/dinghy_backup.c
   
   # Copy BR-DRUM FM-1 adapter
   cp /path/to/BR-Drum/platforms/fm1/fm1_adapter.c firmware/src/brdrum_fm1.c
   ```

3. **Modify the adapter to include platform.c:**
   
   At the top of `brdrum_fm1.c`, add:
   ```c
   #include "platform.c"  // This includes all Dinghy hardware APIs
   ```

4. **Update build configuration:**
   
   Edit `tools/build.py` and change:
   ```python
   PRODUCT = "BRDRUM_990"  # Your product identity
   SCREEN_NAME = "BR-DRUM"
   SCREEN_COLOUR = 0x07E0  # Green (RGB565)
   ```

#### Option B: Create Custom Build Script

Create a standalone build script that compiles BR-DRUM separately and links with Dinghy's platform code. This is more complex but keeps BR-DRUM independent.

### Step 4: Build for FM-1

```bash
cd ~/dinghy

# Build release version
./build.sh --release 1.0

# Or build development version
./build.sh
```

**Build outputs:**
- `build/brdrum.bin` - App binary
- `build/loader/ota.bin` - Update loader
- `build/brdrum.fwsc` - Installable package (for web installer)
- `build/brdrum.dis` - Disassembly (for debugging)

**Build checks:**
The build will fail if:
- Image size exceeds 568KB flash limit
- RAM usage (.data + .bss) exceeds 96KB
- Pool memory exceeds 336KB
- Code accesses chip ROM addresses (0xFFC00000..0xFFCFFFFF)
- Hardware register access outside `hal/` directory

### Step 5: Test in Host Mode (Optional)

Before flashing to hardware, test on your computer:

```bash
cd ~/dinghy

# Compile with host mode
cc -O2 -Wall -DDINGHY_HOST \
   -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
   -o build/host/brdrum firmware/src/brdrum_fm1.c

# Run (produces WAV and PNG files)
build/host/brdrum build/host/brdrum

# Output:
# - build/host/brdrum.wav (audio)
# - build/host/brdrum-*.ppm (screens, convert to PNG with PIL)
```

### Step 6: Install to FM-1 Hardware

#### Method 1: Web Installer (Recommended)

1. Connect FM-1 via USB-C
2. Open https://felucca.xyz/fm1-installer/ in Chrome or Edge
3. Select `build/brdrum.fwsc`
4. Click "Install"

#### Method 2: Command Line

```bash
# Install firmware
python3 tools/fm1_install.py build/brdrum.fwsc

# Get device info
python3 tools/fm1_install.py --info

# Enter rescue mode (if needed)
python3 tools/fm1_install.py --rescue
```

#### Method 3: Manual USB Mass Storage

If the firmware crashes and enters rescue mode:

1. FM-1 appears as "WL82 UBOOT1.00" USB mass storage
2. Copy `build/brdrum.bin` to the device
3. Safely eject and power cycle

### Step 7: Verify Installation

1. Power on FM-1
2. Check screen shows "BR-DRUM" logo
3. Press keys to trigger drum sounds
4. Connect MIDI controller and test note input
5. Verify USB audio appears in DAW (if enabled)

## Troubleshooting

### Build Failures

**"JieLi toolchain not found"**
```bash
# Install toolchain
cd ~/dinghy
./tools/get_toolchain.sh
```

**"AC79 SDK not found"**
- Download AC79NN_SDK_V1.2.1_2023-12-13 from Gitee
- Extract to `~/fw-AC79_AIoT_SDK`
- Verify: `ls ~/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot`

**"Image too big"**
- Check code size: `size build/brdrum.bin`
- Optimize with `-Os` (already default)
- Remove unused features (e.g., disable USB audio if not needed)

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
1. Look up PC in `build/brdrum.dis`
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
- Budget: 5.8ms per 256-frame block
- Target: <2.9ms (leaves headroom)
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

## Optimization Tips

### Fixed-Point Math

All DSP must use fixed-point (no float/double):

```c
// Good: Q15 arithmetic
int32_t result = (a * b) >> 15;

// Bad: Float (will fail to link)
float result = a * b;
```

### Precompute Constants

Calculate values on host, embed as literals:

```c
// On computer: calculate frequency increment
double inc = 440.0 * 4294967296.0 / 44100.0;  // A4 note
uint32_t inc_fixed = (uint32_t)inc;

// In firmware: use precomputed value
#define A4_PHASE_INC 42748651u  // Precomputed
```

### Block Processing

Update slow-changing parameters less frequently:

```c
// Update envelope every 16 frames, not every sample
if (frame_counter % 16 == 0) {
    update_envelope_coefficients();
}
```

### Memory Layout

Use `.pool` section for large buffers:

```c
// Large buffer in pool (zeroed at boot, doesn't count against .bss)
static int16_t delay_line[65536] __attribute__((section(".pool")));
```

## References

- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **Dinghy API Docs**: `docs/API.md` in Dinghy repo
- **Chip Rules**: `docs/RULES.md` in Dinghy repo
- **FM-1 Constraints**: `/home/julesd/Work/BR-Drum/docs/fm1-constraints.md`
- **JieLi AC79 SDK**: Gitee (requires account)
- **Ghidra Jieli Module**: https://github.com/dorfball/ghidra-jieli

## Support

For issues specific to:
- **BR-DRUM core**: See main BR-DRUM documentation
- **Dinghy framework**: See Dinghy GitHub issues
- **FM-1 hardware**: See FM-1 community forums
- **JieLi toolchain**: Contact JieLi support or community

## License

This build process documentation is provided as-is for BR-DRUM project.
The Dinghy framework is GPL-3.0-only licensed.