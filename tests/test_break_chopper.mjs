import assert from "node:assert/strict";
import test from "node:test";
import {
  DEFAULT_SLICE_COUNT,
  MIN_SLICE_COUNT,
  MAX_SLICE_COUNT,
  detectTransients,
  uniformSlices,
  adjustBoundaries,
  extractSlices,
  sliceToMidiNote,
  calculateDuration,
  validateSlices,
  createKitFromSlices
} from "../webapp/break-chopper/slicer.mjs";

test("uniformSlices creates correct number of boundaries", () => {
  const totalSamples = 44100; // 1 second at 44.1kHz
  const sliceCount = 16;
  
  const boundaries = uniformSlices(totalSamples, sliceCount);
  
  assert.equal(boundaries.length, sliceCount + 1);
  assert.equal(boundaries[0], 0);
  assert.equal(boundaries[boundaries.length - 1], totalSamples);
  
  // Check that slices are roughly equal
  for (let i = 1; i < boundaries.length; i++) {
    const sliceSize = boundaries[i] - boundaries[i-1];
    const expectedSize = totalSamples / sliceCount;
    assert.ok(Math.abs(sliceSize - expectedSize) < 2, 
      `Slice ${i} size ${sliceSize} deviates from expected ${expectedSize}`);
  }
});

test("uniformSlices handles edge cases", () => {
  // Empty input returns single boundary
  const empty = uniformSlices(0, 16);
  assert.equal(empty.length, 1);
  assert.equal(empty[0], 0);
  
  // Single sample
  const single = uniformSlices(1, 4);
  assert.ok(single.length >= 2);
  
  // Very small slice count
  const small = uniformSlices(1000, 2);
  assert.equal(small.length, 3);
});

test("adjustBoundaries enforces minimum slice size", () => {
  const boundaries = [0, 50, 100, 150]; // Too close together
  const minSize = 100;
  
  const adjusted = adjustBoundaries(boundaries, minSize);
  
  assert.equal(adjusted.length, boundaries.length);
  assert.equal(adjusted[0], 0);
  
  // Check minimum size constraint
  for (let i = 1; i < adjusted.length; i++) {
    const sliceSize = adjusted[i] - adjusted[i-1];
    assert.ok(sliceSize >= minSize, 
      `Slice ${i} size ${sliceSize} is below minimum ${minSize}`);
  }
});

test("adjustBoundaries preserves monotonic increase", () => {
  const boundaries = [0, 200, 150, 300]; // Out of order
  const adjusted = adjustBoundaries(boundaries, 50);
  
  for (let i = 1; i < adjusted.length; i++) {
    assert.ok(adjusted[i] > adjusted[i-1], 
      `Boundary ${i} (${adjusted[i]}) not greater than ${i-1} (${adjusted[i-1]})`);
  }
});

test("extractSlices creates correct slice objects", () => {
  const samples = new Float32Array(1000).fill(0.5);
  const boundaries = [0, 250, 500, 750, 1000];
  
  const slices = extractSlices(samples, boundaries);
  
  assert.equal(slices.length, 4);
  
  slices.forEach((slice, index) => {
    assert.equal(slice.index, index);
    assert.equal(slice.start, boundaries[index]);
    assert.equal(slice.end, boundaries[index + 1]);
    assert.equal(slice.samples.length, boundaries[index + 1] - boundaries[index]);
    assert.ok(slice.duration > 0);
  });
});

test("extractSlices handles empty boundaries", () => {
  const samples = new Float32Array(100);
  const slices = extractSlices(samples, []);
  
  assert.equal(slices.length, 0);
});

test("sliceToMidiNote maps correctly to GM percussion", () => {
  // Test first few mappings
  assert.equal(sliceToMidiNote(0), 36); // Bass Drum 1
  assert.equal(sliceToMidiNote(1), 37); // Side Stick
  assert.equal(sliceToMidiNote(2), 38); // Acoustic Snare
  
  // Test wrap-around
  assert.equal(sliceToMidiNote(32), sliceToMidiNote(0));
  
  // Test all indices are in valid MIDI range
  for (let i = 0; i < 64; i++) {
    const note = sliceToMidiNote(i);
    assert.ok(note >= 0 && note <= 127, `MIDI note ${note} out of range`);
  }
});

test("calculateDuration computes correctly", () => {
  const boundaries = [0, 44100, 88200]; // 2 seconds total
  const sampleRate = 44100;
  
  const duration = calculateDuration(boundaries, sampleRate);
  
  assert.ok(Math.abs(duration - 2.0) < 0.001, 
    `Duration ${duration} should be ~2.0 seconds`);
});

test("calculateDuration handles edge cases", () => {
  // Empty boundaries
  assert.equal(calculateDuration([], 44100), 0);
  
  // Single boundary
  assert.equal(calculateDuration([0], 44100), 0);
  
  // Zero sample rate (should not crash)
  const duration = calculateDuration([0, 1000], 0);
  assert.ok(Number.isFinite(duration));
});

