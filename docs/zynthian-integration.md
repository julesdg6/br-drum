# Zynthian Integration Architecture for BR-DRUM

**Document Status:** Phase 0 Research  
**Last Updated:** 2026-12-07  
**Scope:** BR-DRUM integration with Zynthian ecosystem  
**Research Sources:** zynthian-ui, zynthian-sys, zynthian-data repositories + Zynthian Wiki

---

## Executive Summary

Zynthian is an open-source synth platform based on Raspberry Pi, Linux, and free software synthesizers. BR-DRUM should integrate as an **LV2 plugin** running within the **JALV (Jack Audio Line 6 Variable)** host environment, with optional custom GUI widgets for enhanced control. This document outlines the integration requirements, constraints, and implementation strategy based on current Zynthian architecture research.

**Key Finding:** BR-DRUM requires a standard LV2 instrument plugin compiled for ARM architecture. Zynthian's JALV host will load it automatically. A custom Python/Tkinter widget (zyngui) is recommended for optimal drum machine control on the touchscreen interface.

---

## 1. Zynthian Architecture Overview

### 1.1 Core Components

Zynthian consists of three primary repositories:

1. **zynthian-ui**: User interface and engine manager
   - Python-based UI framework (Tkinter)
   - Engine wrapper implementations (`zyngine/` directory)
   - Controller mapping and MIDI routing
   - Touch screen interface (typically 800x480 resolution)
   - Built-in widget system for LV2 plugins (`lv2/*-zyngui.lv2/`)

2. **zynthian-sys**: System configuration and scripts
   - Installation scripts for plugins and engines
   - JACK audio connection management
   - System-level configuration files
   - Plugin installation paths and directory structure
   - `engine_config.json` for LV2 plugin registry

3. **zynthian-data**: Presets, samples, and configurations
   - Engine-specific presets (JSON format)
   - Sample libraries and soundfonts
   - Factory configuration files
   - LV2 plugin preset data

### 1.2 Engine Types Supported

Zynthian supports three engine integration types:

#### Standalone Engines
- Require specific wrapper implementations in `zynthian-ui/zyngine/`
- Examples: ZynAddSubFX, Super8, FluidSynth, setBfree, Pianoteq
- Need custom Python classes for parameter mapping and control
- Run as separate processes communicating via JACK MIDI

#### Native Engines
- Included directly in the zynthian codebase
- Deep integration with UI and controller system
- Typically C/C++ applications with custom communication protocols
- Limited to engines developed specifically for Zynthian

#### LV2 Plugins (Recommended for BR-DRUM)
- Run within JALV host environment (customized version)
- Standardized plugin format with Turtle metadata files
- **No custom wrapper required** if using standard LV2 features
- Can be added to synth chains or independent FX chains
- Support custom zyngui widgets for enhanced GUI

### 1.3 Current Zynthian Version Context

Based on research (December 2026):
- **Current Stable:** Vangelis (tested with zynthian-eka plugins)
- **Development:** Oram branch
- **Hardware:** Raspberry Pi 5, V5 kit, 800x480 touch screen (primary target)
- **Architecture:** ARM Cortex-A (AArch64 for Pi 5, ARMv7 for older models)

---

## 2. LV2 Plugin Integration in Zynthian

### 2.1 JALV Host Environment

Zynthian uses a **customized version of JALV** optimized for embedded Raspberry Pi operation:
- Source: `https://github.com/zynthian/jalv.git` (asyncli branch)
- Runs LV2 plugins as standalone processors
- Exposes LV2 ports as JACK ports
- Manages plugin lifecycle and state
- Provides preset management through JSON configuration files
- Handles MIDI input/output routing
- Supports async CLI for improved responsiveness

**Installation:** Built from source via `install_lv2_just_jalv.sh` script in zynthian-sys.

### 2.2 Plugin Directory Structure

LV2 plugins are installed in specific locations:

