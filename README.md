BR-DRUM — Cross-platform architecture requirements

Project identity

Project name: BR-DRUM

Repository name: br-drum

BR-DRUM is an open-source, cross-platform, synthesis-first hybrid drum machine, combining classic drum machine emulation, algorithmic percussion synthesis, sample playback and advanced rhythm sequencing.

It is part of the same instrument family as BR303.

## FM-1 Interface Screenshots

The M-VAVE FM-1 port features a complete 6-page UI system with multi-mode row sequencing:

![Boot Screen](docs/screenshots/fm1-ui/ui_tour-500.png)
*Boot splash — BR-DRUM v0.2.0*

![Kit Selection](docs/screenshots/fm1-ui/ui_tour-1000.png)
*Kit selection — 40 kits with encoder scrolling*

![Drum Editor](docs/screenshots/fm1-ui/ui_tour-1500.png)
*Drum editor — 10 drums × 6 parameters (Pitch, Decay, Tone, Level, Pan, Attack)*

![Sequencer Config](docs/screenshots/fm1-ui/ui_tour-3000.png)
*Sequencer config — per-row mode selection (RANDOM, EUCLID, GRIDS, MIDI, TURING)*

![Effects](docs/screenshots/fm1-ui/ui_tour-4500.png)
*Effects page — Reverb, Delay, Compressor, Sidechain*

![Settings](docs/screenshots/fm1-ui/ui_tour-6000.png)
*Settings — global configuration and calibration*

### Performance Optimization (v0.2.3)

BR-DRUM v0.2.3 includes significant performance optimizations to address "runs out of time" errors on the FM-1 emulator at 240 MHz:

**Phase 1 Complete**: Block-based envelope processing
- ISR time reduced from **26 µs → 17 µs** (35% improvement)
- Envelope calculations reduced by **99%** (2,048 → 2 per ISR)

**Root Cause Identified**: Excessive per-sample synthesis work (110+ synthesis calls per ISR)

**Optimization Roadmap**: 5-phase plan to achieve < 1000 µs ISR time and eliminate audio breakage

See [Performance Optimization Report](docs/performance_optimization_report.md) for details.

### Row Sequencing Modes

Each of the 10 drum rows can be set to an independent sequencing mode:

- **RANDOM** — stochastic step generation with density control
- **EUCLID** — Euclidean rhythm patterns (Bjorklund algorithm)
- **GRIDS** — Mutable Instruments Grids-inspired generative sequencer
- **MIDI** — external MIDI note input per row
- **TURING** — evolving random seed patterns with mutation control

1. Mandatory target platforms

BR-DRUM must support three primary deployment targets from a shared codebase:

Target A: M-VAVE FM-1

Standalone embedded firmware based on Dinghy:

https://github.com/zvenson/dinghy

Use Dinghy for hardware abstraction, physical controls, display, audio, MIDI, storage and firmware recovery.

Target B: Native LV2

A native Linux LV2 instrument plugin suitable for use in compatible DAWs and plugin hosts.

Support at minimum:

- Linux x86-64
- Linux AArch64
- Raspberry Pi 
- MIDI input
- Stereo audio output
- Host tempo and transport synchronisation
- Plugin state persistence
- Multiple independent plugin instances
- Headless operation without a graphical interface

Investigate optional individual drum audio outputs.

Target C: Zynthian

Provide native integration with the Zynthian ecosystem using the same LV2 plugin and shared DSP engine.

Research the current Zynthian architecture and integration requirements using:

- https://github.com/zynthian/zynthian-ui
- https://github.com/zynthian/zynthian-sys
- https://github.com/zynthian/zynthian-data

Implement the appropriate Zynthian engine integration, controller mappings and custom graphical interface or widget.

Do not assume that a generic desktop LV2 graphical interface will automatically work within Zynthian.

2. Shared core architecture

BR-DRUM must not be developed as an embedded firmware project that is subsequently ported to Linux.

Develop a platform-independent DSP and sequencing library from the beginning.

Use a portable C or C++ implementation compatible with the FM-1 toolchain and native Linux compilation.

The shared core must contain:

- Drum synthesis engines
- Circuit-inspired drum models
- FM percussion synthesis
- Physical modelling
- PCM playback
- Instrument definitions
- Factory kits
- User kit management
- Voice allocation
- Choke groups
- Mixer
- Effects
- Sequencer
- Algorithmic rhythm generation
- Parameter definitions
- State serialization
- MIDI event processing

