// Core break-chopper slicing logic (testable without browser)

export const DEFAULT_SLICE_COUNT = 16;
export const MIN_SLICE_COUNT = 4;
export const MAX_SLICE_COUNT = 32;

/**
 * Detect transient peaks in audio buffer for slice points
 * @param {Float32Array} samples - Audio samples (mono)
 * @param {number} sampleRate - Sample rate in Hz
 * @param {number} targetSlices - Number of slices to detect
 * @returns {number[]} Array of slice boundaries in samples
 */
export function detectTransients(samples, sampleRate, targetSlices = DEFAULT_SLICE_COUNT) {
  if (!samples || samples.length === 0) return [0];
  
  const windowSize = Math.floor(sampleRate * 0.01); // 10ms windows
  const energies = [];
  
  // Calculate energy for each window
  for (let i = 0; i < samples.length - windowSize; i += windowSize) {
    let energy = 0;
    for (let j = 0; j < windowSize; j++) {
      energy += samples[i + j] * samples[i + j];
    }
    energies.push({ index: i, energy: energy / windowSize });
  }
  
  if (energies.length === 0) return [0, samples.length];
  
  // Find peaks (local maxima above threshold)
  const threshold = Math.max(...energies.map(e => e.energy)) * 0.3;
  const peaks = [];
  
  for (let i = 1; i < energies.length - 1; i++) {
    if (energies[i].energy > energies[i-1].energy && 
        energies[i].energy > energies[i+1].energy &&
        energies[i].energy > threshold) {
      peaks.push(energies[i]);
    }
  }
  
  // If we have too few or too many peaks, use uniform slicing
  if (peaks.length < targetSlices * 0.5 || peaks.length > targetSlices * 2) {
    return uniformSlices(samples.length, targetSlices);
  }
  
  // Select best peaks closest to target count
  const selected = selectBestPeaks(peaks, targetSlices);
  
  // Ensure first slice starts at 0 and last ends at end
  const boundaries = [0, ...selected.map(p => p.index), samples.length];
  return boundaries;
}

/**
 * Create uniform slice boundaries
 * @param {number} totalSamples - Total number of samples
 * @param {number} sliceCount - Number of slices
 * @returns {number[]} Array of slice boundaries in samples
 */
export function uniformSlices(totalSamples, sliceCount) {
  if (totalSamples <= 0) {
    return [0];
  }
  
  const boundaries = [];
  const sliceSize = totalSamples / sliceCount; // Use float division for precision
  
  for (let i = 0; i <= sliceCount; i++) {
    boundaries.push(Math.floor(i * sliceSize));
  }
  
  // Ensure last boundary is exactly at end
  boundaries[boundaries.length - 1] = totalSamples;
  return boundaries;
}

/**
 * Select best peaks closest to target count, prioritizing evenly spaced ones
 * @param {Array} peaks - Array of peak objects with index and energy
 * @param {number} targetCount - Target number of peaks to select
 * @returns {Array} Selected peaks
 */
function selectBestPeaks(peaks, targetCount) {
  if (peaks.length <= targetCount) return peaks;
  
  // Sort by energy (highest first)
  const sorted = [...peaks].sort((a, b) => b.energy - a.energy);
  
  // Take top peaks, then sort by position
  const selected = sorted.slice(0, targetCount).sort((a, b) => a.index - b.index);
  return selected;
}

/**
 * Adjust slice boundaries to avoid overlaps and ensure minimum size
 * @param {number[]} boundaries - Array of slice boundaries in samples
 * @param {number} minSliceSize - Minimum slice size in samples
 * @returns {number[]} Adjusted boundaries
 */
export function adjustBoundaries(boundaries, minSliceSize = 100) {
  if (boundaries.length < 2) return boundaries;
  
  const adjusted = [boundaries[0]];
  
  for (let i = 1; i < boundaries.length; i++) {
    const prev = adjusted[adjusted.length - 1];
    let current = boundaries[i];
    
    // Ensure minimum slice size
    if (current - prev < minSliceSize) {
      current = prev + minSliceSize;
    }
    
    adjusted.push(current);
  }
  
  return adjusted;
}

/**
 * Extract slice data from audio buffer
 * @param {Float32Array} samples - Audio samples (mono)
 * @param {number[]} boundaries - Slice boundaries in samples
 * @returns {Array} Array of slice objects with start, end, and samples
 */
