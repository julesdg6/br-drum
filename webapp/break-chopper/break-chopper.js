// Break chopper main logic - UI orchestration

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
} from "./slicer.mjs";

let audioContext = null;
let currentAudioBuffer = null;
let currentSlices = [];
let sliceBoundaries = [];
let selectedSliceIndex = -1;

const $ = (id) => document.getElementById(id);

function getContext() {
  if (!audioContext) {
    audioContext = new (window.AudioContext || window.webkitAudioContext)();
  }
  return audioContext;
}

function setStatus(message, isError = false) {
  const statusEl = $("status");
  statusEl.textContent = message;
  statusEl.className = `status ${isError ? "error" : ""}`;
}

// File upload handler
async function handleFileUpload(event) {
  const file = event.target.files[0];
  if (!file) return;

  try {
    setStatus("Loading audio file...");
    const arrayBuffer = await file.arrayBuffer();
    const audioBuffer = await getContext().decodeAudioData(arrayBuffer);
    
    currentAudioBuffer = audioBuffer;
    $("audioInfo").textContent = `${file.name} | ${audioBuffer.duration.toFixed(2)}s | ${audioBuffer.sampleRate}Hz`;
    
    // Initial uniform slicing
    sliceBoundaries = uniformSlices(audioBuffer.length, DEFAULT_SLICE_COUNT);
    updateSlices();
    drawWaveform();
    
    setStatus(`Loaded ${file.name}`);
  } catch (error) {
    setStatus(`Error loading file: ${error.message}`, true);
  }
}

// Slice detection
function detectSlices() {
  if (!currentAudioBuffer) {
    setStatus("No audio loaded", true);
    return;
  }

  const targetCount = parseInt($("sliceCount").value) || DEFAULT_SLICE_COUNT;
  const samples = currentAudioBuffer.getChannelData(0); // Use first channel
  
  sliceBoundaries = detectTransients(samples, currentAudioBuffer.sampleRate, targetCount);
  updateSlices();
  drawWaveform();
  
  setStatus(`Detected ${sliceBoundaries.length - 1} slices`);
}

// Uniform slicing
function uniformSlice() {
  if (!currentAudioBuffer) {
    setStatus("No audio loaded", true);
    return;
  }

  const targetCount = parseInt($("sliceCount").value) || DEFAULT_SLICE_COUNT;
  sliceBoundaries = uniformSlices(currentAudioBuffer.length, targetCount);
  updateSlices();
  drawWaveform();
  
  setStatus(`Created ${targetCount} uniform slices`);
}

// Update slices from boundaries
function updateSlices() {
  if (!currentAudioBuffer) return;

  const samples = currentAudioBuffer.getChannelData(0);
  const adjusted = adjustBoundaries(sliceBoundaries, 100); // Min 100 samples
  
  const validation = validateSlices(adjusted, samples.length);
  if (!validation.valid) {
    setStatus(`Invalid slices: ${validation.errors.join(", ")}`, true);
    return;
  }

  sliceBoundaries = adjusted;
  currentSlices = extractSlices(samples, adjusted);
  
  updateSliceList();
  updateKitPreview();
}

// Draw waveform with slice markers
function drawWaveform() {
  const canvas = $("waveform");
  if (!canvas || !currentAudioBuffer) return;

  const ctx = canvas.getContext("2d");
  const width = canvas.width;
  const height = canvas.height;
  
  // Clear
  ctx.fillStyle = "#0b0f12";
  ctx.fillRect(0, 0, width, height);
  
  if (!currentAudioBuffer) return;

  const samples = currentAudioBuffer.getChannelData(0);
  const step = Math.ceil(samples.length / width);
  
  // Draw waveform
  ctx.strokeStyle = "#f3b54a";
  ctx.lineWidth = 1;
  ctx.beginPath();
  
  for (let x = 0; x < width; x++) {
    const start = x * step;
    const end = Math.min(start + step, samples.length);
    
    let min = 1.0;
    let max = -1.0;
    
    for (let i = start; i < end; i++) {
      min = Math.min(min, samples[i]);
      max = Math.max(max, samples[i]);
    }
    
    const yMin = (0.5 - max * 0.45) * height;
    const yMax = (0.5 - min * 0.45) * height;
    
    ctx.moveTo(x, yMin);
    ctx.lineTo(x, yMax);
  }
  
  ctx.stroke();
  
  // Draw slice boundaries
  ctx.strokeStyle = "#82d69b";
  ctx.lineWidth = 2;
  
  for (const boundary of sliceBoundaries) {
    const x = (boundary / samples.length) * width;
    ctx.beginPath();
    ctx.moveTo(x, 0);
    ctx.lineTo(x, height);
    ctx.stroke();
  }
}

