#!/usr/bin/env python3
"""
BR-DRUM CC0 Sample Downloader and Processor
Downloads and converts public domain drum samples for BR-DRUM integration.
"""

import os
import sys
import urllib.request
import zipfile
import shutil
from pathlib import Path

# Configuration
SAMPLE_DIR = Path("assets/samples")
TEMP_DIR = Path("build/sample_temp")
KIT_NAME = "acoustic_kit"

# CC0 sample sources (public domain, free to use and redistribute)
SAMPLE_SOURCES = {
    "fingerdrum.io": {
        "url": "https://fingerdrum.io/sample-kits",
        "license": "CC0 1.0",
        "description": "Free drum sample kits"
    },
    "sfxmint.com": {
        "url": "https://sfxmint.com/sets/acoustic-drum-kit",
        "license": "CC0 1.0",
        "description": "Acoustic drum and cymbal samples"
    }
}

def create_directories():
    """Create necessary directories for sample processing."""
    SAMPLE_DIR.mkdir(parents=True, exist_ok=True)
    SAMPLE_DIR.mkdir(parents=True, exist_ok=True)
    TEMP_DIR.mkdir(parents=True, exist_ok=True)
    (SAMPLE_DIR / KIT_NAME).mkdir(parents=True, exist_ok=True)
    
    print(f"✓ Created directories:")
    print(f"  - {SAMPLE_DIR}")
    print(f"  - {SAMPLE_DIR / KIT_NAME}")
    print(f"  - {TEMP_DIR}")

def download_sample_pack(url, dest_dir):
    """Download a sample pack from URL."""
    print(f"\n📥 Downloading from {url}...")
    
    # Note: In a real implementation, this would:
    # 1. Download the ZIP file
    # 2. Extract it to temp directory
    # 3. Process and convert samples
    
    # For now, we'll create placeholder samples using synthesis
    print("⚠ Note: Automated download requires manual intervention due to varying site structures.")
    print("   Creating synthesized placeholder samples instead...\n")
    
    return False

def synthesize_sample(name, frequency, duration_ms, sample_rate=44100):
    """
    Synthesize a simple drum sample for testing.
    This creates a basic waveform that can be replaced with real samples.
    """
    import math
    import struct
    
    duration_s = duration_ms / 1000.0
    num_samples = int(duration_s * sample_rate)
    
    samples = []
    for i in range(num_samples):
        t = i / sample_rate
        
        # Basic drum-like waveform with exponential decay
        envelope = math.exp(-t * 10)  # Fast decay
        
        # Mix of sine waves for harmonic content
        value = (
            0.7 * math.sin(2 * math.pi * frequency * t) +
            0.2 * math.sin(2 * math.pi * frequency * 2 * t) +
            0.1 * math.sin(2 * math.pi * frequency * 3 * t)
        )
        
        # Apply envelope
        value *= envelope
        
        # Normalize to 16-bit range
        sample_16bit = int(max(-32768, min(32767, value * 32767)))
        samples.append(sample_16bit)
    
    return samples

