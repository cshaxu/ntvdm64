import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../../../support/fixture-process.mjs';
import { bitmap, stream } from './fixture.mjs';

export async function winlogo(argv, remaining) {
    const { Tool, Output } = fixtureOptions(['Tool', 'Output'], [], argv);
    const out = freshEvidence('Output', ['--output', Output]), rows = [];
    const source = path.join(out, 'source.io');
    async function check(name, input, expected, existing) {
        const output = path.join(out, name + '.bmp');
        fs.writeFileSync(source, input);
        if (existing) fs.writeFileSync(output, existing);
        const capture = {};
        const r = await runOwned(Tool, [source, output], {capture, timeout: remaining(10000)});
        assert.equal(r.exit === 0, Boolean(expected), name + ': ' + capture.stderr);
        assert.deepEqual(fs.readFileSync(source), input, 'Input changed: ' + name);
        if (expected || existing) assert.deepEqual(fs.readFileSync(output), expected ?? existing, name);
        else assert(!fs.existsSync(output), 'Failed extraction left output: ' + name);
        rows.push({name, exit:r.exit});
    }
    const image = bitmap(), padded = bitmap(2);
    for (const distance of [0, 1, 65, 321]) {
        const b = distance ? padded : image;
        await check('distance-' + distance, stream(b, distance, true), b);
    }
    const good = stream(image), marker = Buffer.from('keep');
    await check('existing-output', good, null, marker);
    // Split the BMP header across two independently compressed records.
    const cm = stream(Buffer.concat([Buffer.alloc(49144), image, Buffer.alloc(12)]), 1, false, true);
    await check('cm-spanning', cm, image);
    await check('cm-raw-prefix', Buffer.concat([Buffer.from([67,77,0,2,0,42,43]), cm.subarray(2)]), image);
    await check('cm-truncated', cm.subarray(0, -1));
    await check('cm-ambiguous', stream(Buffer.concat([image, image]), 1, false, true));
    await check('mixed-duplicate', Buffer.concat([good, cm]));
    const corrupt = Buffer.from(cm);
    corrupt[10] = 2;
    await check('cm-unknown-ds', corrupt);
    const over = Buffer.from(cm);
    over.writeUInt16LE(65535, 3);
    await check('cm-block-size', over);
    await check('cm-no-image', stream(Buffer.alloc(65536), 1, false, true));
    await check('empty', Buffer.alloc(0));
    await check('truncated', good.subarray(0, -1));
    await check('duplicate', Buffer.concat([good, good]));
    for (const [name, offset, value] of [['width',18,321],['compression',30,1],['small-bfsize',2,129077],
        ['large-bfsize',2,129079],['offset',10,1079],['image-size',34,127999],['colors',46,257]]) {
        const b = Buffer.from(image); b.writeUInt32LE(value, offset); await check(name, stream(b));
    }
    const bad = Buffer.from(good), ds = bad.indexOf('DS');
    bad[ds + 4] = 0; // A zero-distance backreference cannot precede any output.
    await check('zero-distance', bad);
    const invalidExtent = Buffer.from(good); invalidExtent.writeUInt16LE(0xffff, ds - 4);
    await check('invalid-block-extent', invalidExtent);
    for (const [name, bytes, exit] of [['me', image, 0], ['padded', padded, 0],
        ['partial', image.subarray(0, 129077), 2], ['missing', null, 1]]) {
        const input = path.join(out, name + '.sys');
        if (bytes) fs.writeFileSync(input, bytes);
        const capture = {};
        const r = await runOwned(Tool, ['--bitmap', input], {capture, timeout: remaining(10000)});
        assert.equal(r.exit, exit, name + ': ' + capture.stderr);
        if (bytes) assert.deepEqual(fs.readFileSync(input), bytes);
        rows.push({name, exit:r.exit});
    }
    writeJson(path.join(out, 'result.json'), {passed:true, cases:rows});
    console.log('PASS WINLOGO extraction and rejection: ' + rows.length + ' cases');
}
