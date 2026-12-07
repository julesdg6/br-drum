# BR-DRUM v0.1.0 Release Notes

**Release Date:** 2026-12-07  
**Platform Support:** Linux x86-64 (LV2 plugin + standalone utility)  
**License:** Open source (see LICENSE file)

## Overview

BR-DRUM is an open-source, cross-platform, synthesis-first hybrid drum machine. This release provides the core DSP engine and platform implementations for Linux.

## What's Included

### LV2 Plugin (Linux x86-64)
- Native LV2 instrument plugin
- Compatible with major DAWs (Ardour, Qtractor, Renoise, etc.)
- MIDI input support (Atom-based)
- Stereo audio output
- Host tempo synchronization
- Multiple independent instances
- Real-time safe processing

### Standalone Utility
- Command-line drum machine renderer
- WAV file generation from kit definitions
- Pattern rendering support
- Batch processing capability
- Testing and benchmarking tool

### Assets
- **TR-808 Basic Kit**: Classic 808 drum emulation (synthetic engine)
- **Acoustic Basic Kit**: Sample-based acoustic drum kit
- Sample format support for PCM playback

## Installation

### LV2 Plugin
```bash
# Extract archive
tar -xzf br-drum-v0.1.0-linux-x86_64.tar.gz

# Install to user directory
mkdir -p ~/.lv2
cp -r br-drum-v0.1.0-linux-x86_64/lv2/br-drum.lv2 ~/.lv2/
```

### Standalone Utility
```bash
# Extract archive
tar -xzf br-drum-v0.1.0-linux-x86_64.tar.gz

# Make executable
chmod +x br-drum-v0.1.0-linux-x86_64/bin/br-standalone

# Test
./br-drum-v0.1.0-linux-x86_64/bin/br-standalone --render test.wav
```

## Building from Source

```bash
git clone https://github.com/julesdg6/br-drum.git
cd br-drum
git checkout v0.1.0

mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

**Requirements:**
- CMake 3.16+
- C11-compatible compiler (GCC, Clang)
- LV2 development headers (for plugin builds)

## Known Limitations

- FM-1 firmware not included in this release (coming soon)
- Acoustic samples are synthesized placeholders (replace with CC0 recordings)
- Zynthian integration requires manual setup

## Checksums

All files include SHA256 checksums for verification:
```bash
sha256sum -c br-drum-v0.1.0-linux-x86_64-checksums.txt
```

## Documentation

- **Installation Guide:** docs/INSTALLATION.md
- **Quick Start:** docs/QUICKSTART.md
- **Sample Licenses:** docs/SAMPLE_LICENSES.md

## Future Releases

- FM-1 embedded firmware with web installer
- Additional acoustic drum kits (CC0/public domain)
- Zynthian native integration packages
- Pattern sequencing and algorithmic rhythm generation
- GUI for parameter editing

## Support

- **Issues:** https://github.com/julesdg6/br-drum/issues
- **Documentation:** See docs/ directory
- **License:** Open source (see LICENSE file)

---

**Repository:** https://github.com/julesdg6/br-drum  
**Version:** v0.1.0
