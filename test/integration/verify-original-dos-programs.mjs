import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from './observation/guest-archive.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, EnvironmentProbe, LogRoot, Case, Program = 'KB16' } =
    fixtureOptions(['PackageRoot', 'Observer', 'EnvironmentProbe', 'LogRoot', 'Case'], ['Program']);
assert(['qbasic', 'tsr', 'xp-tools'].includes(Case), 'Expected qbasic, tsr, or xp-tools');
assert(['KB16', 'NLSFUNC'].includes(Program), 'Expected KB16 or NLSFUNC');
const out = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const observer = fs.realpathSync(Observer);

async function verifyXpTools(root, binary) {
    const filenames = ['FORCEDOS.EXE', 'GRAFTABL.COM', 'WIN.COM'];
    const media = copyVerifiedGuestArchiveMembers(binary, filenames.map(name => ['WINNT/SYSTEM32/' + name, name]));
    writeJson(path.join(out, 'guest-media.json'), media);
    const dual = path.join(root, 'DUAL.EXE');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/forcedos/DUAL.EXE'), dual,
        fs.constants.COPYFILE_EXCL);
    const env = await logonEnvironmentVariables(EnvironmentProbe, path.join(out, 'environment-process.json'));
    Object.assign(env, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
    const cases = [
        { name: 'forcedos', image: 'FORCEDOS.EXE', args: [dual], exit: '00000035', output: /FORCEDOS_STUB_MARKER/ },
        { name: 'win-forward', image: 'WIN.COM',
            args: ['/r', path.join(process.env.SystemRoot, 'System32/cmd.exe'), '/d', '/c', 'exit', '37'],
            exit: '00000025' },
        { name: 'graftabl-status', image: 'GRAFTABL.COM', args: ['/STATUS'], exit: '00000000',
            output: /Active Code Page: [0-9]+/i },
        { name: 'graftabl-set', image: 'GRAFTABL.COM', args: ['437'], exit: '00000000',
            output: /Active Code Page: 437\b/i }
    ];
    const results = [];
    for (const { name, image, args, exit, output } of cases) {
        const report = path.join(out, name + '.txt');
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, report, '--wait',
            path.join(binary, image), ...args, '--observation-timeout-ms', '30000'], {
            env, timeout: 40000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x' + exit),
            'Wrong direct completion for ' + name);
        if (output) assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), output);
        results.push({ name, exit });
        console.log('PASS archive ' + name + ' exit=0x' + exit);
    }
    writeJson(path.join(out, 'xp-tools.json'), results);
}

const video = Case === 'tsr' && Program === 'KB16';
if (Case === 'xp-tools' || video) {
    const build = await buildFixture(['x86', video ? 'guest-video-int10' : 'guest-forcedos'], { stdout: path.join(out, 'build.log') });
    assert.equal(build.exit, 0, 'Authored DOS fixture build failed');
}

await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
    if (Case === 'xp-tools') return verifyXpTools(root, binary);
    const qbasic = Case === 'qbasic';
    const report = path.join(out, qbasic ? 'qbasic.txt' : 'tsr-direct.txt');
    const args = [path.join(binary, 'run16.exe'), root, report, '--wait'];
    if (qbasic) {
        const media = copyVerifiedGuestArchiveMembers(root, [['WINNT/QBASIC.EXE', 'QBASIC.EXE'], ['WINNT/QBASIC.HLP', 'QBASIC.HLP']]);
        writeJson(path.join(out, 'guest-media.json'), media);
        fs.writeFileSync(path.join(root, 'QBTEST.IN'), 'XP-QBASIC-READ-WRITE\r\n', 'ascii');
        const basic = path.join(root, 'QBTEST.BAS');
        const program = ['OPEN "' + path.join(root, 'QBTEST.IN') + '" FOR INPUT AS #1', 'LINE INPUT #1, value$', 'CLOSE #1',
            'OPEN "' + path.join(root, 'QBTEST.OUT') + '" FOR OUTPUT AS #1', 'PRINT #1, value$ + "-OK"', 'CLOSE #1',
            'PRINT "XP-QBASIC-EXEC-OK"', 'SYSTEM', ''].join('\r\n');
        fs.writeFileSync(basic, program, 'ascii');
        fs.copyFileSync(basic, path.join(out, 'input.bas'));
        args.push(path.join(root, 'QBASIC.EXE'), '/RUN', basic, '--observation-timeout-ms', '30000');
    } else {
        const program = Program === 'KB16' ? 'KB16.COM' : 'NLSFUNC.EXE';
        const data = Program === 'KB16' ? 'KEYBOARD.SYS' : 'COUNTRY.SYS';
        const media = copyVerifiedGuestArchiveMembers(binary, ['COMMAND.COM', program, data]
            .map(name => ['WINNT/SYSTEM32/' + name, name]));
        writeJson(path.join(out, 'guest-media.json'), media);
        const programArguments = (Program === 'KB16' ? 'US,437,' : '') + path.join(binary, data);
        args.push(path.join(binary, program), programArguments, '--observe-console-input-marker', root.toUpperCase() + '>',
            '--observe-console-input-escaped', 'exit\\r', '--observation-timeout-ms', '20000');
    }
    const env = await logonEnvironmentVariables(EnvironmentProbe, path.join(out, 'environment-process.json'));
    Object.assign(env, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
    if (video) {
        const probe = path.join(root, 'VIDTST.COM');
        fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/video-int10/VIDTST.COM'),
            probe, fs.constants.COPYFILE_EXCL);
        const log = path.join(out, 'video.txt');
        const result = await runOwned(observer, [args[0], root, log, '--wait', probe, '--observation-timeout-ms', '30000'],
            { env, timeout: 40000, stdout: log + '.stdout', stderr: log + '.stderr' });
        const lines = fs.readFileSync(log, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'),
            'DOS/BIOS text probe failed: ' + lines.find(line => line.startsWith('exit=')));
        assert.match(fs.readFileSync(log + '.console.txt', 'utf8'), /S23_INT10_WRITER_OK/);
        console.log('PASS 80x25 and 80x50 DOS and BIOS TAB, CR/LF, wrap and scroll');
    }
    await runOwned(observer, args, { env, timeout: qbasic ? 40000 : 30000,
        stdout: path.join(out, 'observer.stdout.txt'), stderr: path.join(out, 'observer.stderr.txt') });
    const observation = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(observation.includes('result=exited') && observation.includes('exit=0x00000000'), 'Original guest did not exit normally');
    const consoleText = fs.readFileSync(report + '.console.txt', 'utf8');
    if (qbasic) {
        assert.match(consoleText, /XP-QBASIC-EXEC-OK/);
        const output = fs.readFileSync(path.join(root, 'QBTEST.OUT'), 'ascii');
        fs.writeFileSync(path.join(out, 'output.txt'), output, 'ascii');
        assert.equal(output, 'XP-QBASIC-READ-WRITE-OK\r\n');
    } else {
        const before = fs.readFileSync(report + '.pre-input-console.txt.console.txt', 'utf8');
        assert.doesNotMatch(before + consoleText, /Invalid|Incorrect DOS|Unable|not been installed/i);
    }
});
if (Case !== 'xp-tools') console.log(Case === 'qbasic' ? 'PASS archive QBASIC runs, reads, writes and exits 0' :
    'PASS archive ' + Program + ' installs, returns to COMMAND and exits 0');
