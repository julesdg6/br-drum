# Sample Credits and License Information

## Acoustic Drum Kit Samples

### Current Status: Synthetic Placeholders

**Important Note:** The acoustic samples currently included in `assets/samples/acoustic_kit/` are **synthetically generated placeholders** created for development and testing purposes. They are not actual recorded acoustic drums.

These placeholder samples were generated using basic synthesis techniques to demonstrate the PCM playback engine functionality. They should be replaced with properly licensed acoustic drum recordings before production use.

### Planned Sample Sources

The following sources have been identified for CC0/public domain acoustic drum samples:

1. **fingerdrum.io**
   - License: CC0 1.0 (Public Domain) or CC BY 4.0
   - URL: https://fingerdrum.io/sample-kits
   - Status: Under review for download availability

2. **SFXMint**
   - License: CC0 1.0 (Public Domain)
   - URL: https://sfxmint.com/sets/acoustic-drum-kit
   - Status: Available, requires manual download

3. **sfzinstruments.github.io**
   - License: Various (check individual kits)
   - URL: https://sfzinstruments.github.io/
   - Status: Under review

4. **Audizer Free Drum Kits**
   - License: CC0 1.0 (Public Domain)
   - URL: https://audizer.com/free-drum-kits/
   - Status: Available, multiple kits to choose from

### Licensing Requirements

All samples used in BR-DRUM must be:
- **Legally free** to use and redistribute
- **CC0 (Public Domain)** preferred, or
- **CC BY 4.0** with proper attribution

**Prohibited:**
- Copyrighted drum machine ROMs or recordings
- Commercial sample libraries without explicit permission
- Samples with restrictive licenses (NC, ND, etc.)

### Sample Format Requirements

BR-DRUM accepts the following sample formats:
- **Format:** WAV (RIFF)
- **Bit Depth:** 16-bit PCM
- **Sample Rate:** 44.1 kHz or 48 kHz
- **Channels:** Mono (stereo supported but not required)
- **Naming Convention:** Descriptive names matching kit definitions

### Converting Samples to BR-DRUM Format

If you have samples in other formats, convert them using:

```bash
# Using sox (Sound eXchange)
sox input.mp3 -r 44100 -b 16 output.wav

# Using ffmpeg
ffmpeg -i input.mp3 -ar 44100 -sample_fmt s16 output.wav

# Batch conversion
for file in *.mp3; do
  ffmpeg -i "$file" -ar 44100 -sample_fmt s16 "${file%.mp3}.wav"
done
```

### Adding New Sample Kits

1. **Create directory structure:**
   ```bash
   mkdir -p assets/samples/your_kit_name/
   ```

2. **Add WAV files:**
   ```bash
   cp /path/to/your/samples/*.wav assets/samples/your_kit_name/
   ```

3. **Create kit definition JSON:**
   ```json
   {
     "name": "Your Kit Name",
     "description": "Description of your kit",
     "version": "1.0",
     "license": "CC0 1.0",
     "source": "https://example.com/source",
     "pieces": [
       {
         "id": 0,
         "name": "Kick",
         "midi_note": 36,
         "engine": "pcm_playback",
         "sample_path": "your_kit_name/kick.wav"
       }
     ]
   }
   ```

4. **Test the kit:**
   ```bash
   ./bin/br-standalone --kit assets/kits/your_kit.json --output test.wav
   ```

### Current Placeholder Samples

The following synthetic samples are currently included:

| File | Description | Duration | License |
|------|-------------|----------|---------|
| kick.wav | Synthetic kick drum | 0.5s | Public Domain (generated) |
| snare.wav | Synthetic snare | 0.3s | Public Domain (generated) |
| hihat_closed.wav | Synthetic closed hi-hat | 0.1s | Public Domain (generated) |
| hihat_open.wav | Synthetic open hi-hat | 0.4s | Public Domain (generated) |
| tom_low.wav | Synthetic low tom | 0.4s | Public Domain (generated) |
| tom_mid.wav | Synthetic mid tom | 0.35s | Public Domain (generated) |
| tom_high.wav | Synthetic high tom | 0.3s | Public Domain (generated) |
| tom_floor.wav | Synthetic floor tom | 0.5s | Public Domain (generated) |
| ride.wav | Synthetic ride cymbal | 0.8s | Public Domain (generated) |
| crash.wav | Synthetic crash cymbal | 1.0s | Public Domain (generated) |

**These are development placeholders only.** For production use, replace with properly licensed acoustic recordings.

### Attribution Template

If using CC BY 4.0 licensed samples, include this attribution in your kit JSON:

```json
{
  "name": "Kit Name",
  "license": "CC BY 4.0",
  "source": "https://example.com/kit",
  "attribution": {
    "author": "Sample Author Name",
    "license": "Creative Commons Attribution 4.0",
    "license_url": "https://creativecommons.org/licenses/by/4.0/",
    "source_url": "https://example.com/original-source"
  }
}
```

### Legal Compliance Checklist

Before distributing a sample kit, verify:

- [ ] Samples are from a legitimate source
- [ ] License permits redistribution
- [ ] License terms are documented in kit JSON
- [ ] Attribution is provided (if required by license)
- [ ] Samples are in correct format (WAV, 16-bit, 44.1/48 kHz)
- [ ] File names match kit definition paths
- [ ] No copyrighted material is included

### Contact for Sample Licensing Questions

If you're unsure about the licensing status of samples:
1. Check the original source website
2. Review the license file in the download package
3. Contact the sample provider directly
4. Open an issue on GitHub if you believe samples are mislabeled

---

**Last Updated:** December 7, 2026  
**BR-DRUM Version:** 0.1.0