```
/zynthian/zynthian-plugins/lv2/     # Plugin bundles (.lv2 directories)
/zynthian/config/jalv/              # JALV preset data and configuration
/zynthian/zynthian-data/presets/lv2/ # Preset data for LV2 plugins (alternative)
/usr/lib/lv2/                        # System-wide LV2 installation (alternative)
```

**Environment Variables:**
- `ZYNTHIAN_CONFIG_DIR`: `/zynthian/config`
- `ZYNTHIAN_DATA_DIR`: `/zynthian/zynthian-data`
- `ZYNTHIAN_MY_DATA_DIR`: `/zynthian/zynthian-my-data`
- `LV2_PATH`: Typically `/usr/lib/lv2:/usr/local/lib/lv2`

### 2.3 Plugin Bundle Structure

Each LV2 plugin requires:

```
br-drum.lv2/
├── manifest.ttl          # Plugin metadata and port definitions
├── br-drum.so            # Shared library (compiled for ARM on Raspberry Pi)
├── br-drum.ttl           # Plugin description in Turtle format
└── optional: widget files for zyngui integration
```

**Critical Requirement:** Plugins must be compiled for **Raspberry Pi ARM architecture**:
- Raspberry Pi 5: AArch64 (ARMv8-A 64-bit)
- Raspberry Pi 3/4: ARMv7 or ARMv6 (32-bit, depending on OS)

### 2.4 Plugin Registration

Zynthian maintains a plugin registry in `/zynthian/config/engine_config.json`:

```json
{
  "BR/DRUM": {
    "ID": "unique_hash",
    "NAME": "BR-DRUM",
    "TITLE": "BR-DRUM Hybrid Drum Machine",
    "TYPE": "MIDI Synth",
    "CAT": "Drums",
    "ENABLED": true,
    "INDEX": 1000,
    "URL": "http://br-drum.org/br-drum",
    "UI": null,
    "DESCR": "Cross-platform hybrid drum machine with classic emulation and synthesis",
    "QUALITY": 4,
    "COMPLEX": 3,
    "EDIT": 0
  }
}
```

**Note:** Plugins are auto-detected by scanning LV2 directories. The `engine_config.json` is generated/updated automatically when plugins are enabled via webconf.

### 2.5 Preset Management

Zynthian stores LV2 plugin presets in JSON format within `/zynthian/config/jalv/`:

```json
{
  "plugin": "http://br-drum.org/br-drum",
  "preset_name": "Classic 808 Kit",
  "parameters": {
    "http://br-drum.org/kits/current": 1,
    "http://br-drum.org/tempo": 120.0,
    ...
  }
}
```

Presets are loaded via LV2 patch/wildcard extensions or direct parameter setting.

---

## 3. Integration Requirements for BR-DRUM

### 3.1 Mandatory LV2 Features

Based on Zynthian's architecture and existing drum plugins (DrumGizmo, Geonkick, Eka Pads), BR-DRUM must support:

#### Audio/MIDI Ports
- **Input:** MIDI note events via LV2 Atom extension (standard MIDI 1.0)
- **Output:** Stereo audio output (minimum)
- **Optional:** Individual drum outputs for advanced routing (up to 8-16 channels)

#### Parameter System
- Stable URIs for all parameters (required for preset persistence)
- Float and integer parameter types via `lv2:ControlPort`
- Parameter metadata in TTL manifest with scale points, units, defaults
- Support for host automation via LV2 patch extension
- **Parameter groups** for logical organization (kit selection, drum-specific params)

#### Transport Synchronization
- Host tempo synchronization via `lv2:tempo` extension
- Beat/bar position tracking via `lv2:position` extension
- Start/stop/continue callbacks via `lv2:transport` extension
- Optional internal clock mode with external sync fallback

#### State Persistence
- Full plugin state save/restore via LV2 state extension (`lv2:state`)
- Kit switching without reload (hot-swap capability)
- Instrument replacement during playback
- Pattern storage and retrieval

