import assert from "node:assert/strict";
import test from "node:test";
import {
    MAX_SAMPLE_BYTES,
    createDefaultKit,
    estimateSampleBytes,
    normalizeKit,
    serializeKit,
    validateKit
} from "../webapp/kit-editor/kit-editor.mjs";

test("normalizes hybrid kits without dropping synthesis pieces", () => {
    const kit = normalizeKit({
        name: "Hybrid",
        pieces: [
            { id: 0, name: "Kick", engine: "synthesis", midi_note: 36 },
            { id: 1, name: "Snare", engine: "pcm_playback", sample_path: "snare.wav", midi_note: 38 }
        ]
    });
    assert.equal(kit.pieces.length, 2);
    assert.equal(kit.pieces[0].engine, "synthesis");
    assert.equal(kit.pieces[1].sample_path, "snare.wav");
});

test("validates sample storage and duplicate MIDI mappings", () => {
    const kit = createDefaultKit();
    const encoded = `data:audio/wav;base64,${"A".repeat(1024)}`;
    kit.pieces = [
        { name: "A", midi_note: 36, sample_data: encoded },
        { name: "B", midi_note: 36, sample_data: encoded }
    ];
    const result = validateKit(kit);
    assert.equal(result.sampleBytes, estimateSampleBytes(encoded) * 2);
    assert.ok(result.warnings.some((warning) => warning.includes("36")));
    assert.equal(result.valid, true);
    kit.pieces.push({
        name: "Large",
        midi_note: 40,
        sample_data: `data:audio/wav;base64,${"A".repeat(MAX_SAMPLE_BYTES * 2)}`
    });
    assert.equal(validateKit(kit).valid, false);
});

test("serializes processing metadata and sample edits", () => {
    const kit = createDefaultKit();
    kit.processing.style_name = "DUSTY";
    kit.pieces = [{
        name: "Break slice",
        midi_note: 36,
        engine: "pcm_playback",
        sample_data: "data:audio/wav;base64,AAAA",
        trim_start: 0.1,
        trim_end: 0.8,
        parameters: { gain: 0.8 }
    }];
    const exported = JSON.parse(serializeKit(kit));
    assert.equal(exported.processing.style_name, "DUSTY");
    assert.equal(exported.pieces[0].trim_end, 0.8);
    assert.equal(exported.pieces[0].sample_data, "data:audio/wav;base64,AAAA");
});
