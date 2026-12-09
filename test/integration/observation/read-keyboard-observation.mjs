import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions } from '../../support/fixture-process.mjs';

// The worker publishes kind last. Decode the file after it has exited.
const kinds = [null, ['KEY', 9], ['COUNT_BEFORE', 12], ['MARKER', 2], ['COUNT_AFTER', 2], ['PORT60', 7],
    ['HISTORY', 7], ['PREPEND', 6], ['RETURNED_KEY', 9], null, ['RESUME', 13], ['BIOS_BEFORE', 13],
    ['BIOS_AFTER', 13], ['BIOS_INSERT', 4]];
export function readKeyboardObservation(bytes) {
    assert(bytes.length >= 16, 'Truncated keyboard observation header');
    const magic = bytes.readUInt32LE(0);
    const count = bytes.readInt32LE(4);
    const dropped = bytes.readInt32LE(8);
    const capacity = bytes.readUInt32LE(12);
    assert(magic === 0x3144424b && capacity === 4096 && bytes.length === 16 + 64 * capacity, 'Invalid keyboard observation format');
    assert(dropped === 0 && count >= 0 && count <= capacity, 'Incomplete keyboard observation');
    return Array.from({ length: count }, (_, index) => {
        const offset = 16 + 64 * index;
        const format = kinds[bytes.readInt32LE(offset)];
        assert(format, 'Unpublished or invalid keyboard event ' + index);
        const [name, length] = format;
        const data = Array.from({ length }, (_, word) => bytes.readInt32LE(offset + 12 + 4 * word));
        return { Index: index, Kind: name, Tick: bytes.readUInt32LE(offset + 4), Thread: bytes.readUInt32LE(offset + 8),
            Data: data.join(',') };
    });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const { Path } = fixtureOptions(['Path']);
    console.log(JSON.stringify(readKeyboardObservation(fs.readFileSync(Path)), null, 2));
}
