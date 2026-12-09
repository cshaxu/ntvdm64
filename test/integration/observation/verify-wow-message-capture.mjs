import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { EvidenceRoot } = fixtureOptions(['EvidenceRoot']);
const out = freshEvidence('EvidenceRoot', ['--evidence-root', path.resolve(repo, EvidenceRoot)]);
const sources = [fileURLToPath(import.meta.url), path.join(repo, 'test/integration/observation/wow_message_capture_control.c'),
    path.join(repo, 'test/integration/setup/wow-message-probes.cmake')].map(file => ({ file, sha256: hashFile(file) }));
const observations = [];
const unproved = [];
const host = { os: os.release(), user32: {} };
const steps = [];
writeJson(path.join(out, 'source-inputs.json'), sources);

try {
    for (const architecture of ['x86', 'x64']) await verifyArchitecture(architecture);
    for (const row of sources) assert.equal(hashFile(row.file), row.sha256, 'Source changed during observation');
    writeJson(path.join(out, 'observations.json'), observations);
    writeJson(path.join(out, 'result.json'), {
        nativeObservationComplete: true, host, retainedDefaultCases: 8, extendedCases: 20, runtimeAcceptance: false,
        allExtendedOutputsHavePrivateStorage: unproved.length === 0, unprovedDirectOutput: unproved,
        limit: 'This observation describes the recorded native USER builds.'
    });
    console.log('PASS 28 native USER message-capture observations');
} catch (error) {
    fs.writeFileSync(path.join(out, 'error.txt'), String(error.stack ?? error) + '\n');
    throw error;
} finally {
    writeJson(path.join(out, 'steps.json'), steps);
}

async function owned(name, image, args, timeout) {
    const stdout = path.join(out, name + '.out');
    const result = await runOwned(image, args, { stdout, stderr: path.join(out, name + '.err'), timeout });
    steps.push({ name, image, args, timeout, ...result });
    assert.equal(result.exit, 0, name + ' failed');
    return fs.readFileSync(stdout, 'utf8');
}

async function verifyArchitecture(arch) {
    const configured = await buildFixture([arch, 'wow_capture_native_control'], { stdout: path.join(out, 'build-' + arch + '.out') });
    steps.push({ name: 'build-' + arch, ...configured });
    assert.equal(configured.exit, 0, 'Native probe build failed');
    const build = path.join(repo, 'build/.ninja', 'msvc-' + arch + '-release');
    const cache = path.join(build, 'CMakeCache.txt');
    const ninja = fs.readFileSync(cache, 'utf8').match(/^CMAKE_MAKE_PROGRAM:[^=]+=(.+)\r?$/m)?.[1].trim();
    assert(ninja, 'Configured Ninja path missing');
    const graph = await owned(arch + '-commands', ninja, ['-C', build, '-t', 'commands', 'message-probes/MSGCAPTURE.exe'], 10000);
    assert(/wow_message_capture_control\.c/.test(graph) && /\/O2\b/.test(graph) && /[-/]MT\s/.test(graph) &&
        /\/W4\b/.test(graph) && /\/WX\b/.test(graph) && !/src[/\\](mvdm|wow32-dll)[/\\]/.test(graph),
        'Require a native-only Release/MT strict probe graph');
    const probe = path.join(build, 'message-probes/MSGCAPTURE.exe');
    const bytes = fs.readFileSync(probe);
    assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), arch === 'x86' ? 0x14c : 0x8664, 'Probe width mismatch');
    writeJson(path.join(out, arch + '-artifact-inputs.json'), [probe, path.join(build, 'build.ninja'), cache]
        .map(file => ({ file, sha256: hashFile(file) })));
    const version = (await owned(arch + '-user-version', probe, ['--user-version'], 10000)).trim();
    assert.match(version, /^\d+\.\d+\.\d+\.\d+$/);
    const user32 = path.join(process.env.SystemRoot, arch === 'x86' ? 'SysWOW64' : 'System32', 'user32.dll');
    host.user32[arch] = { version, file: user32, sha256: hashFile(user32) };
    for (const mode of ['default', 'extended']) {
        const text = await owned(arch + '-' + mode, probe, mode === 'extended' ? ['--extended'] : [], 180000);
        verifyRows(text, arch, mode);
    }
}

function verifyRows(text, arch, mode) {
    const rows = Array.from(text.matchAll(/^message=([0-9A-F]+) bits=(\d+) alias=(\d+) data_alias=(\d+).*capture_write=(\d+) full_return=1\r?$/gm));
    const details = Array.from(text.matchAll(/^detail case=(\d+) message=([0-9A-F]+) wparam=(\d+) nested_write=(\d+) nested_required=(\d+)\r?$/gm));
    const extended = mode === 'extended';
    assert(/^errors=0\r?$/m.test(text) && rows.length === (extended ? 10 : 4), 'Incomplete native capture observations');
    if (extended) assert.equal(details.length, 10, 'Missing extended case identities');
    for (const [index, row] of rows.entries()) {
        const [line, message, bits, alias, dataAlias, captureWrite] = row;
        assert.equal(bits, arch === 'x86' ? '32' : '64', 'Reported width mismatch');
        const privateOutputStorage = alias === '0' && captureWrite === '1';
        if (index < 3) assert(privateOutputStorage, 'Retained output capture regressed');
        const detail = extended ? details[index] : null;
        if (detail) assert(Number(detail[1]) === index && detail[2] === message, 'Extended case order mismatch');
        const nestedRequired = detail?.[5] === '1';
        const privateNestedStorage = !nestedRequired || (dataAlias === '0' && detail[4] === '1');
        const copyout = line.match(/output_at_reply=(-?\d+)/);
        assert(copyout, 'Missing early reply output observation');
        const fact = { arch, mode, index, message, inputOnly: message === '004A', privateOutputStorage, nestedRequired,
            privateNestedStorage, outputAtReply: Number(copyout[1]) };
        observations.push(fact);
        if (extended && !fact.inputOnly && (!privateOutputStorage || !privateNestedStorage)) unproved.push(fact);
    }
}
