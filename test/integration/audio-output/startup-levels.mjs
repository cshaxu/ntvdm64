import assert from 'node:assert/strict';

// Compare energy, not PCM bytes. The guest resamples and applies mixer gain.
export function referenceLevels(wav) {
    assert.equal(wav.toString('ascii', 0, 4), 'RIFF');
    assert.equal(wav.toString('ascii', 8, 12), 'WAVE');
    let format, pcm;
    for (let pos = 12; pos + 8 <= wav.length;) {
        const length = wav.readUInt32LE(pos + 4);
        const chunk = wav.subarray(pos + 8, pos + 8 + length);
        assert.equal(chunk.length, length);
        const id = wav.toString('ascii', pos, pos + 4);
        if (id === 'fmt ') format = chunk;
        if (id === 'data') pcm = chunk;
        pos += 8 + length + (length & 1);
    }
    assert(format && pcm && format.readUInt16LE() === 1, 'Expected startup PCM');
    const rate = format.readUInt32LE(4), step = format.readUInt16LE(12), bits = format.readUInt16LE(14);
    assert(rate >= 8000 && [8, 16].includes(bits) && step >= bits / 8);
    const levels = [];
    for (let bin = 1, start = 0; bin * rate * step <= pcm.length * 100; ++bin) {
        const end = Math.round(bin * rate / 100);
        let energy = 0;
        for (let i = start; i < end; ++i) {
            const v = bits === 8 ? (pcm[i * step] - 128) / 128 : pcm.readInt16LE(i * step) / 32768;
            energy += v * v;
        }
        levels.push(Math.sqrt(energy / (end - start)));
        start = end;
    }
    return levels;
}

function audible(levels) {
    const first = levels.findIndex(v => v > 0.0005);
    assert(first >= 0, 'No startup audio');
    return levels.slice(first, levels.findLastIndex(v => v > 0.0005) + 1);
}

function median(values) {
    values.sort((a, b) => a - b);
    return (values[4] + values[5]) / 2;
}

export function compareStartup(reference, capture) {
    const expected = audible(reference), got = audible(capture);
    assert(expected.length > 100 && got.length > 100, 'Short startup audio');
    const dips = [];
    for (let i = 10; i < got.length - 10; ++i) {
        const low = Math.min(median(got.slice(i - 10, i)), median(got.slice(i + 1, i + 11)));
        if (Math.max(got[i], 0.00001) * 20 < low) dips.push(i * 10);
    }
    // Compare the relative level contour in 20 equal segments, including both ends.
    const contour = levels => Array.from({length: 20}, (_, i) => {
        const part = levels.slice(Math.floor(i * levels.length / 20), Math.floor((i + 1) * levels.length / 20));
        return part.reduce((s, v) => s + v, 0) / part.length;
    });
    const x = contour(expected), y = contour(got);
    const norm = Math.hypot(...x) * Math.hypot(...y);
    const similarity = x.reduce((sum, value, i) => sum + value * y[i], 0) / norm;
    return {expectedMs: expected.length * 10, observedMs: got.length * 10, dips, similarity};
}

export function verifyStartup(result) {
    assert.equal(result.dips.length, 0, 'Startup audio dropouts at ms ' + result.dips);
    assert(Math.abs(result.observedMs - result.expectedMs) <= 120, 'Startup duration outside tolerance');
    assert(result.similarity >= 0.95, 'Startup envelope mismatch');
}
