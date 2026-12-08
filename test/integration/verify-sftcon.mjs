import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { verifyGuestDesktopStartup } from './verify-guest-desktop-startup.mjs';

const { PackageRoot, Observer, OutputRoot, Case, InstallSource, ProbeInstallRoot } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot'], ['Case', 'InstallSource', 'ProbeInstallRoot']);
if (Case === 'WINSTD' || Case === 'WIN386') {
    assert(InstallSource, 'Supply the installed Win31 source for Windows cases');
    await verifyGuestDesktopStartup({ Case: Case === 'WINSTD' ? 'win31-standard' : 'win31-enhanced',
        PackageRoot, Observer, OutputRoot, InstallSource, ProbeInstallRoot });
} else {
    await verifyDosProfiles();
}

async function verifyDosProfiles() {
    const profiles = {
        SFTTEST: { drivers: ['KRNLEXEC.SYS', 'SFTCON.SYS'], marker: 'SFT.OK', other: 'SFT.BAD', phase: 6 },
        NODRIVER: { drivers: ['KRNLEXEC.SYS'], marker: 'SFT.BAD', other: 'SFT.OK', phase: 1 },
        KRNTEST: { drivers: ['KRNLEXEC.SYS'], marker: 'KRN.OK', other: 'KRN.BAD', exit: 0, program: 'KRNPROBE.COM' },
        KRNNODRIVER: { drivers: [], marker: 'KRN.BAD', other: 'KRN.OK', exit: 1, program: 'KRNPROBE.COM' }
    };
    assert(!Case || Case === 'DOSALL' || Object.hasOwn(profiles, Case), 'Unknown DOS driver case');
    const selected = Case === 'DOSALL' ? Object.keys(profiles) : Case ? [Case] : ['SFTTEST', 'NODRIVER'];
    const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const observer = fs.realpathSync(Observer);
    const release = path.join(repo, 'assets/release');
    const api = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api');
    requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    assert.equal((await buildFixture(['x86', 'guest-api'], { stdout: path.join(out, 'probe-build.log') })).exit, 0);
    const manifest = JSON.parse(fs.readFileSync(path.join(release, 'addon-manifest.json'), 'utf8').replace(/^\uFEFF/, ''));
    function hashDriver(name) {
        const rows = manifest.drivers.filter(row => row.file.toUpperCase() === name);
        const hash = hashFile(path.join(release, name));
        assert(rows.length === 1 && hash === rows[0].sha256.toUpperCase(), 'Release driver identity mismatch: ' + name);
        return hash;
    }
    const results = [];
    for (const name of selected) {
        const { drivers, marker, other, phase, program = 'SFTTEST.COM', exit = 0 } = profiles[name];
        const evidence = path.join(out, name);
        fs.mkdirSync(evidence);
        const files = [path.join(api, program)];
        if (program === 'KRNPROBE.COM') files.push(path.join(api, 'KRNTEST.EXE'));
        for (const driver of drivers) {
            const sha256 = hashDriver(driver);
            const copy = path.join(evidence, driver);
            fs.copyFileSync(path.join(release, driver), copy, fs.constants.COPYFILE_EXCL);
            assert.equal(hashFile(copy), sha256);
            files.push(copy);
        }
        const inputs = files.map(file => ({ file, sha256: hashFile(file) }));
        writeJson(path.join(evidence, 'inputs.json'), inputs);
        await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
            saveRuntimeManifest(root, path.join(evidence, 'runtime-manifest.json'));
            const guest = path.join(root, 'tests', 'driver');
            for (const input of inputs) assert.equal(hashFile(path.join(guest, path.basename(input.file))), input.sha256);
            const config = path.join(guest, 'CONFIG.NT');
            const auto = path.join(guest, 'AUTOEXEC.NT');
            const pif = path.join(guest, 'TEST.PIF');
            fs.writeFileSync(config, ['dos=high, umb', 'device=%SystemRoot%\\system32\\himem.sys', 'files=128',
                ...drivers.map(driver => 'device=' + path.join(guest, driver)), ''].join('\r\n'));
            fs.writeFileSync(auto, '@echo off\r\n');
            fs.copyFileSync(config, path.join(evidence, 'CONFIG.NT'));
            const created = await runOwned(path.join(release, 'PIF.EXE'), ['create', pif, '--title', name,
                '--program', path.join(guest, program), '--directory', guest, '--arguments', '', '--config', config,
                '--autoexec', auto, '--close-on-exit', '--w386-max-xms', '65535', '--w386-flags', '0x1003', '--nt31-flags', '1'],
            { stdout: path.join(evidence, 'pif.log'), timeout: 10000 });
            assert.equal(created.exit, 0, 'Driver probe PIF creation failed');
            const report = path.join(evidence, 'observer.txt');
            const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
            Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
                MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
            const args = [path.join(binary, 'run16.exe'), guest, report, '--wait', pif, '--observation-timeout-ms', '30000'];
            const result = await runOwned(observer, args, { cwd: guest, env, timeout: 50000,
                stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
            writeJson(path.join(evidence, 'observer-process.json'), { ...result, args });
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            const expectedExit = 'exit=0x' + exit.toString(16).padStart(8, '0');
            assert(result.exit === 0 && lines.includes('result=exited') &&
                lines.includes(expectedExit), 'Wrong direct exit for ' + name + ': ' + lines.find(line => line.startsWith('exit=')));
            const witness = path.join(guest, marker);
            assert(!fs.existsSync(path.join(guest, other)), 'Unexpected marker for ' + name);
            const payload = fs.readFileSync(witness);
            if (phase === undefined) {
                assert.equal(payload.toString('ascii'), 'KRNLEXEC three EXECs, consumed flag, DOSONLY=0, failure propagation\r\n');
            } else {
                assert.deepEqual(payload, Buffer.of(phase), 'Wrong SFTCON phase');
            }
            fs.copyFileSync(witness, path.join(evidence, marker), fs.constants.COPYFILE_EXCL);
            results.push({ case: name, marker, phase, exit, passed: true, workerSha256: hashFile(path.join(binary, 'ntvdm.exe')) });
        }, { freshPackageIdentity: true, testFiles: files, testSubdirectory: 'driver', retireOwnedUsers: true });
        console.log('PASS ' + name);
    }
    writeJson(path.join(out, 'result.json'), results);
}
