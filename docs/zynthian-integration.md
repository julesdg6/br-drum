# Zynthian Integration Architecture

**Document Status:** Phase 0 Research  
**Last Updated:** 2026-12-07  
**Scope:** BR-DRUM integration with Zynthian ecosystem

---

## Executive Summary

Zynthian is an open-source synth platform based on Raspberry Pi, Linux, and free software synthesizers. It provides a multi-engine architecture where BR-DRUM can be integrated as an **LV2 plugin** running within the **JALV (Jack Audio Line 6 Variable)** host environment. This document outlines the integration requirements, constraints, and implementation strategy for making BR-DRUM a first-class citizen in the Zynthian ecosystem.

---

## 1. Zynthian Architecture Overview

### 1.1 Core Components

Zynthian consists of three primary repositories:

1. **zynthian-ui**: User interface and engine manager
   - Python-based UI framework
   - Engine wrapper implementations (`zyngine/` directory)
   - Controller mapping and MIDI routing
   - Touch screen interface (typically 800x480 resolution)

2. **zynthian-sys**: System configuration and scripts
   - Installation scripts for plugins and engines
   - JACK audio connection management
   - System-level configuration files
   - Plugin installation paths and directory structure

3. **zynthian-data**: Presets, samples, and configurations
   - Engine-specific presets (JSON format)
   - Sample libraries and soundfonts
   - Factory configuration files
   - LV2 plugin preset data

### 1.2 Engine Types

Zynthian supports three engine integration types:

#### Standalone Engines
- Require specific wrapper implementations in `zynthian-ui/zyngine/`
- Examples: ZynAddSubFX, Super8, FluidSynth
- Need custom Python classes for parameter mapping and control
- Run as separate processes communicating via JACK MIDI

#### Native Engines
- Included directly in the zynthian codebase
- Deep integration with UI and controller system
- Typically C/C++ applications with custom communication protocols
- Limited to engines developed specifically for Zynthian

#### LV2 Plugins (Recommended for BR-DRUM)
- Run within JALV host environment
- Standardized plugin format with Turtle metadata files
- No custom wrapper required if using standard LV2 features
- Can be added to synth chains or independent FX chains
- Support MOD-GUI for graphical interface integration

---

## 2. LV2 Plugin Integration in Zynthian

### 2.1 JALV Host Environment

JALV is a simplified but fully featured LV2 host for JACK that:
- Runs LV2 plugins as standalone processors
- Exposes LV2 ports as JACK ports
- Manages plugin lifecycle and state
- Provides preset management through JSON configuration files
- Handles MIDI input/output routing

**Key Constraint:** Zynthian uses a customized version of JALV optimized for embedded Raspberry Pi operation.

### 2.2 Plugin Directory Structure

LV2 plugins are installed in specific locations:

```
/zynthian/zynthian-plugins/lv2/     # Plugin bundles (.lv2 directories)
/zynthian/zynthian-data/presets/lv2/ # Preset data for LV2 plugins
/usr/lib/lv2/                        # System-wide LV2 installation (alternative)
```

### 2.3 Plugin Bundle Structure

Each LV2 plugin requires:

```
br-drum.lv2/
├── manifest.ttl          # Plugin metadata and port definitions
├── br-drum.so            # Shared library (compiled for ARM on Raspberry Pi)
├── br-drum.ttl           # Plugin description in Turtle format
└── optional GUI files    # MOD-GUI or other interface elements
```

**Critical Requirement:** Plugins must be compiled for **Raspberry Pi ARM architecture** (ARMv6 or ARMv7 depending on Zynthian version).

### 2.4 Preset Management

Zynthian stores LV2 plugin presets in JSON format:

```json
{
  "plugin": "br-drum",
  "preset_name": "Classic 808 Kit",
  "parameters": {
    "http://br-drum.org/kits/current": 1,
    "http://br-drum.org/tempo": 120.0,
    ...
  }
}
```

Presets are loaded from `/zynthian/config/jalv/` directory structure.

---

## 3. Integration Requirements for BR-DRUM

### 3.1 Mandatory LV2 Features

Based on Zynthian's architecture, BR-DRUM must support:

#### Audio/MIDI Ports
- **Input:** MIDI note events (standard MIDI or LV2 Atom)
- **Output:** Stereo audio output (minimum)
- **Optional:** Individual drum outputs for advanced routing

#### Parameter System
- Stable URIs for all parameters (required for preset persistence)
- Float and integer parameter types
- Parameter metadata in TTL manifest
- Support for host automation

#### Transport Synchronization
- Host tempo synchronization via LV2 transport extension
- Beat/bar position tracking
- Start/stop/continue callbacks
- Optional internal clock mode with external sync

