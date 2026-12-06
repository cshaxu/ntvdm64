import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../observation/guest-archive.mjs';
import { logonEnvironmentVariables } from '../observation/logon-environment.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, EnvironmentProbe, LogRoot, Case, Program = 'KB16' } =
    fixtureOptions(['PackageRoot', 'Observer', 'EnvironmentProbe', 'LogRoot', 'Case'], ['Program']);
assert(['qbasic', 'tsr'].includes(Case), 'Expected qbasic or tsr');
assert(['KB16', 'NLSFUNC'].includes(Program), 'Expected KB16 or NLSFUNC');
const out = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const observer = fs.realpathSync(Observer);

await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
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
console.log(Case === 'qbasic' ? 'PASS archive QBASIC runs, reads, writes and exits 0' :
    'PASS archive ' + Program + ' installs, returns to COMMAND and exits 0');
