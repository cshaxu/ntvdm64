import { observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../support/guest-archive.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { withPhysicalRuntimeStage, retirePhysicalRuntimeUsers } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, EnvironmentProbe, LogRoot } =
    fixtureOptions(['PackageRoot', 'Observer', 'EnvironmentProbe', 'LogRoot']);
const out = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const observer = fs.realpathSync(Observer);
const gui = path.join(repo, 'build/.ninja/msvc-x86-release/worker/native-gui-startup-probe.exe');
const env = await logonEnvironmentVariables(EnvironmentProbe, path.join(out, 'environment-process.json'));
Object.assign(env, observerJob);

async function verifyXpTools(root, binary) {
    const dual = path.join(root, 'DUAL.EXE');
    const marker = path.join(root, 'WINFWD.OK');
    const cases = [
        { name: 'forcedos', image: 'FORCEDOS.EXE', args: [dual], exit: '00000035', output: /FORCEDOS_STUB_MARKER/ },
        // WIN.COM is a GUI launcher. A console child would implicitly allocate
        // a new terminal. Verify switch removal, argument forwarding and exit.
        { name: 'win-forward', image: 'WIN.COM',
            args: ['/r', path.join(root, 'tests', path.basename(gui)), '--mark', marker],
            exit: '00000025' },
        { name: 'graftabl-status', image: 'GRAFTABL.COM', args: ['/STATUS'], exit: '00000000',
            output: /Active Code Page: [0-9]+/i },
        { name: 'graftabl-set', image: 'GRAFTABL.COM', args: ['437'], exit: '00000000',
            output: /Active Code Page: 437\b/i }
    ];
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/forcedos/DUAL.EXE'), dual,
            fs.constants.COPYFILE_EXCL);
    const results = [];
    for (const { name, image, args, exit, output } of cases) {
        const report = path.join(out, name + '.txt');
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, report, '--wait',
            path.join(binary, image), ...args, '--observation-timeout-ms', '30000'], {
            env, timeout: 40000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x' + exit),
            'Wrong direct completion for ' + name + ' observer=' + result.exit +
            ' expected=' + exit + ' ' + lines.filter(line => /^(exit|result)=/.test(line)).join(' '));
        if (output) assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), output);
        if (name === 'win-forward') assert.equal(fs.readFileSync(marker, 'utf8'), 'S9-GUI-TARGET-EXECUTED');
        results.push({ name, exit });
        console.log('PASS archive ' + name + ' exit=0x' + exit);
    }
    writeJson(path.join(out, 'xp-tools.json'), results);
}

async function verifyResident(root, binary, Program, program, data) {
    const report = path.join(out, Program + '.txt');
    const args = [path.join(binary, 'run16.exe'), root, report, '--wait'];
    const programArguments = (Program === 'KB16' ? 'US,437,' : '') + path.join(binary, data);
    args.push(path.join(binary, program), programArguments, '--observe-console-input-marker', root.toUpperCase() + '>',
        '--observe-console-input-escaped', 'TSR ' + Program[0] + '\\rexit\\r', '--observation-timeout-ms', '20000');
    const result = await runOwned(observer, args, {
        env: { ...env, MVDM_OBSERVER_MILESTONE_INPUT: '1' }, timeout: 30000,
        stdout: report + '.stdout', stderr: report + '.stderr' });
    const observation = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && observation.includes('scripted-console-input=delivered'), 'Missing TSR exit input');
    assert(observation.includes('result=exited') && observation.includes('exit=0x00000000'), 'Original guest did not exit normally');
    const consoleText = fs.readFileSync(report + '.console.txt', 'utf8');
    const before = fs.readFileSync(report + '.pre-input-console.txt.console.txt', 'utf8');
    const resident = fs.readFileSync(report + '.line-01.console.txt', 'utf8');
    assert(resident.split(/\r?\n/).some(line => line.replace(/^\[\d+\]/, '').trim() === Program + '-RESIDENT-OK'),
        Program + ' did not report residency via INT 2Fh');
    assert.doesNotMatch(before + resident + consoleText, /Invalid|Incorrect DOS|Unable|not been installed/i);
    console.log('PASS archive ' + Program + ' installs, returns to COMMAND and exits 0');
}

for (const target of ['guest-forcedos', 'guest-video-int10', 'guest-command']) {
    const build = await buildFixture(['x86', target], { stdout: path.join(out, target + '.log') });
    assert.equal(build.exit, 0, 'Authored DOS fixture build failed: ' + target);
}

await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
    const files = ['COMMAND.COM', 'KB16.COM', 'KEYBOARD.SYS', 'NLSFUNC.EXE', 'COUNTRY.SYS', 'FORCEDOS.EXE', 'WIN.COM', 'GRAFTABL.COM'];
    const media = copyVerifiedGuestArchiveMembers(binary, files.map(name => ['WINNT/SYSTEM32/' + name, name]));
    writeJson(path.join(out, 'guest-media.json'), media);
    {
        const stage = { root, source: PackageRoot };
        fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/command/TSR.COM'),
            path.join(root, 'TSR.COM'), fs.constants.COPYFILE_EXCL);
        const probe = path.join(root, 'VIDTST.COM');
        fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/video-int10/VIDTST.COM'),
            probe, fs.constants.COPYFILE_EXCL);
        const log = path.join(out, 'video.txt');
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, log, '--wait', probe, '--observation-timeout-ms', '30000'],
            { env, timeout: 40000, stdout: log + '.stdout', stderr: log + '.stderr' });
        const lines = fs.readFileSync(log, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'),
            'DOS/BIOS text probe failed: ' + lines.find(line => line.startsWith('exit=')));
        const screen = fs.readFileSync(log + '.console.txt', 'utf8');
        for (const marker of ['VVVV', 'S23I', 'S23_INT10_WRITER_OK'])
            assert(screen.includes(marker), 'Missing BIOS or DOS output: ' + marker);
        console.log('PASS 80x25 and 80x50 DOS and BIOS TAB, CR/LF, wrap and scroll');
        retirePhysicalRuntimeUsers(stage, observer, true);
        await verifyResident(root, binary, 'KB16', 'KB16.COM', 'KEYBOARD.SYS');
        retirePhysicalRuntimeUsers(stage, observer, true);
        await verifyResident(root, binary, 'NLSFUNC', 'NLSFUNC.EXE', 'COUNTRY.SYS');
        retirePhysicalRuntimeUsers(stage, observer, true);
    }
    await verifyXpTools(root, binary);
}, { testFiles: [gui] });
