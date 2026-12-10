#!/usr/bin/env python3
"""Audio quality comparison test for BR-DRUM synthesis."""
import numpy as np
import scipy.io.wavfile as wav
from pathlib import Path

def analyze_wav(path):
    """Extract key metrics from WAV file."""
    sr, data = wav.read(path)
    
    # Normalize to [-1, 1]
    if data.dtype == np.int16:
        data = data.astype(np.float32) / 32768.0
    
    # Calculate metrics
    peak = np.max(np.abs(data))
    rms = np.sqrt(np.mean(data**2))
    crest_factor = peak / rms if rms > 0 else 0
    
    # Detect clipping
    clipped = np.sum(np.abs(data) >= 0.99)
    clip_pct = 100 * clipped / len(data)
    
    return {
        'peak': peak,
        'rms': rms,
        'crest_factor': crest_factor,
        'clip_pct': clip_pct,
        'duration_s': len(data) / sr
    }

def compare_kits(wav_dir="build/host"):
    """Compare all kit styles for distinct character."""
    kits = ['808', '909', '606', 'acoustic']
    results = {}
    
    for kit in kits:
        wav_path = Path(wav_dir) / f"brdrum-{kit}.wav"
        if wav_path.exists():
            results[kit] = analyze_wav(wav_path)
    
    # Check that each kit has distinct RMS/crest profile
    rms_values = [r['rms'] for r in results.values()]
    crest_values = [r['crest_factor'] for r in results.values()]
    
    print("Kit Analysis:")
    for kit, metrics in results.items():
        print(f"  {kit}: peak={metrics['peak']:.3f}, rms={metrics['rms']:.4f}, "
              f"crest={metrics['crest_factor']:.2f}, clip={metrics['clip_pct']:.1f}%")
    
    # Verify distinctiveness (RMS should vary by at least 20% between kits)
    rms_spread = (max(rms_values) - min(rms_values)) / min(rms_values) if min(rms_values) > 0 else 0
    assert rms_spread > 0.2, f"Kits not distinct enough: RMS spread only {rms_spread:.1%}"
    
    print(f"\n✓ Kits are audibly distinct (RMS spread: {rms_spread:.1%})")

if __name__ == "__main__":
    compare_kits()