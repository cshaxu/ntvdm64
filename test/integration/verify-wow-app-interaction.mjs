import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, findWorkers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case, Guest, Mode, Rounds = '1', VisibleDesktop = '0', CaptureFault = '0',
    NoTrace = '0', RuntimeImages } = fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot', 'Case'],
    ['Guest', 'Mode', 'Rounds', 'VisibleDesktop', 'CaptureFault', 'NoTrace', 'RuntimeImages', 'CompilerDriver']);
assert(['sol', 'dialog'].includes(Case), 'Select sol or dialog');
for (const value of [VisibleDesktop, CaptureFault, NoTrace]) assert(['0', '1'].includes(value), 'Expected 0 or 1');
const visible = VisibleDesktop === '1';
const rounds = Number(Rounds);
assert(Number.isInteger(rounds) && rounds >= 1 && rounds <= (Case === 'sol' ? 1 : 32), 'Invalid round count');
const runtimeImages = RuntimeImages?.split(',') ?? ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
const observer = fs.realpathSync(Observer);
const guest = Guest && fs.realpathSync(Guest);
if (Case === 'dialog') {
    assert(guest && ['notepad', 'progman', 'winmine', 'calc', 'calc-arithmetic', 'write'].includes(Mode), 'Dialog requires guest and mode');
    if (Mode === 'calc-arithmetic') assert.equal(hashFile(guest),
        '09B5E717589598B9DF943A690A78B5F5F0A586468CF08BEB8CED58623C49BCC7', 'Calculator command IDs require the original image');
}
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
if (!visible) requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const logs = name => ({ stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr') });
const probe = path.join(out, 'probe.exe');
const fixture = await prepareProbe();
const result = await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const target = Case === 'sol' ? path.join(root, 'SOL.EXE') : path.join(root, 'tests', 'GUEST', path.basename(guest));
    if (Mode === 'progman') {
        const args = ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'test/integration/setup/prepare-progman-test.cmd'), [root, path.dirname(guest)])];
        assert.equal((await runOwned(process.env.ComSpec || 'cmd.exe', args, {
            ...logs('program-groups'), windowsVerbatimArguments: true, timeout: 30000
        })).exit, 0, 'Program group preparation failed');
    }
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|MVDM_WOW_SOL_OPTIONS_NO_DEBUG$|PATH$|TEMP$|TMP$)/i.test(key)));
    Object.assign(env, { TEMP: root, TMP: root, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') });
    if (!visible) Object.assign(env, privateDesktop);
    if (Case === 'dialog') {
        if (CaptureFault !== '1') env.MVDM_WOW_SOL_OPTIONS_NO_DEBUG = '1';
        for (const [key, name] of [
            ['MVDM_WOW_WINDOW_TRACE_PATH', 'windows'], ['MVDM_WOW_DIALOG_PROCEDURE_TRACE_PATH', 'dialog-procedures'],
            ['MVDM_WOW_DIALOG_CREATE_TRACE_PATH', 'dialog-creates'], ['MVDM_WOW_CALLPROC_TRACE_PATH', 'callproc']
        ]) {
            if (NoTrace === '1') delete env[key];
            else env[key] = path.join(out, name + '.txt');
        }
    }
    return observeApplication(root, bin, target, env);
}, { runtimeImages, testFiles: fixture, testSubdirectory: guest && 'GUEST', retireOwnedUsers: true });
writeJson(path.join(out, 'result.json'), result);
console.log('PASS ' + (Mode ?? Case) + ' ' + result.disposition);

async function prepareProbe() {
    if (Case === 'sol') {
        const prepared = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
            'wow-app', '--output-root', out, '--name', 'sol-gameplay'], { ...logs('prepare'), timeout: 300000 });
        assert.equal(prepared.exit, 0, 'SOL probe preparation failed');
        return undefined;
    }
    assert.equal((await buildFixture(['x86', 'wow-multi-dialog'], logs('compile'))).exit, 0, 'Dialog probe build failed');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/wow-multi-dialog.exe'), probe, fs.constants.COPYFILE_EXCL);
    const source = path.join(out, path.basename(guest));
    fs.copyFileSync(guest, source, fs.constants.COPYFILE_EXCL);
    return [source];
}

async function observeApplication(root, bin, target, env) {
    const timeout = 60000 + (rounds - 1) * 70000;
    const report = path.join(out, 'observer.txt');
    const controller = new AbortController();
    let observerPid;
    let completed = false;
    const launch = runOwned(observer, [path.join(bin, 'run16.exe'), root, report, '--wait', target,
        '--observation-timeout-ms', String(timeout)], { ...logs('observer'), env, cwd: root,
        signal: controller.signal, timeout: timeout + 5000, onSpawn: pid => { observerPid = pid; } })
        .then(result => ({ result }), error => ({ error })).finally(() => { completed = true; });
    try {
        const deadline = Date.now() + 10000;
        let workerPid;
        do {
            const workers = findWorkers(observer, bin);
            assert(workers.length <= 1, 'More than one owned WOW worker');
            [workerPid] = workers;
            if (workerPid && observerPid || completed) break;
            await delay(50);
        } while (Date.now() < deadline);
        assert(observerPid && /^[1-9]\d*$/.test(workerPid ?? ''), 'No worker in this owned runtime');
        const desktop = visible ? '-' : 'NTVDMConsoleTest-' + observerPid;
        const witness = path.join(out, 'probe.txt');
        const args = Case === 'sol' ? [workerPid, desktop, path.join(out, 'sol')] :
            [workerPid, Mode, witness, String(rounds), desktop];
        const observed = await runOwned(probe, args, { ...logs('probe'), env, cwd: root, timeout: timeout + 5000,
            ...(Case === 'sol' ? { stdout: witness } : {}) });
        const result = fs.readFileSync(witness, 'utf8');
        let disposition = 'full';
        if (Case === 'sol' && observed.exit === 77) {
            assert(result.includes('PARTIAL SOL startup and window close; full gameplay UNVERIFIED: geometry matches host max tracking size'),
                'Geometry-limited disposition missing its exact witness');
            disposition = 'geometry-limited';
        } else {
            assert.equal(observed.exit, 0, 'Gameplay probe failed');
            if (Case === 'sol') assert(result.includes('PASS SOL stock draw, Deal cleared nonempty waste'), 'Missing actual SOL actions');
            else {
                const dialogs = [...result.matchAll(/^PASS menu dialog and parent recovery\r?$/gm)];
                assert.equal(dialogs.length, rounds);
                if (Mode === 'calc-arithmetic') {
                    const calculation = result.search(/^PASS calculator 1\/2 = 0\.5\r?$/m);
                    assert(calculation > (dialogs.at(-2)?.index ?? -1) && calculation < dialogs.at(-1).index,
                        'Expected 1/2 = 0.5 before the final About dialog');
                }
            }
        }
        const { result: launcher, error } = await launch;
        if (error) throw error;
        const record = fs.readFileSync(report, 'utf8');
        assert(launcher.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record),
            'WOW launcher did not exit normally');
        return { case: Case, mode: Mode, rounds, visible, workerPid: Number(workerPid), guestSha256: hashFile(target),
            probeSha256: hashFile(probe), probeExit: observed.exit, launcher, disposition };
    } finally {
        if (!completed) controller.abort();
        await launch;
    }
}
