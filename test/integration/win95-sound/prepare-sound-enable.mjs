import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';

// The fixture needs an exact one-byte device change and an optional RGDB
// checksum update. Registry reserialization would change this control input.
const [input, output] = process.argv.slice(2);
assert(input && output && process.argv.length === 4, 'Usage: prepare-sound-enable.mjs INPUT OUTPUT');
assert(!fs.existsSync(output) && !fs.existsSync(output + '.json'), 'Candidate and receipt must be fresh');
const original = fs.readFileSync(input);
const data = Buffer.from(original);
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const u16 = offset => data.readUInt16LE(offset);
const u32 = offset => data.readUInt32LE(offset);
const magic = offset => data.toString('latin1', offset, offset + 4);

function checksum(start, size) {
    let sum = 0;
    for (let offset = start; offset < start + size; offset += 4) sum = (sum + u32(offset)) >>> 0;
    return sum;
}

function checkBlock(start, size, flags) {
    assert(size % 4 === 0 && start + size <= data.length, 'Invalid CREG checksum extent');
    if (u32(start + flags) & 4) assert.equal(checksum(start, size), 0, 'Invalid CREG checksum');
}

function parseDevice(entry, length) {
    assert(length >= 20, 'Truncated CREG entry');
    const keyLength = u16(entry + 12), valueCount = u16(entry + 14);
    const entryEnd = entry + length;
    let cursor = entry + 20 + keyLength;
    assert(cursor <= entryEnd, 'Truncated CREG key');
    const key = data.toString('latin1', entry + 20, cursor);
    const values = new Map(), duplicates = new Set();
    for (let index = 0; index < valueCount; ++index) {
        assert(cursor <= entryEnd - 12, 'Truncated value record');
        const kind = u32(cursor), nameBytes = u16(cursor + 8), count = u16(cursor + 10);
        const offset = cursor + 12 + nameBytes, end = offset + count;
        assert(end <= entryEnd, 'Truncated value contents');
        const name = data.toString('latin1', cursor + 12, offset);
        if (values.has(name)) duplicates.add(name);
        values.set(name, { kind, offset, count });
        cursor = end;
    }
    const nameOf = name => {
        const value = values.get(name);
        return value && data.toString('latin1', value.offset, value.offset + value.count).replace(/\0+$/, '');
    };
    if (nameOf('DeviceDesc') !== 'Creative Labs Sound Blaster' || nameOf('HardwareID') !== '*PNPB000') return;
    for (const name of ['DeviceDesc', 'HardwareID', 'ConfigFlags']) assert(!duplicates.has(name), 'Ambiguous device record');
    return { key, flags: values.get('ConfigFlags') };
}

assert(magic(0) === 'CREG' && u16(4) === 0 && u16(6) === 1 && magic(32) === 'RGKN', 'Expected a Win95 CREG hive');
let block = u32(8);
const indexSize = u32(36), blockCount = u16(16);
assert(indexSize >= 32 && block === 32 + indexSize, 'Invalid CREG index');
checkBlock(0, 32, 18);
checkBlock(32, indexSize, 16);
const devices = [];
for (let index = 0; index < blockCount; ++index) {
    assert(magic(block) === 'RGDB', 'Expected RGDB data block');
    const size = u32(block + 4), end = block + size;
    assert(size >= 32 && end <= data.length && u16(block + 14) === index, 'Invalid RGDB extent');
    checkBlock(block, size, 12);
    for (let entry = block + 32; entry < end;) {
        const length = u32(entry);
        if (!length) {
            assert(!data.subarray(entry, end).some(Boolean), 'Expected empty CREG tail');
            break;
        }
        assert(length >= 8 && entry + length <= end, 'Invalid CREG entry extent');
        if (u16(entry + 4) !== 65535) {
            const found = parseDevice(entry, length);
            if (found) devices.push({ ...found, block, size, entry });
        }
        entry += length;
    }
    block = end;
}
assert(block === data.length && devices.length === 1, 'Expected exactly one identified Sound Blaster device');
const [device] = devices;
const { flags, key, entry, size } = device;
const blockOffset = device.block;
assert(flags?.kind === 3 && flags.count === 4 && u32(flags.offset) === 5,
    'Expected previously disabled device ConfigFlags=5');
const valueOffset = flags.offset, oldValue = data.subarray(valueOffset, valueOffset + 4).toString('hex');
data[valueOffset] = 4;
if (u32(blockOffset + 12) & 4) {
    data.writeUInt32LE(0, blockOffset + 28);
    data.writeUInt32LE(-checksum(blockOffset, size) >>> 0, blockOffset + 28);
}
checkBlock(blockOffset, size, 12);
const changedOffsets = [];
for (let index = 0; index < data.length; ++index) {
    if (data[index] === original[index]) continue;
    assert(index === valueOffset || (index >= blockOffset + 28 && index < blockOffset + 32),
        'Unexpected candidate byte change: ' + index);
    changedOffsets.push(index);
}
assert(changedOffsets.includes(valueOffset));
const receipt = { input: path.resolve(input), output: path.resolve(output), inputSha256: sha(original),
    outputSha256: sha(data), keyLeaf: key, entryOffset: entry, valueOffset, oldValue,
    newValue: data.subarray(valueOffset, valueOffset + 4).toString('hex'), changedOffsets, blockOffset, blockSize: size };
fs.writeFileSync(output, data, { flag: 'wx' });
fs.writeFileSync(output + '.json', JSON.stringify(receipt, null, 2) + '\n', { flag: 'wx' });
console.log(JSON.stringify(receipt));
