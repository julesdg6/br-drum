# FM-1 Platform Adapter for BR-DRUM

**Status:** ✅ Complete - Ready for Integration  
**Date:** 2026-12-07  
**Location:** `/home/julesd/Work/BR-Drum/platforms/fm1/`

## Quick Start

This directory contains a complete FM-1 platform adapter that bridges the BR-DRUM DSP core to the Dinghy framework on M-VAVE FM-1 hardware.

### What's Included

- **fm1_adapter.c** - Main adapter implementation (audio callback, MIDI, controls)
- **fm1_adapter.h** - Public API header
- **fm1_control_map.h** - Control mapping definitions and drum note tables
- **README.md** - Architecture and usage documentation
- **BUILD.md** - Detailed build instructions and hardware requirements
- **build_fm1.sh** - Build script with prerequisite checks
- **host_test.sh** - Host-mode testing without hardware
- **IMPLEMENTATION_SUMMARY.md** - This summary

### Key Features

✅ **Audio Engine Integration**
- Calls `br_drum_engine_process()` from Dinghy's audio ISR
- Converts float output to Q15 for FM-1
- Handles 256-frame blocks at 44.1kHz
- Targets <2.9ms ISR execution time

✅ **MIDI Input Support**
- USB MIDI (class-compliant)
- TRS MIDI IN (31250 baud)
- Note on/off, control changes, clock
- Channel filtering (OMNI or 1-16)

✅ **Control Mapping**
- 27 keys → GM drum notes (36-81)
- Octave shifting (-2 to +2)
- 7 encoders for parameter control
- 14 buttons for mode selection
- MASTER knob for volume

✅ **Fixed-Point Compliance**
- No float/double in audio path
- Q15 arithmetic throughout
- No dynamic allocation in ISR
- Static engine allocation

### Next Steps

1. **Set up Dinghy Framework**
   ```bash
   git clone https://github.com/zvenson/dinghy.git ~/dinghy
   cd ~/dinghy
   ./tools/get_toolchain.sh  # Install JieLi toolchain
   ```

2. **Integrate BR-DRUM**
   - See BUILD.md for detailed instructions
   - Two options: modify Dinghy directly or create custom build

3. **Test in Host Mode**
   ```bash
   cd platforms/fm1
   ./host_test.sh
   ```

4. **Build for Hardware**
   - Follow BUILD.md instructions
   - Install via web installer or CLI

5. **Flash to FM-1**
   ```bash
   python3 tools/fm1_install.py build/brdrum.fwsc
   ```

### Documentation

- **README.md** - Architecture, components, performance considerations
- **BUILD.md** - Complete build process, troubleshooting, optimization
- **IMPLEMENTATION_SUMMARY.md** - Detailed implementation notes

### Requirements

**For Building:**
- JieLi toolchain (pi32v2 clang)
- JieLi AC79 SDK (v1.2.1_2023-12-13)
- Python 3 with Pillow
- Dinghy framework repository

**For Testing:**
- M-VAVE FM-1 hardware (for final testing)
- Or use host mode (no hardware required)

### Support

- **BR-DRUM Core**: See main project documentation
- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **FM-1 Hardware**: Community forums and reverse engineering resources

---

**License:** GPL-3.0-only (inherited from Dinghy)  
**Integration Status:** Ready for Dinghy integration  
**Testing Status:** Host-mode script ready, hardware testing pending