import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const { RuntimeRoot, OutputRoot } = fixtureOptions(['RuntimeRoot', 'OutputRoot']);
const runtime = fs.realpathSync(RuntimeRoot);
const inputs = ['system32/NTIO.SYS', 'system.ini'].map(file => ({
    path: file, sha256: hashFile(path.join(runtime, file))
}));
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const fixtures = ['package-layout-fixture', 'softpc-firmware-resource-fixture',
    'softpc-wow-boot-environment-fixture', 'softpc-media-resource-fixture'];
const cases = [];
for (const architecture of ['x86', 'x64']) {
    const buildLog = path.join(out, architecture + '-build.log');
    const built = await buildFixture([architecture, 'package-resources'], { stdout: buildLog });
    assert.equal(built.exit, 0, 'Build failed; see ' + buildLog);
    const directory = path.join(out, architecture);
    const system = path.join(directory, 'system32');
    const flat = path.join(directory, 'flat');
    const flatSystem = path.join(flat, 'system32');
    for (const root of [system, flatSystem]) fs.mkdirSync(root, { recursive: true });
    fs.copyFileSync(path.join(runtime, 'system32/NTIO.SYS'), path.join(system, 'NTIO.SYS'));
    fs.copyFileSync(path.join(runtime, 'system32/NTIO.SYS'), path.join(flat, 'NTIO.SYS'));
    fs.copyFileSync(path.join(runtime, 'system.ini'), path.join(directory, 'system.ini'));
    for (const name of fixtures) {
        const exe = path.join(system, name + '.exe');
        fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-' + architecture, name + '.exe'), exe);
        const args = name === 'softpc-media-resource-fixture' ? [directory] : [];
        const stdout = path.join(directory, name + '.txt');
        const result = await runOwned(exe, args, { stdout });
        assert.equal(result.exit, 0, 'Failed; see ' + stdout);
        cases.push({ architecture, name, exit: result.exit, sha256: hashFile(exe), output: fs.readFileSync(stdout, 'utf8') });
    }
    const media = 'softpc-media-resource-fixture.exe';
    fs.copyFileSync(path.join(system, media), path.join(flatSystem, media));
    const stdout = path.join(directory, 'flat-media-rejection.txt');
    const result = await runOwned(path.join(flatSystem, media), [flat, '--flat-copy-only'], { stdout });
    assert.equal(result.exit, 0, 'Flat media rejection failed; see ' + stdout);
    cases.push({ architecture, name: 'flat-media-rejection', exit: result.exit });
}
writeJson(path.join(out, 'result.json'), { exit: 0, cases, inputs });
console.log('PASS ten x86/x64 package resource cases');
