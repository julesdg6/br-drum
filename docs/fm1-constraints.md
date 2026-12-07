# M-VAVE FM-1 Embedded Target: Dinghy Framework Constraints

**Phase 0 Research Document**  
**Date:** 2026-12-07  
**Target Hardware:** M-VAVE FM-1 (JieLi AC791N chip)  
**Framework:** Dinghy v0.6+ (https://github.com/zvenson/dinghy)

---

## Executive Summary

The M-VAVE FM-1 is a compact embedded drum machine/synthesizer running the JieLi AC791N microcontroller. The Dinghy framework provides a minimal but complete firmware foundation for building custom instruments on this hardware. For BR-DRUM's shared DSP core architecture, the FM-1 target imposes **severe computational constraints** that will dictate the design of the common DSP library.

### Key Constraints Summary

| Constraint | Value | Impact on BR-DRUM |
|------------|-------|-------------------|
| **CPU** | JieLi AC791N (pi32v2 architecture) | No FPU, integer-only DSP |
| **Audio ISR Budget** | 5.8 ms per 256 frames @ 44.1 kHz | Must complete before next block; USB/key scan interrupt it |
| **RAM (.data + .bss)** | 96 KB total | Globals and statics for DSP state |
| **Pool Memory** | 336 KB (zeroed at boot) | Large buffers: delay lines, sample storage |
| **Flash Code Space** | 568 KB | Runs from flash; const tables cost no RAM |
| **Stack** | 24 KB | Keep large arrays off stack |
| **Screen** | 240×240 pixels, 16-bit color | Limited UI real estate |
| **Storage** | 1 MiB flash (shared with other firmwares) | Settings, presets, samples in designated regions |

---

## 1. Hardware Platform: JieLi AC791N

### 1.1 Chip Characteristics

- **Architecture:** pi32v2 (JieLi's custom RISC-V variant, derived from Blackfin)
- **Clock Speed:** 240 MHz (dual-core capable, but FM-1 uses single core for audio)
- **FPU:** The AC791N silicon **has** an FPU, but Dinghy's toolchain configuration does **not** expose it. No libgcc available for software float emulation. Link fails on float/double operations.
- **No 64-bit Division:** int64_t multiplication works, but `/` or `%` on 64-bit values requires `__udivdi3`, which is absent. Use shifts or 32-bit division.
- **Division by Zero:** Does not crash; returns wrong value (trap disabled for compiler optimizations). **Test all divisors explicitly.**

### 1.2 Exact Chip Variant

- **IC Model:** JieLi AC7911B (marking JL C156211-11A-B)
- **Package:** QFN-48, 6 × 6 mm, 0.4 mm pitch
- **Internal Memory:** 4M×16-bit / 8 MB SDRAM (AC7911BB variant) or 2 MB (AC7911BA)
- **Flash:** 1 MB / 8 Mbit SPI NOR Flash co-packaged in SiP (Puya P25Q80H, JEDEC ID 0x856014)
- **Wireless:** Integrated Wi-Fi 802.11b/g/n and Bluetooth 5.0/BLE 5.3 (not used by Dinghy)

### 1.3 Memory Map

```
Flash (1 MiB total):
  - App code + constants:     568 KB (runs from flash, const tables free)
  - Update staging area:      ~128 KB (at 0xE0000 for FM-1)
  - Storage regions:          ~300 KB (settings, blobs, slots)
  
RAM:
  .data + .bss:               96 KB   (globals, statics)
  Pool (.pool section):       336 KB  (large buffers, zeroed at boot)
  Stack:                      24 KB   (keep big arrays off it!)
```

**Build-time checks:** `./build.sh` fails if image, RAM, or pool exceeds limits.

### 1.4 Flash Layout Details

**Bootloader & Recovery:**
- **UBOOT:** First 16 KB (0x00000000 – 0x00003FFF) — **NEVER overwrite**
- **App Code:** Starts at 0x4000 (16 KB offset) or 0x10000 (64 KB) per isd_config.ini
- **Mask ROM Recovery:** If firmware crashes twice at boot, chip enters WL82 UBOOT1.00 USB mass-storage mode (VID: 0x4C4A, PID: 0x8057)

**Execution Model:**
- **XIP (Execute-In-Place):** Code runs directly from SPI flash via hardware cache
- **SRAM Limitation:** .bss/.data limited by RAM size, but code size in flash unrestricted
- **Max Image Size:** ~3.9 MB for 4 MB flash variant (FM-1 uses 1 MB variant)

### 1.5 Hardware Peripherals

**Display:**
- ST7789-based 240×240 color TFT LCD
- SPI1 interface (PC10 MOSI, PC9 SCK, PC8 D/C, PC7 CS)
- Backlight control on PA2

**Audio:**
- JieLi ALNK0 I2S / Left-Justified 24-bit DMA engine
- External codec via PC0 (MCK), PC1 (BCLK), PC2 (LRCK), PC6 (Reset)
- On-chip 16-bit DAC on pin 13 (DACL, auxiliary)

**Input Matrix:**
- 11-column × 6-row diode-isolated matrix
- Driven by cascaded dual 74HC595 shift registers (U2, U3)
- 27 note keys, 14 buttons, 7 encoders, MASTER potentiometer

**MIDI:**
- USB Full-Speed (class compliant) on FUSBDM/FUSBDP
- TRS MIDI IN via UART1 RX on PH8 (pin 19), 31250 baud
- No hardware MIDI OUT (would require mod or USB D+ repurposing)

**Storage:**
- 1 MB SPI NOR flash (co-packaged in SiP)
- Puya P25Q80H, JEDEC ID 0x856014
- SFC controller on PD0-PD6

---

## 2. Audio Subsystem Constraints

### 2.1 Real-Time Audio Interrupt (ISR)

The audio ISR runs **every 5.8 ms** with **n = 256 frames at 44.1 kHz** (FS).

```c
static void app_audio(int32_t *out, uint32_t n);
```

**Critical Requirements:**
- `out` is L R L R interleaved, already zeroed — **add** your sound to it
- Full scale: ±32767 (Q15 fixed-point); clipping occurs beyond this
- After app_audio: MASTER knob applied, clip detection, USB audio stream, DAC output
- DAC gets signal 6 dB under full scale to prevent output stage distortion

**Performance Budget:**
- **Hard limit:** 5.8 ms per block
- **Recommended:** < 2.9 ms (half budget) to account for USB and key scan interrupts
- If late: sound crackles; if never ends: watchdog resets FM-1

**What You CAN'T Do in the ISR:**
- ❌ Access flash memory
- ❌ Draw to screen
- ❌ Call `platform_poll()`
- ❌ Wait/block

**What You SHOULD Do:**
- ✅ Per-frame work only where necessary (envelopes, filters, LFOs can run per-block of 16-32 frames)
- ✅ Measure with `fm1_ticks()` before/after, divide by `FM1_TICKS_PER_US` (24)
- ✅ Share data with main loop via volatile variables (one writer each)

### 2.2 Fixed-Point Arithmetic Requirements

Since there's no FPU, **all DSP must use fixed-point**:

| Format | Use Case | Range |
|--------|----------|-------|
| **Q15** | Levels, amplitudes | -32768 to +32767 (value × 32768) |
| **Q12** | Gains | Smaller range, more headroom for multiplication |
| **32-bit phase** | Oscillators | Wrapping phase accumulator; `inc = f * 2^32 / 44100` |

**Example from dinghy.c:**
```c
// Sine oscillator using 32-bit phase wrap
static int32_t sine(uint32_t ph) {
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;               // 4x(1-|x|), Q15
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15; // + 0.225 (y|y| - y)
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}

// Phase accumulation per frame
uint32_t ph = voice[v].ph;
uint32_t step = (uint32_t)(((uint64_t)voice[v].inc * scale) >> 16);  // int64 multiply OK
ph += step;
```

**Key Insight:** Compute constants on your computer and embed as numbers in source (see `INC_C9` table in dinghy.c for MIDI note frequencies).

---

## 3. Main Loop Architecture

### 3.1 Application Structure

Your firmware supplies two functions:

```c
static void app_audio(int32_t *out, uint32_t n);   // Audio ISR
static void app_main(void);                        // Main loop (never returns)
```

**Main Loop Requirements:**
- Call `platform_poll()` **every few milliseconds** (USB, MIDI, watchdog)
- Never less than once every 8 seconds (watchdog timeout → reset)
- Long jobs (drawing, saving) are fine; waiting loops must poll

### 3.2 Watchdog

- **Timeout:** 8 seconds
- **Feed:** Automatic via `platform_poll()`
- **Consequence:** Reset if not fed

---

## 4. Input/Output Subsystems

### 4.1 Panel (Keys, Buttons, Encoders)

Scanned at **10 kHz** in background, debounced.

**FM-1 Panel Layout:**
- **27 keys:** F3 to G5 (bit 0 = F3 ... bit 26 = G5)
- **14 buttons:** BTN_OCT_DOWN, BTN_OCT_UP, BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO, BTN_HOME, BTN_SAVE, BTN_ARP, BTN_SEQ, BTN_PLAY, BTN_REC
- **7 encoders:** ENC_SELECT, ENC_ALGORITHM, ENC_KNOB1..ENC_KNOB4, ENC_PRESETS
- **MASTER knob:** ADC read (0..1023), already mapped to volume by platform.c

**API:**
```c
fm1_in.notes           // Current held keys (bitmask)
fm1_in.buttons         // Current held buttons (bitmask)
fm1_input_edges(&released)  // Pressed/released since last call
fm1_enc_take(ENC_...)       // Detents turned (+ = clockwise)
fm1_adc_read(FM1_ADC_MASTER) // MASTER knob raw value
```

### 4.2 LEDs

```c
fm1_led_key(id, on)        // Button or key LED (on/off)
fm1_led_key_glow(id, on)   // Dim LED (~1/24 brightness): "something here"
fm1_led[col], fm1_led_dim[col]  // Raw layers for batch updates
```

### 4.3 Screen

- **Resolution:** 240 × 240 pixels
- **Color Depth:** 16-bit (RGB565)
- **Refresh:** DMA-based, strip of 240×64 in ~3 ms
- **Fonts:** FONT_S (16 px, ASCII 32..126), FONT_L (32 px, capitals/digits only)

**Drawing API:**
```c
lcd_fill(x, y, w, h, colour)                    // Rectangle
draw_text_box(x, y, w, font, "text", colour, align)  // Text in box

// Canvas for complex drawing (no flicker):
cv_begin(240, 56, C_BLACK);                     // Buffer up to CV_MAX pixels
cv_rect(x, y, w, h, colour);
cv_line(x0, y0, x1, y1, colour);
cv_text(x, y, &FONT_S, "text", colour);
cv_blit(0, 140);                                // Send to screen at (0, 140)
```

**LCD_IDLE Hook:** Define `LCD_IDLE` callback to process MIDI/keys while screen DMA runs:
```c
static void app_idle(void);
#define LCD_IDLE app_idle
#include "platform.c"
// ...
static void app_idle(void) { if (idle_ok) midi_in(); }
```

### 4.4 MIDI

**Inputs:**
- USB-MIDI (class compliant)
- TRS MIDI IN jack (31250 baud, polled at 2 kHz)

**Outputs:**
- USB-MIDI only (midi_send from main loop)

**API:**
```c
midi_get(&status, &d1, &d2)  // Next message: 1=USB, 2=TRS, 0=none
midi_send(status, d1, d2)    // Send over USB (main loop only)
```

**System Messages:** Clock (0xF8), Start (0xFA), Continue (0xFB), Stop (0xFC) reach app via `MIDI_RT_HOOK` if defined.

---

## 5. Storage System

### 5.1 Flash Layout (FM-1)

| Region | Address | Size | Purpose |
|--------|---------|------|---------|
| Settings | 0xFC000 | 4 KB (SECTOR_MAX = 4084 B) | User preferences |
| Blobs | 0xF4000.. | 8 × 4 KB | Presets, patterns |
| Slots | 0x97000.. | 8 × 16 KB (SLOT_MAX = 16372 B) | Songs, samples |

**Note:** Other firmwares share 0x97000..0xFBFFF. Your firmware finds its own magic missing and starts fresh. **Give your fork a unique STORE_MAGIC.**

### 5.2 Storage API

```c
settings_load(void *p, uint32_t n);      // 0 = loaded; else *p unchanged
settings_save(const void *p, uint32_t n); // 0 = saved
blob_load(uint32_t i, void *p, uint32_t n);   // Blob i (0..7)
blob_save(uint32_t i, const void *p, uint32_t n);
slot_load(uint32_t i, void *p, uint32_t n);   // Slot i (0..7), reads directly into p
slot_save(uint32_t i, const void *p, uint32_t n);
```

**Each record has:** Magic, length, CRC32 (store.h). Failed loads leave data alone or return error.

### 5.3 Flash Write Constraints

- **Erase time:** ~50 ms per sector (sound drops out during erase)
- **Save timing:** Save when nothing sounds (dinghy.c saves 2 s after last change, once voices silent)
- **Wear limit:** ~100,000 erases per sector — **never save in a loop**

---

## 6. MIDI Clock Sync (kit_clock.h)

Dinghy provides OberVave's battle-tested MIDI clock synchronization:

### 6.1 Features

- **PPQN:** 24 ticks per quarter note
- **Sync Modes:** INTERNAL (own tempo) or AUTO (MIDI clock leads)
- **Lock Algorithm:** PI loop, max ~3% adjustment per quarter (no audible lurch)
- **Accuracy:** Beats stay within few ms over 5 minutes at odd tempos with jitter

### 6.2 API

```c
// In audio ISR (first thing):
clock_audio(n);  // Runs transport, calls CLOCK_TICK(tick, ofs) 24 times per quarter

// Define tick handler:
#define CLOCK_TICK(tick, ofs) my_tick(tick, ofs)
#include "kit_clock.h"

static void my_tick(uint32_t tick, uint32_t ofs) {
    if (tick % 6u == 0u) step();  // 16th notes
}

// In main loop:
clock_start(), clock_stop(), clock_toggle()
clock_tap()           // Tap tempo
clock_set_sync(internal)  // SYNC INTERNAL (1) or AUTO (0)
clock_poll()          // Each pass: detect lost master
```

**Variables:**
- `clk_tempo`: Current BPM (40..240)
- `clk_run`: Transport running flag
- `clk_ext()`: MIDI clock leading?
- `clk_bpm10()`: Tempo × 10

---

## 7. Build System & Toolchain

### 7.1 Requirements

- **OS:** Linux x86-64 (or macOS/Windows with Docker/WSL)
- **Python:** 3.x with Pillow, mido, python-rtmidi
- **Toolchain:** JieLi's clang (pi32v2) via `tools/get_toolchain.sh`
- **SDK:** AC79NN_SDK_V1.2.1_2023-12-13 from Gitee

### 7.2 Build Commands

```bash
# Host mode (test without FM-1):
tests/run_host.sh  # -> build/host/dinghy.wav and screen PNGs

# Build for FM-1:
./build.sh  # -> build/dinghy.fwsc

# Install to device:
python3 tools/fm1_install.py build/dinghy.fwsc

# Get device info:
python3 tools/fm1_install.py --info
```

### 7.3 Build-Time Checks

`./build.sh` fails on:
- Image, RAM, or pool too big
- Code calls/loads address in chip ROM (0xFFC00000..0xFFCFFFFF)
- Hardware register access outside `hal/` directory
- `.ram_text` code calling anything (flash driver conflict)

---

## 8. Crash Recovery & Debugging

### 8.1 Crash Screen

On fault: red screen shows vector, PC (program counter), return address. Look up PC in `build/dinghy.dis` (disassembly). Then restarts.

**Disassembly Tools:**
- **Ghidra Processor Module (ghidra-jieli):** Open-source Ghidra module for pi32v2 architecture
- **JieLi Official Toolchain:** `pi32v2-elf-objdump` for accurate instruction decoding
- **Build Output:** `build/dinghy.dis` generated automatically by `./build.sh`

### 8.2 USB Rescue Mode

- **Trigger:** Hold OCT- while powering on
- **Behavior:** No audio, only updater works
- **Auto-trigger:** Two boot crashes → automatic rescue mode

### 8.3 ROM Fallback

If app broken before boot guard: FM-1's boot ROM still updates over USB (FM-1-transporter tool).

**Recovery Methods:**
1. **Automatic:** Two consecutive boot crashes → automatic WL82 UBOOT1.00 mode
2. **Manual Key Hold:** Hold OCT- and OCT+ simultaneously while powering on, keep holding 10 seconds
3. **Three Quick Restarts:** Power on for 10s, off; repeat twice; third failure forces ROM boot
4. **Hardware Dongle:** RP2040-based FM-1 Transporter pulses boot key (0x16EF at ~50 kHz) over USB D+/D- during power-up

**Recovery Protocol:**
- Device enumerates as "WL82 UBOOT1.00" USB mass storage (VID: 0x4C4A, PID: 0x8057)
- Use `jl-uboot-tool` (Windows/Linux) or automated tools like MvaveFM1Unbricker
- SCSI pass-through allows direct SPI flash access for recovery

---

## 9. Implications for BR-DRUM Shared DSP Core

### 9.1 Design Constraints for Common DSP Library

Given the FM-1 constraints, the **shared DSP core** must:

1. **Be Pure Integer/Fixed-Point:**
   - No float/double anywhere in DSP code
   - Use Q15/Q12 formats consistently
   - Precompute constants on host, embed as literals

2. **Minimize Per-Sample Work:**
   - Audio ISR budget: 5.8 ms for 256 frames = ~22.7 µs/frame
   - At 44.1 kHz, that's ~1.26 million samples/second max
   - Target < 50% CPU usage for headroom

3. **Avoid Dynamic Memory:**
   - No malloc/free in DSP code
   - All buffers pre-allocated in .pool or static sections
   - Stack usage minimal (< 1 KB per voice)

4. **Block-Based Processing Where Possible:**
   - Envelopes, filters: update coefficients per 16-32 frames, not per sample
   - LFOs: low-frequency modulation can update less often

5. **No Flash Access in Audio Path:**
   - Sample playback: load into RAM pool before playing
   - Preset loading: main loop only, never in ISR

6. **Thread-Safe Data Sharing:**
   - Volatile variables for ISR ↔ main loop communication
   - One writer per variable (no races)
   - 32-bit stores are atomic; structs are not

### 9.2 Recommended Architecture

```
┌─────────────────────────────────────────────────────────┐
│                  BR-DRUM DSP Core                       │
│  (Pure C, integer-only, no platform dependencies)       │
│                                                         │
│  • Drum synthesis algorithms                           │
│  • Filter implementations (SVF, ladder, etc.)          │
│  • Envelope generators                                 │
│  • Effects (reverb, delay, compression)                │
│  • All in fixed-point (Q15/Q12)                        │
└─────────────────────────────────────────────────────────┘
                           ↓
        ┌──────────────────┴──────────────────┐
        ↓                                     ↓
┌──────────────────┐              ┌──────────────────────┐
│  FM-1 Backend    │              │  LV2 Plugin Backend  │
│  (Dinghy)        │              │  (Native Linux)      │
│                  │              │                      │
│ • app_audio()    │              │ • lv2_run()          │
│ • Fixed-point    │              │ • Float OK           │
│ • 5.8ms budget   │              │ • No real-time req   │
│ • Q15 I/O        │              │ • Can use float      │
└──────────────────┘              └──────────────────────┘
```

### 9.3 Testing Strategy

1. **Host Mode First:** Use Dinghy's host mode (`tests/run_host.sh`) to prototype DSP without hardware
2. **Measure Early:** Use `fm1_ticks()` to profile audio ISR performance
3. **Unit Test DSP:** Create test harness that runs DSP core on host with known inputs/outputs
4. **Profile on Target:** Build for FM-1, measure actual ISR timing, optimize hot paths

---

## 10. Additional Resources

### 10.1 Dinghy Documentation

- **API Reference:** `docs/API.md` (comprehensive platform.c API)
- **Chip Rules:** `docs/RULES.md` (build checks, ISR constraints)
- **SMK-37 Support:** `docs/SMK37.md` (keyboard variant)
- **Make It Yours:** `docs/MAKE-IT-YOURS.md` (forking, branding)

### 10.2 Example Code

- **dinghy.c:** ~450 lines, 4-voice sine synth with GLOBAL page
- **platform.c:** ~500 lines, complete hardware abstraction (don't modify)
- **kit_*.h:** Optional headers for clock sync, MIDI, mirror, backup, VIBE LINK

### 10.3 Community

- **GitHub:** https://github.com/zvenson/dinghy
- **FM-1 Firmware Hub:** Web-based firmware installer (Chrome/Edge)
- **License:** GPL-3.0-only (share-alike)

### 10.4 Reverse Engineering Resources

- **aroum/fm1-custom-fw:** Comprehensive hardware reverse engineering reference
  - Complete pinout mapping for AC7911B QFN-48
  - Bootloader memory maps and recovery vectors
  - OTA MIDI SysEx protocol specifications
  - Binary offsets and disassembly tooling
- **AL-255/FM-1-RE:** Verified OTA protocol documentation and flash memory specs
- **ghidra-jieli:** Ghidra processor module for pi32v2 architecture analysis

---

## 11. Risk Assessment

| Risk | Severity | Mitigation |
|------|----------|------------|
| Audio ISR overrun | High | Profile early, optimize hot paths, use host mode for testing |
| Flash wear from frequent saves | Medium | Save only when silent, debounce changes, use CRC to detect no-op saves |
| Memory exhaustion (RAM/pool) | Medium | Static analysis, build-time checks, careful buffer sizing |
| MIDI clock drift | Low | Use kit_clock.h (proven PI loop algorithm) |
| Screen redraw blocking audio | Low | Use LCD_IDLE hook, draw only what changed |

---

## 12. Next Steps for BR-DRUM Implementation

1. **Design DSP Core API:** Define clean interface between DSP algorithms and platform backends
2. **Implement Fixed-Point Math Library:** Q15/Q12 operations, trig lookup tables, filter primitives
3. **Create Host Test Harness:** Run DSP core on Linux with WAV output for rapid iteration
4. **Port to FM-1:** Integrate with Dinghy, measure performance, optimize
5. **LV2 Plugin Wrapper:** Expose same DSP core as LV2 plugin for Linux/Zynthian

---

**Document Status:** Complete  
**Research Sources:** Dinghy GitHub repository (zvenson/dinghy), docs/API.md, docs/RULES.md, source code analysis  
**Contact:** For questions about FM-1 constraints, consult Dinghy documentation or community.
