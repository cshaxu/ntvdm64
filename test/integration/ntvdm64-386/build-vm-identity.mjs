import assert from 'node:assert/strict';
import path from 'node:path';
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';
import { buildOwnedPath, cmdLine, fixtureOptions, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import inputs from '../../../src/addon/test/win16/ntvdm64-386/inputs.mjs';

const required = ['DriverImage', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'];
export function identityOptions(switches, values, argv = process.argv.slice(2)) {
    const flags = {}, named = [];
    for (let i = 0; i < argv.length; i++) {
        const flag = switches.find(name => ['-' + name.toLowerCase(),
            '--' + name.replace(/[A-Z]/g, (c, index) => (index ? '-' : '') + c.toLowerCase())].includes(argv[i].toLowerCase()));
        if (flag) {
            assert(!flags[flag], 'Duplicate switch: ' + argv[i]);
            flags[flag] = true;
        } else named.push(argv[i], argv[++i]);
    }
    return { ...fixtureOptions(required, values, named), ...flags };
}

// NASM flag order is immaterial for independent feature switches.
function identityTemplate(kind, defines) {
    const source = 'dos/ntvdm64-386/dos-' + (kind === 'dos' ? 'identity' : kind) + '.asm';
    let flags = [...defines].sort().join(' ');
    // These two aliases produce byte-identical images.
    if (flags === '-DCONTINUATION=1 -DORDERED_COMMAND=1 -DREAL_COMMAND=1')
        flags = '-DCONTINUATION=1 -DCUSTOM_COMMAND=1 -DREAL_COMMAND=1';
    if (flags === '-DCONTINUATION=1 -DNESTED_COMMAND=1 -DNESTED_MAP_MISSING=1 -DREAL_COMMAND=1')
        flags = '-DCONTINUATION=1 -DNESTED_COMMAND=1 -DREAL_COMMAND=1';
    for (const [file, [asm, ...args]] of Object.entries(inputs))
        if (asm === source && args.sort().join(' ') === flags) return path.join(repo, 'assets/test/dos', file);
    throw Error('Missing precompiled ' + kind + ' identity image for ' + flags);
}

export async function buildVmIdentity(output, kind, defines = []) {
    const image = buildOwnedPath(output);
    assert(['dos', 'retirement', 'reuse', 'controller'].includes(kind), 'Unknown VM identity probe');
    if (kind !== 'controller')
        return fs.copyFileSync(identityTemplate(kind, defines), image, fs.constants.COPYFILE_EXCL);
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
