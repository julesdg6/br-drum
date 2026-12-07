# BR-DRUM LV2 Plugin Requirements

**Phase 0 Research Document**  
**Date:** 2026-12-07  
**Status:** Pre-Implementation Research

---

## Executive Summary

This document outlines the technical requirements, constraints, and architectural decisions for implementing the BR-DRUM native LV2 plugin target. The research covers LV2 specification compliance, required extensions, real-time safety constraints, drum machine architecture patterns, and integration with Linux audio hosts.

---

## 1. LV2 Specification Overview

### 1.1 Core Concepts

LV2 (LADSPA Version 2) is a platform-agnostic plugin standard consisting of:

- **C API**: Minimal interface for audio processing
- **Turtle/RDF metadata**: Plugin descriptions, ports, parameters
- **Bundle structure**: Directory-based plugin distribution
- **Extensions**: Optional features beyond the core specification

### 1.2 Plugin Structure Requirements

Every LV2 plugin requires:

```
plugin.lv2/
├── manifest.ttl          # Required: Bundle contents listing
├── plugin.so             # Shared library with C entry points
└── plugin.ttl            # Plugin definition (can be in manifest.ttl)
```

**Critical:** All discovery information MUST be present in `manifest.ttl`. Hosts scan this file to find plugins.

---

## 2. Required LV2 Extensions for BR-DRUM

Based on the README requirements, BR-DRUM must implement:

### 2.1 Essential Extensions (Required)

| Extension | URI | Purpose |
|-----------|-----|---------|
| **Atom** | `http://lv2plug.in/ns/ext/atom` | MIDI event handling via atom ports |
| **URID** | `http://lv2plug.in/ns/ext/urid` | URI-to-ID mapping for efficient atom processing |
| **State** | `http://lv2plug.in/ns/ext/state` | Plugin state persistence (kits, patterns) |
| **Time** | `http://lv2plug.in/ns/ext/time` | Host transport and tempo synchronization |
| **Worker** | `http://lv2plug.in/ns/ext/worker` | Non-realtime operations (sample loading) |

### 2.2 Recommended Extensions (Optional but Valuable)

| Extension | URI | Purpose |
|-----------|-----|---------|
| **Presets** | `http://lv2plug.in/ns/ext/presets` | Factory and user preset management |
| **Options** | `http://lv2plug.in/ns/ext/options` | Runtime configuration from host |
| **BufSize** | `http://lv2plug.in/ns/ext/buf-size` | Block length constraints and negotiation |
| **UI** | `http://lv2plug.in/ns/lv2core#ui` | Optional graphical interface |

### 2.3 Extension Implementation Priority

**Phase 1 (MVP):**
- Atom + URID (MIDI input)
- State (kit/pattern persistence)
- Time (transport sync)

**Phase 2:**
- Worker (background sample loading)
- Presets (factory kits)
- BufSize (block length optimization)

**Phase 3:**
- UI (optional GUI for Linux DAWs)
- Options (advanced configuration)

---

## 3. Port Architecture

### 3.1 Required Ports

Based on README requirements:

```turtle
@prefix lv2:  <http://lv2plug.in/ns/lv2core#> .
@prefix atom: <http://lv2plug.in/ns/ext/atom#> .
@prefix midi: <http://lv2plug.in/ns/ext/midi#> .
@prefix time: <http://lv2plug.in/ns/ext/time#> .

<plugin> 
    lv2:port [
        a lv2:InputPort, atom:AtomPort ;
        atom:bufferType atom:Sequence ;
        atom:supports midi:MidiEvent ;
        lv2:index 0 ;
        lv2:name "MIDI In" ;
        lv2:symbol "midi_in"
    ] , [
        a lv2:InputPort, atom:AtomPort ;
        atom:bufferType atom:Sequence ;
        atom:supports time:Position ;
        lv2:index 1 ;
        lv2:name "Transport" ;
        lv2:symbol "transport"
    ] , [
        a lv2:OutputPort, lv2:AudioPort ;
        lv2:index 2 ;
        lv2:name "Left Out" ;
        lv2:symbol "out_l"
    ] , [
        a lv2:OutputPort, lv2:AudioPort ;
        lv2:index 3 ;
        lv2:name "Right Out" ;
        lv2:symbol "out_r"
    ] .
```