#### MIDI Processing
- Configurable MIDI channel (omni or fixed)
- MIDI clock sync (internal/external switchable)
- Program change handling for kit switching
- MIDI thru for daisy-chaining (via Zynthian routing, not plugin)

### 3.2 Zynthian-Specific Considerations

#### Controller Mapping
Zynthian provides:
- **Physical encoders:** Typically 4-8 rotary encoders (context-sensitive)
- **Touchscreen:** 800x480 resolution, context-sensitive parameter editing
- **Buttons:** Transport control, layer switching, menu navigation
- **MIDI controllers:** External hardware integration

BR-DRUM must map its parameters to Zynthian's controller system through:
1. Standard LV2 parameter exposure (automatic mapping via JALV)
2. Custom zyngui widget for specialized drum machine interface
3. Context-sensitive pages for individual drum instruments

#### MIDI Routing
Zynthian supports:
- Multiple MIDI input sources (keyboard, step sequencer, external hardware)
- MIDI thru and filtering (handled by Zynthian, not plugin)
- Clock synchronization from external sources or internal step sequencer
- MIDI learn for controller assignment

BR-DRUM should:
- Accept MIDI notes on configurable channels (default: channel 10 for drums)
- Support MIDI clock sync (internal/external switchable)
- Handle program changes for kit switching (PC 0-127 maps to kits)
- Provide velocity-sensitive triggering with aftertouch support

#### Snapshot Management
Zynthian's snapshot system allows:
- Multiple parameter states per preset (up to 8 snapshots)
- Smooth transitions between snapshots (morphing)
- Per-snapshot parameter overrides

BR-DRUM should:
- Expose key parameters via LV2 for snapshot control
- Support instant kit switching without audio glitches
- Maintain pattern state across snapshot changes
- Provide "performance mode" with quick-access parameter pages

---

## 4. Graphical Interface Integration

### 4.1 Zynthian Widget System (zyngui) - RECOMMENDED

Zynthian has a **custom widget system** specifically for LV2 plugins:

**Location:** `/zynthian/zynthian-ui/lv2/*-zyngui.lv2/`

**Mechanism:**
- Python/Tkinter widgets loaded by zynthian-ui
- Declared via `zyngui:widget` class in TTL manifest
- Uses standard LV2 UI mechanism (`ui:ui`) with custom UI class
- Widget binary is a Python module named `zynthian_widget_<name>.py`
- Must define class `zynthian_widget_<name>` derived from `zyngui.zynthian_widget_base`

**Example Structure:**
```
br-drum-zyngui.lv2/
├── manifest.ttl              # Widget declaration
└── zynthian_widget_brdrum.py # Python/Tkinter widget implementation
```

**Widget Manifest Example:**
```turtle
@prefix ui:     <http://lv2plug.in/ns/extensions/ui#> .
@prefix zyngui: <http://zynthian.org/ns/lv2/zyngui#> .

<http://br-drum.org/br-drum> ui:ui <http://zynthian.org/plugins/zyngui/brdrum#widget> .

<http://zynthian.org/plugins/zyngui/brdrum#widget>
    a zyngui:widget ;
    ui:binary <zynthian_widget_brdrum.py> ;
    zyngui:apiVersion 1 .
```

**Advantages:**
- Native integration with Zynthian's UI framework
- Touch-optimized design for 800x480 screen
- Access to Zynthian's controller system and MIDI routing
- No additional process overhead
- Consistent look and feel with other Zynthian plugins

**Implementation Requirements:**
- Python 3.x with Tkinter
- Inherit from `zynthian_widget_base` class
- Implement `refresh_gui()` for parameter updates
- Handle touch events for interactive controls
- Support context-sensitive pages (kit selector, drum editor, mixer, sequencer)

### 4.2 MOD-GUI Option (Alternative)

