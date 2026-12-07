# BR-DRUM FM-1 Firmware Build

This directory contains the firmware source and build system for running BR-DRUM on the M-VAVE FM-1 hardware.

## Overview

BR-DRUM for FM-1 is built on the [Dinghy framework](https://github.com/zvenson/dinghy), a minimal FM-1 firmware foundation that provides:
- Hardware abstraction (USB, MIDI, screen, keys, flash)
- Fixed-point audio ISR framework
- Update loader and web installer support
- Host-mode testing (run firmware on your computer without hardware)

## Files

- `firmware/brdrum_fm1.c` - The main application (like Dinghy's `dinghy.c`)
  - Implements `app_audio()` and `app_main()` as required by Dinghy's `platform.c`
  - Fixed-point drum synthesis (TR-808/908-style, Q15/Q12)
  - No float, no malloc in audio path (FM-1 constraints)
  
- `build_firmware.sh` - Build script that integrates with Dinghy's build system
  - Requires JieLi toolchain and AC79 SDK
  - Outputs `brdrum.fwsc` (installable firmware package)

- `fm1_adapter.c` - **Legacy prototype** (uses float/malloc, not for production)
  - Kept for reference; the production firmware is `firmware/brdrum_fm1.c`

## Building

### Prerequisites

1. **JieLi Toolchain** (pi32v2 clang compiler)
   ```bash
   cd ~/dinghy
   ./tools/get_toolchain.sh
   ```

2. **JieLi AC79 SDK**
   - Download `AC79NN_SDK_V1.2.1_2023-12-13` from Gitee
   - Extract to `~/fw-AC79_AIoT_SDK`

3. **Dinghy Framework**
   ```bash
   git clone https://github.com/zvenson/dinghy.git ~/dinghy
   ```

4. **Python 3** with Pillow
   ```bash
   pip3 install Pillow
   ```

### Build Steps

```bash
cd /home/julesd/Work/BR-Drum/platforms/fm1
./build_firmware.sh
```

Or for a release build:
```bash
./build_firmware.sh --release 1.0
```

**Output:** `build/fm1/brdrum.fwsc` (installable firmware package)

### What the Build Does

1. Copies `firmware/brdrum_fm1.c` into Dinghy's `firmware/src/` directory
2. Modifies Dinghy's `tools/build.py` to compile BR-DRUM instead of the sine synth
3. Runs Dinghy's build system (JieLi toolchain, linker, package maker)
4. Copies outputs back to BR-DRUM's `build/fm1/` directory

**Build outputs:**
- `brdrum.bin` - App binary (runs on FM-1)
- `brdrum.fwsc` - Installable package (for web installer or `fm1_install.py`)
- `brdrum.dis` - Disassembly (for debugging)
- `ota.bin` - Update loader

## Testing

### Host Mode (No Hardware Required)

Test the firmware on your computer without an FM-1:

```bash
cd ~/dinghy
cc -O2 -Wall -Wno-unused-function -DDINGHY_HOST \
   -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
   -o build/host/brdrum firmware/src/brdrum_fm1.c

./build/host/brdrum build/host/brdrum
```

**Outputs:**
- `build/host/brdrum.wav` - Audio output (WAV file)
- `build/host/brdrum-*.ppm` - Screen captures (convert to PNG with PIL)

### FM-1 Hardware

#### Method 1: Web Installer (Recommended)

1. Connect FM-1 via USB-C
2. Open https://julesdg6.github.io/br-drum/webapp/installer/ in Chrome or Edge
3. Select `build/fm1/brdrum.fwsc`
4. Click "Install"

#### Method 2: Command Line

```bash
cd ~/dinghy
python3 tools/fm1_install.py /home/julesd/Work/BR-Drum/build/fm1/brdrum.fwsc
```

#### Method 3: Manual USB Mass Storage (Rescue Mode)

If the firmware crashes and enters rescue mode:
1. FM-1 appears as "WL82 UBOOT1.00" USB mass storage
2. Copy `build/fm1/brdrum.bin` to the device
3. Safely eject and power cycle

## FM-1 Constraints

The FM-1 runs a JieLi AC791N chip with severe constraints:

- **No FPU**: Fixed-point arithmetic only (Q15/Q12)
- **No libgcc**: No float/double operations in the audio path
- **Audio ISR budget**: 5.8 ms per 256 frames @ 44.1 kHz
- **RAM**: 96 KB total (.data + .bss)
- **Pool memory**: 336 KB (zeroed at boot, for large buffers)
- **Flash code space**: 568 KB

The build will fail if these limits are exceeded. See `docs/fm1-constraints.md` in the BR-DRUM repo for details.

## Firmware Architecture

### Audio Path (`app_audio`)

Runs in the audio interrupt every 5.8 ms with 256 frames to fill:
- **Kick**: Sine sweep from 150 Hz down to 50 Hz
- **Snare**: Noise + 180 Hz triangle
- **Hi-hat**: High-passed noise (closed: short decay, open: long decay)
- **Clap**: Band-passed noise bursts
- **Toms**: Sine with pitch drop (low/mid/high)
- **Rimshot**: 400 Hz square + noise
- **Cowbell**: 540 + 800 Hz squares

All synthesis uses fixed-point oscillators and envelopes. No malloc, no float.

### Main Loop (`app_main`)

- Calls `platform_poll()` regularly (watchdog, USB, MASTER knob)
- Reads panel keys (F3..G5) to trigger drums
- Handles MIDI input (USB or TRS jack)
- Updates LEDs and screen

### Controls

- **Keys F3..G5** (27 keys): Trigger drums (GM drum map, notes 35..61)
- **OCT- / OCT+**: Shift the key range by octaves
- **PLAY**: Start/stop the sequencer (placeholder)
- **GLO**: Toggle the GLOBAL page (tempo, volume, kit select)
- **Encoders KNOB1-4**: Adjust parameters on the GLOBAL page
- **MASTER**: Volume (handled by platform.c)
- **MIDI in**: Notes from USB or TRS jack trigger drums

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

## References

- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **Dinghy API Docs**: `docs/API.md` in Dinghy repo
- **FM-1 Constraints**: `/home/julesd/Work/BR-Drum/docs/fm1-constraints.md`
- **JieLi AC79 SDK**: Gitee (requires account)

## License

This firmware is provided as-is for the BR-DRUM project.
The Dinghy framework is GPL-3.0-only licensed.