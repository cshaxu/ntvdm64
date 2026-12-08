import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from './run-prepared-windows-desktop.mjs';

const { PackageRoot, InstallSource, InstallRoot, OutputRoot,
    Observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe') } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'OutputRoot'], ['InstallRoot', 'Observer']);
const release = path.join(repo, 'assets/release');
const out = path.resolve(OutputRoot);
const install = path.resolve(InstallRoot ?? freshGuestProbePath('95', InstallSource));
assert(!fs.existsSync(install) && !fs.existsSync(out), 'Use fresh guest and evidence paths');
const guest = name => path.join(install, name);
const log = name => path.join(out, name);
const original = guest('SYSTEM/IOSUBSYS/RMM.PDR');
const originalHash = '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0';
const image = log('RMMCHECK.EXE');
const witness = guest('PATCH/RMM.BIN');
const baseline = path.join(repo, 'build/.ninja/fixtures-x64');
const observer = fs.realpathSync(Observer);

let copy;
const results = [];
try {
    copy = await prepareGuestProbeCopy({ Version: '95', InstallSource, InstallRoot: install, OutputRoot: out,
        DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
    assert.equal((await runOwned(observer, ['--environment-check', '9', log('environment.txt')], { stdout: log('environment.log') })).exit,
        0, 'Win95 private desktop and audio environment unavailable');
    assert.equal(hashFile(original), originalHash, 'Unexpected original RMM.PDR');
    assert(!fs.existsSync(witness), 'Existing RMM witness');
    assert.equal((await buildFixture(['x64', 'win31-matrix'], { stdout: log('witness-build.log') })).exit, 0, 'RMM witness build failed');
    assert.equal((await buildFixture(['x64', 'win31-probe-paths'], { stdout: log('paths-build.log') })).exit, 0, 'Path binder failed');
    fs.copyFileSync(path.join(baseline, 'guest-probes/win31-matrix/RMMCHECK.EXE'), image, fs.constants.COPYFILE_EXCL);
    assert.equal((await runOwned(path.join(baseline, 'win31-probe-paths.exe'), ['--fields', image, '@W31_RMM_PATH@', witness],
        { stdout: log('rmm-path.log') })).exit, 0, 'RMM guest path binding failed');

    for (const dosonly of [0, 1]) {
        for (const multitask of [0, 1]) {
            const name = 'final-d' + dosonly + '-m' + multitask;
            const selection = dosonly === 0 && multitask === 0 ? ['install'] : ['select', '', name];
            await runGuestCommand('select-guest-launch', [install, out, '95', String(dosonly), String(multitask), ...selection],
                out, name + '-select.log');
            const adapter = guest('PATCH/rmmcmp95.386');
            const adapterHash = hashFile(adapter);
            assert.equal(adapterHash, hashFile(path.join(release, 'rmmcmp95.386')));
            const runtime = log(name);
            const matrix = await runPreparedWindowsDesktop({ PackageRoot, InstallRoot: install, Observer: observer, OutputRoot: runtime,
                Case: '386-dosonly' + dosonly, Windows95: true, WindowsProbeImage: image, TimeoutMs: 90000 });
            const diag = fs.readFileSync(witness);
            assert.equal(diag.length, 8);
            assert.deepEqual([diag.readUInt16LE(0), diag.readUInt16LE(2), diag.readUInt16LE(4)], [0x4d52, 1, 1], 'RMM queries not witnessed');
            assert.equal(hashFile(original), originalHash, 'RMM.PDR changed');
            fs.renameSync(witness, path.join(runtime, 'RMM.BIN'));
            fs.copyFileSync(guest('SYSTEM.INI'), path.join(runtime, 'selected-system.ini'));
            const row = { rmmSha256: originalHash, adapterSha256: adapterHash, ddt: 1, list: 1, dosonly, multitask,
                normalExit: matrix.normalExit, knownExitOne: matrix.knownExitOne };
            writeJson(path.join(runtime, 'rmm-receipt.json'), row);
            results.push(row);
            writeJson(log('result.json'), results);
        }
    }
} finally {
    try {
        for (const row of copy?.Original ?? []) assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Source changed: ' + row.path);
    } finally {
        removeGuestProbeCopy(install, out, InstallSource);
    }
}
console.log('PASS four Win95 RMM adapter profiles');
