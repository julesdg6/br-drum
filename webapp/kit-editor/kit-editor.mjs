export const MAX_KIT_PIECES = 10;
export const MAX_SAMPLE_BYTES = 344 * 1024;
export const DEFAULT_MIDI_NOTES = [36, 38, 42, 46, 45, 47, 48, 41, 51, 49];

export function createDefaultKit() {
    return {
        name: "New User Kit",
        description: "",
        version: "1.0",
        license: "",
        source: "",
        author: "",
        processing: {
            crush_bits: 16,
            crush_snh: 0,
            drive: 0,
            style_name: "STUDIO"
        },
        pieces: []
    };
}

function asNumber(value, fallback) {
    const number = Number(value);
    return Number.isFinite(number) ? number : fallback;
}

function normalizePiece(piece, index) {
    const normalized = {
        id: Number.isInteger(piece.id) ? piece.id : index,
        name: String(piece.name || `Drum ${index + 1}`),
        midi_note: Math.max(0, Math.min(127, Math.round(asNumber(piece.midi_note, DEFAULT_MIDI_NOTES[index] || 36)))),
        engine: String(piece.engine || "synthesis"),
        parameters: { ...(piece.parameters || {}) }
    };
    if (piece.sample_path)
        normalized.sample_path = String(piece.sample_path);
    if (piece.sample_data)
        normalized.sample_data = String(piece.sample_data);
    if (piece.sample_rate)
        normalized.sample_rate = Math.max(1, Math.round(asNumber(piece.sample_rate, 44100)));
    if (piece.channels)
        normalized.channels = Math.max(1, Math.round(asNumber(piece.channels, 1)));
    if (piece.duration)
        normalized.duration = Math.max(0, asNumber(piece.duration, 0));
    if (piece.trim_start !== undefined)
        normalized.trim_start = Math.max(0, asNumber(piece.trim_start, 0));
    if (piece.trim_end !== undefined)
        normalized.trim_end = Math.max(0, asNumber(piece.trim_end, normalized.duration || 0));
    if (piece.fade_in !== undefined)
        normalized.fade_in = Math.max(0, asNumber(piece.fade_in, 0));
    if (piece.fade_out !== undefined)
        normalized.fade_out = Math.max(0, asNumber(piece.fade_out, 0));
    if (piece.source)
        normalized.source = String(piece.source);
    if (piece.license)
        normalized.license = String(piece.license);
    return normalized;
}

export function normalizeKit(input) {
    const kit = createDefaultKit();
    Object.assign(kit, input || {});
    kit.name = String(kit.name || "User Kit");
    kit.description = String(kit.description || "");
    kit.version = String(kit.version || "1.0");
    kit.license = String(kit.license || "");
    kit.source = String(kit.source || "");
    kit.author = String(kit.author || "");
    kit.processing = {
        ...createDefaultKit().processing,
        ...(input && input.processing ? input.processing : {})
    };
    kit.pieces = Array.isArray(kit.pieces)
        ? kit.pieces.map(normalizePiece)
        : [];
    return kit;
}

export function estimateSampleBytes(sampleData) {
    if (!sampleData)
        return 0;
    const comma = sampleData.indexOf(",");
    const encoded = comma >= 0 ? sampleData.slice(comma + 1) : sampleData;
    return Math.floor((encoded.length * 3) / 4) -
        (encoded.endsWith("==") ? 2 : encoded.endsWith("=") ? 1 : 0);
}

export function validateKit(kit) {
    const normalized = normalizeKit(kit);
    const samplePieces = normalized.pieces.filter((piece) => piece.sample_data);
    const sampleBytes = samplePieces.reduce(
        (total, piece) => total + estimateSampleBytes(piece.sample_data), 0);
    const errors = [];
    const warnings = [];

    if (normalized.pieces.length > MAX_KIT_PIECES)
        errors.push(`A kit can contain at most ${MAX_KIT_PIECES} pieces.`);
    if (sampleBytes > MAX_SAMPLE_BYTES)
        errors.push(`Samples use ${formatBytes(sampleBytes)}, above the ${formatBytes(MAX_SAMPLE_BYTES)} limit.`);
    const notes = new Set();
    for (const piece of normalized.pieces) {
        if (notes.has(piece.midi_note))
            warnings.push(`MIDI note ${piece.midi_note} is assigned more than once.`);
        notes.add(piece.midi_note);
        if (piece.sample_data && piece.trim_end !== undefined &&
            piece.trim_start !== undefined && piece.trim_end <= piece.trim_start) {
            errors.push(`${piece.name} has an empty trim range.`);
        }
    }
    return {
        valid: errors.length === 0,
        errors,
        warnings,
        sampleBytes,
        sampleCount: samplePieces.length
    };
}

export function serializeKit(kit) {
    const normalized = normalizeKit(kit);
    const validation = validateKit(normalized);
    if (!validation.valid)
        throw new Error(validation.errors.join(" "));
    return JSON.stringify(normalized, null, 2);
}

export function formatBytes(bytes) {
    if (bytes < 1024)
        return `${bytes} B`;
    if (bytes < 1024 * 1024)
        return `${(bytes / 1024).toFixed(1)} KB`;
    return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}

export function dataUrlFromFile(file) {
    return new Promise((resolve, reject) => {
        const reader = new FileReader();
        reader.onerror = () => reject(reader.error || new Error("Unable to read sample."));
        reader.onload = () => resolve(String(reader.result));
        reader.readAsDataURL(file);
    });
}

export async function decodeAudioFile(file, audioContext) {
    const data = await file.arrayBuffer();
    const audioBuffer = await audioContext.decodeAudioData(data.slice(0));
    return {
        dataUrl: await dataUrlFromFile(file),
        audioBuffer,
        bytes: data.byteLength
    };
}