Zynthian also supports **MOD-GUI** (Mod Devices GUI):
- Web-based interface embedded in plugin bundle
- Runs in separate process, communicates via WebSocket
- Touch-optimized design for Zynthian's screen
- Can be created with MOD Desktop toolkit or custom HTML/JS

**Advantages:**
- No native code required for GUI
- Cross-platform compatibility (can reuse web UI on other platforms)
- Easy to update independently of DSP core

**Disadvantages:**
- Additional process overhead (WebSocket server)
- Slightly higher latency for parameter updates
- Requires web development skills (HTML/CSS/JS)
- Less integrated with Zynthian's native controller system

### 4.3 Recommended Approach: zyngui Widget

For BR-DRUM, implement a **zyngui widget** with:
- Drum kit selector grid (visual pad layout)
- Individual drum parameter pages (synthesis controls)
- Pattern sequencer view (step sequencer with 16-32 steps)
- Mixer controls (per-drum volume, pan, send levels)
- Effects rack (reverb, delay, compression per drum or master)
- Real-time waveform visualization (optional)
- Performance mode with quick-access pages

**Widget Features:**
- Multi-touch support for intuitive control
- Context-sensitive encoder mapping (encoders adjust visible parameters)
- Snapshot indicator and switching
- Tempo display and tap tempo
- Pattern chain/playlist view
- Export/import kit functionality

---

## 5. Installation and Deployment

### 5.1 Installation Script Requirements

Zynthian expects installation scripts that:
1. Copy LV2 bundle to `/zynthian/zynthian-plugins/lv2/`
2. Install widget bundle (if applicable) to same directory
3. Install presets to `/zynthian/config/jalv/` or `/zynthian/zynthian-data/presets/lv2/br-drum/`
4. Update plugin registry (automatic via webconf or manual JSON edit)
5. Restart Zynthian UI service (optional, auto-reload detected)

**Example installation script:**
```bash
#!/bin/bash
# install-br-drum.sh

LV2_DIR="/zynthian/zynthian-plugins/lv2"
PRESET_DIR="/zynthian/config/jalv/presets/br-drum"

# Copy plugin bundle
cp -r br-drum.lv2 "$LV2_DIR/"

# Copy widget bundle (if separate)
cp -r br-drum-zyngui.lv2 "$LV2_DIR/"

# Install factory presets
mkdir -p "$PRESET_DIR"
cp presets/*.json "$PRESET_DIR/"

# Trigger LV2 reload (optional, Zynthian auto-detects)
touch /zynthian/config/lv2.stamp

echo "BR-DRUM installed successfully."
echo "Enable via webconf: Software -> LV2 plugins -> BR-DRUM"
```

### 5.2 Removal Script

```bash
#!/bin/bash
# uninstall-br-drum.sh

rm -rf /zynthian/zynthian-plugins/lv2/br-drum.lv2
rm -rf /zynthian/zynthian-plugins/lv2/br-drum-zyngui.lv2
rm -rf /zynthian/config/jalv/presets/br-drum

touch /zynthian/config/lv2.stamp

echo "BR-DRUM removed successfully."
```

### 5.3 Version Compatibility

Zynthian has multiple versions:
- **Vangelis** (current stable, tested with zynthian-eka)
- **Oram** (development branch)
- **Testing** branches

BR-DRUM should target Vangelis initially, with backward compatibility considerations for Oram.

**Key Compatibility Notes:**
- LV2 API version: Target LV2 1.18+ (widely supported)
- Python version: 3.7+ (Zynthian uses Python 3.x)
- Tkinter: Available in standard Python installation
- ARM architecture: Compile for AArch64 (Pi 5) and ARMv7 (Pi 3/4)

---

## 6. Performance Constraints

### 6.1 Raspberry Pi Limitations

