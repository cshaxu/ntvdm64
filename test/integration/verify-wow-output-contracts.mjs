import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { BuildRoot, PackageRoot } = fixtureOptions(['BuildRoot', 'PackageRoot']);
const output = buildOwnedPath(path.resolve(repo, BuildRoot));
fs.mkdirSync(output);
const results = [];
const guest = path.join(output, 'GDIPROBE.EXE');
const assembly = await runOwned('nasm.exe', [
    '-f', 'bin', '-o', guest, path.join(repo, 'test/integration/observation/win16_gdi_output.asm')
], { stdout: path.join(output, 'assembly.log'), timeout: 15000 });
assert.equal(assembly.exit, 0, 'GDI guest assembly failed');
const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
writeJson(path.join(output, 'hashes.json'), [
    { image: guest, sha256: hashFile(guest) },
    { image: observer, sha256: hashFile(observer) }
]);
requirePrivateDesktop(observer, path.join(output, 'environment.txt'));

await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
    const tests = path.join(runtime, 'tests');
    const report = path.join(output, 'gdi.txt');
    const launcher = path.join(binary, 'run16.exe');
    const result = await runOwned(observer, [
        launcher, tests, report, '--wait', path.join(tests, path.basename(guest)), '--observation-timeout-ms', '40000'
    ], {
        stdout: path.join(output, 'gdi-observer.txt'), timeout: 60000,
        env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' }
    });
    assert.equal(result.exit, 0, 'GDI startup observer failed');
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'GDI probe did not exit cleanly');
    const guestReceipt = 'GDIOK.DAT';
    fs.copyFileSync(path.join(tests, guestReceipt), path.join(output, guestReceipt), fs.constants.COPYFILE_EXCL);
    results.push({ name: 'win16-gdi-output', exit: result.exit, witness: guestReceipt, launcherSha256: hashFile(launcher) });
}, { freshPackageIdentity: true, testFiles: [guest], retireOwnedUsers: true });
writeJson(path.join(output, 'result.json'), results);
console.log('PASS Win16 GDI output and owned runtime cleanup');
