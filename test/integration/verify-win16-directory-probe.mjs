import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, DiagnoseWindows = '0', WindowObserver } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['DiagnoseWindows', 'WindowObserver']);
assert(/^[01]$/.test(DiagnoseWindows) && (DiagnoseWindows === '0' || WindowObserver), 'Window diagnostics require a window observer');
const observer = fs.realpathSync(Observer);
const windowObserver = DiagnoseWindows === '1' && fs.realpathSync(WindowObserver);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const artifact = name => path.join(out, name);
requirePrivateDesktop(observer, artifact('environment.txt'));
const image = artifact('DIRP.EXE');
const assembled = await buildFixture(['x86', 'win16-controls'], { stdout: artifact('assembly.log') });
assert.equal(assembled.exit, 0, 'Directory probe assembly failed');
fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16-controls/DIRP.EXE'), image, fs.constants.COPYFILE_EXCL);

await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
    const tests = path.join(stage, 'tests');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
    Object.assign(env, { ...ownedDesktop, NtvdmSystemRoot: path.join(stage, 'wrong-root') });
    const report = artifact('observer.txt');
    const controller = new AbortController();
    let observerPid, ended = false;
    const running = runOwned(observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
        path.join(tests, 'DIRP.EXE'), '--observation-timeout-ms', '20000'], {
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
    assert(fs.existsSync(path.join(tests, 'DIRP.DON')), 'Guest directory calls did not complete');
    const witness = path.join(tests, 'DIRP.BIN');
    const bytes = fs.readFileSync(witness);
    assert.equal(bytes.length, 768);
    const actual = [0, 256, 512].map(offset => bytes.toString('ascii', offset, offset + 256).split('\0')[0]);
    for (const [index, relative] of ['', 'system', 'system32\\KRNL386.EXE'].entries()) {
        assert.match(actual[index], /^[A-Za-z]:[\\/]/, 'Expected an absolute drive-root path');
        assert.equal(path.win32.normalize(actual[index]).replace(/\\+$/, '').toLowerCase(),
            path.join(stage, relative).replace(/\\+$/, '').toLowerCase(), 'Wrong guest directory field');
    }
    fs.copyFileSync(witness, artifact('DIRP.BIN'));
    writeJson(artifact('directories.json'), { Windows: actual[0], System: actual[1], Kernel: actual[2], ProbeSha256: hashFile(image) });
}, { testFiles: [image], retireOwnedUsers: true });

console.log('PASS real Win16 Windows/system/system32 directory APIs in relocated package');
