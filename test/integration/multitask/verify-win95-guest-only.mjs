import { ownedDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { mapGuestDrive, guestWindowsPath, freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand } from '../run-prepared-windows-desktop.mjs';

const { PackageRoot, InstallSource, Observer, OutputRoot, Multitask = '0', RejectNativeImage } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'], ['Multitask', 'RejectNativeImage']);
assert(/^[01]$/.test(Multitask), 'Invalid multitask setting');
const gitRelease = path.join(repo, 'assets/release');
const observer = fs.realpathSync(Observer);
const install = freshGuestProbePath('95', InstallSource);
const out = path.resolve(OutputRoot);
assert(!fs.existsSync(out), 'Use a fresh evidence directory');
const log = name => path.join(out, name);
const patch = name => path.join(install, 'PATCH', name);

async function command(file, args, logName) {
    assert.equal((await runOwned(file, args, { stdout: log(logName), timeout: 30000 })).exit, 0, logName + ' failed');
}

function verifyDosStub(image) {
    const pe = fs.readFileSync(image);
    const header = pe.readUInt32LE(60);
    assert.equal(pe.toString('ascii', 0, 2), 'MZ');
    assert.equal(pe.readUInt32LE(header), 0x4550);
    assert.equal(pe.readUInt16LE(header + 4), 0x8664, 'Expected an AMD64 image');
    const stub = pe.readUInt16LE(8) * 16;
    assert.equal(pe.readUInt32LE(20), 0, 'Unexpected DOS entry point');
    assert.equal(pe.subarray(stub, stub + 14).toString('hex'), '0e1fba0e00b409cd21b8014ccd21', 'Unexpected DOS refusal stub');
}

let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '95', InstallSource, InstallRoot: install, OutputRoot: out,
        DriverImage: path.join(gitRelease, 'mltitask.386'), InstanceDriver: path.join(gitRelease, 'insignia.386') });
    requirePrivateDesktop(observer, log('environment.txt'));
    await runGuestCommand('select-guest-launch', [install, out, '95', '1', Multitask, 'install'], out, 'select-launch.log');
    assert.match(fs.readFileSync(patch('CONFIG.NT'), 'latin1'), /^\s*dosonly[ \t\r]*$/im);
    const ini = fs.readFileSync(path.join(install, 'SYSTEM.INI'), 'latin1');
    assert.match(ini, /^device=.*INSIGNIA\.386[ \t\r]*$/im);
    assert.equal(/^device=.*MLTITASK\.386[ \t\r]*$/im.test(ini), Multitask === '1');

    if (RejectNativeImage) {
        const image = fs.realpathSync(RejectNativeImage);
        verifyDosStub(image);
        await runGuestCommand('prepare-test-inputs', ['-GuestPatch', install, out, image, 'NATIVE.EXE'], out, 'native-stage.log');
        writeJson(log('native-image.json'), { sha256: hashFile(patch('NATIVE.EXE')), expectedDosExit: 1 });
    }
    assert.equal((await buildFixture(['x86', 'win95-guest-only'], { stdout: log('witness-build.log') })).exit, 0);
    const cache = path.join(repo, 'build/.ninja/fixtures-x86');
    const template = path.join(cache, 'guest-probes/win95-guest-only', RejectNativeImage ? 'REJECT.COM' : 'ONLY.COM');
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', install, out, template, 'ONLY.COM'], out, 'witness-stage.log');
    const fields = ['--fields', patch('ONLY.COM'), '@OUTPUT@', patch('ONLY.BIN')];
    if (RejectNativeImage) fields.push('@NATIVE@', patch('NATIVE.EXE'));
    await command(path.join(cache, 'win31-probe-paths.exe'), fields, 'path-binding.log');
    await command(path.join(gitRelease, 'PIF.EXE'), ['create', patch('ONLY.PIF'), '--title', 'Guest DOS',
        '--program', path.join(guestWindowsPath(install), 'PATCH/ONLY.COM'), '--directory', path.join(guestWindowsPath(install), 'PATCH'), '--arguments', '', '--config', '', '--autoexec', '',
        '--close-on-exit', '--w386-flags', '0x21002', '--min-memory', '128', '--max-memory', '640'], 'pif.log');
    await runGuestCommand('prepare-guest-witness', [install, out, '-', 'load', 'only'], out, 'load.log');

    const result = await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        mapGuestDrive(stage, install);
        const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') + ';' + process.env.SystemRoot,
            TEMP: patch('TEMP'), TMP: patch('TEMP'), ...ownedDesktop,
            MVDM_OBSERVER_SERIAL_NTVDM: path.join(binary, 'ntvdm.exe') };
        const controller = new AbortController();
        let ended = false;
        const pending = runOwned(observer, [path.join(process.env.SystemRoot, 'System32/cmd.exe'), install, log('observer.txt'),
            '/d', '/c', 'call', path.join(binary, 'run16.exe'), patch('WIN.PIF'), '--observation-timeout-ms', '90000'], {
            env, signal: controller.signal, timeout: 100000, stdout: log('observer.stdout'), stderr: log('observer.stderr')
        }).then(result => ({ result }), error => ({ error })).finally(() => { ended = true; });
        try {
            const deadline = Date.now() + 90000;
            const witness = patch('ONLY.BIN');
            while (!fs.existsSync(witness) && !ended && Date.now() < deadline) await delay(200);
            assert(!ended && fs.existsSync(witness), 'Guest DOS witness stopped before publishing PASS');
            const contents = fs.readFileSync(witness, 'ascii');
            assert.equal(contents, 'PASS');
            const users = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(Boolean).map(line => line.split('\t').at(-1));
            assert(users.some(image => path.basename(image).toLowerCase() === 'ntvdm.exe'), 'DOS worker was not live at the witness');
            assert(!users.some(image => path.basename(image).toLowerCase() === 'ntvwm.exe'), 'Unexpected native CUI worker');
            fs.copyFileSync(witness, log('ONLY.BIN'));
            return { guest: contents, multitask: Number(Multitask), nativeStub: Boolean(RejectNativeImage), users };
        } finally {
            controller.abort();
            await pending;
        }
    }, { retireOwnedUsers: true });
    writeJson(log('result.json'), result);
} finally {
    try {
        for (const row of copy?.Original ?? []) assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Source changed: ' + row.path);
    } finally {
        removeGuestProbeCopy(install, out, InstallSource);
    }
}
console.log('PASS Win95 guest DOS request, no native CUI worker');
