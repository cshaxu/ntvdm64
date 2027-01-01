import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { packageBinaryRoot, stageSystem32, verifiedPackageManifest } from './runtime-package.mjs';

const options = fixtureOptions(['BaselineRoot', 'BuildCache', 'Wow32', 'NativeWorker', 'NativeHook', 'NativeHook64', 'RunRoot'],
    ['NativeFrontend', 'NativeMonitor', 'NativeLauncher', 'NativeService']);
const run = freshEvidence('RunRoot', ['--run-root', options.RunRoot]);
const baseline = fs.realpathSync(options.BaselineRoot);
const fixture = path.join(run, 'baseline');
fs.cpSync(baseline, fixture, { recursive: true });
const registry = path.join(fixture, 'NTVDM.REG');
fs.writeFileSync(registry, 'S5-REGISTRY-PRESERVATION-FIXTURE', { flag: 'wx' });
const hash = hashFile(registry);
const { RunRoot, ...inputs } = options;
const common = Object.fromEntries(Object.entries(inputs).map(([name, value]) => [name, path.resolve(value)]));
const output = path.join(run, 'candidate');
const success = await stageSystem32({ ...common, BaselineRoot: fixture, OutputRoot: output }, path.join(run, 'candidate.log'));
assert.equal(success.exit, 0, 'Stage failed; see candidate.log');
const images = verifiedPackageManifest(output);
assert.equal(images.length, 13);
const selected = {
    'run16.exe': common.NativeLauncher, 'ntsrv.exe': common.NativeService, 'ntcon.exe': common.NativeFrontend,
    'ntvwm.exe': common.NativeWorker, 'ntmon.exe': common.NativeMonitor, 'wow32.dll': common.Wow32,
    'nthook32.dll': common.NativeHook, 'nthook64.dll': common.NativeHook64
};
for (const { name, sha256 } of images) {
    const source = selected[name.toLowerCase()] || path.join(common.BuildCache, name);
    assert.equal(hashFile(source), sha256, 'Staging changed linked bytes of ' + name);
}
const system = packageBinaryRoot(output);
assert.equal(system, path.join(output, 'system32'));
assert.equal(hashFile(path.join(system, 'NTVDM.REG')), hash);
assert(!fs.existsSync(path.join(output, 'NTVDM.REG')));
assert.equal(hashFile(registry), hash);
fs.copyFileSync(path.join(system, 'run16.exe'), path.join(output, 'run16.exe'), fs.constants.COPYFILE_EXCL);
assert.throws(() => packageBinaryRoot(output), /Mixed product binary layout/);
fs.unlinkSync(path.join(output, 'run16.exe'));

async function reject(name, overrides, expected, destination = path.join(run, name)) {
    const log = path.join(run, name + '.log');
    const result = await stageSystem32({ ...common, ...overrides, OutputRoot: destination }, log, { prepared: true });
    assert.notEqual(result.exit, 0, 'Stage unexpectedly accepted ' + name);
    assert(fs.readFileSync(log, 'utf8').includes(expected), 'Wrong staging rejection; see ' + log);
    return path.join(destination, 'product-system32-manifest.json');
}
fs.writeFileSync(path.join(fixture, 'system32/NTVDM.REG'), 'DIFFERENT-OVERLAY');
assert(!fs.existsSync(await reject('conflict', { BaselineRoot: fixture }, 'Conflicting Registry overlays')));
assert.equal(hashFile(registry), hash);
const negatives = [
    ['wrong-worker', { NativeWorker: common.Wow32 }, 'Wrong PE machine input: ntvwm.exe'],
    ['missing-hook64', { NativeHook64: '' }, 'Native worker requires both Hooks'],
    ['outside-worker', { NativeWorker: 'O:\\winnt\\system32\\ntvwm.exe' }, 'Native worker requires both Hooks'],
    ['outside-diagnostic', { DiagnosticNtvdm: path.join(repo, 'assets/release/core/ntvdm.exe') }, 'Require a build-owned diagnostic NTVDM image and link map'],
    ['missing-diagnostic-map', { DiagnosticNtvdm: path.join(run, 'absent.exe') }, 'Require a build-owned diagnostic NTVDM image and link map'],
    ['missing-vcdex', { Vcdex: path.join(run, 'absent.dll') }, 'Wrong PE machine input: VCDEX.DLL'],
];

if (common.NativeFrontend) {
    negatives.push(
        ['wrong-frontend-machine', { NativeFrontend: common.Wow32 }, 'Wrong PE machine input: ntcon.exe'],
        ['outside-build-frontend', { NativeFrontend: 'O:\\winnt\\system32\\ntcon.exe' },
            'Native frontend requires the native worker and a build-owned input']);
}
if (common.NativeMonitor) {
    // Make the unselected x64 cache case deterministic even with an x86 host cache.
    // Retain all inputs consulted before monitor selection.
    const nativeCache = path.join(run, 'monitor-negative-cache');
    fs.mkdirSync(nativeCache);
    for (const name of ['NTVDMD.DLL', 'VJOY.DLL', 'VCDEX.DLL', 'ntvdm.exe']) {
        fs.copyFileSync(path.join(common.BuildCache, name), path.join(nativeCache, name));
    }
    for (const name of ['run16.exe', 'ntsrv.exe']) fs.copyFileSync(path.join(nativeCache, 'ntvdm.exe'), path.join(nativeCache, name));
    fs.copyFileSync(common.NativeMonitor, path.join(nativeCache, 'ntmon.exe'));
    negatives.push(
        ['wrong-monitor-machine', { NativeMonitor: common.Wow32 }, 'Wrong PE machine input: ntmon.exe'],
        ['missing-native-selection', { NativeMonitor: '', NativeLauncher: '', NativeService: '',
            BuildCache: nativeCache
        }, 'Wrong PE machine input: ntmon.exe'],
        ['outside-build-monitor', { NativeMonitor: 'O:\\winnt\\system32\\ntmon.exe' },
            'Native monitor requires the native frontend and a build-owned input']);
}
for (const [name, overrides, expected] of negatives) {
    assert(!fs.existsSync(await reject(name, overrides, expected)), 'Rejected package has completion manifest');
}
const manifest = path.join(output, 'product-system32-manifest.json');
const before = hashFile(manifest);
await reject('existing', {}, 'fresh repository-build staging root', output);
assert.equal(hashFile(manifest), before, 'Existing stage was not preserved');
writeJson(path.join(run, 'results.json'), { components: 13, overlayMovedByteExactly: true, sourcePreserved: true,
    mixedLayoutRejected: true, conflictingOverlaysRejected: true, rejectedCases: negatives.map(([name]) => name) });
console.log('PASS system32 staging, unchanged images, registry preservation and rejection cases');
