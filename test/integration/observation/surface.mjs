import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { withObserverProcess } from './test-input-event.mjs';

const header = 54;
const limit = 4096;

export function raster(frame) {
    assert(Buffer.isBuffer(frame) && frame.length >= header && frame.readUInt16LE(0) === 0x4d42 &&
        frame.readUInt32LE(2) === frame.length && frame.readUInt32LE(10) === header &&
        frame.readUInt32LE(14) === 40 && frame.readUInt16LE(26) === 1 &&
        frame.readUInt16LE(28) === 32 && frame.readUInt32LE(30) === 0, 'Invalid top-down BGRA header');
    const width = frame.readInt32LE(18), height = -frame.readInt32LE(22);
    assert(width > 0 && height > 0 && width <= limit && height <= limit &&
        frame.length === header + width * height * 4, 'Invalid surface extent');
    const pixels = frame.subarray(header);
    return { width, height, pixels, rgb: (x, y) => pixels.readUIntLE((y * width + x) * 4, 3) };
}

export function surfaceHash(frame, region) {
    const hash = createHash('sha256');
    if (!region) return hash.update(frame).digest('hex').toUpperCase();
    const { width, height, pixels } = raster(frame);
    const parts = region.split(',');
    assert(parts.length === 4 && parts.every(part => /^\s*\d+\s*$/.test(part)));
    const [left, top, right, bottom] = parts.map(Number);
    assert(left < right && top < bottom && right <= width && bottom <= height, 'Invalid surface crop');
    for (let y = top; y < bottom; ++y)
        hash.update(pixels.subarray((y * width + left) * 4, (y * width + right) * 4));
    return hash.digest('hex').toUpperCase();
}

// One request at a time. A pipe chunk can split the length or contain
// both the length and the first pixels. Do not decode binary data as text.
export async function readSurface(input, previous) {
    let frame, used = 0;
    const prefix = Buffer.alloc(4);
    for (;;) {
        const { value, done } = await input.next();
        assert(!done, 'Truncated surface response');
        let chunk = value;
        if (!frame) {
            const took = chunk.copy(prefix, used);
            used += took;
            if (used < 4) continue;
            const length = prefix.readUInt32LE();
            if (length === 1) {
                assert(previous?.length && chunk.length === took, 'Invalid repeated surface');
                return previous;
            }
            assert(length === 0 || (length >= header && length <= header + limit * limit * 4));
            frame = Buffer.allocUnsafe(length);
            chunk = chunk.subarray(took);
            used = 0;
        }
        assert(chunk.length <= frame.length - used, 'Oversized surface response');
        used += chunk.copy(frame, used);
        if (used === frame.length) {
            if (used) raster(frame);
            return frame;
        }
    }
}

export function withSurface(exe, pid, desktop, run) {
    return withObserverProcess(exe, [String(pid), desktop], async child => {
        const input = child.stdout[Symbol.asyncIterator]();
        // Consumers only inspect the returned frame. Keep history local to this pipe.
        let previous, shots = 0, saved = 0;
        const result = await run(async () => {
            const timer = setTimeout(() => child.kill(), 10000);
            try {
                child.stdin.write('S');
                const image = await readSurface(input, previous);
                shots++;
                if (image === previous) saved += image.length;
                previous = image;
                return image;
            } finally { clearTimeout(timer); }
        });
        if (process.env.NTVDM_TRACE_ENTRY) console.log('surface pid', pid, 'samples', shots, 'saved bytes', saved);
        return result;
    });
}

export function captureSurface(exe, pid, desktop) {
    return withSurface(exe, pid, desktop, shot => shot());
}

export function matchesSurface(frame, width, height, match) {
    if (!frame.length) return false;
    const view = raster(frame);
    return view.width === width && view.height === height && match(view.rgb, view.pixels);
}
