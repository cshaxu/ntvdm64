// Offline DS decoder adapted from the retained MIT contribution by Jaroslav Hensl,
// JHRobotics/patcher9x pe/ds_decompress.c, b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e.
// See src/addon/win95-drv/compat95-sys/DS-LICENSE.txt.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const inputHash = '325695a4b4022a6fb373263d41e51f8ca0947f449dba61741eafaabc8ad34673';
const sha = bytes => createHash('sha256').update(bytes).digest('hex');

function decode(stream, size) {
    let bit = 0, output = 0;
    const bytes = Buffer.alloc(size);
    function take(count) {
        assert(bit + count <= stream.length * 8, 'Truncated DS stream');
        let value = 0;
        for (let index = 0; index < count; ++index, ++bit)
            value |= ((stream[bit >>> 3] >>> (bit & 7)) & 1) << index;
        return value;
    }
    while (output < size) {
        const tag = take(2);
        if (tag === 1 || tag === 2) {
            bytes[output++] = take(7) | (tag === 1 ? 128 : 0);
            continue;
        }
        const distance = tag === 0 ? take(6) : take(1) === 0 ? take(8) + 64 : take(12) + 320;
        if (distance === 4415) continue;
        assert(distance > 0 && distance <= output, 'Invalid DS distance');
        let zeros = 0;
        while (take(1) === 0) assert(++zeros <= 8, 'Invalid DS length');
        const count = (1 << zeros) + take(zeros) + 1;
        assert(output + count <= size, 'DS output overflow');
        for (let index = 0; index < count; ++index, ++output) bytes[output] = bytes[output - distance];
    }
    return bytes;
}

const { IoSys, Output } = fixtureOptions(['IoSys', 'Output']);
const data = fs.readFileSync(IoSys);
const identity = sha(data);
assert.equal(identity, inputHash, 'Unsupported IO.SYS identity');
let position = 0x1b830;
const chunks = [];
for (;;) {
    const size = data.readUInt16LE(position), decodedBytes = data.readUInt16LE(position + 2);
    assert((size & 0x8000) && data.toString('latin1', position + 4, position + 8) === 'DS\0\0', 'Invalid logo block');
    const end = position + 4 + (size & 0x7fff);
    assert(position + 8 <= end && end <= data.length && decodedBytes > 0 && decodedBytes <= 8192, 'Invalid logo block extent');
    chunks.push(decode(data.subarray(position + 8, end), decodedBytes));
    position = end;
    if (decodedBytes !== 8192) break;
}
const bitmap = Buffer.concat(chunks);
assert(bitmap.length === 129078 && bitmap.toString('ascii', 0, 2) === 'BM' && bitmap.readInt32LE(18) === 320 &&
    bitmap.readInt32LE(22) === 400 && bitmap.readUInt16LE(26) === 1 && bitmap.readUInt16LE(28) === 8 &&
    bitmap.readUInt32LE(30) === 0, 'Expected 320x400 uncompressed 8-bit bitmap');
fs.writeFileSync(Output, bitmap, { flag: 'wx' });
console.log(JSON.stringify({ inputSha256: identity, outputSha256: sha(bitmap), bytes: bitmap.length, width: 320, height: 400 }));
