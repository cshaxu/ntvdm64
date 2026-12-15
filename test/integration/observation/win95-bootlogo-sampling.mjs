import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import { writeJson } from '../../support/fixture-process.mjs';

const symbols = ['_sc', '_PCDisplay', '_EGA_GRAPH', '_paint_screen', '_DAC', '_Start_of_M_area', '_Length_of_M_area'];
const fields = ['info', 'pixels', 'width', 'height', 'pitch', 'chain4', 'seq4', 'actual_pitch', 'colour256'];
const driverFields = ['logo_active', 'logo_timer_hooked', 'logo_frames', 'logo_stopped_frames', 'logo_handoffs'];

export function bootLogoSampler(executable, at) {
    const map = fs.readFileSync(at('current-worker.map'), 'utf8');
    const preferred = map.match(/Preferred load address is ([0-9a-f]+)/i);
    assert(preferred, 'Worker MAP has no preferred load address');
    const imageBase = parseInt(preferred[1], 16);
    const addresses = new Map([...map.matchAll(/^[ \t]*[0-9a-f]+:[0-9a-f]+[ \t]+(\S+)[ \t]+([0-9a-f]+)[ \t]/gmi)]
        .map(([, name, address]) => [name, parseInt(address, 16)]));
    const layout = JSON.parse(fs.readFileSync(at('layout.json'), 'utf8'));
    const listing = fs.readFileSync(at('w9xcore-sys.lst'), 'utf8');
    const driver = fs.readFileSync(at('w9xcore.sys'));
    const offsets = driverFields.map((label, index) => {
        const match = listing.match(new RegExp('^[ \\t]*\\d+[ \\t]+([0-9a-fA-F]{8})[ \\t]+\\S+[ \\t]+.*?\\b' +
            label + '\\s+' + (index < 2 ? 'db' : 'dw') + '\\b', 'm'));
        assert(match, 'Missing driver field ' + label);
        const offset = parseInt(match[1], 16);
        assert(offset + (index < 2 ? 1 : 2) <= driver.length, 'Driver field outside binary: ' + label);
        return offset;
    });
    const request = Buffer.alloc(100);
    const values = [...symbols.map(name => addresses.get(name) - imageBase), ...fields.map(name => layout[name]), ...offsets];
    for (const [index, value] of values.entries()) {
        assert(Number.isInteger(value) && value >= 0 && value <= 0xffffffff, 'Invalid sampler parameter ' + index);
        request.writeUInt32LE(value, 4 * index);
    }
    assert.equal(driver.toString('ascii', 10, 18), 'W95COMP$');
    driver.copy(request, 4 * values.length, 4, 18);
    const requestPath = at('sampler.bin');
    fs.writeFileSync(requestPath, request, { flag: 'wx' });

    const logo = fs.readFileSync(at('LOGO.SYS'));
    const wanted = Buffer.alloc(640 * 400);
    for (let y = 0; y < 400; ++y) {
        for (let x = 0; x < 320; ++x) {
            const pixel = logo[1078 + (399 - y) * 320 + x];
            wanted.fill(pixel, y * 640 + x * 2, y * 640 + x * 2 + 2);
        }
    }
    const palette = Buffer.from(Array.from({ length: 768 },
        (_, index) => logo[54 + Math.floor(index / 3) * 4 + 2 - index % 3] >> 2));
    const ring = palette.subarray(236 * 3);
    const phases = Array.from({ length: 20 }, (_, phase) =>
        Buffer.concat([ring.subarray(phase * 3), ring.subarray(0, phase * 3)]));

    return (pid, worker, prefix) => {
        const sample = spawnSync(executable, [String(pid), worker, requestPath],
            { windowsHide: true, timeout: 10000, maxBuffer: 70 * 1024 * 1024 });
        if (sample.error) throw sample.error;
        if (sample.status !== 0) {
            fs.writeFileSync(prefix + '.capture.txt', 'Sampler exit ' + sample.status + '\n');
            assert(sample.status === 65 || sample.status === 66, 'Sampler rejected its arguments or stage');
            return undefined; // The worker may have changed modes or exited between snapshots.
        }
        const data = sample.stdout;
        const header = 80;
        const raw = data.subarray(header + 768);
        assert(data.length >= header + 768, 'Truncated native sample');
        const words = Array.from({ length: 20 }, (_, index) => data.readUInt32LE(4 * index));
        const [base, width, , depth, stride, scWidth, scHeight, paint, pitch, chain4, seq4, actual_pitch, colour256] = words;
        const height = data.readInt32LE(8);
        assert(raw.length === stride * Math.abs(height), 'Incorrect sampled pixel count');
        const actualPalette = data.subarray(header, header + 768);
        const rowNonzero = new Array(Math.abs(height)).fill(0);
        const values = new Map();
        for (let offset = 0; offset < raw.length; ++offset) {
            const pixel = raw[offset];
            if (pixel) ++rowNonzero[Math.floor(offset / stride)];
            values.set(pixel, (values.get(pixel) ?? 0) + 1);
        }
        const phase = actualPalette.subarray(0, 236 * 3).equals(palette.subarray(0, 236 * 3))
            ? phases.findIndex(candidate => actualPalette.subarray(236 * 3).equals(candidate)) : -1;
        const hex = value => '0x' + value.toString(16);
        const frame = {
            pid: Number(pid), base: hex(base), width, height, depth, stride, scWidth, scHeight, paint: hex(paint),
            nonzero: rowNonzero.reduce((total, count) => total + count, 0),
            rowsNonzero: rowNonzero.filter(Boolean).length, rowNonzero,
            topValues: [...values].sort((a, b) => b[1] - a[1]).slice(0, 12),
            pc: { pitch, chain4, seq4 }, ega: { actual_pitch, colour256 },
            logoExact: width === 640 && Math.abs(height) === 400 && depth === 8 && raw.equals(wanted),
            palettePhase: phase < 0 ? null : phase,
            paletteSha256: createHash('sha256').update(actualPalette).digest('hex'),
            driver: { ...Object.fromEntries(driverFields.map((name, index) => [name, words[13 + index]])),
                timerVectorOwned: Boolean(words[18]), videoVectorOwned: Boolean(words[19]) }
        };
        if (frame.logoExact) fs.writeFileSync(prefix + '.dib.bin', raw);
        writeJson(prefix + '.json', frame);
        return frame;
    };
}