// Update slice list UI
function updateSliceList() {
  const container = $("sliceList");
  if (!container) return;
  
  container.innerHTML = "";
  
  currentSlices.forEach((slice, index) => {
    const item = document.createElement("div");
    item.className = `slice-item ${index === selectedSliceIndex ? "selected" : ""}`;
    
    const midiNote = sliceToMidiNote(index);
    const duration = slice.duration.toFixed(3);
    
    item.innerHTML = `
      <span class="slice-index">Slice ${index + 1}</span>
      <span class="slice-duration">${duration}s</span>
      <span class="slice-midi">MIDI ${midiNote}</span>
    `;
    
    item.onclick = () => selectSlice(index);
    container.appendChild(item);
  });
}

// Select a slice for editing
function selectSlice(index) {
  selectedSliceIndex = index;
  
  if (index >= 0 && index < currentSlices.length) {
    const slice = currentSlices[index];
    $("sliceEditor").style.display = "block";
    $("sliceName").value = `Slice ${index + 1}`;
    $("sliceMidiNote").value = sliceToMidiNote(index);
    
    updateSliceList();
  } else {
    $("sliceEditor").style.display = "none";
  }
}

// Preview a slice
function previewSlice() {
  if (selectedSliceIndex < 0 || selectedSliceIndex >= currentSlices.length) return;
  
  const slice = currentSlices[selectedSliceIndex];
  const ctx = getContext();
  const buffer = ctx.createBuffer(1, slice.samples.length, ctx.sampleRate);
  buffer.copyToChannel(slice.samples, 0);
  
  const source = ctx.createBufferSource();
  source.buffer = buffer;
  source.connect(ctx.destination);
  source.start();
}

// Update kit preview
function updateKitPreview() {
  const preview = $("kitPreview");
  if (!preview) return;
  
  const duration = calculateDuration(sliceBoundaries, currentAudioBuffer?.sampleRate || 44100);
  const sliceCount = currentSlices.length;
  
  preview.textContent = `${sliceCount} slices | ${duration.toFixed(2)}s total`;
}

// Export kit as JSON
function exportKit() {
  if (currentSlices.length === 0) {
    setStatus("No slices to export", true);
    return;
  }

  const metadata = {
    name: $("kitName").value || "Break Kit",
    author: $("kitAuthor").value || "",
    license: $("kitLicense").value || "",
    source: $("kitSource").value || "",
    description: $("kitDescription").value || ""
  };

  // Convert slices to data URLs (simplified - in real implementation would encode audio)
  const slicesWithAudio = currentSlices.map(slice => ({
    ...slice,
    dataUrl: `data:audio/wav;base64,PLACEHOLDER` // Would be actual encoded audio
  }));

  const kit = createKitFromSlices(slicesWithAudio, metadata);
  const json = JSON.stringify(kit, null, 2);
  
  const blob = new Blob([json], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = `${kit.name.replace(/\s+/g, "_")}.json`;
  a.click();
  URL.revokeObjectURL(url);
  
  setStatus(`Exported ${kit.pieces.length} pieces`);
}

// Initialize event listeners
function init() {
  $("fileInput").addEventListener("change", handleFileUpload);
  $("detectBtn").addEventListener("click", detectSlices);
  $("uniformBtn").addEventListener("click", uniformSlice);
  $("previewBtn").addEventListener("click", previewSlice);
  $("exportBtn").addEventListener("click", exportKit);
  
  // Canvas click to adjust boundaries
  const canvas = $("waveform");
  canvas.addEventListener("click", (e) => {
    if (!currentAudioBuffer) return;
    
    const rect = canvas.getBoundingClientRect();
    const x = e.clientX - rect.left;
    const sampleIndex = Math.floor((x / canvas.width) * currentAudioBuffer.length);
    
    // Find closest boundary
    let closestIndex = 0;
    let closestDist = Infinity;
    
    sliceBoundaries.forEach((boundary, index) => {
      const dist = Math.abs(boundary - sampleIndex);
      if (dist < closestDist) {
        closestDist = dist;
        closestIndex = index;
      }
    });
    
    // Move boundary
    sliceBoundaries[closestIndex] = sampleIndex;
    updateSlices();
    drawWaveform();
  });
}

// Start when DOM is ready
if (document.readyState === "loading") {
  document.addEventListener("DOMContentLoaded", init);
} else {
  init();
}