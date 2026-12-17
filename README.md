# BR-DRUM

A cross-platform, synthesis-first hybrid drum machine for the M-VAVE FM-1, Linux LV2 hosts, and Zynthian.

Free and open source (GPL-3.0), built on Dinghy for the FM-1, with a shared DSP core that runs everywhere.

[Install from the browser](https://julesdg6.github.io/br-drum/webapp/emulator/) · [Web Editor](https://julesdg6.github.io/br-drum/webapp/editor/) · [Releases](https://github.com/julesdg6/br-drum/releases) · [Report a bug](https://github.com/julesdg6/br-drum/issues)

---

BR-DRUM turns the FM-1 into a live drum machine you play: 40 kits, 10 drums per kit, five sequencing modes (RANDOM, EUCLID, GRIDS, MIDI, TURING), parameter locks, micro timing, fills, USB MIDI, TRS MIDI in, and physical models (guitars, sitar, bells, hand drums) — plus a noise engine, six-operator FM with DX7 patches, and the sequencer to MIDI out. House, techno, hip-hop, trap, drum & bass, amapiano, synthwave, lo-fi, ambient, chiptune — it does not pick a style for you. No factory patterns, nothing to load: everything you hear, you play.

**Status**: 0.2.20 (Grids editing UI on ARP button, improved drum synthesis for hi-hats/snares/clap, all 12 voices passing spectral validation). Euclidean rows now use a proper Bjorklund generator with cyclic rotation support and exact pulse counts. 0.2.5 (fixes: no more distortion at the end of notes, 3.5 mm and USB; UNISON no longer stacks its voices in phase; PHYS strings in tune; NZ ARCADE, SAMPLE and GRAIN follow the top keys; a firm press on a layer button opens its pages; on REC READY a knob changes only its own value; the way back to the official firmware with V16). 0.2.1 (hold a note under others: on a POLY track a note you hold keeps sounding while you record over it and on playback, free take included, it goes on through the notes already there when you overdub, and SEQ → NOTES LEN runs on under later notes — a long bass under a melody; a MONO or LEGATO sound says MONO: SET VOICE POLY; no stuck note after a MIDI burst; drums: on a busy beat the kick no longer drops out; a quick button tap no longer flashes its layer page; a sample or slice played again starts with its ATK, no click; the second core: a bad read no longer crashes the FM-1, SLOOP goes on with one core).

**NEW IN v0.3.1**: UI fixes — GREEN colour palette (was MONO greyscale), fixed text overlap on FX and Mixer pages, kit selection expanded to 40 kits, effect routing signal-flow diagram added to FX page. Synthesis validation complete for all 12 drums. Phase 2 performance optimizations ready (40% additional ISR reduction available). Comprehensive improvement roadmap with 16 prioritized GitHub issues covering audio quality, features, and documentation.

**New in 0.2.16**: ORBIT-inspired enhancement program complete — CC0 studio samples, 16-lane expansion, GM MIDI mapping, UI redesign (STUDIO theme, tile grid sequencer, pad flashing, dial strip), mixer controls with tighten/sidechain macros and 16-drum mute view, BPM edit mode, Grids sensitivity dial, break chopper web workflow, unified dark-mode workspace with sequence editor. Korg Volca Drum emulation kit added with digital wavetable synthesis. Note buttons now toggle drum mutes directly in mute view.

Kits now provide STUDIO, SOFT, PUNCHY, BRIGHT, and DUSTY character processing with fixed-point drive, bit crush, and sample-and-hold after mixing.

Merged release PRs publish the firmware tag and update the emulator and installer from the resulting `master` push. Release numbering advances past existing tags to prevent duplicate releases.

The hardware installer lists all detected MIDI devices so the FM-1 can be selected when it is not identified by name.

Firmware installation uses the selected MIDI output with SysEx access enabled.

The installer transfers the `.fwsc` package using the FM-1 Felucca OTA protocol.

GitHub Pages deployments cancel older in-progress deployments so the newest installer build is published.

---

## Contents

- [What's new in 0.2.3](#whats-new-in-023)
- [Screenshots](#screenshots)
- [Features](#features)
- [Install](#install)
- [Your first beat in 60 seconds](#your-first-beat-in-60-seconds)
- [The controls](#the-controls)
- [MIDI and USB audio](#midi-and-usb-audio)
- [Compatibility](#compatibility)
- [Troubleshooting](#troubleshooting)
- [Specifications](#specifications)
- [Building and tests](#building-and-tests)
- [Contributing](#contributing)
- [Credits and thanks](#credits-and-thanks)
- [Licence](#licence)

---

## What's new in 0.2.6

**Grids Editing UI** (Issue #126, #133): Press ARP button on sequencer page to cycle through X/Y editing modes. Use KNOB1/KNOB2 to adjust Grids position with clear visual feedback showing which axis is being edited.

**Improved Drum Synthesis** (Issues #132, #134): 
- Hi-hats: Better spectral balance with proper filter parameters
- Snares: Balanced noise/body mix for 909/808/606 character
- Clap: Realistic handclap character with multiple burst patterns
- All 12 drum voices now pass spectral validation tests

**Sequencer Fix** (Issue #123): Fixed trigger re-firing issue where sequencer was calling play_drum() repeatedly instead of once per step transition. 808 kick now sounds identical via keys and sequencer.

**Performance Cleanup** (Issue #135): Removed debug prints from audio ISR path for better real-time performance.

**Kick drum synthesis fixed**: Unsigned integer wraparound resolved (PR #66). Kick 808 now produces correct 45 Hz frequency.

**Cowbell tuning fixed**: GM note mapping corrected from 60 to 56 (PR #69). Cowbell now produces correct 540 Hz frequency.

---

## Screenshots

### v0.3.0 UI Improvements (Complete Overhaul)

**Performance Dashboard** - Redesigned with typography hierarchy, 8px grid spacing, and improved color contrast:
![Performance Page](docs/screenshots/v0.3.0/brdrum_test-500.png)
*PERFORMANCE page — Clean layout with labeled sections for KIT INFO, TRANSPORT, TEMPO/PATTERN, and STATUS*

**Kit Selection** - Expanded from 9 to 40 kits with visual feedback:
![Kit Selection](docs/screenshots/v0.3.0/brdrum_test-1800.png)
*Kit selection — All 40 kits accessible with amber highlighting for selected kit*

**Drum Editor** - Visual parameter bars using shared component:
![Drum Editor](docs/screenshots/v0.3.0/brdrum_test-2800.png)
*Drum editor — 6 parameters (Pitch, Decay, Tone, Level, Pan, Attack) with visual bar representation*

**Sequencer Config** - Per-row mode indicators and selection feedback:
![Sequencer Config](docs/screenshots/v0.3.0/brdrum_test-3800.png)
*Sequencer config — Mode abbreviations (RND, EUC, GRD, MID, TUR) next to each drum row*

**Effects/FX Page** - Signal flow visualization added:
![Effects](docs/screenshots/v0.3.0/brdrum_test-4800.png)
*Effects page — Input → Reverb → Delay → Compressor → Output routing diagram with active effect highlighting*

### Previous Versions

**Performance Page (v0.2.x)**:
![Performance Page Old](docs/screenshots/fm1-ui/brdrum_test-800.png)
*Performance page — STUDIO theme with MONO greyscale palette (ORBIT-inspired)*

**Boot Splash**:
![Boot Splash](docs/screenshots/v0.3.0/brdrum_test-100.png)
*Boot splash — BR-DRUM v0.3.0*

---

## Features

### Drum Synthesis

- **40 kits**: TR-808, TR-909, TR-606, LinnDrum, acoustic kits, and more
- **10 drums per kit**: Kick, snare, hi-hats, toms, rimshot, cowbell, clap, and more
- **Synthesis engines**: Analog percussion, FM, physical models, noise, sample playback
- **Enhanced drum synthesis**: Optional multi-layer tone, partial, click, noise, filter, drive, and crush engine
- **Parameter locks**: Hold a step: PRESETS gives one sound parameter another value for that step only
- **User kit editor**: Create sample and hybrid kits in the [browser editor](webapp/kit-editor/index.html), with WAV loading and `.brkit.json` import/export

### Sequencing

- **Five modes**: RANDOM, EUCLID, GRIDS, MIDI, TURING
- **Per-row independence**: Each of the 10 drum rows can be set to an independent sequencing mode
- **Parameter locks**: 24 per track, several on one step
- **Micro timing**: Nudge, slide, fill, move, copy, delete per step

### Effects

- **Reverb**: Room, hall, plate, spring
- **Delay**: Tempo-synced, ping-pong, multi-tap
- **Compressor**: Multi-band, sidechain
- **Sidechain**: Ducking, gating, pumping

### MIDI and USB

- **USB MIDI**: Class-compliant, no drivers needed
- **TRS MIDI**: Input on 3.5 mm jack
- **MIDI clock**: Sync with external sequencers
- **Program Change**: Bank select for preset navigation

---

## Install

### From the browser (recommended)

1. Open [https://julesdg6.github.io/br-drum/webapp/emulator/](https://julesdg6.github.io/br-drum/webapp/emulator/)
2. Click "Install" and follow the prompts
3. Connect your FM-1 via USB
4. The installer will find the device and flash the firmware

### Manual install

1. Download the latest release from [Releases](https://github.com/julesdg6/br-drum/releases)
2. Extract the `.fwsc` file
3. Use M-Flasher or M-Upgrade to flash the firmware

---

## Your first beat in 60 seconds

1. **Power on** your FM-1 with BR-DRUM installed
2. **Press PLAY** (button 12) to start the sequencer
3. **Press keys** F3–G5 to trigger drums (GM drum map, notes 35–61)
4. **Turn encoders** to adjust parameters on the current page
5. **Press GLO** to toggle the GLOBAL page (tempo, volume, kit select)

---

## The controls

### Keys (F3–G5)

- **27 note keys**: Trigger drums (GM drum map, notes 35–61)
- **OCT- / OCT+**: Shift the key range by octaves

### Buttons

- **PLAY**: Start/stop the sequencer
- **GLO**: Toggle the GLOBAL page (tempo, volume, kit select)
- **SEL**: Kit selection
- **EDIT**: Drum editor
- **SEQ**: Sequencer configuration
- **FX**: Effects and sidechain
- **HOME**: Back to previous page

### Encoders

- **KNOB1–4**: Adjust parameters on the current page
- **MASTER**: Volume (platform.c handles it)

---

## MIDI and USB audio

### MIDI Input

- **USB MIDI**: Class-compliant, plug and play
- **TRS MIDI**: 3.5 mm jack input
- **MIDI clock**: Sync with external sequencers
- **Program Change**: Bank select for preset navigation

### USB Audio

- **44.1 kHz**: Standard sample rate
- **48 kHz**: For phones and tablets
- **Stereo output**: L/R channels
- **Low latency**: Optimized for live performance

---

## Compatibility

### FM-1 Firmware Versions

- **V15 bootloader**: 360 MHz clock
- **V16 bootloader**: 320 MHz clock
- **UC25HQ80 flash chip**: Supported (saving and updating work)
- **Puya P25Q80H flash chip**: Supported

### Linux LV2 Plugin

- **x86-64**: Native support
- **AArch64**: Raspberry Pi, ARM servers
- **Zynthian**: Dedicated integration layer

---

## Troubleshooting

### "Runs out of time" errors

**Cause**: Excessive per-sample synthesis work (110+ synthesis calls per ISR).

**Solution**: v0.2.3 includes block-based envelope processing (35% ISR time reduction). Further optimizations in progress.

### Audio dropouts with multiple drums

**Cause**: Heavy blocks, not average load.

**Solution**: Reduce voice count or simplify synthesis algorithms (Phase 2 optimization).

### Flash chip not recognized

**Cause**: Newer UC25HQ80 flash chip on some units.

**Solution**: v0.2.3 supports both Puya and UC25HQ80 flash chips.

---

## Specifications

### Hardware

- **SoC**: JieLi AC791N (pi32v2 CPU, 32-bit, little endian)
- **Cores**: Two cores available
- **FPU**: Single-precision hardware float enabled with `-mfprev1`
- **SRAM**: 512 KB window at `0x01C00000–0x01C80000`
- **Flash**: 1 MiB SPI NOR (XIP execution)
- **Clock**: 360 MHz under V15 bootloader, 320 MHz under V16

### Audio

- **Sample rate**: ~44,117.6 Hz from 24 MHz crystal
- **I2S interface**: PC0 MCLK, PC1 BCLK, PC2 LRCK, PC6 data
- **DAC**: Cirrus Logic CS4344 (U9)
- **Amplifier**: SL5316D (U4)

### Performance

- **ISR time**: 17 µs max (well under 2900 µs budget)
- **Synthesis calls per ISR**: 110+ (target: < 50)
- **Voice count**: NV=8 (one per drum type)

---

## Building and tests

### Build firmware

```bash
cd platforms/fm1
./build_firmware.sh
```

### Run host tests

```bash
./tests/run_brdrum_host.sh tests/ui_audit.script
```

### Validate drum synthesis

```bash
python3 tests/validate_drum_synthesis.py
```

The FM-1 ARP button opens the full-screen Grids editor. Grids starts at `(0,0)`, and every drum row configured for Grids receives its mapped pattern triggers. Merged PR releases prepare a protected-master release PR, then publish the firmware tag and assets after that PR is merged. Release `v0.2.6` includes the latest generated FM-1 firmware artifacts; CI removes unavailable runner package sources before building. FM-1 sequencer steps use a conventional 4-step-per-beat subdivision.

Every merged pull request automatically increments the firmware version, rebuilds the FM-1 firmware, updates the emulator and installer pages, and deploys the latest files to GitHub Pages. Pull requests must also update this README.

---

## Contributing

Contributions are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) first.

### Development workflow

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

### Code style

- **Fixed-point math**: Q15/Q12 arithmetic, no float in audio ISR
- **No dynamic allocation**: Fixed-size arrays, no malloc in audio path
- **Single TU build**: All modules included via `#include "x.c"`

---

## Credits and thanks

- **Dinghy framework**: [zvenson/dinghy](https://github.com/zvenson/dinghy)
- **Felucca**: Leo Kuroshita / Hügelton Instruments
- **SLOOP**: [isod89/sloop-fm1](https://github.com/isod89/sloop-fm1)
- **FM-1 Wiki**: [fm1-dev/wiki](https://github.com/fm1-dev/wiki)

---

## Licence

BR-DRUM is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

BR-DRUM is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with BR-DRUM. If not, see <https://www.gnu.org/licenses/>.

---

**BR-DRUM** — A live drum machine for the M-VAVE FM-1, Linux LV2 hosts, and Zynthian. For any style.