#### State Persistence
- Full plugin state save/restore via LV2 state extension
- Kit switching without reload
- Instrument replacement during playback
- Pattern storage and retrieval

### 3.2 Zynthian-Specific Considerations

#### Controller Mapping
Zynthian provides:
- **Physical encoders:** Typically 4-8 rotary encoders
- **Touchscreen:** Context-sensitive parameter editing
- **Buttons:** Transport control, layer switching, menu navigation
- **MIDI controllers:** External hardware integration

BR-DRUM must map its parameters to Zynthian's controller system through:
1. Standard LV2 parameter exposure (automatic mapping)
2. Custom MOD-GUI for specialized drum machine interface
3. Context-sensitive pages for individual drum instruments

#### MIDI Routing
Zynthian supports:
- Multiple MIDI input sources
- MIDI thru and filtering
- Clock synchronization from external sources
- MIDI learn for controller assignment

BR-DRUM should:
- Accept MIDI notes on configurable channels
- Support MIDI clock sync (internal/external switchable)
- Provide MIDI thru for daisy-chaining
- Handle program changes for kit switching

#### Snapshot Management
Zynthian's snapshot system allows:
- Multiple parameter states per preset
- Smooth transitions between snapshots
- Per-snapshot parameter overrides

BR-DRUM should:
- Expose key parameters via LV2 for snapshot control
- Support instant kit switching without audio glitches
- Maintain pattern state across snapshot changes

---

## 4. Graphical Interface Integration

### 4.1 MOD-GUI Option

Zynthian supports **MOD-GUI** (Mod Devices GUI) for LV2 plugins:
- Web-based interface embedded in plugin bundle
- Runs in separate process, communicates via WebSocket
- Touch-optimized design for Zynthian's screen
- Can be created with MOD Desktop toolkit or custom HTML/JS

**Advantages:**
- No native code required for GUI
- Cross-platform compatibility
- Easy to update independently of DSP core

**Disadvantages:**
- Additional process overhead
- Slightly higher latency for parameter updates
- Requires web development skills

### 4.2 Native LV2 UI (Alternative)

Some LV2 hosts support native UI extensions:
- Qt-based interfaces via lv2-qt
- GTK interfaces via lv2-gtk
- **Not recommended for Zynthian** due to complexity and limited support

### 4.3 Recommended Approach

For BR-DRUM, implement **MOD-GUI** with:
- Drum kit selector grid
- Individual drum parameter pages
- Pattern sequencer view
- Mixer controls
- Effects rack
- Real-time waveform visualization (optional)

---

## 5. Installation and Deployment

### 5.1 Installation Script Requirements

Zynthian expects installation scripts that:
1. Copy LV2 bundle to `/zynthian/zynthian-plugins/lv2/`
2. Install presets to `/zynthian/zynthian-data/presets/lv2/br-drum/`
3. Update plugin registry (if required)
4. Restart Zynthian UI service

Example installation script:
```bash
#!/bin/bash
# install-br-drum.sh

LV2_DIR="/zynthian/zynthian-plugins/lv2"
PRESET_DIR="/zynthian/zynthian-data/presets/lv2/br-drum"

# Copy plugin bundle
cp -r br-drum.lv2 "$LV2_DIR/"

# Install factory presets
mkdir -p "$PRESET_DIR"
cp presets/*.json "$PRESET_DIR/"

# Restart Zynthian UI
systemctl restart zynthian-ui
```

### 5.2 Removal Script

```bash
#!/bin/bash
# uninstall-br-drum.sh

rm -rf /zynthian/zynthian-plugins/lv2/br-drum.lv2
rm -rf /zynthian/zynthian-data/presets/lv2/br-drum

systemctl restart zynthian-ui
```

### 5.3 Version Compatibility

Zynthian has multiple versions:
- **Vangelis** (current stable)
- **Oram** (development)
- **Testing** branches

BR-DRUM should target Vangelis initially, with backward compatibility considerations for Oram.

---

## 6. Performance Constraints

### 6.1 Raspberry Pi Limitations

Zynthian typically runs on:
- **Raspberry Pi 3B+**: 1GB RAM, quad-core ARMv8 @ 1.4GHz
- **Raspberry Pi 4B**: 2-8GB RAM, quad-core ARMv8 @ 1.5GHz
- **Raspberry Pi 5**: Up to 8GB RAM, quad-core ARMv8 @ 2.4GHz

**Resource Budget for BR-DRUM:**
- **CPU:** ~30% of one core (leaving headroom for other engines)
- **RAM:** ~100-200MB for plugin + samples
- **Audio Latency:** Target <10ms round-trip at 48kHz/128 samples

