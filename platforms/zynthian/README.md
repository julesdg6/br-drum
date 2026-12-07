# Zynthian Integration Layer for BR-DRUM

This directory contains the platform-specific integration code for running BR-DRUM on Zynthian (open-source synth platform based on Raspberry Pi).

## Overview

BR-DRUM integrates with Zynthian as an **LV2 plugin** running within Zynthian's JALV host environment. This provides:

- Standard LV2 plugin interface compatible with Zynthian's engine system
- Preset management through Zynthian's preset infrastructure
- Controller mapping for Zynthian's encoders and touchscreen
- Optimized performance for Raspberry Pi hardware (Pi 3B+, 4B, 5)

## Architecture

```
platforms/zynthian/
├── zynthian_engine.h/c          # Engine wrapper for JALV host
├── controller_mappings.h/c      # Encoder/touchscreen parameter mapping
├── preset_manager.h/c           # Preset and kit management
└── installation_scripts/        # Install/uninstall scripts
    ├── install-br-drum.sh
    └── uninstall-br-drum.sh
```

## Components

### 1. Engine Wrapper (`zynthian_engine.h/c`)

Wraps the core BR-DRUM engine with Zynthian-specific functionality:

- **Engine lifecycle**: Create, initialize, destroy
- **Audio processing**: Real-time audio generation via JALV host
- **MIDI handling**: Note triggering from Zynthian's MIDI router
- **Parameter control**: Volume, mode, kit selection
- **Preset integration**: Load/save presets from Zynthian directories

**Key APIs:**
```c
br_drum_zynthian_engine_t* br_drum_zynthian_engine_create(void);
int br_drum_zynthian_engine_init(br_drum_zynthian_engine_t* engine);
void br_drum_zynthian_process(br_drum_zynthian_engine_t* engine, 
                              float** outputs, int num_samples);
void br_drum_zynthian_trigger_note(br_drum_zynthian_engine_t* engine, 
                                   int note, float velocity);
```

### 2. Controller Mappings (`controller_mappings.h/c`)

Maps Zynthian's hardware controls to BR-DRUM parameters:

- **Context-sensitive encoders**: 4-8 rotary encoders mapped per UI page
- **Page-based navigation**: Main, Mixer, Drum Edit, FX, Sequencer pages
- **Parameter binding**: Each encoder bound to relevant parameters
- **Shift modifier**: Fine adjustment mode for precise control

**Supported Pages:**
1. **Main**: Kit selection, master volume, tempo, swing
2. **Mixer**: Per-drum volume, pan, FX send
3. **Drum Edit**: Synthesis parameters (tune, decay, tone, attack)
4. **FX**: Reverb, delay, compression controls
5. **Sequencer**: Pattern length, quantize, humanize
6. **Presets**: Preset browser and navigation
7. **Settings**: MIDI channel, default tempo, operating mode

**Example Usage:**
```c
zynthian_controller_state_t state;
br_drum_zynthian_init_controllers(&state);
br_drum_zynthian_set_page(&state, ZYNTHIAN_PAGE_MIXER);

// Process encoder rotation
br_drum_param_t param_id;
float value;
if (br_drum_zynthian_process_encoder(&state, ZYNTHIAN_ENC_KNOB1, 
                                      delta, &param_id, &value)) {
    br_drum_zynthian_apply_parameter(engine, param_id, value);
}
```

### 3. Preset Manager (`preset_manager.h/c`)

Manages BR-DRUM presets and kits in Zynthian's file structure:

- **Preset browser**: Scan, filter, select presets
- **Factory vs User**: Separate directories for factory and user presets
- **Load/Save**: JSON-based preset files
- **Kit management**: Support for multi-kit presets (future)

**Directory Structure:**
```
/zynthian/zynthian-data/presets/lv2/br-drum/
├── factory/          # Read-only factory presets
│   ├── classic_808.json
│   ├── linndrum.json
│   └── ...
└── user/             # Writable user presets
    ├── my_kit.json
    └── ...
```

**Preset Format (JSON):**
```json
{
  "kit": 0,
  "volume": 0.8,
  "mode": 0,
  "name": "My Preset"
}
```

## Installation

### On Zynthian Device

1. **Build BR-DRUM** on development machine:
   ```bash
   cd /home/julesd/Work/BR-Drum
   mkdir -p build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   make -j$(nproc)
   ```

2. **Copy to Zynthian**:
   ```bash
   scp -r build/platforms/lv2/br-drum.lv2 \
       root@zynthian.local:/tmp/
   scp platforms/zynthian/installation_scripts/*.sh \
       root@zynthian.local:/tmp/
   ```

3. **Run installation script**:
   ```bash
   ssh root@zynthian.local
   cd /tmp
   chmod +x install-br-drum.sh
   ./install-br-drum.sh
   ```

4. **Enable in Zynthian**:
   - Open Zynthian web interface (http://zynthian.local)
   - Navigate to: Software → LV2 plugins
   - Find "BR-DRUM" and enable it
   - Save configuration

### Manual Installation

If the script doesn't work:

```bash
# Copy LV2 bundle
cp -r br-drum.lv2 /zynthian/zynthian-plugins/lv2/

# Copy presets
mkdir -p /zynthian/zynthian-data/presets/lv2/br-drum/factory
cp presets/*.json /zynthian/zynthian-data/presets/lv2/br-drum/factory/

# Trigger reload
touch /zynthian/config/lv2.stamp
```

## Performance Targets

BR-DRUM is optimized for Raspberry Pi hardware:

| Hardware | CPU Usage | Latency | Notes |
|----------|-----------|---------|-------|
| Pi 3B+   | ~30%      | <10ms   | Minimum target |
| Pi 4B    | ~20%      | <8ms    | Recommended |
| Pi 5     | ~10%      | <5ms    | Optimal |

**Optimization Strategies:**
- Fixed voice pool (no dynamic allocation)
- Pre-computed lookup tables
- NEON instructions where available (ARMv7+)
- Lock-free data structures for real-time safety

## Development Workflow

### Testing on Zynthian

1. **SSH into Zynthian**:
   ```bash
   ssh root@zynthian.local
   # Default password: zynthian
   ```

2. **Check JACK status**:
   ```bash
   jack_lsp  # List JACK ports
   ```

3. **Monitor logs**:
   ```bash
   tail -f /var/log/zynthian/zynthian-ui.log
   ```

4. **Test MIDI routing**:
   ```bash
   aconnect -i  # List MIDI inputs
   aconnect -o  # List MIDI outputs
   ```

### Debugging

**LV2 Plugin Issues:**
```bash
# Verify plugin loads
lv2info /zynthian/zynthian-plugins/lv2/br-drum.lv2

# Test with jalv standalone
jalv.gtk http://br-drum.org/lv2/plugin
```

**Performance Profiling:**
```bash
# CPU profiling
perf top -p $(pgrep jalv)

# Memory usage
ps aux | grep jalv
```

## Future Enhancements

- **zyngui widget**: Native touchscreen interface for drum machine control
- **Multi-kit presets**: Support for preset files with multiple kits
- **Pattern sequencer**: Internal step sequencer with pattern chaining
- **Advanced effects**: Per-drum effects routing and sends
- **Sample loading**: Support for custom samples in kits

## References

- [Zynthian Wiki](https://wiki.zynthian.org/)
- [LV2 Specification](https://lv2plug.in/spec/)
- [JALV Host](https://github.com/jackaudio/jalv)
- [BR-DRUM Integration Docs](../../docs/zynthian-integration.md)

## License

GPL-3.0-or-later (same as BR-DRUM core)
