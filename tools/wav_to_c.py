#!/usr/bin/env python3
"""Convert WAV files to C arrays for embedding in firmware."""

import wave
import struct
import sys
from pathlib import Path

def wav_to_c_array(wav_path, array_name):
    """Convert a WAV file to a C array declaration."""
    with wave.open(str(wav_path), 'rb') as w:
        n_channels = w.getnchannels()
        sample_width = w.getsampwidth()
        frame_rate = w.getframerate()
        n_frames = w.getnframes()
        
        if sample_width != 2:
            raise ValueError(f"Only 16-bit samples supported, got {sample_width*8}-bit")
        if n_channels != 1:
            raise ValueError(f"Only mono supported, got {n_channels} channels")
        
        # Read all frames
        audio_data = w.readframes(n_frames)
        samples = struct.unpack(f'<{n_frames}h', audio_data)
        
        # Generate C array
        lines = [f"/* {wav_path.name}: {n_frames} frames @ {frame_rate}Hz */"]
        lines.append(f"const int16_t {array_name}[{n_frames}] = {{")
        
        for i in range(0, len(samples), 12):
            chunk = samples[i:i+12]
            line = "    " + ", ".join(f"{s:6d}" for s in chunk)
            if i + 12 < len(samples):
                line += ","
            lines.append(line)
        
        lines.append("};")
        lines.append("")
        
        return "\n".join(lines), n_frames, frame_rate

def main():
    input_dir = Path("assets/samples/acoustic_kit")
    output_file = Path("platforms/fm1/firmware/samples_acoustic.c")
    
    # Map filenames to array names - ONLY ESSENTIAL SAMPLES TO FIT MEMORY BUDGET
    # Full kit would be 448KB which exceeds available RAM
    sample_map = {
        "kick.wav": "SAMPLE_KICK",           # 43KB - essential
        "snare.wav": "SAMPLE_SNARE",         # 26KB - essential  
        "hihat_closed.wav": "SAMPLE_HIHAT_CLOSED",  # 8.7KB - essential
        # Skip: hihat_open (52K), toms (100K+), ride/crash (130K+) 
        # These can use synthesis or be added later if memory allows
    }
    
    output_lines = [
        "/* Auto-generated from assets/samples/acoustic_kit/*.wav */",
        "/* Do not edit manually - regenerate with tools/wav_to_c.py */",
        "",
        "#ifndef SAMPLES_ACOUSTIC_H",
        "#define SAMPLES_ACOUSTIC_H",
        "",
        "#include <stdint.h>",
        "",
    ]
    
    total_size = 0
    
    for wav_name, array_name in sample_map.items():
        wav_path = input_dir / wav_name
        if not wav_path.exists():
            print(f"Warning: {wav_path} not found, skipping")
            continue
        
        try:
            c_array, n_frames, sample_rate = wav_to_c_array(wav_path, array_name)
            output_lines.append(c_array)
            
            # Also declare the length
            output_lines.append(f"#define {array_name}_LEN {n_frames}")
            output_lines.append("")
            
            total_size += n_frames * 2  # int16_t = 2 bytes
            
            print(f"Converted {wav_name}: {n_frames} frames ({total_size/1024:.1f}KB cumulative)")
            
        except Exception as e:
            print(f"Error converting {wav_name}: {e}")
    
    output_lines.append("#endif // SAMPLES_ACOUSTIC_H")
    
    # Write output file
    output_file.parent.mkdir(parents=True, exist_ok=True)
    with open(output_file, 'w') as f:
        f.write("\n".join(output_lines))
    
    print(f"\nWrote {output_file}")
    print(f"Total sample data: {total_size/1024:.1f}KB")

if __name__ == "__main__":
    main()