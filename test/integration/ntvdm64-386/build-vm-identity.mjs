import assert from 'node:assert/strict';
import path from 'node:path';
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';
import { buildOwnedPath, cmdLine, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

export async function buildVmIdentity(output, kind, defines = []) {
    const image = buildOwnedPath(output);
    assert(['dos', 'retirement', 'reuse', 'controller'].includes(kind), 'Unknown VM identity probe');
    const cmd = cmdLine(path.join(repo, 'test/integration/setup/build-vm-identity.cmd'), [image, kind, defines.join(';')]);
    const receipt = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmd], {
        stdout: image + '.build.stdout.txt', stderr: image + '.build.stderr.txt',
        timeout: 300000, windowsVerbatimArguments: true,
        onSpawn: pid => writeJson(image + '.build.process.json', { pid, start: new Date().toISOString(), command: cmd })
    });
    fs.writeFileSync(image + '.build.exit.txt', String(receipt.exit) + '\n');
    assert.equal(receipt.exit, 0, 'Identity probe build failed: ' + image + '.build.stderr.txt');
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const [output, kind, ...defines] = process.argv.slice(2);
    assert(output && kind, 'Expected output, probe kind, and optional NASM defines');
    await buildVmIdentity(output, kind, defines);
}
