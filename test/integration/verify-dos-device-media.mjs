import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../observation/guest-archive.mjs';
import { logonEnvironmentVariables } from '../observation/logon-environment.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, EnvironmentProbe, LogRoot, Cases = 'share,ansi-absent,ansi-loaded', DefaultsProbe } =
    fixtureOptions(['PackageRoot', 'Observer', 'EnvironmentProbe', 'LogRoot'], ['Cases', 'DefaultsProbe']);
const cases = Cases.split(',');
const allowed = ['share', 'ansi-absent', 'ansi-loaded', 'defaults'];
assert(cases.every(name => allowed.includes(name)) && new Set(cases).size === cases.length, 'Unknown or duplicate DOS media case');
const root = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(root, 'environment.txt'));
const environment = await logonEnvironmentVariables(EnvironmentProbe, path.join(root, 'environment-process.json'));
Object.assign(environment, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });

if (cases.includes('defaults') && !DefaultsProbe) {
    const result = await buildFixture(['x86', 'guest-api'], { stdout: path.join(root, 'build.log') });
    assert.equal(result.exit, 0, 'Default settings probe build failed');
}
function ansiProbe() {
    const payload = Buffer.from('\x1b[2J\x1b[4;7HANSI-ORIGINAL-OK', 'ascii');
    // Query the original ANSI install multiplex, then write the cursor-position witness.
    return Buffer.concat([Buffer.of(
        0xb8, 0, 0x1a, 0xcd, 0x2f, 0x3c, 0xff, 0x74, 5, 0xb8, 2, 0x4c, 0xcd, 0x21,
        0xbb, 1, 0, 0xb9, payload.length, 0, 0xba, 0x20, 1, 0xb4, 0x40, 0xcd, 0x21, 0xb8, 0, 0x4c, 0xcd, 0x21
    ), payload]);
}

const results = [];
for (const name of cases) {
    const out = path.join(root, name);
    fs.mkdirSync(out);
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const members = name === 'defaults' ? [['autoexec.nt', 'AUTOEXEC.NT'], ['config.nt', 'CONFIG.NT']]
            : name === 'share' ? [['SHARE.EXE', 'SHARE.EXE']] : [['ANSI.SYS', 'ANSI.SYS']];
        const media = copyVerifiedGuestArchiveMembers(binary, members.map(([source, target]) => ['WINNT/SYSTEM32/' + source, target]));
        writeJson(path.join(out, 'media.json'), media);
        const config = path.join(binary, 'CONFIG.NT');
        const env = { ...environment };
        let target = [path.join(binary, 'SHARE.EXE')];
        let blaster;
        if (name.startsWith('ansi-')) {
            const image = path.join(stage, 'ANSITEST.COM');
            fs.writeFileSync(image, ansiProbe(), { flag: 'wx' });
            fs.copyFileSync(image, path.join(out, 'ANSITEST.COM'));
            target = [image];
            if (name === 'ansi-loaded') fs.appendFileSync(config, '\r\ndevice=' + path.join(binary, 'ANSI.SYS') + '\r\n', 'ascii');
            fs.copyFileSync(config, path.join(out, 'CONFIG.NT'));
        } else if (name === 'defaults') {
            const autoexec = path.join(binary, 'AUTOEXEC.NT');
            fs.copyFileSync(autoexec, path.join(out, 'AUTOEXEC.NT'));
            fs.copyFileSync(config, path.join(out, 'CONFIG.NT'));
            const values = [...fs.readFileSync(autoexec, 'utf8').matchAll(/^\s*set\s+BLASTER=([^\r\n]+)/gim)];
            assert.equal(values.length, 1, 'Expected one original BLASTER assignment');
            blaster = values[0][1].trimEnd();
            for (const key of Object.keys(env)) if (/^blaster$/i.test(key)) delete env[key];
            const source = path.resolve(repo, DefaultsProbe ?? 'build/.ninja/fixtures-x86/guest-probes/api/DEFAULTS.COM');
            const image = path.join(stage, 'DEFAULTS.COM');
            const batch = path.join(stage, 'DEFAULTS.BAT');
            fs.copyFileSync(source, image, fs.constants.COPYFILE_EXCL);
            writeJson(path.join(out, 'probe.json'), { source, sha256: hashFile(image) });
            fs.writeFileSync(batch, '@echo off\r\necho [%BLASTER%]>BLASTER.TXT\r\n' + image + '\r\n', 'ascii');
            fs.copyFileSync(batch, path.join(out, 'DEFAULTS.BAT'));
            target = [path.join(binary, 'COMMAND.COM'), '/c', batch];
        }

        const report = path.join(out, 'observer.txt');
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), stage, report, '--wait', ...target,
            '--observation-timeout-ms', '20000'], { cwd: stage, env, timeout: 30000,
            stdout: report + '.stdout', stderr: report + '.stderr' });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const exit = name === 'ansi-absent' ? 2 : 0;
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x0000000' + exit),
            'Unexpected DOS media completion: ' + name);
        if (name === 'ansi-loaded') {
            assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), /^\[3\] {7}ANSI-ORIGINAL-OK\r?$/m);
        } else if (name === 'defaults') {
            for (const file of ['BLASTER.TXT', 'FILES.BIN']) fs.copyFileSync(path.join(stage, file), path.join(out, file));
            assert.equal(fs.readFileSync(path.join(out, 'BLASTER.TXT'), 'ascii').trimEnd(), '[' + blaster + ']');
            const capacity = fs.readFileSync(path.join(out, 'FILES.BIN'));
            assert(capacity.length === 6 && capacity.toString('ascii', 0, 4) === 'SFT1' && capacity.readUInt16LE(4) === 40,
                'Original CONFIG files=40 did not set DOS SFT capacity');
        }
        results.push({ case: name, exit, workerSha256: hashFile(path.join(binary, 'ntvdm.exe')),
            media: media.map(({ source, sha256 }) => ({ source, sha256 })) });
    }, { freshPackageIdentity: true, retireOwnedUsers: true });
    console.log('PASS ' + name);
}
writeJson(path.join(root, 'result.json'), results);
