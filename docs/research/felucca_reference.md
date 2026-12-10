# Felucca FM-1 Firmware Reference

This document provides comprehensive technical reference for Felucca custom firmware on the M-VAVE FM-1, focusing on features relevant to BR-Drum development and sound comparison.

## Overview

**Felucca** is open-source custom synthesizer firmware for the M-VAVE FM-1, developed by Leo Kuroshita of Hügelton Instruments. It transforms the FM-1 into a four-track, 13-engine synthesizer with a deep 64-step sequencer.

- **License:** GPL-3.0-only
- **Current Version:** 1.8.4 (as of December 2026)
- **Repository:** https://github.com/hugelton/Felucca
- **Wiki:** https://github.com/hugelton/Felucca/wiki
- **Web Editor:** https://hugelton.github.io/Felucca/

## Core Architecture

### Engine System
Felucca features **13 distinct synthesis engines**, each with factory presets categorized as BASS, LEAD, PAD, PLUCK, KEYS, DRUM, FX, or OTHER:

1. **ANALOG** - Virtual analog with two oscillators (WAVE SYNC, SUB), noise, drive, resonant filter
2. **FM6** - Classic 6-operator FM (Dexed-based) with 32 algorithms, full patch editing
3. **PHASE** - Phase distortion (ported from CrispyZebra) with wavefolder
4. **LOFI** - Chiptune engine: pulse, triangle, saw, noise, 4-bit wave RAM
5. **SAMPLE** - Multisampled instruments and 3 user sample slots
6. **VOICE** - Formant oscillator with sung vowels
7. **TRIO** - 3 oscillators with ring modulation and sync, multimode filter
8. **WHEEL** - Tonewheel-style organ with drawbar registrations
9. **GRAIN** - Granular textures from built-in samples or user slot
10. **PHYS** - Physical models: modal resonators, strings, struck membranes
11. **NOISE** - Noise from analog to digital: colours, crackle, shift-register
12. **SLICE** - Drum break or piano note cut into slices, one per key
13. **DRUM** - 8-lane kit of Felucca's own drum voices on General MIDI key map

### Track System
- **4 tracks**, each with its own engine and sound
- **8 voices shared** between all tracks
- Drums use the DRUM engine
- ALGORITHM button selects track on every page

## 64-Step Sequencer

The Felucca sequencer is one of its most sophisticated features, offering deep per-step control:

### Basic Structure
- **64 steps per track** with chords, ties, accent, slide
- **Per-step parameters:** chance (probability), velocity, ratchets (2-4 times per step)
- **Conditions:** steps that play on specific loop iterations or with modifiers held

### Recording Modes
- **Live loop recording** with overdub capability
- **Step recording** at cursor position (REC on SEQ > STEP while stopped, or SEQ + REC while playing)
- **Chord entry:** one chord at a time or note by note
- **Divisions:** 4 bars to 1/32, listed by length

### Timing and Quantization
- **Per-step NUDGE:** 1/16 of a step resolution (half step early to 7/16 late)
- **QUANTIZE toggle:** ON (default, grid-locked) or OFF (preserve played timing)
- Nudges can be set by hand or captured from live recording

### Advanced Features
- **Parameter locks:** Hold step + turn knob to set parameter for that step only
- **Automation list:** 128 records shared across tracks for chance, ratchet, nudge, velocity, locks
- **Piano roll view:** KNOB 3 sets note length, follows play position
- **Drum grid:** White keys = steps, black keys = lanes

### SEQ Tools (hold SEQ button)
- CLEAR, REVERSE, SHIFT < / >
- RANDOM (new beat or new notes in scale on same rhythm)
- COOK (changes pattern slightly each press)
- EUCLID (Euclidean rhythm: HITS, STEPS, ROT)
- DOUBLE and HALF (pattern twice or first half)
- On DRUM tracks: BEAT, lane-specific CLEAR/REVERSE/FILL/RANDOM

### Song Mode
- Up to **16 sections** in song mode (GLO > SONG)
- Each section names project slot (A-D) for every track
- Tracks can rest ("-" symbol) or play with repeats
- Timeline view with lane per track

## USB Audio I/O

Felucca provides comprehensive USB connectivity:

### USB Audio Interface
- **Class-compliant** - no driver needed on Windows, macOS, Linux
- **Stereo audio input** named "Felucca"
- **Sample rates:** 44.1 kHz or 48 kHz (computer selects)
- **Records master output** on the computer
- **Fixed level option:** MENU > USB LEVEL FIXED
- **macOS 13-15 note:** Set MENU > USB SERIAL to OFF for audio input to appear

