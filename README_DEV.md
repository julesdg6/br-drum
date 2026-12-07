# BR-DRUM

Cross-platform, synthesis-first hybrid drum machine.

## Targets

- **M-VAVE FM-1**: Embedded firmware using Dinghy framework
- **Native LV2**: Linux instrument plugin for DAWs
- **Zynthian**: Native integration with Zynthian ecosystem

## Architecture

BR-DRUM uses a shared DSP core (`core/`) with platform-specific adapters (`platforms/`). The core is written in portable C with no platform dependencies.

## Building

See `docs/architecture/core-api.md` for the core API documentation.

### Native Linux build

```bash
mkdir -p build && cd build
cmake .. && make
```

### LV2 plugin

```bash
cd platforms/lv2
./build.sh
```

### FM-1 firmware

Requires Dinghy SDK and JieLi toolchain. See `platforms/fm1/README.md`.

## Development

This project follows TDD. Run tests:

```bash
cd build && make test
```

## License

GPL-3.0 (see LICENSE file)
