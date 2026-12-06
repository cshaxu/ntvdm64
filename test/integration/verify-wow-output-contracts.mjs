import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { BuildRoot, PackageRoot } = fixtureOptions(['BuildRoot', 'PackageRoot']);
const output = buildOwnedPath(path.resolve(repo, BuildRoot));
fs.mkdirSync(output);
const build = await buildFixture(['x86', 'wow-output-contracts'], { stdout: path.join(output, 'build.log') });
assert.equal(build.exit, 0, 'WOW output fixture build failed');
const fixtureRoot = path.join(repo, 'build/.ninja/fixtures-x86');
const data = path.join(output, 'data');
fs.mkdirSync(data);
const inputs = [];
const results = [];
for (const name of ['embedding_root', 'fax_failure', 'font_output']) {
    const image = path.join(fixtureRoot, 'wow-output-' + name + '.exe');
    const stdout = path.join(output, name + '.txt');
    inputs.push({ image, sha256: hashFile(image) });
    const result = await runOwned(image, [], {
        cwd: output, stdout, stderr: path.join(output, name + '.err'), timeout: 10000,
        env: { ...process.env, T478_EMBEDDING_ROOT: data }
    });
    process.stdout.write(fs.readFileSync(stdout, 'utf8'));
    results.push({ name, exit: result.exit });
    assert.equal(result.exit, 0, 'WOW output contract failed: ' + name);
}
assert(!fs.existsSync(path.join(data, 'NTVDM.REG')), 'Embedding fixture did not retire its file');
const guest = path.join(output, 'GDIPROBE.EXE');
const assembly = await runOwned('nasm.exe', [
    '-f', 'bin', '-o', guest, path.join(repo, 'test/observation/win16_gdi_output.asm')
], { stdout: path.join(output, 'assembly.log'), timeout: 15000 });
assert.equal(assembly.exit, 0, 'GDI guest assembly failed');
const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
inputs.push({ image: guest, sha256: hashFile(guest) }, { image: observer, sha256: hashFile(observer) });
writeJson(path.join(output, 'hashes.json'), inputs);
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