### 3.2 Optional Individual Drum Outputs

**Consideration:** Multi-output drum machines (like Drumlabooh's 36-channel mode) allow per-drum processing but add complexity.

**Recommendation:** 
- **Default:** Stereo output with internal mixer
- **Optional mode:** 16+ discrete outputs for advanced mixing
- **Implementation:** Use `lv2:port` with dynamic port creation or fixed maximum (e.g., 16 outputs)

**Trade-offs:**
- Individual outputs increase host routing complexity
- Most users will use stereo output
- Zynthian integration likely expects stereo

---

## 4. MIDI Event Handling

### 4.1 Atom Sequence Processing

MIDI events arrive as atom sequences in the input port:

```c
#include <lv2/atom/atom.h>
#include <lv2/midi/midi.h>
#include <lv2/urid/urid.h>

// In run() callback:
const LV2_Atom_Sequence* control = (const LV2_Atom_Sequence*)ports[0];
LV2_Atom_Event* ev = lv2_atom_sequence_begin(&(control->body));

while(!lv2_atom_sequence_is_end(&(control->body), control->atom.size, ev)) {
    if (ev->body.type == urids.midi_event) {
        const LV2_MIDI_Buffer* midi = (const LV2_MIDI_Buffer*)ev->body.value;
        // Process MIDI message
        process_midi(midi->bytes, midi->size);
    }
    ev = lv2_atom_sequence_next(ev);
}
```

### 4.2 MIDI Message Types for Drums

Standard GM drum mapping (notes 35-81):
- **36:** Bass Drum 1
- **38:** Snare Drum
- **42:** Closed Hi-Hat
- **46:** Open Hi-Hat
- **48-50:** Tom patterns
- **49:** Crash Cymbal 1
- **51:** Ride Cymbal 1
- **56:** Cowbell
- **etc.**

**BR-DRUM consideration:** Support both GM mapping and custom kit mappings.

### 4.3 Velocity and Aftertouch

- Extract velocity from MIDI note-on events
- Map to drum instrument parameters (volume, brightness)
- Support MIDI CC for real-time control (filter cutoff, effects)

---

## 5. Transport Synchronization

### 5.1 Time Extension Usage

The time extension provides host transport information:

```c
#include <lv2/time/time.h>

// In run() callback:
const LV2AtomEvent* ev = lv2_atom_sequence_begin(&(transport_port->body));

while(!lv2_atom_sequence_is_end(&(transport_port->body), transport_port->atom.size, ev)) {
    if (ev->body.type == urids.time_position) {
        const LV2_Time_Position* pos = (const LV2_Time_Position*)ev->body.value;
        
        // Update internal sequencer clock
        update_sequencer_time(pos->frames, pos->beats_per_minute);
    }
    ev = lv2_atom_sequence_next(ev);
}
```

### 5.2 Transport States

Handle these transport states:
- **Playing:** Sequencer advances with host tempo
- **Paused:** Sequencer stops but retains position
- **Stopped:** Sequencer resets to beginning
- **Looping:** Handle loop points if provided

### 5.3 Internal Clock Fallback

When no host transport is available:
- Use internal clock at default BPM (e.g., 120)
- Allow manual BPM control via parameter
- Switch seamlessly when host transport connects

---

## 6. Real-Time Safety Constraints

### 6.1 Critical Rules

**NEVER in audio callback (`run()` function):**
- ❌ Memory allocation (`malloc`, `free`, `new`, `delete`)
- ❌ File I/O operations
- ❌ Network access
- ❌ Mutex locks or blocking synchronization
- ❌ Dynamic library loading
- ❌ Logging to console/files

**ALWAYS in audio callback:**
- ✅ Pre-allocated buffers only
- ✅ Fixed-size data structures
- ✅ Lock-free ring buffers for communication
- ✅ Atomic operations for shared state
- ✅ Deterministic execution time

### 6.2 Sample Loading Strategy

Use **Worker extension** for non-realtime operations:

```c
#include <lv2/worker/worker.h>

// Schedule sample loading in worker thread
LV2_Worker_Schedule* schedule = (LV2_Worker_Schedule*)feature->data;
schedule->schedule_work(schedule->handle, sizeof(SampleLoadJob), &job);

// In worker callback:
void* work_data = worker->run(worker->handle, size, data);
// Load sample from disk here
// Return result via message port or state update
```

**Pattern:**
1. UI requests sample load
2. Plugin schedules worker job
3. Worker loads sample asynchronously
4. Worker sends completion message to audio thread
5. Audio thread swaps in new sample (atomic pointer swap)

### 6.3 Memory Management

- Pre-allocate all voice pools at instantiation
- Use fixed-size sample buffers
- Implement sample cache with LRU eviction
- Never exceed maximum polyphony limits

---

## 7. State Persistence

### 7.1 State Interface Implementation

```c
#include <lv2/state/state.h>

static LV2_State_Interface state_iface = {
    .save = state_save,
    .restore = state_restore,
    .free = state_free
};

// In instantiate():
if (strcmp(feature->URI, LV2_STATE__interface) == 0) {
    return &state_iface;
}
```

### 7.2 State Data to Persist

**Kit data:**
- Current kit ID/name
- Per-drum instrument assignments
- Sample offsets and lengths
- Tuning and pitch parameters

**Pattern data:**
- Active pattern(s)
- Step sequences (16 steps typical)
- Per-step velocity and accent
- Pattern length and shuffle

**Global settings:**
- Master volume
- Effects parameters
- MIDI channel mapping
- Tempo and time signature

### 7.3 State Serialization Format

Use **RDF/Turtle** for human-readable state:

```turtle
@prefix br: <http://br-drum.org/ns#> .

<state> 
    a br:KitState ;
    br:kitName "TR-808 Classic" ;
    br:tempo 120.0 ;
    br:pattern [
        a br:Pattern ;
        br:name "Verse Beat" ;
        br:steps (
            [ br:step 0 ; br:drum "kick" ; br:velocity 127 ]
            [ br:step 4 ; br:drum "snare" ; br:velocity 100 ]
            ...
        )
    ] .
```

**Alternative:** Binary format for compactness (use sratom library).

---

## 8. Plugin Modes

### 8.1 Dual Operating Modes (per README)

**Mode 1: Drum Module**
- External MIDI notes trigger drums directly
- Internal sequencer disabled
- Behaves like a traditional drum synth/sampler

**Mode 2: Drum Machine**
- Internal sequencer generates events
- Synchronized to host transport
- External MIDI can override or layer

### 8.2 Mode Switching

Implement as a control parameter:

```turtle
<plugin> lv2:port [
    a lv2:InputPort, lv2:ControlPort ;
    lv2:index 100 ;
    lv2:name "Operating Mode" ;
    lv2:symbol "mode" ;
    lv2:minimum 0 ;
    lv2:maximum 1 ;
    lv2:default 0 ;
    rdfs:label "0=Module, 1=Drum Machine"
] .
```

**Avoid double-triggering:** When both MIDI and sequencer active, implement priority system or merge logic.

---

## 9. Parameter Design

### 9.1 Stable Parameter IDs

Use consistent URIs across releases:

```turtle
<plugin> lv2:port [
    a lv2:InputPort, lv2:ControlPort ;
    lv2:index 0 ;
    lv2:name "Master Volume" ;
    lv2:symbol "master_volume" ;
    lv2:default 0.8 ;
    lv2:minimum 0.0 ;
    lv2:maximum 1.0 ;
    rdfs:label "Volume" ;
    rdfs:comment "Overall output level"
] .
```

**Best practice:** Never change parameter indices or symbols after release.

### 9.2 Parameter Categories

Organize parameters logically:

- **Global:** Volume, tempo, mode
- **Per-drum:** Tuning, decay, pitch, filter
- **Sequencer:** Step gates, velocities, probabilities
- **Effects:** Reverb, delay, compression
- **Mixer:** Per-drum levels, pan, mute

### 9.3 Automation Support

All parameters should support DAW automation:
- Use `lv2:ControlPort` for automatable values
- Provide smooth interpolation for continuous parameters
- Document scaling curves (linear, logarithmic, exponential)

---

## 10. Build System Requirements

### 10.1 Dependencies

**Minimum:**
- LV2 SDK headers (`lv2 >= 1.18`)
- C99 or C++11 compatible compiler
- Math library (`libm`)

**Optional:**
- GLib (for utilities)
-libsndfile (for sample loading in worker)
- FFTW (for advanced synthesis)

### 10.2 Compilation Flags

```makefile
CFLAGS += -Wall -O3 -fPIC -DPIC -std=c99
CFLAGS += $(pkg-config --cflags lv2)
LDFLAGS += $(pkg-config --libs lv2) -lm -lsndfile
```

**Important flags:**
- `-fPIC`: Position-independent code (required for shared libraries)
- `-O3`: Optimization (test with `-O2` for stability)
- `-ffast-math`: Enable aggressive floating-point optimizations (use cautiously)

### 10.3 Installation Paths

Follow LV2 filesystem hierarchy:

```
/usr/lib/lv2/          # System-wide installation
/usr/local/lib/lv2/    # Local installation
~/.lv2/                # User installation
```

Bundle naming: `br-drum.lv2/`

---

## 11. Testing and Validation

### 11.1 LV2 Compliance Tools

**lv2lint:** Validates plugin against specification

```bash
lv2lint http://br-drum.org/lv2/plugin
```

Checks:
- Manifest validity
- Port definitions
- Feature declarations
- Metadata completeness

### 11.2 Host Compatibility Testing

Test with major LV2 hosts:
- **Ardour** (DAW)
- **Carla** (plugin host)
- **Zynthian** (embedded platform)
- **JACK** (audio connection kit)
- **Qtractor** (DAW)

### 11.3 Real-Time Safety Testing

Use tools to detect violations:
- **Valgrind** (memory leaks, invalid access)
- **Helgrind** (thread safety issues)
- **Custom RT tests** (measure callback latency)

### 11.4 Audio Quality Validation

- Compare output across platforms (FM-1 vs LV2)
- Verify sample accuracy
- Test with various buffer sizes (64, 128, 256, 512, 1024)
- Check for clicks/pops during parameter changes

---

## 12. Zynthian Integration Considerations

### 12.1 Zynthian-Specific Requirements

From README:
- Must work within Zynthian's engine framework
- Map to physical encoders and touchscreen
- Integrate with Zynthian's sequencer and mixer
- Support snapshot management

### 12.2 Interface Design

Zynthian uses a custom UI layer, not standard LV2 GUI:
- Implement Zynthian-specific controller mappings
- Provide parameter metadata for automatic UI generation
- Support context-sensitive pages (per-drum editing)

### 12.3 Resource Constraints

Zynthian runs on Raspberry Pi:
- Limit polyphony based on available RAM
- Optimize for ARM architecture
- Test on actual Zynthian hardware early

---

## 13. Performance Targets

### 13.1 Latency Requirements

- **Audio callback latency:** < 1ms (at 48kHz, 64-sample buffer)
- **MIDI-to-audio latency:** < 5ms total
- **Parameter change response:** Immediate (no smoothing delay unless intentional)

### 13.2 CPU Usage Targets

| Platform | Target Polyphony | CPU Budget |
|----------|------------------|------------|
| FM-1 (embedded) | 8-12 voices | Limited (measure on hardware) |
| Linux x86-64 | 32+ voices | < 10% of one core |
| Raspberry Pi 4 | 16-24 voices | < 50% of one core |

### 13.3 Memory Limits

- **FM-1:** Measure available RAM, target < 50MB
- **Linux:** No hard limit, but optimize for < 200MB typical usage
- **Zynthian:** Depends on model (Pi 3: 1GB, Pi 4: 4GB)

---

## 14. Reference Implementations

### 14.1 Studied Plugins

**AVL Drumkits (x42/avldrums.lv2):**
- Dedicated drum kit player
- Uses Hydrogen kit format
- GTK GUI (optional)
- Good example of sample playback architecture

**Drumlabooh (psemiletov/drumlabooh):**
- LV2/VSTi drum machine
- Supports multiple kit formats
- Built-in mixer with per-drum controls
- 36-channel multi-output option

**DrMr (nicklan/drmr):**
- Sampler focused on Hydrogen kits
- State persistence example
- Simpler architecture, good starting point

### 14.2 Key Patterns to Adopt

From these implementations:
- ✅ Atom-based MIDI input
- ✅ Worker-based sample loading
- ✅ State serialization for kits
- ✅ Multi-output option (optional)
- ✅ Internal mixer with per-drum controls

---

## 15. Development Roadmap

### Phase 1: Minimal Viable Plugin (Weeks 1-4)

**Goals:**
- Basic LV2 plugin structure
- MIDI input via atom ports
- Stereo audio output
- Simple drum synthesis (sine wave + noise)
- State save/restore for basic parameters

**Deliverables:**
- Compiles on Linux x86-64 and AArch64
- Passes lv2lint validation
- Works in Ardour and Carla

### Phase 2: Core Features (Weeks 5-8)

**Goals:**
- Sample playback engine
- Kit management system
- Transport synchronization
- Internal sequencer
- Worker-based sample loading

**Deliverables:**
- Full drum machine functionality
- Host tempo sync working
- Multiple kit support

### Phase 3: Advanced Features (Weeks 9-12)

**Goals:**
- Effects chain (reverb, delay, compression)
- Advanced synthesis engines
- Pattern programming interface
- Preset management
- Optional GUI

**Deliverables:**
- Feature-complete LV2 plugin
- Zynthian integration prototype
- Performance optimized

### Phase 4: Polish and Testing (Weeks 13-16)

**Goals:**
- Cross-platform validation
- Real-time safety audit
- Memory leak fixes
- Documentation completion
- User testing feedback

**Deliverables:**
- Production-ready plugin
- Comprehensive test suite
- User documentation

---

## 16. Risks and Mitigations

### 16.1 Technical Risks

| Risk | Impact | Mitigation |
|------|--------|------------|
| Real-time violations | Audio dropouts, crashes | Rigorous testing with RT tools |
| Memory leaks | Gradual performance degradation | Valgrind monitoring, leak detection tests |
| Host incompatibility | Plugin fails in some DAWs | Test with multiple hosts early |
| Performance issues | High CPU usage | Profile on target hardware, optimize hot paths |
| Sample loading delays | UI freezes, poor UX | Worker extension for all I/O |

### 16.2 Architectural Risks

| Risk | Impact | Mitigation |
|------|--------|------------|
| Shared core divergence | FM-1 and LV2 sounds differ | Strict code review, shared test suite |
| Parameter instability | Broken DAW projects | Versioned parameter IDs, migration path |
| Kit format incompatibility | Users can't share kits | Document format, provide conversion tools |

---

## 17. Success Criteria

The LV2 plugin is considered complete when:

✅ Passes lv2lint validation  
✅ Works in Ardour, Carla, and Zynthian  
✅ Supports MIDI input with GM drum mapping  
✅ Synchronizes to host transport  
✅ Saves/restores complete kit and pattern state  
✅ Loads samples without audio glitches  
✅ Maintains < 10% CPU on x86-64 at 32 voices  
✅ Runs on Raspberry Pi 4 with acceptable performance  
✅ No real-time safety violations detected  
✅ Documentation complete for users and developers  

---

## 18. References

### LV2 Documentation
- Official spec: https://lv2plug.in/ns/lv2core
- Programming guide: https://lv2plug.in/book/
- Extension docs: https://lv2plug.in/ns/ext/
- Wiki: https://github.com/lv2/lv2/wiki

### Tutorial Resources
- sjaehn/lv2tutorial: https://github.com/sjaehn/lv2tutorial
- LV2 atoms paper: https://lac.linuxaudio.org/2014/papers/31.pdf
- Harry Haaren's blog: http://harryhaaren.blogspot.com/

### Reference Plugins
- AVL Drumkits: https://github.com/x42/avldrums.lv2
- Drumlabooh: https://github.com/psemiletov/drumlabooh
- DrMr: https://github.com/nicklan/drmr

### Tools
- lv2lint: https://github.com/sfztools/lv2lint
- LV2 SDK: https://github.com/drobilla/lv2

---

## Appendix A: Example manifest.ttl

```turtle
@prefix lv2:  <http://lv2plug.in/ns/lv2core#> .
@prefix rdfs: <http://www.w3.org/2000/01/rdf-schema#> .
@prefix doap: <http://usefulinc.com/ns/doap#> .

<http://br-drum.org/lv2/plugin>
    a lv2:Plugin , lv2:InstrumentPlugin ;
    doap:name "BR-DRUM" ;
    doap:license "GPL-3.0-or-later" ;
    lv2:microVersion 0 ;
    lv2:minorVersion 1 ;
    
    lv2:requiredFeature <http://lv2plug.in/ns/ext/urid#map> ;
    lv2:optionalFeature <http://lv2plug.in/ns/ext/state#interface> ,
                        <http://lv2plug.in/ns/ext/worker#interface> ,
                        <http://lv2plug.in/ns/lv2core#hardRTCapable> ;
    
    lv2:port <http://br-drum.org/lv2/plugin#midi_in> ,
             <http://br-drum.org/lv2/plugin#transport> ,
             <http://br-drum.org/lv2/plugin#out_l> ,
             <http://br-drum.org/lv2/plugin#out_r> ;
    
    rdfs:seeDown <http://br-drum.org/docs> .

<http://br-drum.org/lv2/plugin#midi_in>
    a lv2:InputPort , atom:AtomPort ;
    atom:bufferType atom:Sequence ;
    atom:supports midi:MidiEvent ;
    lv2:index 0 ;
    lv2:name "MIDI Input" ;
    lv2:symbol "midi_in" .

<http://br-drum.org/lv2/plugin#transport>
    a lv2:InputPort , atom:AtomPort ;
    atom:bufferType atom:Sequence ;
    atom:supports time:Position ;
    lv2:index 1 ;
    lv2:name "Transport Sync" ;
    lv2:symbol "transport" .

<http://br-drum.org/lv2/plugin#out_l>
    a lv2:OutputPort , lv2:AudioPort ;
    lv2:index 2 ;
    lv2:name "Left Output" ;
    lv2:symbol "out_l" .

<http://br-drum.org/lv2/plugin#out_r>
    a lv2:OutputPort , lv2:AudioPort ;
    lv2:index 3 ;
    lv2:name "Right Output" ;
    lv2:symbol "out_r" .
```

---

## Appendix B: Minimal Plugin Skeleton

```c
#include <lv2/lv2plug.in/ns/lv2core/lv2.h>
#include <lv2/atom/atom.h>
#include <lv2/urid/urid.h>
#include <string.h>

#define BR_DRUM_URI "http://br-drum.org/lv2/plugin"

typedef struct {
    float* out_l;
    float* out_r;
    const LV2_Atom_Sequence* midi_in;
    const LV2_Atom_Sequence* transport;
    
    // Internal state
    int sample_rate;
    double current_bpm;
    // ... more fields
} BRDrum;

static LV2_Handle
instantiate(const LV2_Descriptor* descriptor,
            double rate,
            const char* bundle_path,
            const LV2_Feature* const* features) {
    
    BRDrum* plugin = (BRDrum*)calloc(1, sizeof(BRDrum));
    if (!plugin) return NULL;
    
    plugin->sample_rate = (int)rate;
    plugin->current_bpm = 120.0;
    
    // Parse features (URID map, etc.)
    for (int i = 0; features[i]; ++i) {
        if (!strcmp(features[i]->URI, LV2_URID__map)) {
            // Store URID map function
        }
    }
    
    return (LV2_Handle)plugin;
}

static void
run(LV2_Handle instance, uint32_t n_samples) {
    BRDrum* plugin = (BRDrum*)instance;
    
    // Process MIDI events
    const LV2_Atom_Sequence* midi = plugin->midi_in;
    if (midi) {
        LV2_Atom_Event* ev = lv2_atom_sequence_begin(&(midi->body));
        while(!lv2_atom_sequence_is_end(&(midi->body), midi->atom.size, ev)) {
            // Handle MIDI events
            ev = lv2_atom_sequence_next(ev);
        }
    }
    
    // Generate audio
    for (uint32_t i = 0; i < n_samples; i++) {
        float sample = generate_drum_audio(plugin, i);
        plugin->out_l[i] = sample;
        plugin->out_r[i] = sample;
    }
}

static void
cleanup(LV2_Handle instance) {
    BRDrum* plugin = (BRDrum*)instance;
    free(plugin);
}

static const LV2_Descriptor descriptor = {
    BR_DRUM_URI,
    instantiate,
    NULL, // connect_port
    run,
    NULL, // activate
    NULL, // deactivate
    NULL, // free
    cleanup,
    NULL  // extension_data
};

LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index) {
    return index == 0 ? &descriptor : NULL;
}
```

---

**Document Status:** Complete  
**Next Steps:** Review with team, begin Phase 1 implementation  
**Owner:** BR-DRUM Development Team