### 6.2 Optimization Strategies

For ARM target:
- Use NEON instructions where available (ARMv7+)
- Minimize dynamic allocation during audio processing
- Pre-compute lookup tables for expensive operations
- Use fixed-point arithmetic where appropriate
- Implement voice stealing for polyphony limits

---

## 7. Development Workflow

### 7.1 Local Testing Setup

Before deploying to Zynthian:

1. **Install JACK and JALV on development machine:**
   ```bash
   sudo apt install jackd2 jalv lv2-dev
   ```

2. **Test LV2 plugin locally:**
   ```bash
   jalv.gtk http://br-drum.org/br-drum
   ```

3. **Verify MIDI routing:**
   ```bash
   aconnect -i  # List MIDI inputs
   aconnect -o  # List MIDI outputs
   ```

4. **Check parameter automation:**
   - Use Qtractor or Ardour to test host integration
   - Verify preset save/load functionality

### 7.2 Zynthian Testing

1. **SSH into Zynthian device:**
   ```bash
   ssh root@zynthian.local
   ```

2. **Copy plugin and presets:**
   ```bash
   scp br-drum.lv2 root@zynthian.local:/zynthian/zynthian-plugins/lv2/
   scp presets/*.json root@zynthian.local:/zynthian/zynthian-data/presets/lv2/br-drum/
   ```

3. **Restart Zynthian UI:**
   ```bash
   systemctl restart zynthian-ui
   ```

4. **Verify in Zynthian interface:**
   - Navigate to Engine Manager
   - Add BR-DRUM to synth chain or FX chain
   - Test MIDI input and audio output
   - Verify parameter controls respond

### 7.3 Debugging Tools

- **JACK Logging:** `jack_lsp` to list ports, `jack_connect` for manual routing
- **LV2 Inspection:** `lv2info br-drum.lv2` to verify manifest
- **Zynthian Logs:** `/var/log/zynthian/` directory
- **Performance Monitoring:** `htop`, `perf top` for CPU profiling

---

## 8. Known Challenges and Solutions

### 8.1 Challenge: Parameter URI Stability

**Problem:** Changing parameter URIs breaks existing presets.

**Solution:** 
- Define stable URIs in initial release
- Use versioned namespaces (e.g., `http://br-drum.org/v1/`)
- Provide migration scripts for future versions
- Document all URIs in public API documentation

### 8.2 Challenge: Sample Loading Latency

**Problem:** Loading large samples blocks audio thread.

**Solution:**
- Use LV2 worker extension for background loading
- Implement progressive sample loading
- Pre-load factory kits at plugin initialization
- Cache recently used samples

### 8.3 Challenge: Controller Mapping Complexity

**Problem:** Zynthian's limited encoders vs. BR-DRUM's many parameters.

**Solution:**
- Implement context-sensitive parameter pages
- Use MOD-GUI for detailed editing
- Provide "quick access" presets for common parameters
- Support MIDI learn for custom mappings

### 8.4 Challenge: ARM Cross-Compilation

**Problem:** Building ARM binaries on x86 development machine.

**Solution:**
- Use Docker containers with ARM toolchain
- Set up CI/CD pipeline for automated builds
- Test on actual Raspberry Pi hardware regularly
- Provide pre-built binaries for common architectures

---

## 9. Implementation Roadmap

### Phase 1: Basic LV2 Plugin (Weeks 1-4)
- [ ] Implement core DSP engine as shared library
- [ ] Create LV2 manifest with basic ports
- [ ] Add MIDI input handling
- [ ] Implement stereo audio output
- [ ] Test with JALV on Linux

### Phase 2: Zynthian Integration (Weeks 5-8)
- [ ] Compile for ARM architecture
- [ ] Install on test Zynthian device
- [ ] Verify basic operation in Zynthian UI
- [ ] Test MIDI routing and clock sync
- [ ] Create installation/removal scripts

### Phase 3: Parameter System (Weeks 9-12)
- [ ] Implement full parameter metadata
- [ ] Add preset save/load functionality
- [ ] Test with Zynthian's snapshot system
- [ ] Verify automation support
- [ ] Document parameter URIs

### Phase 4: GUI Integration (Weeks 13-16)
- [ ] Develop MOD-GUI interface
- [ ] Optimize for touch screen interaction
- [ ] Add kit selector and drum editor
- [ ] Implement pattern sequencer view
- [ ] Test on Zynthian's display

### Phase 5: Advanced Features (Weeks 17-20)
- [ ] Add individual drum outputs (optional)
- [ ] Implement advanced effects rack
- [ ] Optimize for Raspberry Pi performance
- [ ] Create factory preset library
- [ ] Write user documentation

---

## 10. Resources and References