The core must not depend directly on:

- Dinghy hardware APIs
- Linux-specific APIs
- LV2 APIs
- Zynthian APIs
- Display libraries
- Filesystem implementations
- Desktop graphical frameworks

All platform-specific functionality must be implemented through adapters.

3. Repository structure

Use a monorepo with a structure similar to:

br-drum/
  core/
    dsp/
    engines/
    instruments/
    sequencer/
    mixer/
    effects/
    state/
    midi/
  platforms/
    fm1/
    lv2/
    zynthian/
    standalone/
  assets/
    instruments/
    kits/
    patterns/
    samples/
  tools/
    sample-converter/
    kit-editor/
    audio-renderer/
    benchmarks/
  tests/
  docs/
  third_party/

The standalone Linux target is primarily a development, testing and audio-rendering utility.

Keep Dinghy-specific code isolated within the FM-1 platform adapter.

4. Platform capability profiles

Implement configurable resource profiles rather than separate implementations of the drum engines.

Embedded profile

Optimised for FM-1:

- Limited RAM and flash consumption
- Fixed-size voice pools
- Compact sample representations
- Efficient synthesis algorithms
- Reduced effects complexity
- No dynamic allocation during audio processing
- Measured polyphony limits
- Shared factory instrument definitions

Native profile

Optimised for Linux and Zynthian:

- Increased polyphony
- Larger sample libraries
- Multisampled acoustic kits
- Velocity layers
- Round-robin samples
- Higher-quality interpolation
- More sophisticated physical modelling
- Expanded effects
- Optional individual drum outputs
- Additional pattern and project storage

The same instrument should sound substantially equivalent on both platforms when using the same synthesis algorithm, parameters and quality profile.

Platform-specific enhancements must be explicitly identified.

5. LV2 plugin implementation

Implement a standards-compliant LV2 instrument plugin.

Investigate and implement the appropriate LV2 extensions for:

- Atom-based MIDI events
- Sample-offset event scheduling
- Host transport and tempo information
- Plugin state
- Patch-based parameter communication
- Worker-based non-real-time processing
- Presets
- Optional graphical interface

The plugin must support both operating modes:

Drum module mode

External MIDI notes trigger drum instruments directly.

The internal sequencer is disabled.

Drum machine mode

The internal sequencer generates drum events and synchronises with the host transport and tempo.

Support internal clock operation where appropriate.

Avoid double-triggering when using external MIDI and the internal sequencer simultaneously.

The plugin must support changing complete kits and individual instruments without requiring the plugin to be reloaded.

Use stable parameter identifiers to preserve DAW automation and saved projects across releases.

Do not perform sample loading, file access, memory allocation or blocking operations inside the real-time audio processing callback.

6. Zynthian integration

Zynthian is a first-class target, not an afterthought.

Provide a dedicated integration layer around the BR-DRUM LV2 plugin.

Investigate the current Zynthian APIs and existing instrument integrations before selecting the implementation approach.

The interface should provide:

- Factory and user kit selection
- Individual drum replacement
- Instrument auditioning
- Drum synthesis parameter editing
- Sample selection
- Mixer controls
- Effects controls
- Pattern editing
- Sequencer transport
- Rhythm generation
- Project saving and loading

Map Zynthian's physical encoders and touchscreen controls to the shared BR-DRUM parameter system.

Provide context-sensitive controller pages for individual drum instruments.

Investigate integration with Zynthian's existing sequencer, mixer, snapshot management and MIDI routing.

BR-DRUM must be usable as a conventional drum instrument controlled by Zynthian's existing sequencer without requiring its own internal sequencer.

Where BR-DRUM's internal sequencer is used, ensure reliable clock and transport synchronisation.

Avoid maintaining a separate DSP engine or duplicate kit library specifically for Zynthian.

Provide installation and removal scripts appropriate to supported Zynthian releases.

7. Portable instruments, kits and patterns

Define a common, versioned format for:

- Drum instrument definitions
- Factory kits
- User kits
- Patterns
- Songs
- Sample metadata
- Parameter overrides

Use stable instrument and parameter identifiers across all platforms.

Provide a human-readable interchange format and a compact embedded representation generated from the same source definitions.

