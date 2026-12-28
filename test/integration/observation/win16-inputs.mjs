import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { buildOwnedPath, hashFile, writeJson } from '../../support/fixture-process.mjs';

// The lane starts its Node children with the same token and tool search path.
export function probeTools() {
    const query = (exe, args, timeout) => execFileSync(path.join(process.env.SystemRoot, 'System32', exe),
        args, { encoding: 'utf8', timeout });
    const token = query('whoami.exe', ['/groups', '/fo', 'csv', '/nh'], 15000);
    const integrity = /\bS-1-16-\d+\b/.exec(token)?.[0];
    assert.equal(integrity, 'S-1-16-8192', 'Require desktop-capable medium token');
    const assembler = query('where.exe', ['nasm.exe'], 10000).split(/\r?\n/)[0];
    return { pid: process.pid, host: process.execPath, integrity, assembler };
}

let local;
export function recordProbeTools(root, lane) {
    const tools = lane ? JSON.parse(lane) : local ??= probeTools();
    if (lane) assert.equal(tools.pid, process.ppid, 'Unrelated Win16 runner');
    assert.equal(tools.integrity, 'S-1-16-8192');
    writeJson(path.join(root, 'runner-context.json'), { ...tools, provider: tools.pid,
        pid: process.pid, host: process.execPath, script_sha256: hashFile(process.argv[1]) });
    return tools.assembler;
}

// Only fresh probe evidence. Guest installations use the separate owned copier.
export function copyProbeInputs(root, pairs) {
    buildOwnedPath(root);
    assert(pairs.length && pairs.length % 2 === 0);
    for (let i = 0; i < pairs.length; i += 2) {
        const leaf = pairs[i + 1];
        assert.match(leaf, /^[a-z0-9_.-]+$/i);
        assert(leaf !== '.' && leaf !== '..');
        fs.copyFileSync(pairs[i], buildOwnedPath(path.join(root, leaf)), fs.constants.COPYFILE_EXCL);
    }
}
