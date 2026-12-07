# BR-DRUM FM-1 Emulator Integration

This directory provides web-based testing for BR-DRUM firmware using the [fm1-emu](https://github.com/joakimeriksson/fm1-emu) WebAssembly emulator.

## Quick Start (Manual Testing)

The simplest way to test BR-DRUM in the emulator:

1. **Build the firmware:**
   ```bash
   cd /home/julesd/Work/BR-Drum/platforms/fm1
   ./build_firmware.sh
   ```

2. **Open the fm1-emu page:**
   https://joakimeriksson.github.io/fm1-emu/

3. **Load BR-DRUM:**
   - Click "Open .fwsc..."
   - Select `build/fm1/brdrum.fwsc`
   - Click "Start"

4. **Play:**
   - Use your computer keyboard (keys map to FM-1 keys)
   - Connect a MIDI keyboard (USB or Bluetooth)
   - The screen shows BR-DRUM's output

## Full Integration (In-Page Emulator)

To run the emulator directly in this page (without leaving the site):

### Step 1: Build fm1-emu's WebAssembly Module

```bash
git clone https://github.com/joakimeriksson/fm1-emu.git
cd fm1-emu

# Install Rust and wasm32 target
rustup target add wasm32-unknown-unknown

# Build the web module
./web/build.sh
```

This creates `web/dist/fm1_web.wasm` and supporting files.

### Step 2: Copy Files to BR-DRUM

```bash
cp -r fm1-emu/web/dist/* /home/julesd/Work/BR-Drum/webapp/emulator/
```

You'll need:
- `fm1_web.wasm` - The emulator module
- `main.js`, `worklet.js`, `fwsc.js` - Supporting JavaScript
- `style.css` - Styling
- Other assets as needed

### Step 3: Update the Test Page

Modify `index.html` to load the wasm module and instantiate the emulator. This requires:

1. Loading `fm1_web.wasm`
2. Instantiating with the firmware package
3. Setting up audio rendering (Web Audio API)
4. Handling input (keyboard, MIDI, touch)
5. Rendering the LCD screen

Example integration code:

```javascript
// Load the wasm module
const wasmResponse = await fetch('fm1_web.wasm');
const wasmBytes = await wasmResponse.arrayBuffer();

const { instance } = await WebAssembly.instantiate(wasmBytes, {
    env: {
        // Import functions from the page (audio, LCD, input)
        fm1_audio_render: (frames) => { /* render audio */ },
        fm1_lcd_update: () => { /* update screen */ },
        // ... other imports
    }
});

const emu = instance.exports;

// Load the firmware package
const fwscBytes = new Uint8Array(firmwareBytes);
const ptr = emu.fm1_alloc(fwscBytes.length);
new Uint8Array(emu.memory.buffer, ptr, fwscBytes.length).set(fwscBytes);
emu.fm1_boot_fwsc(ptr, fwscBytes.length, 0, 0, 100);

// Start rendering
function renderLoop() {
    emu.fm1_render(128, 50_000_000);  // Render 128 frames
    requestAnimationFrame(renderLoop);
}
renderLoop();
```

### Step 4: Serve Over HTTP

The emulator requires HTTP (not `file://`):

```bash
cd /home/julesd/Work/BR-Drum/webapp/emulator
python3 -m http.server 8080
```

Then open: http://localhost:8080

## Alternative: Use fm1-live (Desktop)

For headless testing or automation, use `fm1-live` from the command line:

```bash
# Download fm1-live from fm1-emu releases
# https://github.com/joakimeriksson/fm1-emu/releases

# Run BR-DRUM with scripted input
FM1_BENCH_KEYS='500:C4,500:E4,500:G4'   ./fm1-live --fwsc /home/julesd/Work/BR-Drum/build/fm1/brdrum.fwsc --shot 5000

# Outputs:
# - work/panel.ppm (screen at 5000 ms)
# - Audio (if --record is used)
```

## Testing Workflow

### Automated Testing (CI/CD)

1. Build firmware: `./build_firmware.sh`
2. Run host tests: `cd ~/dinghy && tests/run_host.sh`
3. Run emulator tests: `fm1-live --fwsc build/fm1/brdrum.fwsc --bench 5000`
4. Check outputs (WAV, PPM) for correctness

### Manual Testing

1. Build firmware
2. Load in fm1-emu (web or desktop)
3. Test keyboard input (keys trigger drums)
4. Test MIDI input (connect a controller)
5. Verify audio output
6. Check screen rendering

## Troubleshooting

**"WebAssembly.instantiate failed"**
- Ensure you're serving over HTTP (not `file://`)
- Check browser console for errors
- Verify `fm1_web.wasm` is accessible

**"Firmware package not valid"**
- Ensure the .fwsc file was built correctly
- Check that it's an FM-1 package (not SMK-37)
- Verify the file isn't corrupted

**"No audio"**
- Check browser audio permissions
- Ensure your system volume is up
- Try clicking the page first (some browsers require user interaction)

**"Screen is black"**
- The firmware may have crashed (check console for errors)
- Try a different firmware package to verify the emulator works
- Check that the firmware targets FM-1 (not SMK-37)

## References

- **fm1-emu Repository**: https://github.com/joakimeriksson/fm1-emu
- **fm1-emu Live Page**: https://joakimeriksson.github.io/fm1-emu/
- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **BR-DRUM FM-1 Build**: `/home/julesd/Work/BR-Drum/platforms/fm1/README_BUILD.md`

## License

fm1-emu is MIT licensed. The BR-DRUM emulator integration is provided as-is for testing purposes.