test("validateSlices accepts valid boundaries", () => {
  const boundaries = [0, 100, 200, 300];
  const totalSamples = 400;
  
  const result = validateSlices(boundaries, totalSamples);
  
  assert.equal(result.valid, true);
  assert.equal(result.errors.length, 0);
});

test("validateSlices rejects invalid boundaries", () => {
  const totalSamples = 400;
  
  // Too few boundaries
  let result = validateSlices([0], totalSamples);
  assert.equal(result.valid, false);
  assert.ok(result.errors.length > 0);
  
  // First boundary not zero
  result = validateSlices([50, 100, 200], totalSamples);
  assert.equal(result.valid, false);
  
  // Last boundary exceeds samples
  result = validateSlices([0, 100, 500], totalSamples);
  assert.equal(result.valid, false);
  
  // Non-monotonic boundaries
  result = validateSlices([0, 200, 100, 300], totalSamples);
  assert.equal(result.valid, false);
});

test("createKitFromSlices generates valid kit structure", () => {
  const slices = [
    { index: 0, duration: 0.5, dataUrl: "data:audio/wav;base64,AAA" },
    { index: 1, duration: 0.3, dataUrl: "data:audio/wav;base64,BBB" },
    { index: 2, duration: 0.7, dataUrl: "data:audio/wav;base64,CCC" }
  ];
  
  const metadata = {
    name: "Test Kit",
    author: "Tester",
    license: "CC0"
  };
  
  const kit = createKitFromSlices(slices, metadata);
  
  assert.equal(kit.name, "Test Kit");
  assert.equal(kit.author, "Tester");
  assert.equal(kit.license, "CC0");
  assert.equal(kit.version, "1.0");
  assert.equal(kit.pieces.length, 3);
  
  kit.pieces.forEach((piece, index) => {
    assert.equal(piece.id, index);
    assert.equal(piece.name, `Slice ${index + 1}`);
    assert.equal(piece.engine, "pcm_playback");
    assert.equal(piece.sample_data, slices[index].dataUrl);
    assert.equal(piece.duration, slices[index].duration);
    assert.ok(piece.midi_note >= 0 && piece.midi_note <= 127);
  });
});

test("createKitFromSlices uses defaults for missing metadata", () => {
  const slices = [{ index: 0, duration: 0.5, dataUrl: "" }];
  const kit = createKitFromSlices(slices);
  
  assert.equal(kit.name, "Break Kit");
  assert.ok(kit.version);
  assert.ok(Array.isArray(kit.pieces));
});

test("detectTransients returns boundaries for valid input", () => {
  // Create synthetic audio with clear transients
  const sampleRate = 44100;
  const duration = 2.0;
  const samples = new Float32Array(sampleRate * duration);
  
  // Add some peaks
  const peakPositions = [0.1, 0.5, 0.9, 1.3, 1.7];
  peakPositions.forEach(pos => {
    const index = Math.floor(pos * sampleRate);
    for (let i = 0; i < 100; i++) {
      if (index + i < samples.length) {
        samples[index + i] = 0.8 * Math.sin(i * 0.5);
      }
    }
  });
  
  const boundaries = detectTransients(samples, sampleRate, 8);
  
  assert.ok(boundaries.length >= 2);
  assert.equal(boundaries[0], 0);
  assert.ok(boundaries[boundaries.length - 1] <= samples.length);
});

test("detectTransients handles empty input", () => {
  const boundaries = detectTransients(new Float32Array(0), 44100, 16);
  
  // Should return single boundary for empty input
  assert.equal(boundaries.length, 1);
  assert.equal(boundaries[0], 0);
});

test("detectTransients falls back to uniform for quiet audio", () => {
  const samples = new Float32Array(44100).fill(0.01); // Very quiet
  const boundaries = detectTransients(samples, 44100, 8);
  
  // Should still produce valid boundaries
  assert.ok(boundaries.length >= 2);
  assert.equal(boundaries[0], 0);
});

test("integration: full slicing workflow", () => {
  // Simulate complete workflow
  const sampleRate = 44100;
  const duration = 3.0;
  const samples = new Float32Array(sampleRate * duration);
  
  // Fill with some audio
  for (let i = 0; i < samples.length; i++) {
    samples[i] = Math.sin(i * 0.01) * 0.5;
  }
  
  // Step 1: Create uniform slices
  let boundaries = uniformSlices(samples.length, 16);
  assert.equal(boundaries.length, 17);
  
  // Step 2: Adjust boundaries
  boundaries = adjustBoundaries(boundaries, 100);
  
  // Step 3: Validate
  const validation = validateSlices(boundaries, samples.length);
  assert.equal(validation.valid, true);
  
  // Step 4: Extract slices
  const slices = extractSlices(samples, boundaries);
  assert.equal(slices.length, 16);
  
  // Step 5: Create kit
  const kit = createKitFromSlices(slices, { name: "Integration Test Kit" });
  assert.equal(kit.pieces.length, 16);
  assert.equal(kit.name, "Integration Test Kit");
  
  // Step 6: Verify MIDI mappings
  kit.pieces.forEach((piece, index) => {
    assert.equal(piece.midi_note, sliceToMidiNote(index));
  });
});