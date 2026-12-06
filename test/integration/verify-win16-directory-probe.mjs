import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Probe, Observer, RunRoot, DiagnoseWindows = '0', WindowObserver } =
    fixtureOptions(['PackageRoot', 'Probe', 'Observer', 'RunRoot'], ['DiagnoseWindows', 'WindowObserver']);
assert(/^[01]$/.test(DiagnoseWindows) && (DiagnoseWindows === '0' || WindowObserver), 'Window diagnostics require a window observer');
const observer = fs.realpathSync(Observer);
const probe = fs.realpathSync(Probe);
const windowObserver = DiagnoseWindows === '1' && fs.realpathSync(WindowObserver);
const out = freshEvidence('RunRoot', ['--run-root', RunRoot]);
const artifact = name => path.join(out, name);
const drive = 'Z:';
const alias = drive + '\\';
const subst = path.join(process.env.SystemRoot, 'System32/subst.exe');
assert(!fs.existsSync(alias), 'Require a free Z: drive');
requirePrivateDesktop(observer, artifact('environment.txt'));
const image = artifact('DIRP.EXE');
fs.copyFileSync(probe, image, fs.constants.COPYFILE_EXCL);

function querySubst(args) {
    const result = spawnSync(subst, args, { encoding: 'utf8', windowsHide: true, timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'SUBST failed: ' + result.stderr.trim());
    return result.stdout;
}

await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
    assert(!fs.existsSync(alias), 'Z: was acquired by another program');
    querySubst([drive, stage]);
    try {
        const expectedMapping = drive + '\\: => ' + stage;
        assert(querySubst([]).split(/\r?\n/).some(line => line.trim().toLowerCase() === expectedMapping.toLowerCase()),
            'Unexpected Z: target');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
        Object.assign(env, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', NtvdmSystemRoot: 'C:\\wrong-root' });
        const report = artifact('observer.txt');
        const controller = new AbortController();
        let observerPid, ended = false;
        const running = runOwned(observer, [alias + 'system32\\run16.exe', alias + 'tests', report, '--wait',
            alias + 'tests\\DIRP.EXE', '--observation-timeout-ms', '20000'], {
            env, stdout: artifact('observer.stdout'), stderr: artifact('observer.stderr'), timeout: 25000,
            signal: controller.signal, onSpawn: pid => { observerPid = pid; },
        }).then(result => ({ result }), error => ({ error })).finally(() => { ended = true; });
        try {
            if (windowObserver) {
                await Promise.race([running, delay(1500)]);
                if (!ended && observerPid) {
                    const workers = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(Boolean).map(line => line.split('\t'))
                        .filter(([, file]) => file.toLowerCase() === path.join(binary, 'ntvdm.exe').toLowerCase());
                    for (const [pid] of workers) {
                        const log = artifact('diagnostic-windows-' + pid + '.txt');
                        assert.equal((await runOwned(windowObserver, [pid, 'NTVDMConsoleTest-' + observerPid], {
                            stdout: log, timeout: 10000
                        })).exit, 0, 'Owned window diagnostic failed');
                    }
                }
            }
            const { result, error } = await running;
            if (error) throw error;
            assert.equal(result.exit, 0);
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Guest did not exit normally');
        } finally {
            controller.abort();
            await running;
        }
        const tests = path.join(stage, 'tests');
        assert(fs.existsSync(path.join(tests, 'DIRP.DON')), 'Guest directory calls did not complete');
        const witness = path.join(tests, 'DIRP.BIN');
        const bytes = fs.readFileSync(witness);
        assert.equal(bytes.length, 768);
        const actual = [0, 256, 512].map(offset => bytes.toString('ascii', offset, offset + 256).split('\0')[0]);
        for (const [index, relative] of ['', 'system', 'system32\\KRNL386.EXE'].entries()) {
            assert.match(actual[index], /^[A-Za-z]:[\\/]/, 'Expected an absolute drive-root path');
            assert.equal(path.win32.normalize(actual[index]).replace(/\\+$/, '').toLowerCase(),
                (alias + relative).replace(/\\+$/, '').toLowerCase(), 'Wrong guest directory field');
        }
        fs.copyFileSync(witness, artifact('DIRP.BIN'));
        writeJson(artifact('directories.json'), { Windows: actual[0], System: actual[1], Kernel: actual[2], ProbeSha256: hashFile(image) });
    } finally {
        const expectedMapping = drive + '\\: => ' + stage;
        assert(querySubst([]).split(/\r?\n/).some(line => line.trim().toLowerCase() === expectedMapping.toLowerCase()),
            'Z: ownership changed');
        querySubst([drive, '/d']);
    }
}, { freshPackageIdentity: true, testFiles: [image], retireOwnedUsers: true });

console.log('PASS real Win16 Windows/system/system32 directory APIs in relocated package');
