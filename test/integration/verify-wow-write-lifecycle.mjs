import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, BuildRoot, Observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'),
    RuntimeImages = 'run16.exe,ntsrv.exe,ntcon.exe,ntvdm.exe,ntvwm.exe' } =
    fixtureOptions(['PackageRoot', 'BuildRoot'], ['Observer', 'RuntimeImages']);
const runtimeImages = RuntimeImages.split(',');
const supported = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
assert(runtimeImages.every(name => supported.includes(name.toLowerCase())), 'Unsupported runtime image');
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const preparation = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
    'wow-app', '--output-root', out, '--name', 'write-lifecycle'], { stdout: path.join(out, 'prepare.txt'), timeout: 130000 });
assert.equal(preparation.exit, 0, 'WRITE fixture preparation failed');

await withPhysicalRuntimeStage(packageRoot, observer, async (stage, binary) => {
    const files = [path.join(stage, 'WRITE.EXE'), ...['run16.exe', 'ntvdm.exe', 'WOW32.DLL'].map(name => path.join(binary, name))];
    writeJson(path.join(out, 'inputs.json'), files.map(file => ({ file: path.relative(stage, file), sha256: hashFile(file) })));
    const env = { ...process.env, TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_WOW_WINDOW_TRACE_PATH: path.join(out, 'windows.txt'),
        MVDM_WOW_REGISTRATION_TRACE_PATH: path.join(out, 'registration.txt'),
        MVDM_WOW_DISPATCH_TRACE_PATH: path.join(out, 'dispatch.txt') };
    const result = await runOwned(path.join(out, 'probe.exe'), [stage], { stdout: path.join(out, 'probe.txt'), env, timeout: 130000 });
    writeJson(path.join(out, 'probe-process.json'), result);
    assert.equal(result.exit, 0, 'WRITE restart lifecycle probe failed');
}, { runtimeImages, retireOwnedUsers: true });

const witness = 'PASS WRITE edit, save with content verification and normal close across clean restart';
fs.writeFileSync(path.join(out, 'result.txt'), witness + '\n');
console.log(witness);
