import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import { writeJson } from '../support/fixture-process.mjs';
import { checkedPath } from '../support/output-path.mjs';
import { encodeRgbPng } from './observation/rgb-png.mjs';

// CPU/View/Settings/Misc glyphs from the verified startup image, excluding the animated cursor.
const menu = '23cc9e02d7f682bd9963a2e85a4863c92c09967f8b7a6b6fcc1e0d4d75a3eeae';

function readFrame(path) {
    const data = fs.readFileSync(path);
    let start = 0;
    const [magic, dimensions, depth] = Array.from({ length: 3 }, () => {
        const end = data.indexOf(10, start);
        assert(end >= 0, 'Missing PPM header line: ' + path);
        const line = data.toString('latin1', start, end);
        start = end + 1;
        return line;
    });
    const extent = /^(\d+)\s+(\d+)$/.exec(dimensions);
    assert(magic === 'P6' && depth === '255' && extent, 'Unexpected graphics frame: ' + path);
    const width = Number(extent[1]), height = Number(extent[2]), scale = width / 320;
    assert(Number.isInteger(scale) && scale >= 1 && height === 200 * scale &&
        data.length - start === width * height * 3, 'Invalid graphics extent: ' + path);
    const stride = width * 3;
    const mask = Buffer.alloc(8 * 160);
    for (let y = 0; y < 8; ++y) {
        for (let x = 40; x < 200; ++x) {
            const from = start + (y * width + x) * scale * 3;
            mask[y * 160 + x - 40] = Number(Math.min(data[from], data[from + 1], data[from + 2]) > 120);
        }
    }
    const digest = createHash('sha256').update(mask).digest('hex');
    const rows = Buffer.alloc(height * (stride + 1));
    for (let y = 0; y < height; ++y) {
        data.copy(rows, y * (stride + 1) + 1, start + y * stride, start + (y + 1) * stride);
    }
    fs.writeFileSync(checkedPath(path.replace(/\.ppm$/, '.png')), encodeRgbPng(width, height, rows));
    return { path, width, height, menu_mask_sha256: digest, menu_present: digest === menu,
        menu_hidden: !mask.some(Boolean) };
}

export function verifyNesticleFrames(prefix) {
    const frames = ['before', 'hidden', 'restored'].map(phase => readFrame(prefix + '.graphics-' + phase + '.ppm'));
    const pass = frames[0].menu_present && frames[1].menu_hidden && frames[2].menu_present;
    writeJson(prefix + '.graphics-result.json', { pass, frames });
    assert(pass, 'NESticle menu pixels or Escape hide/restore did not match');
    return 'PASS NESticle rendered menu pixels and Escape hide/restore';
}