### MIDI Implementation
- **USB and TRS MIDI in**
- **Channel modes:**
  - CH1-4: channels 1-4 play tracks 1-4
  - CH5-8, CH9-12, CH13-16: other blocks of four (for multiple FM-1s)
  - SEL: every channel plays selected track
  - TRACK: each track its own channel (1-16, OMNI or OFF)
- **MIDI CC mapping:**
  - CC 5: GLIDE
  - CC 7: LEVEL
  - CC 10: PAN
  - CC 71: resonance
  - CC 72/73/75: release/attack/decay
  - CC 74: brightness
  - CC 91/93/94: reverb, chorus, delay sends
- **MIDI LEARN:** GLO + D4 to map up to 16 additional CCs
- **Program Change:** loads track's sound by PRESETS number
- **Clock sources:** internal, USB, or TRS

## Browser Editor

The Felucca web editor provides comprehensive remote control:

### Features
- **Every parameter editable** from browser
- **6-operator FM patch editor** with .syx file import
- **32-voice bank support** (B1-B32 slots)
- **Step grid editor** for sequencer programming
- **Mixer** for level and pan control
- **Preset library** management
- **Sample upload** with slot-specific sample rate and bit depth
- **Recording with trim** capability
- **Full backup and restore** (except FM6 voice bank - keep .syx separately)
- **Return to official firmware** option
- **Browser emulator:** Felucca itself running in browser (no hardware needed)

### Access
- **Web installer:** https://hugelton.github.io/Felucca/
- **Editor source:** Available in repository web/ directory
- **Requirements:** Chrome or Edge browser, USB connection to FM-1

## 808/909 Drum Kit Implementations

### Current Status (Issue #72)
**Issue:** https://github.com/kmplngj/Felucca/issues/72 (also tracked in kmplngj/Felucca-Engines-GPL#5)

Felucca's DRUM engine currently provides **8-lane kits** with five virtual-analog (VA) kit variants:

1. **Kit 80:** Deep sine kick with long decay, noisy snare, six-square hats
2. **Kit 10:** Swept kick, white-noise snare, long-tailed claps, cymbal
3. **Kit 66:** Soft round kick, bright snare, noise hats, conga
4. **Kit 55:** Dropping kick, high metal hats, metal bell
5. **Kit 77:** Swelling kick, multi-burst claps, claves, cymbal

Plus three custom kits assembled from pieces: DEEP, TIGHT, PERC.

**All sounds are synthesized by Felucca, no samples.**

### Planned 808/909 Kits
Issue #72 proposes adding **optional circuit-inspired 808 and synthesized 909 drum kits**:

#### Scope
- Port one kit at a time behind opt-in build/configuration path
- Use original/generated data with preserved attribution
- Append new kit IDs and map controls through per-drum override contract
- Retain every existing kit and lane/note mapping
- Document synthesized cymbal/hat approximations

#### Acceptance Criteria
- Distinct, reproducible demos for both new kits
- Focused regression fixtures for all voices and extreme settings
- Existing kit IDs, saved sounds, and goldens remain unchanged
- Burst/ratchet/choke, long decays, and four-track mixes within bounded voice/state ownership
- Full-feature app/RAM/POOL/NOINIT deltas measured on real device
- Code/data provenance reviewed under CONTRIBUTING/LICENSING

