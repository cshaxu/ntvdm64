import assert from 'node:assert/strict';
import { toolFiles } from '../files.mjs';
import path from 'node:path';
import { fixtureOptions } from '../../../support/fixture-process.mjs';
import { cliCases } from '../cli.mjs';
import { bitmap, stream } from './fixture.mjs';

export async function winlogo(argv, remaining, files = toolFiles(false)) {
    const { fs, freshEvidence } = files;
    const { Tool, Output } = fixtureOptions(['Tool', 'Output'], [], argv);
    const out = freshEvidence('Output', ['--output', Output]), vectors = [];
    function check(name, input, expected, existing) {
        const source = path.join(out, name + '.io');
        const output = path.join(out, name + '.bmp');
        const direct = name === 'distance-0' || !!existing;
        fs.writeFileSync(source, input);
        if (existing) fs.writeFileSync(output, existing);
        vectors.push({ name, args: [source, output], direct, input,
            verify({ exit, stderr }) {
                assert.equal(exit === 0, Boolean(expected), name + ': ' + stderr);
                if (direct) assert.deepEqual(fs.readFileSync(source), input, 'Input changed: ' + name);
                if (expected || existing) assert.deepEqual(fs.readFileSync(output), expected ?? existing, name);
                else assert(!fs.existsSync(output), 'Failed extraction left output: ' + name);
            } });
    }
    const image = bitmap(), padded = bitmap(2);
    for (const distance of [0, 1, 65, 321]) {
        const b = distance ? padded : image;
        check('distance-' + distance, stream(b, distance, true), b);
    }
    const good = stream(image), marker = Buffer.from('keep');
    check('existing-output', good, null, marker);
    // Split the BMP header across two independently compressed records.
    const cm = stream(Buffer.concat([Buffer.alloc(49144), image, Buffer.alloc(12)]), 1, false, true);
    check('cm-spanning', cm, image);
    check('cm-raw-prefix', Buffer.concat([Buffer.from([67,77,0,2,0,42,43]), cm.subarray(2)]), image);
    check('cm-truncated', cm.subarray(0, -1));
    check('cm-ambiguous', stream(Buffer.concat([image, image]), 1, false, true));
    check('mixed-duplicate', Buffer.concat([good, cm]));
    const corrupt = Buffer.from(cm);
    corrupt[10] = 2;
    check('cm-unknown-ds', corrupt);
    const over = Buffer.from(cm);
    over.writeUInt16LE(65535, 3);
    check('cm-block-size', over);
    check('cm-no-image', stream(Buffer.alloc(65536), 1, false, true));
    check('empty', Buffer.alloc(0));
    check('truncated', good.subarray(0, -1));
    check('duplicate', Buffer.concat([good, good]));
    for (const [name, offset, value] of [['width',18,321],['compression',30,1],['small-bfsize',2,129077],
        ['large-bfsize',2,129079],['offset',10,1079],['image-size',34,127999],['colors',46,257]]) {
        const b = Buffer.from(image); b.writeUInt32LE(value, offset); check(name, stream(b));
    }
    const bad = Buffer.from(good), ds = bad.indexOf('DS');
    bad[ds + 4] = 0; // A zero-distance backreference cannot precede any output.
    check('zero-distance', bad);
    const invalidExtent = Buffer.from(good); invalidExtent.writeUInt16LE(0xffff, ds - 4);
    check('invalid-block-extent', invalidExtent);
    for (const [name, bytes, exit] of [['me', image, 0], ['padded', padded, 0],
        ['partial', image.subarray(0, 129077), 2], ['missing', null, 1]]) {
        const input = path.join(out, name + '.sys');
        const direct = name === 'me' || name === 'missing';
        if (bytes) fs.writeFileSync(input, bytes);
        vectors.push({ name, args: ['--bitmap', input], direct, input: bytes,
            verify(result) {
                assert.equal(result.exit, exit, name + ': ' + result.stderr);
                if (direct && bytes) assert.deepEqual(fs.readFileSync(input), bytes);
            } });
    }
    const driverSha256 = await cliCases(Tool, vectors, remaining, 10000, files);
    const rows = vectors.map(({ name, direct, result, verify }) => {
        verify(result);
        return { name, direct, exit: result.exit, elapsedMs: result.elapsedMs };
    });
    console.log('PASS WINLOGO extraction and rejection: ' + rows.length + ' cases');
    return { cases: rows, driverSha256 };
}
