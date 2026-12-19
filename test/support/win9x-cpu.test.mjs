import assert from 'node:assert/strict';
import {test} from 'node:test';
import {win9xCpuProfiles} from '../integration/setup/win9x-cpu.mjs';

test('Win9x boot matrix excludes only Me on SPC386 for both VMM32 formats', () => {
    const image = Buffer.alloc(0x104);
    image.write('MZ');
    image.writeUInt32LE(0x100, 0x3c);
    for (const format of ['W3', 'W4']) {
        image.write(format, 0x100);
        for (const version of [0x0400, 0x040a, 0x045a]) {
            image.writeUInt16LE(version, 0x102);
            assert.deepEqual(win9xCpuProfiles(image),
                version === 0x045a ? ['spc486'] : ['spc386', 'spc486']);
        }
    }
    assert.throws(() => win9xCpuProfiles(image.subarray(0, -1)), RangeError);
});