Zynthian typically runs on:
- **Raspberry Pi 3B+**: 1GB RAM, quad-core ARMv8 @ 1.4GHz (32-bit OS common)
- **Raspberry Pi 4B**: 2-8GB RAM, quad-core ARMv8 @ 1.5GHz
- **Raspberry Pi 5**: Up to 8GB RAM, quad-core ARMv8 @ 2.4GHz (AArch64)

**Resource Budget for BR-DRUM:**
- **CPU:** ~30% of one core (leaving headroom for other engines and Zynthian UI)
- **RAM:** ~100-200MB for plugin + samples (varies by kit complexity)
- **Audio Latency:** Target <10ms round-trip at 48kHz/128 samples
- **Storage:** ~50-500MB depending on sample library size

### 6.2 Optimization Strategies

For ARM target:
- Use NEON instructions where available (ARMv7+ and AArch64)
- Minimize dynamic allocation during audio processing
- Pre-compute lookup tables for expensive operations (filters, envelopes)
- Use fixed-point arithmetic where appropriate (carefully, for precision)
- Implement voice stealing for polyphony limits
- Optimize sample playback with linear interpolation (cubic optional)
- Use multithreading carefully (avoid real-time thread contention)
- Profile with `perf` and optimize hot paths

**Testing Targets:**
- Raspberry Pi 3B+: Minimum viable target (limited resources)
- Raspberry Pi 4B: Recommended baseline (good balance)
- Raspberry Pi 5: Optimal performance (future-proof)

---

## 7. Development Workflow

### 7.1 Local Testing Setup

Before deploying to Zynthian:

1. **Install JACK and JALV on development machine:**
   ```bash
   sudo apt install jackd2 jalv lv2-dev liblilv-0-0
   ```

2. **Test LV2 plugin locally:**
   ```bash
   # Start JACK
   jackd -d alsa -d hw:0 -p 128 -n 3
   
   # Run plugin with JALV
   jalv.gtk http://br-drum.org/br-drum
   # Or headless:
   jalv http://br-drum.org/br-drum
   ```

3. **Verify MIDI routing:**
   ```bash
   aconnect -i  # List MIDI inputs
   aconnect -o  # List MIDI outputs
   # Connect MIDI controller to plugin
   aconnect 24 0  # Example: connect MIDI keyboard to plugin
   ```

4. **Check parameter automation:**
   - Use Qtractor or Ardour to test host integration
   - Verify preset save/load functionality
   - Test snapshot morphing if supported

5. **Test on ARM architecture:**
   - Use Docker with ARM toolchain: `docker run --platform linux/arm64 ...`
   - Or cross-compile with `gcc-arm-linux-gnueabihf`
   - Test on actual Raspberry Pi hardware regularly

### 7.2 Zynthian Testing

1. **SSH into Zynthian device:**
   ```bash
   ssh root@zynthian.local
   # Default password: zynthian (change after first login)
   ```

2. **Copy plugin and presets:**
   ```bash
   scp br-drum.lv2 root@zynthian.local:/zynthian/zynthian-plugins/lv2/
   scp br-drum-zyngui.lv2 root@zynthian.local:/zynthian/zynthian-plugins/lv2/
   scp presets/*.json root@zynthian.local:/zynthian/config/jalv/presets/br-drum/
   ```

3. **Trigger LV2 reload:**
   ```bash
   touch /zynthian/config/lv2.stamp
   # Or restart Zynthian UI:
   systemctl restart zynthian-ui
   ```

4. **Enable plugin via webconf:**
   - Access Zynthian web interface (typically `http://zynthian.local:80`)
   - Navigate to: Software -> LV2 plugins
   - Find "BR-DRUM" in the list
   - Check the enable box and save

5. **Verify in Zynthian interface:**
   - Navigate to Engine Manager
   - Add BR-DRUM to synth chain or create independent FX chain
   - Test MIDI input and audio output
   - Verify parameter controls respond
   - Test widget GUI if implemented