export function extractSlices(samples, boundaries) {
  const slices = [];
  
  for (let i = 0; i < boundaries.length - 1; i++) {
    const start = Math.floor(boundaries[i]);
    const end = Math.min(Math.floor(boundaries[i + 1]), samples.length);
    
    if (start < end) {
      slices.push({
        index: i,
        start,
        end,
        samples: samples.slice(start, end),
        duration: (end - start) / 44100 // Assume 44.1kHz for now
      });
    }
  }
  
  return slices;
}

/**
 * Map slice index to MIDI note (GM drum kit mapping)
 * @param {number} sliceIndex - Slice index (0-based)
 * @returns {number} MIDI note number
 */
export function sliceToMidiNote(sliceIndex) {
  // GM percussion map starting at C2 (36)
  const gmPercussion = [
    36, // Bass Drum 1
    37, // Side Stick
    38, // Acoustic Snare
    39, // Hand Clap
    40, // Electric Snare
    41, // Low Floor Tom
    42, // Closed Hi-Hat
    43, // High Floor Tom
    44, // Pedal Hi-Hat
    45, // Low Tom
    46, // Open Hi-Hat
    47, // Low-Mid Tom
    48, // Hi-Mid Tom
    49, // Crash Cymbal 1
    50, // High Tom
    51, // Ride Cymbal 1
    52, // Chinese Cymbal
    53, // Ride Bell
    54, // Tambourine
    55, // Splash Cymbal
    56, // Cowbell
    57, // Crash Cymbal 2
    58, // Vibraslap
    59, // Ride Cymbal 2
    60, // Hi Bongo
    61, // Low Bongo
    62, // Mute Hi Conga
    63, // Open Hi Conga
    64, // Low Conga
    65, // High Timbale
    66, // Low Timbale
    67  // High Agogo
  ];
  
  return gmPercussion[sliceIndex % gmPercussion.length];
}

/**
 * Calculate total duration from boundaries
 * @param {number[]} boundaries - Slice boundaries in samples
 * @param {number} sampleRate - Sample rate in Hz
 * @returns {number} Duration in seconds
 */
export function calculateDuration(boundaries, sampleRate) {
  if (boundaries.length < 2 || sampleRate <= 0) return 0;
  return (boundaries[boundaries.length - 1] - boundaries[0]) / sampleRate;
}

/**
 * Validate slice configuration
 * @param {number[]} boundaries - Slice boundaries in samples
 * @param {number} totalSamples - Total number of samples
 * @returns {object} Validation result with valid flag and errors array
 */
export function validateSlices(boundaries, totalSamples) {
  const errors = [];
  
  if (boundaries.length < 2) {
    errors.push("Need at least 2 boundaries to create slices");
  }
  
  if (boundaries[0] !== 0) {
    errors.push("First boundary must be 0");
  }
  
  if (boundaries[boundaries.length - 1] > totalSamples) {
    errors.push("Last boundary exceeds sample length");
  }
  
  // Check for monotonic increase
  for (let i = 1; i < boundaries.length; i++) {
    if (boundaries[i] <= boundaries[i-1]) {
      errors.push(`Boundary ${i} is not greater than boundary ${i-1}`);
    }
  }
  
  return {
    valid: errors.length === 0,
    errors
  };
}

/**
 * Create kit JSON from slices and metadata
 * @param {Array} slices - Array of slice objects
 * @param {object} metadata - Kit metadata (name, author, license, etc.)
 * @returns {object} Kit JSON object
 */
export function createKitFromSlices(slices, metadata = {}) {
  const kit = {
    name: metadata.name || "Break Kit",
    description: metadata.description || "",
    version: "1.0",
    license: metadata.license || "",
    source: metadata.source || "",
    author: metadata.author || "",
    processing: {
      crush_bits: 16,
      crush_snh: 0,
      drive: 0,
      style_name: "STUDIO"
    },
    pieces: slices.map((slice, index) => ({
      id: index,
      name: `Slice ${index + 1}`,
      midi_note: sliceToMidiNote(index),
      engine: "pcm_playback",
      sample_data: slice.dataUrl || "", // Will be filled by UI
      duration: slice.duration,
      trim_start: 0,
      trim_end: slice.duration,
      parameters: { gain: 1.0 }
    }))
  };
  
  return kit;
}