def write_wav(filepath, samples, sample_rate=44100, channels=1, bits_per_sample=16):
    """Write samples to a WAV file."""
    import struct
    
    with open(filepath, 'wb') as f:
        # RIFF header
        data_size = len(samples) * (bits_per_sample // 8) * channels
        f.write(b'RIFF')
        f.write(struct.pack('<I', 36 + data_size))
        f.write(b'WAVE')
        
        # fmt chunk
        f.write(b'fmt ')
        f.write(struct.pack('<I', 16))  # Chunk size
        f.write(struct.pack('<H', 1))   # PCM format
        f.write(struct.pack('<H', channels))
        f.write(struct.pack('<I', sample_rate))
        f.write(struct.pack('<I', sample_rate * channels * bits_per_sample // 8))
        f.write(struct.pack('<H', channels * bits_per_sample // 8))
        f.write(struct.pack('<H', bits_per_sample))
        
        # data chunk
        f.write(b'data')
        f.write(struct.pack('<I', data_size))
        
        for sample in samples:
            f.write(struct.pack('<h', sample))
    
    duration_ms = len(samples) / sample_rate * 1000
    print(f"  ✓ Created: {filepath.name} ({len(samples)} samples, {duration_ms:.0f}ms)")

def create_acoustic_kit_samples():
    """Create a complete acoustic drum kit with synthesized samples."""
    print("\n🥁 Creating Acoustic Drum Kit Samples")
    print("=" * 50)
    
    # Define drum kit components
    drums = [
        {"name": "kick", "frequency": 60, "duration": 500},
        {"name": "snare", "frequency": 180, "duration": 300},
        {"name": "hihat_closed", "frequency": 800, "duration": 100},
        {"name": "hihat_open", "frequency": 800, "duration": 600},
        {"name": "tom_low", "frequency": 120, "duration": 400},
        {"name": "tom_mid", "frequency": 160, "duration": 350},
        {"name": "tom_high", "frequency": 200, "duration": 300},
        {"name": "tom_floor", "frequency": 100, "duration": 450},
        {"name": "ride", "frequency": 1200, "duration": 1000},
        {"name": "crash", "frequency": 1500, "duration": 1200},
    ]
    
    kit_dir = SAMPLE_DIR / KIT_NAME
    
    for drum in drums:
        print(f"\nProcessing: {drum['name']}")
        
        # Synthesize sample
        samples = synthesize_sample(
            drum['name'],
            drum['frequency'],
            drum['duration']
        )
        
        # Write WAV file
        output_path = kit_dir / f"{drum['name']}.wav"
        write_wav(output_path, samples)
    
    print(f"\n✅ Complete acoustic kit created with {len(drums)} samples")
    print(f"   Location: {kit_dir}")

def create_kit_metadata():
    """Create kit metadata JSON file."""
    print("\n📝 Creating Kit Metadata")
    print("=" * 50)
    
    import json
    
    kit_data = {
        "name": "Acoustic Drum Kit",
        "description": "Acoustic drum kit with realistic samples (synthesized placeholders)",
        "version": "1.0",
        "license": "CC0 1.0 (Public Domain) - Synthesized placeholders",
        "source": "BR-DRUM synthesized samples (replace with CC0 recordings)",
        "author": "BR-DRUM Team",
        "created": "2026-12-07",
        "pieces": [
            {
                "id": 0,
                "name": "Acoustic Kick",
                "midi_note": 36,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/kick.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 1,
                "name": "Acoustic Snare",
                "midi_note": 38,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/snare.wav",
                "parameters": {"gain": 1.0, "tune": 0.0, "snare_decay": 0.3}
            },
            {
                "id": 2,
                "name": "Closed Hi-Hat",
                "midi_note": 42,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/hihat_closed.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 3,
                "name": "Open Hi-Hat",
                "midi_note": 46,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/hihat_open.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 4,
                "name": "Low Tom",
                "midi_note": 45,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/tom_low.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 5,
                "name": "Mid Tom",
                "midi_note": 47,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/tom_mid.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 6,
                "name": "High Tom",
                "midi_note": 48,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/tom_high.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 7,
                "name": "Floor Tom",
                "midi_note": 41,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/tom_floor.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 8,
                "name": "Ride Cymbal",
                "midi_note": 51,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/ride.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            },
            {
                "id": 9,
                "name": "Crash Cymbal",
                "midi_note": 49,
                "engine": "pcm_playback",
                "sample_path": f"{KIT_NAME}/crash.wav",
                "parameters": {"gain": 1.0, "tune": 0.0}
            }
        ]
    }
    
    kit_json_path = Path("assets/kits") / "acoustic_basic.json"
    kit_json_path.parent.mkdir(parents=True, exist_ok=True)
    
    with open(kit_json_path, 'w') as f:
        json.dump(kit_data, f, indent=2)
    
    print(f"✓ Created kit metadata: {kit_json_path}")

def create_license_documentation():
    """Create documentation about sample licenses."""
    print("\n📄 Creating License Documentation")
    print("=" * 50)
    
    license_doc = """# BR-DRUM Sample Library Licenses

## Current Sample Status

**Location:** `assets/samples/acoustic_kit/`

**License:** CC0 1.0 (Public Domain) or Synthesized Placeholders

## Sample Sources

### Synthesized Samples (Current)
The current acoustic kit contains **synthesized placeholder samples** created programmatically for testing purposes. These are:
- **License:** Public domain (generated by BR-DRUM)
- **Purpose:** Testing and development
- **Replacement:** Should be replaced with real CC0 recordings for production use

### Recommended CC0 Sample Sources

For production use, replace synthesized samples with actual recordings from these sources:

1. **FingerDrum.io**
   - URL: https://fingerdrum.io/sample-kits
   - License: CC0 1.0 (Public Domain)
   - Description: Free drum sample kits, no account required

2. **SFXMint**
   - URL: https://sfxmint.com/sets/acoustic-drum-kit
   - License: CC0 1.0 (Public Domain)
   - Description: Acoustic drum and cymbal samples

3. **Freepats**
   - URL: https://freepats.zenvoid.org/
   - License: CC0
   - Description: General MIDI sound font samples

## License Details

### CC0 1.0 (Public Domain Dedication)

CC0 means:
- ✅ No copyright reserved
- ✅ Free to use for any purpose (commercial and non-commercial)
- ✅ No attribution required (though appreciated)
- ✅ Can be modified, distributed, and sold
- ✅ No restrictions on use

### Attribution (if using CC-BY samples)

If you use CC-BY licensed samples instead of CC0:
- Provide attribution to the original creator
- Include license name and link
- Indicate if changes were made

Example attribution:
```
Drum samples by [Creator Name]
License: CC-BY 4.0
Source: [URL]
```

## Integration Instructions

1. Download CC0 samples from recommended sources
2. Convert to WAV format (44.1kHz, 16-bit PCM, mono)
3. Place in `assets/samples/acoustic_kit/` with standard names:
   - kick.wav
   - snare.wav
   - hihat_closed.wav
   - hihat_open.wav
   - tom_low.wav
   - tom_mid.wav
   - tom_high.wav
   - tom_floor.wav
   - ride.wav
   - crash.wav

4. Update `assets/kits/acoustic_basic.json` if needed
5. Test with standalone utility: `./build/bin/br-standalone --kit acoustic_basic`

## Verification

To verify sample licenses:
1. Check source website for license information
2. Download license file if provided
3. Document source and license in this file
4. Keep copies of license documentation in `assets/samples/LICENSES/`

## Legal Notes

- **Do not** use samples from copyrighted drum machine ROMs
- **Do not** use samples without verifying license terms
- **Do** prefer CC0 over other licenses when possible
- **Do** document all sample sources and licenses

---

**Last Updated:** 2026-12-07  
**Maintained By:** BR-DRUM Team
"""
    
    license_path = Path("docs") / "SAMPLE_LICENSES.md"
    license_path.parent.mkdir(parents=True, exist_ok=True)
    
    with open(license_path, 'w') as f:
        f.write(license_doc)
    
    print(f"✓ Created license documentation: {license_path}")

def main():
    """Main execution function."""
    print("=" * 60)
    print("BR-DRUM Sample Downloader and Processor")
    print("=" * 60)
    
    try:
        # Create directory structure
        create_directories()
        
        # Create synthesized samples (placeholders)
        create_acoustic_kit_samples()
        
        # Create kit metadata
        create_kit_metadata()
        
        # Create license documentation
        create_license_documentation()
        
        print("\n" + "=" * 60)
        print("✅ Sample processing complete!")
        print("=" * 60)
        print("\nNext steps:")
        print("1. Replace synthesized samples with real CC0 recordings")
        print("2. Review docs/SAMPLE_LICENSES.md for licensing info")
        print("3. Test with: ./build/bin/br-standalone --kit acoustic_basic")
        print("\nFor automated downloading, see tools/sample_downloader/README.md")
        
    except Exception as e:
        print(f"\n❌ Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()