### 7.3 Debugging Tools

- **JACK Logging:** `jack_lsp` to list ports, `jack_connect` for manual routing
- **LV2 Inspection:** `lv2info br-drum.lv2` to verify manifest
- **Zynthian Logs:** `/var/log/zynthian/` directory
- **Performance Monitoring:** `htop`, `perf top` for CPU profiling
- **JALV Debug Mode:** Run with `-v` flag for verbose output
- **Python Widget Debugging:** Add logging to widget, check Zynthian logs

---

## 8. Known Challenges and Solutions

### 8.1 Challenge: Parameter URI Stability

**Problem:** Changing parameter URIs breaks existing presets and automation.

**Solution:** 
- Define stable URIs in initial release (versioned namespace)
- Use versioned namespaces (e.g., `http://br-drum.org/v1/`)
- Provide migration scripts for future versions
- Document all URIs in public API documentation
- Never change existing URIs, only add new ones

### 8.2 Challenge: Sample Loading Latency

**Problem:** Loading large samples blocks audio thread, causing dropouts.

**Solution:**
- Use LV2 worker extension for background loading
- Implement progressive sample loading (load low-priority in background)
- Pre-load factory kits at plugin initialization
- Cache recently used samples with LRU eviction
- Provide "quick load" mode for performance (pre-loaded subset)

### 8.3 Challenge: Controller Mapping Complexity

**Problem:** Zynthian's limited encoders (4-8) vs. BR-DRUM's many parameters.

**Solution:**
- Implement context-sensitive parameter pages in widget
- Use LV2 parameter groups for logical organization
- Provide "quick access" presets for common parameters
- Support MIDI learn for custom mappings
- Design widget with touch-first interaction (encoders as secondary)

### 8.4 Challenge: ARM Cross-Compilation

**Problem:** Building ARM binaries on x86 development machine.

**Solution:**
- Use Docker containers with ARM toolchain
- Set up CI/CD pipeline for automated builds (GitHub Actions)
- Test on actual Raspberry Pi hardware regularly
- Provide pre-built binaries for common architectures
- Document build process for reproducibility

### 8.5 Challenge: Real-Time Performance

**Problem:** Meeting <10ms latency requirement on resource-constrained hardware.

**Solution:**
- Optimize DSP algorithms for ARM (NEON, fixed-point)
- Minimize dynamic allocation in audio thread
- Use lock-free data structures where possible
- Profile with `perf` and optimize hot paths
- Test on minimum target hardware (Pi 3B+) early
- Provide quality/performance trade-off settings

---

## 9. Implementation Roadmap

### Phase 1: Basic LV2 Plugin (Weeks 1-4)
- [ ] Implement core DSP engine as shared library
- [ ] Create LV2 manifest with basic ports (MIDI in, stereo out)
- [ ] Add MIDI input handling (note on/off, velocity)
- [ ] Implement stereo audio output
- [ ] Test with JALV on Linux x86-64
- [ ] Verify parameter exposure and automation

### Phase 2: Zynthian Integration (Weeks 5-8)
- [ ] Compile for ARM architecture (AArch64 and ARMv7)
- [ ] Install on test Zynthian device (Pi 4 or Pi 5)
- [ ] Verify basic operation in Zynthian UI
- [ ] Test MIDI routing and clock sync
- [ ] Create installation/removal scripts
- [ ] Test plugin detection and enabling via webconf

### Phase 3: Parameter System (Weeks 9-12)
- [ ] Implement full parameter metadata with scale points
- [ ] Add preset save/load functionality
- [ ] Test with Zynthian's snapshot system
- [ ] Verify automation support in DAW hosts
- [ ] Document parameter URIs and groups
- [ ] Create factory preset library

