import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {writeJson} from '../../support/fixture-process.mjs';

// Read the same W3/W4 version as W9XCORE. A staging path need not name the OS.
export function win9xCpuProfiles(image) {
    assert.equal(image.toString('ascii', 0, 2), 'MZ');
    const offset = image.readUInt32LE(0x3c);
    assert.match(image.toString('ascii', offset, offset + 2), /^W[34]$/);
    const version = image.readUInt16LE(offset + 2);
    if (version === 0x045a) return ['spc486']; // Me VMM executes CMPXCHG during boot.
    assert([0x0400, 0x040a].includes(version), 'Unknown VMM32 version');
    return ['spc386', 'spc486'];
}

export function selectWin9xCpu(root, profile, out) {
    const profiles = win9xCpuProfiles(fs.readFileSync(path.join(root, 'WINDOWS/SYSTEM/VMM32.VXD')));
    if (profile === undefined && profiles.length === 2) return true;
    const cpu = profile?.toLowerCase();
    assert(['spc386', 'spc486'].includes(cpu), 'Specify the package CPU with --cpu-profile spc386 or spc486');
    if (profiles.includes(cpu)) return true;
    const reason = 'Windows Me VMM requires CMPXCHG';
    writeJson(path.join(out, 'excluded.json'), {cpu, reason});
    console.log(`EXCLUDED ${cpu}: ${reason}`);
    return false;
}