Users must be able to:

- Create a kit on Linux and transfer it to FM-1.
- Create a pattern on FM-1 and load it into the LV2 plugin.
- Edit a drum on Zynthian and export it for use on FM-1.
- Share factory instruments across all targets.
- Exchange kits without duplicating sample data unnecessarily.

Where a kit exceeds the capabilities of the destination platform, provide an explicit compatibility report.

Never silently discard instruments, substitute sounds or truncate patterns.

Provide optional conversion tools to reduce sample size or complexity for embedded deployment.

8. Shared parameter metadata

Every instrument parameter must have a common definition containing:

- Stable identifier
- Display name
- Description
- Minimum and maximum values
- Default value
- Unit
- Scaling curve
- Step size
- Automation support
- Engine applicability

Generate platform-specific control mappings from the shared metadata wherever practical.

The same parameter definitions should drive:

- FM-1 encoder assignments
- FM-1 display labels
- LV2 parameter metadata
- Zynthian controller pages
- Companion editor controls
- Documentation

Avoid maintaining separate parameter definitions for each platform.

9. Sample and asset management

Maintain a common master sample library.

Generate platform-specific sample packs from the master library.

The FM-1 version should use compact sample packs optimised for its measured storage and processing constraints.

The native version may use higher-resolution samples, additional velocity layers and larger acoustic libraries.

Support sample identifiers and checksums so that kits reference assets rather than embedding duplicate audio data.

Provide a build-time procedural sample generator for sounds that are too computationally expensive to synthesize in real time on the FM-1.

Use real-time synthesis wherever practical.

Do not redistribute copyrighted drum machine ROMs or recordings without appropriate permission.

10. Cross-platform testing

Develop a native command-line audio renderer using the shared DSP core.

This renderer must be capable of generating WAV files from:

- Individual drum instruments
- Complete kits
- MIDI sequences
- BR-DRUM patterns
- Automated synthesis parameter sweeps

Use it to validate drum sounds before deploying firmware.

Implement automated tests for:

- Shared DSP algorithms
- Kit compatibility
- Pattern compatibility
- Parameter consistency
- Sample playback
- Audio scheduling
- Plugin state restoration
- Multiple LV2 instances
- Host tempo synchronisation
- Embedded resource consumption
- Cross-platform audio consistency

Build and test all supported targets through continuous integration wherever practical.

Hardware-specific tests must be clearly distinguished from host-based tests.

11. Revised development milestones

Phase 0 — Research and architecture

- Inspect Dinghy.
- Inspect the current Zynthian integration architecture.
- Research LV2 requirements.
- Determine FM-1 resource limits.
- Establish shared core interfaces.
- Establish the build system.
- Document platform capability profiles.

Phase 1 — Shared drum engine

- Implement the portable DSP library.
- Implement core analogue percussion algorithms.
- Implement instrument and kit definitions.
- Implement the native WAV renderer.
- Establish automated audio tests.

Phase 2 — Platform bring-up

- Integrate the core with Dinghy.
- Build a minimal functional LV2 instrument.
- Verify LV2 operation on Linux AArch64.
- Verify basic operation within Zynthian.
- Benchmark the FM-1 implementation.

All three targets must be functional before substantial feature expansion.

Phase 3 — Classic drum machines

Implement the TR-606, TR-808, TR-909, LinnDrum and acoustic kits, followed by additional machines.

Ensure every instrument is available independently of its original kit.

Phase 4 — Sequencing and performance

Implement the shared sequencer, rhythm generation, mixer, effects and platform-specific performance controls.

Phase 5 — User interfaces

Complete the FM-1 interface, native LV2 interface and Zynthian-specific integration.

Phase 6 — Compatibility and release

Validate kit and pattern interchange, publish firmware and LV2 builds, provide Zynthian installation packages and complete documentation.

12. Definition of success

BR-DRUM must behave as one instrument available across multiple platforms.

A user should be able to construct a hybrid drum kit on Zynthian, use it in a Linux DAW and transfer a compatible version to the FM-1.

Improvements to the shared drum synthesis algorithms should benefit every platform without requiring independent implementations.

Do not fork the DSP engine for individual targets unless a documented hardware limitation makes it unavoidable.

Begin by researching all three target platforms and producing a unified architecture and implementation plan.