### Phase 4: GUI Integration (Weeks 13-16)
- [ ] Develop zyngui widget (Python/Tkinter)
- [ ] Implement kit selector grid
- [ ] Add drum editor pages (per-drum synthesis controls)
- [ ] Implement pattern sequencer view
- [ ] Add mixer controls
- [ ] Test on Zynthian's 800x480 display
- [ ] Optimize for touch interaction

### Phase 5: Advanced Features (Weeks 17-20)
- [ ] Add individual drum outputs (optional, up to 8 channels)
- [ ] Implement advanced effects rack (reverb, delay, compression)
- [ ] Optimize for Raspberry Pi performance (NEON, profiling)
- [ ] Create comprehensive factory preset library
- [ ] Write user documentation and help pages
- [ ] Performance mode with quick-access pages

### Phase 6: Testing and Release (Weeks 21-24)
- [ ] Cross-platform testing (Pi 3B+, Pi 4B, Pi 5)
- [ ] Kit and pattern interchange validation
- [ ] Documentation completion
- [ ] CI/CD pipeline setup
- [ ] Beta release to Zynthian community
- [ ] Iterate based on feedback
- [ ] Official release

---

## 10. Resources and References

### Official Documentation
- **Zynthian Wiki:** https://wiki.zynthian.org/
- **LV2 Specification:** https://lv2plug.in/spec/
- **JALV Documentation:** https://github.com/jackaudio/jalv
- **Zynthian GitHub:** https://github.com/zynthian/

### Community Resources
- **Zynthian Discourse:** https://discourse.zynthian.org/
- **LV2 Plugin Examples:** https://github.com/dmtry3/zynthian-eka (15 plugins with zyngui widgets)
- **Drum Plugin Examples:** DrumGizmo, Geonkick, Eka Pads (in zynthian-eka)

### Development Tools
- **LV2 Development Headers:** `lv2-dev` package
- **JACK Audio Connection Kit:** `jackd2` package
- **Raspberry Pi Cross-Compilation:** `gcc-arm-linux-gnueabihf` or Docker ARM containers
- **Python/Tkinter:** Standard in Python 3.x installation

### Key Files for Reference
- **Zynthian Widget Base:** `/zynthian/zynthian-ui/zyngui/zynthian_widget_base.py`
- **Example Widget:** `/zynthian/zynthian-ui/lv2/tuna-zyngui.lv2/zynthian_widget_tunaone.py`
- **JALV Engine Wrapper:** `/zynthian/zynthian-ui/zyngine/zynthian_engine_jalv.py`
- **LV2 Management:** `/zynthian/zynthian-ui/zyngine/zynthian_lv2.py`

---

## 11. Success Criteria

BR-DRUM integration is considered successful when:

1. ✅ Plugin loads successfully in Zynthian's JALV host on Raspberry Pi
2. ✅ MIDI notes trigger drum sounds with <10ms latency
3. ✅ All parameters are accessible via Zynthian's encoders/touchscreen
4. ✅ Presets save and load correctly across sessions
5. ✅ Host tempo synchronization works reliably (internal and external clock)
6. ✅ Installation/removal scripts function without errors
7. ✅ Performance meets resource constraints on Raspberry Pi 3B+ (minimum target)
8. ✅ Factory presets demonstrate full capability range
9. ✅ User can create and share custom kits/patterns
10. ✅ Widget GUI provides intuitive drum machine control
11. ✅ Documentation covers all user-facing features
12. ✅ Plugin works in both "drum module" mode (external MIDI) and "drum machine" mode (internal sequencer)

---

## 12. Next Steps

1. **Set up development environment** with LV2 SDK, JACK, and ARM toolchain
2. **Create minimal LV2 plugin** with basic MIDI-to-audio functionality
3. **Test on Raspberry Pi** to verify ARM compilation and performance
4. **Deploy to test Zynthian** device for initial validation
5. **Implement zyngui widget** for enhanced control interface
6. **Iterate based on feedback** from Zynthian community
7. **Document lessons learned** for future plugin development
8. **Prepare for Phase 1 implementation** with validated architecture

