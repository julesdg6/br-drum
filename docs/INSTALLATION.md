# BR-DRUM Installation Guide

## Table of Contents
1. [Linux Installation](#linux-installation)
2. [FM-1 Firmware Installation](#fm-1-firmware-installation)
3. [Building from Source](#building-from-source)
4. [Verification](#verification)

---

## Linux Installation

### LV2 Plugin (Recommended for DAW users)

**Prerequisites:**
- Linux x86-64 or AArch64
- LV2-compatible host (Ardour, Qtractor, Renoise, Zynthian, etc.)
- `lv2apply` or manual file copying

**Installation Methods:**

#### Method 1: User Installation (No root required)
```bash
# Create LV2 directory if it doesn't exist
mkdir -p ~/.lv2

# Copy plugin bundle
cp -r br-drum.lv2 ~/.lv2/

# Scan for new plugins (if using lilv)
lv2apply ~/.lv2/br-drum.lv2
```

#### Method 2: System-wide Installation
```bash
# Copy to system LV2 directory
sudo cp -r br-drum.lv2 /usr/lib/lv2/

# Update plugin cache
sudo ldconfig
```

**Verification:**
1. Open your DAW
2. Add a new instrument/effect
3. Browse to "BR-DRUM" in the plugin list
4. Load the plugin - you should see the TR-808 Basic kit by default

### Standalone Utility

The standalone utility is useful for testing, batch rendering, and benchmarking.

```bash
# Make executable
chmod +x bin/br-standalone

# Test with included kit
./bin/br-standalone --kit assets/kits/tr808_basic.json --output test.wav

# Render a pattern
./bin/br-standalone --kit assets/kits/acoustic_basic.json --pattern "kick:4 snare:2 hihat:1" --bpm 120 --output demo.wav
```

**Available Options:**
- `--kit <file>`: Kit definition JSON file
- `--output <file>`: Output WAV file path
- `--bpm <number>`: Tempo in beats per minute (default: 120)
- `--pattern <string>`: Simple pattern notation
- `--duration <seconds>`: Render duration (default: 4.0)

---

## FM-1 Firmware Installation

### Prerequisites
- M-VAVE FM-1 synthesizer
- USB cable (USB-A to USB-B or USB-C, depending on your unit)
- Chrome, Edge, or other WebMIDI-compatible browser
- Custom firmware file (.bin, .hex, or .fw)

### Installation Steps

1. **Connect Your FM-1**
   - Power off the FM-1
   - Connect via USB to your computer
   - Power on the FM-1
   - The device should be recognized as a MIDI device

2. **Open the Web Installer**
   - Navigate to the BR-DRUM FM-1 web installer (provided in release or hosted online)
   - Or open `platforms/fm1/web_installer/index.html` locally

3. **Scan for Devices**
   - Click "Scan for FM-1 Devices"
   - Grant MIDI access when prompted by your browser
   - The installer should detect your FM-1

4. **Select Firmware File**
   - Click "Select Firmware File"
   - Choose your custom firmware file
   - Verify the file name and size are displayed

5. **Install Firmware**
   - Click "Install Firmware"
   - Confirm the installation prompt
   - **DO NOT disconnect the FM-1 during installation**
   - Wait for the progress bar to complete (typically 2-5 minutes)

6. **Completion**
   - The FM-1 will automatically reboot
   - The new firmware should be active immediately
   - Verify by checking the device settings or MIDI implementation

### Troubleshooting

**Device Not Detected:**
- Ensure USB cable is data-capable (not charge-only)
- Try a different USB port
- Check that FM-1 appears in your system's MIDI devices
- Restart the FM-1 and try again

**Installation Fails:**
- Verify firmware file is not corrupted
- Check available storage on FM-1
- Ensure FM-1 battery is charged (>50% recommended)
- Try a different browser (Chrome recommended)

**Device Won't Boot After Update:**
- This is rare but possible with incompatible firmware
- Contact the firmware provider for recovery instructions
- Some units may require JTAG recovery

---

## Building from Source

### Prerequisites

**Required:**
- CMake 3.16 or higher
- C11-compatible compiler (GCC 8+, Clang 7+)
- Make or Ninja build system

**Optional:**
- LV2 development headers (for plugin builds)
- Python 3.6+ (for sample generation tools)

### Build Steps

```bash
# Clone repository
git clone https://github.com/julesdg6/br-drum.git
cd br-drum

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j$(nproc)

# Install (optional)
sudo make install
```

### Build Outputs

After successful build, you'll find:
- `build/bin/br-standalone`: Standalone utility
- `build/platforms/lv2/br-drum.lv2/`: LV2 plugin bundle
- `build/libdsp.a`: Static DSP library

### Cross-Compilation

For ARM targets (Raspberry Pi, Zynthian):

```bash
# Install cross-compilation toolchain
sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu

# Configure for AArch64
cmake .. -DCMAKE_SYSTEM_NAME=Linux          -DCMAKE_SYSTEM_PROCESSOR=aarch64          -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc

# Build
make -j$(nproc)
```

---

## Verification

### Checksum Verification

All release packages include SHA256 checksums:

```bash
# Verify all files
sha256sum -c br-drum-v0.1.0-checksums.txt

# Verify specific file
sha256sum bin/br-standalone
# Compare output with checksums file
```

### Functional Testing

**LV2 Plugin:**
1. Load in DAW
2. Send MIDI notes 36-48 (drum sounds)
3. Verify audio output
4. Test tempo synchronization

**Standalone:**
```bash
./bin/br-standalone --kit assets/kits/tr808_basic.json --output test.wav
# Should generate a valid WAV file
file test.wav  # Should show "RIFF (little-endian) data, WAVE audio"
```

**FM-1 Firmware:**
1. After installation, verify device responds to MIDI
2. Check firmware version in device settings
3. Test all drum pads and controls

---

## Getting Help

- **Documentation:** See README.md and platform-specific guides
- **Issues:** https://github.com/julesdg6/br-drum/issues
- **Discussions:** GitHub Discussions (coming soon)

---

**License:** Open source (see LICENSE file)  
**Version:** 0.1.0  
**Last Updated:** December 7, 2026