#### Technical Constraints
- **No exact TR-909 hardware fidelity claimed** - synthesized approximations only
- Floating-point model cost as explicit target measurement (no global FPU change)
- Must fit within existing flash budget (~86 KB spare in dated builds)
- X0X integration (Issue #107) evaluates alternative source implementations

### X0X Integration Plans (Issue #107)
**Issue:** https://github.com/kmplngj/Felucca/issues/107

Experiment to integrate X0X's 303, 808, and 909 instruments through staged Felucca adapters:

#### Stage 1: Monophonic 303
- Adapt bass303_t engine through Felucca's engine_t interface
- Map X0X's twelve controls to eight engine parameters
- Test nominal OS=2/CTRL=4 and reference variants
- Evaluate selective float/FPU compilation

#### Stage 2: 808 Adapter
- Coordinated with Issue #72 (808/909 kits)
- Preserve every existing kit, GM note/lane identity
- X0X's 11-track machine has more sounds than Felucca's eight-lane grid
- Measure active dense hats/cymbals and long decays
- Bound voice admission, arena state, conversion/mixing costs

#### Stage 3: 909 Asset Feasibility
- **Challenge:** X0X's 909 has sampled hats/ride/crash (110,549 mono frames = 221,098 B)
- **Constraint:** Dated Felucca build had only 85,984 B app spare
- Straight additive asset import cannot fit
- Options: compressed assets with bounded decoder, reduced assets with fidelity loss, fully synthesized cymbals, or optional build configuration

#### Optional Follow-ups
- X0X's break rearranger
- TB-3PO acid-line generation
- BB Gen (breakbeat generator) - requires license review

## Sound Quality Characteristics

### Synthesis Approach
Felucca emphasizes **synthesized sounds over samples**:
- All DRUM engine kits are fully synthesized
- FM6 engine provides classic 6-operator FM synthesis
- Physical modeling engines (PHYS) for acoustic instrument models
- Granular synthesis (GRAIN) for texture creation

### Audio Quality Notes
From community feedback and technical documentation:

**Strengths:**
- Deep sequencer with per-step control rivals hardware workstations
- 13 engines provide wide sonic palette
- USB audio interface enables direct recording
- Web editor facilitates sound design workflow
- Active development with regular updates

**Trade-offs:**
- **Polyphony limitation:** 8 voices shared across 4 tracks (vs. 20 on stock v16)
- Voice stealing occurs when load exceeds capacity (fades out voices one at a time)
- Fixed-point DSP limitations at extreme filter cutoffs
- Some engine implementations require careful resource management

### Comparison Context
Per The Synth Source firmware comparison (October 2026):
- **Felucca:** "four-track, 13-engine synth with a deep sequencer"
- **Best for:** "Sound designers who want many engines and a pro sequencer"
- **DX7 compatibility:** Yes, via FM6 engine
- **Community position:** Foundation firmware - much community work builds on it

## Development Status

### Maintenance Note
**Important:** As of the repository README, Felucca is **not actively maintained**. The maintainer (Leo Kuroshita) is now developing **Fune** as a successor project.

However:
- Stable release 1.8.4 remains available
- Community forks continue development (e.g., SLOOP, Clipper, kmplngj/Felucca)
- Bug fixes and small updates may still occur
- Web installer and editor remain functional

### Related Projects
- **felucca-bsp:** Hardware abstraction layer (MPL-2.0 license)
- **Felucca-Engines:** Sound engines library (MIT license)
- **SLOOP:** Live groovebox firmware based on Felucca
- **Clipper:** Experimental single-instrument firmware from SLOOP

## References

### Official Resources
- **GitHub Repository:** https://github.com/hugelton/Felucca
- **Wiki Features Page:** https://github.com/hugelton/Felucca/wiki/Features
- **Wiki Engines Page:** https://github.com/hugelton/Felucca/wiki/Engines
- **itch.io Page:** https://hugelton.itch.io/felucca
- **Web Installer:** https://hugelton.github.io/Felucca/

### Community Forks and Extensions
- **kmplngj/Felucca:** Active fork with additional experiments
  - Issue #72: 808/909 drum kits proposal
  - Issue #107: X0X integration experiment
- **isod89/sloop-fm1:** SLOOP groovebox firmware
- **charlesvestal/fm1-x0x:** X0X groovebox firmware (Felucca fork)

### Documentation Sources
- **The Synth Source Comparison:** https://thesynthsource.com/fm-1-firmware-compared/
- **Felucca Wiki:** Multiple pages covering installation, controls, menu, troubleshooting
- **Release Notes:** Available in repository and wiki

### Video Demos
- **M-VAVE FM-1 // Felucca custom firmware // 4 Tracks & Own samples**
  - URL: https://www.youtube.com/watch?v=W2wY8yzsPPM
- **FM-1 Felucca!!!**
  - URL: https://www.youtube.com/watch?v=Es__1DRHjXg

## Relevance to BR-Drum

Felucca serves as a reference point for:

1. **Sequencer architecture:** 64-step design with per-step parameters
2. **Drum synthesis approaches:** Fully synthesized kits vs. sampled
3. **USB audio integration:** Class-compliant interface implementation
4. **Web-based editing:** Browser editor patterns and capabilities
5. **Resource management:** Voice sharing and polyphony constraints
6. **Community development:** Open-source firmware collaboration models

The planned 808/909 kit implementations (Issue #72) and X0X integration experiments (Issue #107) provide insight into approaches for authentic drum machine emulation on constrained hardware.

---

**Document Version:** 1.0  
**Last Updated:** December 10, 2026  
**Research Sources:** GitHub repositories, wiki pages, issue trackers, community documentation