---

## Appendix A: Example LV2 Manifest Snippet

```turtle
@prefix lv2:   <http://lv2plug.in/ns/lv2core#>.
@prefix doap:  <http://usefulinc.com/ns/doap#>.
@prefix foaf:  <http://xmlns.com/foaf/0.1/>.
@prefix rdfs:  <http://www.w3.org/2000/01/rdf-schema#>.
@prefix atom:  <http://lv2plug.in/ns/ext/atom#>.
@prefix urid:  <http://lv2plug.in/ns/ext/urid#>.
@prefix patch: <http://lv2plug.in/ns/ext/patch#>.
@prefix state: <http://lv2plug.in/ns/ext/state#>.

<http://br-drum.org/br-drum>
    a lv2:Plugin, lv2:InstrumentPlugin;
    doap:name "BR-DRUM";
    doap:license "GPL-3.0-or-later";
    lv2:minorVersion 0;
    lv2:microVersion 1;
    
    lv2:optionalFeature lv2:hardRTCapable,
                        atom:AtomPlugin,
                        patch:Patch,
                        state:State;
    
    lv2:requiredFeature urid:map;
    
    lv2:port 
        [ a lv2:InputPort, atom:AtomPort;
          atom:bufferType atom:Sequence;
          lv2:index 0;
          lv2:symbol "midi_in";
          lv2:name "MIDI Input";
          lv2:designation lv2:midiControl;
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
        ],
        [ a lv2:ControlPort;
          lv2:index 3;
          lv2:symbol "tempo";
          lv2:name "Tempo";
          lv2:default 120.0;
          lv2:minimum 40.0;
          lv2:maximum 300.0;
        ],
        [ a lv2:ControlPort;
          lv2:index 4;
          lv2:symbol "kit_select";
          lv2:name "Kit Select";
          lv2:default 0;
          lv2:minimum 0;
          lv2:maximum 127;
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
│   │   ├── zynthian_engine_jalv.py      # JALV host wrapper
│   │   ├── zynthian_lv2.py              # LV2 plugin management
│   │   └── ...
│   ├── zyngui/               # GUI components
│   │   ├── zynthian_widget_base.py      # Base widget class
│   │   └── ...
│   └── lv2/                  # Built-in LV2 widget bundles
│       ├── tuna-zyngui.lv2/  # Example widget bundle
│       └── ...
├── zynthian-sys/             # System scripts and config
│   ├── scripts/              # Installation and setup scripts
│   │   └── recipes/          # Plugin installation recipes
│   └── config/               # System configuration files
│       └── engine_config.json         # LV2 plugin registry
├── zynthian-data/            # Presets and samples
│   ├── presets/              # Engine-specific presets
│   │   └── lv2/              # LV2 plugin presets
│   └── samples/              # Sample libraries
├── zynthian-plugins/         # Installed plugins
│   └── lv2/                  # LV2 plugin bundles
└── config/                   # Runtime configuration
    └── jalv/                 # JALV preset data
        └── presets/          # Plugin-specific presets
```

---

## Appendix C: Example zyngui Widget Manifest

```turtle
@prefix ui:     <http://lv2plug.in/ns/extensions/ui#> .
@prefix zyngui: <http://zynthian.org/ns/lv2/zyngui#> .
@prefix rdfs:   <http://www.w3.org/2000/01/rdf-schema#> .

<http://br-drum.org/br-drum> 
    ui:ui <http://zynthian.org/plugins/zyngui/brdrum#widget> .

<http://zynthian.org/plugins/zyngui/brdrum#widget>
    a zyngui:widget ;
    rdfs:label "BR-DRUM Drum Machine Control" ;
    ui:binary <zynthian_widget_brdrum.py> ;
    zyngui:apiVersion 1 .
```

---

**Document End**  
*For questions or corrections, please open an issue in the BR-DRUM repository.*