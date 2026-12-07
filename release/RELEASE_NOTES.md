# BR-DRUM v0.1.0 Release Notes

**Release Date:** December 7, 2026  
**Platform Support:** Linux x86-64 (LV2 plugin + standalone)  
**License:** Open source (see LICENSE file)

## Overview

BR-DRUM is an open-source, cross-platform, synthesis-first hybrid drum machine. This initial release provides the core DSP engine and two platform implementations: LV2 plugin for Linux DAWs and a standalone command-line utility.

## What's Included

### LV2 Plugin (Linux x86-64)
- Native VST/LV2 instrument plugin
- Compatible with major DAWs (Ardour, Qtractor, Renoise, etc.)
- MIDI input support
- Stereo audio output
- Host tempo synchronization
- Multiple independent instances

**Installation:**
```bash
# Copy to LV2 plugins directory
cp -r br-drum.lv2 ~/.lv2/
# Or system-wide
sudo cp -r br-drum.lv2 /usr/lib/lv2/
```

### Standalone Utility
- Command-line drum machine renderer
- WAV file generation from kit definitions
- Batch processing support
- Testing and benchmarking tool

**Usage:**
```bash
./bin/br-standalone --kit assets/kits/tr808_basic.json --output test.wav
```

### Assets
- **TR-808 Basic Kit**: Classic 808 drum emulation (synthetic engine)
- Sample format support ready for acoustic kits

## Building from Source

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

**Requirements:**
- CMake 3.16+
- C11-compatible compiler (GCC, Clang)
- Linux x86-64 (for pre-built binaries)

## Known Limitations

- FM-1 firmware not included in this release (coming soon)
- Acoustic sample kits pending license verification
- Zynthian integration in development

## Checksums

All files include SHA256 checksums for verification:
```bash
sha256sum -c br-drum-v0.1.0-checksums.txt
```

## Future Releases

- FM-1 embedded firmware with web installer
- Additional acoustic drum kits (CC0/public domain)
- Zynthian native integration
- Pattern sequencing and algorithmic rhythm generation

---

**Repository:** https://github.com/julesdg6/br-drum  
**Documentation:** See README.md and platform-specific guides