### Official Documentation
- **Zynthian Wiki:** https://wiki.zynthian.org/
- **LV2 Specification:** https://lv2plug.in/spec/
- **JALV Documentation:** https://github.com/jackaudio/jalv
- **MOD-GUI Guide:** https://wiki.zynthian.org/index.php/Zynthian_MOD-GUI_Guide

### Community Resources
- **Zynthian Discourse:** https://discourse.zynthian.org/
- **Zynthian GitHub:** https://github.com/zynthian/
- **LV2 Plugin Examples:** https://github.com/dmtry3/zynthian-eka

### Development Tools
- **LV2 Development Headers:** `lv2-dev` package
- **JACK Audio Connection Kit:** `jackd2` package
- **Raspberry Pi Cross-Compilation:** `gcc-arm-linux-gnueabihf`

---

## 11. Success Criteria

BR-DRUM integration is considered successful when:

1. ✅ Plugin loads successfully in Zynthian's JALV host
2. ✅ MIDI notes trigger drum sounds with <10ms latency
3. ✅ All parameters are accessible via Zynthian's encoders/touchscreen
4. ✅ Presets save and load correctly across sessions
5. ✅ Host tempo synchronization works reliably
6. ✅ Installation/removal scripts function without errors
7. ✅ Performance meets resource constraints on Raspberry Pi 3B+
8. ✅ Factory presets demonstrate full capability range
9. ✅ User can create and share custom kits/patterns
10. ✅ Documentation covers all user-facing features

---

## 12. Next Steps

1. **Set up development environment** with LV2 SDK and JACK
2. **Create minimal LV2 plugin** with basic MIDI-to-audio functionality
3. **Test on Raspberry Pi** to verify ARM compilation
4. **Deploy to test Zynthian** device for initial validation
5. **Iterate based on feedback** from Zynthian community
6. **Document lessons learned** for future plugin development

---

## Appendix A: Example LV2 Manifest Snippet

```turtle
@prefix lv2:   <http://lv2plug.in/ns/lv2core#>.
@prefix doap:  <http://usefulinc.com/ns/doap#>.
@prefix foaf:  <http://xmlns.com/foaf/0.1/>.
@prefix rdfs:  <http://www.w3.org/2000/01/rdf-schema#>.

<http://br-drum.org/br-drum>
    a lv2:Plugin, lv2:InstrumentPlugin;
    doap:name "BR-DRUM";
    doap:license "GPL-3.0-or-later";
    lv2:minorVersion 0;
    lv2:microVersion 1;
    
    lv2:optionalFeature lv2:hardRTCapable,
                        <http://lv2plug.in/ns/ext/atom#AtomPlugin>,
                        <http://lv2plug.in/ns/ext/patch#Patch>;
    
    lv2:requiredFeature <http://lv2plug.in/ns/ext/urid#map>;
    
    lv2:port 
        [ a lv2:InputPort, lv2:ControlPort;
          lv2:index 0;
          lv2:symbol "tempo";
          lv2:name "Tempo";
          lv2:default 120.0;
          lv2:minimum 40.0;
          lv2:maximum 300.0;
        ],
        [ a lv2:AudioPort, lv2:OutputPort;
          lv2:index 1;
          lv2:symbol "out_l";
          lv2:name "Output Left";
        ],
        [ a lv2:AudioPort, lv2:OutputPort;
          lv2:index 2;
          lv2:symbol "out_r";
          lv2:name "Output Right";
        ];
        
    lv2:midiInterface 
        <http://br-drum.org/midi/in>,
        <http://br-drum.org/midi/out>.
```

---

## Appendix B: Zynthian Directory Structure Reference

```
/zynthian/
├── zynthian-ui/              # UI and engine wrappers
│   ├── zyngine/              # Engine wrapper implementations
│   │   ├── zynthian_engine_zynaddsubfx.py
│   │   ├── zynthian_engine_fluidsynth.py
│   │   └── ...
│   └── ui/                   # User interface components
├── zynthian-sys/             # System scripts and config
│   ├── scripts/              # Installation and setup scripts
│   └── config/               # System configuration files
├── zynthian-data/            # Presets and samples
│   ├── presets/              # Engine-specific presets
│   │   ├── lv2/              # LV2 plugin presets
│   │   ├── zynaddsubfx/      # ZynAddSubFX presets
│   │   └── ...
│   └── samples/              # Sample libraries
├── zynthian-plugins/         # Installed plugins
│   └── lv2/                  # LV2 plugin bundles
└── config/                   # Runtime configuration
    └── jalv/                 # JALV preset data
```

---

**Document End**  
*For questions or corrections, please open an issue in the BR-DRUM repository.*