# FM-1 Hardware Test Checklist

**Purpose:** Systematic verification when FM-1 hardware becomes available.  
**Target:** M-VAVE FM-1 (JieLi AC791N) running BR-DRUM firmware  
**Prerequisites:** Emulator audio verified working (Issue #39 closed or documented)

---

## Pre-Flash Verification

Complete these steps in the emulator before flashing hardware:

### Audio System
- [ ] Audio callback fires correctly (debug counters increment)
- [ ] All 10 drum types produce distinct sounds in emulator
- [ ] Kit switching works without audio dropout
- [ ] Volume control responds to encoder/button input
- [ ] No audio glitches during 5-minute playback loop

### UI System
- [ ] All 7 pages render correctly at 240×240 resolution
- [ ] Button navigation works (HOME, arrows, SELECT)
- [ ] Text is readable and properly positioned
- [ ] Step indicator animates with tempo
- [ ] No screen flicker during page transitions

### MIDI Input
- [ ] MIDI note input triggers correct drum sounds
- [ ] MIDI clock syncs transport (start/stop/continue)
- [ ] Program changes load correct kits
- [ ] No MIDI latency > 10ms

### Build Verification
- [ ] Firmware builds without warnings: `cd platforms/fm1 && ./build_firmware.sh`
- [ ] Binary size within flash budget (< 568 KB code space)
- [ ] RAM usage documented (`.data + .bss < 96 KB`)
- [ ] No dynamic allocation in audio path (verify with static analysis)

### Performance Validation
- [ ] ISR completes within 2900 µs per 256-sample block @ 44.1 kHz
- [ ] CPU usage < 80% during full kit playback
- [ ] No stack overflow (check high-water mark if available)

---

## Flash Procedure

### Preparation
- [ ] Backup existing firmware: `python3 tools/fm1_install.py --backup`
- [ ] Verify backup file exists and is readable
- [ ] Charge FM-1 battery or connect USB power
- [ ] Close all other applications using USB/MIDI

### Connection
- [ ] Connect FM-1 via USB-C cable
- [ ] Device appears as MIDI device (check `amidi -l` or equivalent)
- [ ] Note the device port name for flashing command
- [ ] Verify device identity: `python3 tools/fm1_install.py --info`

### Flashing
- [ ] Flash firmware: `python3 tools/fm1_install.py build/fm1/brdrum.fwsc`
- [ ] Monitor progress output (no errors or timeouts)
- [ ] Wait for "Install complete" message
- [ ] Device restarts automatically
- [ ] Verify new firmware version on boot screen

### Post-Flash Verification
- [ ] Boot screen displays correctly (Mr Broccoli image or BR-DRUM logo)
- [ ] Firmware version matches expected build
- [ ] No error messages on startup
- [ ] All hardware buttons respond (test each one)
- [ ] Encoders rotate smoothly without skipping

---

## Post-Flash Tests

### Audio Tests

#### Basic Playback
- [ ] Press PLAY → hear kick drum on step 1
- [ ] Transport runs at correct tempo (verify with tap tempo or clock source)
- [ ] All 16 steps play in sequence
- [ ] Loop point works correctly
- [ ] STOP halts playback immediately

#### Drum Sound Quality
- [ ] Kick: deep, punchy low-end (60-100 Hz fundamental)
- [ ] Snare: crisp with tonal body (around 180-200 Hz)
- [ ] Hi-hat closed: tight, metallic (high-frequency content)
- [ ] Hi-hat open: longer decay, washy character
- [ ] Tom-toms: pitched drums with clear fundamental
- [ ] Cymbals: shimmering, long decay
- [ ] Claps: layered, spacious character
- [ ] Rides: pingy with bell tone
- [ ] Cowbell: two-pitch metallic tone
- [ ] Percussion: distinct from other sounds

#### Kit Switching
- [ ] Switch between 808, 909, 606, acoustic kits
- [ ] Each kit produces audibly distinct sounds
- [ ] No audio dropout during switch (< 10ms gap acceptable)
- [ ] Pattern continues playing after kit change
- [ ] Kit selection persists across power cycle

#### Volume & Mixing
- [ ] Master volume knob controls output level smoothly
- [ ] No clipping at maximum volume (check with oscilloscope or recorder)
- [ ] Individual drum levels adjustable (if per-piece mix implemented)
- [ ] Mute/solo functions work correctly (if implemented)

#### Stability
- [ ] No audio glitches during 30-minute continuous playback
- [ ] No dropouts when adjusting parameters during playback
- [ ] CPU usage remains stable (no memory leaks)
- [ ] Device does not crash or freeze under normal use

### UI Tests

#### Navigation
- [ ] All 7 pages accessible via button navigation
- [ ] HOME button returns to main page from anywhere
- [ ] Arrow buttons move cursor/selection correctly
- [ ] SELECT button confirms actions
- [ ] Back/exit works from sub-menus

#### Display Quality
- [ ] Text readable at normal viewing distance (30cm)
- [ ] No pixel corruption or artifacts
- [ ] Colors render correctly (16-bit color mode)
- [ ] Screen brightness adequate in various lighting
- [ ] No screen burn-in after extended use (check after 1 hour)

#### Parameter Editing
- [ ] Encoders adjust values smoothly
- [ ] Value changes reflected immediately on display
- [ ] Range limits enforced (e.g., BPM 30-300)
- [ ] Fine adjustment possible with slow encoder turns
- [ ] Coarse adjustment possible with fast encoder turns

#### Pattern Editing
- [ ] Step programming works (toggle steps on/off)
- [ ] Step velocity adjustable per pad
- [ ] Pattern length configurable (1-64 steps)
- [ ] Clear pattern function works
- [ ] Copy/paste patterns functions correctly (if implemented)

### MIDI Tests

#### Input Response
- [ ] MIDI notes trigger correct drum sounds
- [ ] Note-on/note-off handled correctly
- [ ] Velocity sensitivity works (soft vs hard hits)
- [ ] Aftertouch responds (if supported)
- [ ] Pitch bend does not cause crashes (may be ignored)

#### Clock Sync
- [ ] External MIDI clock starts transport
- [ ] Transport tempo follows external clock
- [ ] Stop/continue commands work
- [ ] Song position pointer updates correctly
- [ ] No timing jitter during sync

#### Program Changes
- [ ] Program change loads correct kit
- [ ] Bank select works (if implemented)
- [ ] Control changes map to parameters correctly
- [ ] No crashes from unexpected MIDI messages

#### Multi-Channel
- [ ] Device responds to correct MIDI channel
- [ ] Omni mode works (if implemented)
- [ ] Channel filtering prevents cross-talk

### Integration Tests

#### End-to-End Workflow
- [ ] Boot → Select Kit → Enter Pattern → Play → Save → Power Cycle → Load
- [ ] All settings persist across power cycles
- [ ] No data corruption in saved patterns
- [ ] Kit definitions load correctly from storage

#### USB/MIDI Simultaneous Use
- [ ] MIDI input works while connected to computer
- [ ] File transfer does not interrupt audio (if supported)
- [ ] Device charges while in use
- [ ] No USB enumeration issues after extended connection

#### Stress Testing
- [ ] Rapid button pressing (10 presses/second for 1 minute)
- [ ] Simultaneous MIDI input from multiple sources
- [ ] Maximum polyphony (all 10 drums triggering at once)
- [ ] Extreme parameter values (min/max BPM, volume, etc.)
- [ ] Random parameter changes during playback

---

## Known Issues to Watch For

### Hardware-Specific
- **Audio dropouts on kit switch:** Check synthesis dispatch timing
- **MIDI latency > 10ms:** Verify `clock_audio()` timing and buffer sizes
- **Screen flicker:** May indicate refresh rate or drawing order issues
- **Encoder jitter:** Could be hardware debounce or software filtering issue
- **USB disconnection:** Check power management and cable quality

### Firmware-Specific
- **Memory leaks:** Monitor RAM usage over time (if debug build available)
- **Stack overflow:** Large arrays on stack can crash silently
- **Division by zero:** AC791N returns wrong value, doesn't crash — test all divisors
- **Float operations:** Toolchain doesn't expose FPU; ensure integer-only DSP
- **64-bit division:** Avoid `/` or `%` on int64_t (use shifts or 32-bit)

### Performance Issues
- **ISR overrun:** Audio processing exceeding 2900 µs causes dropouts
- **CPU throttling:** Device may reduce clock under heat (check after 30+ min)
- **Flash wear:** Excessive writes to storage region (if saving frequently)

---

## Sign-Off

### Test Completion
- **Tester:** _______________
- **Date:** _______________
- **Firmware Version:** _______________
- **Build Hash:** _______________
- **FM-1 Serial Number:** _______________

### Results Summary
- **Total Tests:** _____ / _____ passed
- **Critical Failures:** _____ (must be zero for approval)
- **Minor Issues:** _____ (document but may approve)

### Final Result
- [ ] **PASS** — All critical tests passed, ready for release
- [ ] **FAIL** — Critical failures found, requires fixes and retest
- [ ] **CONDITIONAL PASS** — Minor issues documented, approved with known limitations

### Notes
```
_________________________________________________________________________
_________________________________________________________________________
_________________________________________________________________________
_________________________________________________________________________
_________________________________________________________________________
```

### Approval Signature
- **Lead Developer:** _______________  Date: _______
- **QA Lead:** _______________  Date: _______

---

## Appendix: Quick Reference

### Build Commands
```bash
# Build firmware
cd /home/julesd/Work/BR-Drum/platforms/fm1
./build_firmware.sh

# Check binary size
size build/fm1/brdrum.elf

# Flash to device
python3 tools/fm1_install.py build/fm1/brdrum.fwsc

# Get device info
python3 tools/fm1_install.py --info
```

### Debug Commands
```bash
# Monitor MIDI input (Linux)
amidi -p hw:1,0,0 -d  # Replace with actual port

# Check USB devices
lsusb | grep -i "jie\|fm-1\|mvave"

# Monitor system logs
dmesg -w | grep -i usb
```

### Performance Metrics
- **ISR Budget:** < 2900 µs per 256 samples @ 44.1 kHz
- **Code Size:** < 568 KB (flash)
- **RAM Usage:** < 96 KB (.data + .bss)
- **Stack:** < 24 KB
- **Audio Latency:** < 10 ms (MIDI to sound)

---

**Document Version:** 1.0  
**Last Updated:** 2026-12-10  
**Maintainer:** BR-DRUM Development Team