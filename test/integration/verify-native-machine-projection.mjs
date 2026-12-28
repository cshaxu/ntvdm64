import { privateDesktop, observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess } from './observation/pinned-test-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { signalTestEvent, waitTestEvent, withTestEventGroup } from './observation/test-input-event.mjs';

let reentry = false;
const args = [];
const argv = process.argv.slice(2);
for (let index = 0; index < argv.length; ++index) {
    if (/^--?reentry$/i.test(argv[index])) {
        assert(!reentry, 'Duplicate reentry flag');
        reentry = true;
    } else args.push(argv[index], argv[++index]);
}
const { RuntimeRoot, Observer, MonitorClient, LogRoot, NativeMachine = 'AMD64', WorkerMachine, GuiTarget } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'MonitorClient', 'LogRoot'], ['NativeMachine', 'WorkerMachine', 'GuiTarget'], args);
const widths = { AMD64: 0x8664, I386: 0x14c };
const width = NativeMachine.toUpperCase();
const workerWidth = WorkerMachine?.toUpperCase();
assert(Object.hasOwn(widths, width) && (!workerWidth || Object.hasOwn(widths, workerWidth)), 'Unknown PE machine');
assert(!reentry || !GuiTarget, 'Select GUI projection or native reentry');
const expectedKind = width === 'AMD64' ? 3 : 2;
const observer = fs.realpathSync(Observer);
const client = fs.realpathSync(MonitorClient);
const gui = GuiTarget && fs.realpathSync(GuiTarget);
const evidence = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const out = name => path.join(evidence, name);
const read = file => fs.readFileSync(file, 'utf8');
const report = out('direct.txt');

function pe(file) {
    const bytes = fs.readFileSync(file);
    const offset = bytes.readUInt32LE(60);
    assert.equal(bytes.readUInt32LE(offset), 0x4550, 'Expected PE image: ' + file);
    return { machine: bytes.readUInt16LE(offset + 4), subsystem: bytes.readUInt16LE(offset + 24 + 68) };
}
if (gui) {
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), gui);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'GUI fixture must be build-owned');
    assert.deepEqual(pe(gui), { machine: widths[width], subsystem: 2 }, 'GUI fixture ABI mismatch');
}
function cmd(amd64, launcherMachine) {
    const root = process.env.SystemRoot;
    const image = path.join(root, amd64 ? 'System32' : 'SysWOW64', 'cmd.exe');
    assert.equal(pe(image).machine, amd64 ? widths.AMD64 : widths.I386, 'CMD image machine mismatch');
    return amd64 && launcherMachine === widths.I386 ? path.join(root, 'Sysnative/cmd.exe') : image;
}
requirePrivateDesktop(observer, out('environment.txt'));
const fixtures = [client, ...(gui ? [gui] : [])];
writeJson(out('inputs.json'), [fileURLToPath(import.meta.url), observer, ...fixtures].map(file => ({
    Path: file, Hash: hashFile(file)
})));

await withPhysicalRuntimeStage(RuntimeRoot, observer, async (stage, binary) => {
    saveRuntimeManifest(stage, out('stage-manifest.json'));
    const launcher = path.join(binary, 'run16.exe');
    const monitor = path.join(binary, path.basename(client));
    const launcherMachine = pe(launcher).machine;
    const self = cmd(width === 'AMD64', launcherMachine);
    const childMark = path.join(stage, 'child.txt');
    const parentMark = path.join(stage, 'parent.txt');
    const guiName = gui ? path.basename(gui) : undefined;
    const image = guiName && path.join(binary, guiName);
    let shellArgs = [self, '/d', '/c', 'echo MACHINE-BEGIN & ping -n 9 127.0.0.1 >nul & echo MACHINE-END'];
    function reentryCommand(group) {
        const wait = phase => '"' + observer + '" --test-event-operation ' + group + ' ' + phase + ' 25000';
        const opposite = cmd(width !== 'AMD64', launcherMachine);
        const batch = path.join(stage, 'reentry.cmd');
        fs.writeFileSync(batch, [
            '@echo off',
            '"' + launcher + '" "' + opposite + '" /d /c "echo CHILD-PHASE>' + childMark + ' & ' + wait('child') + ' && echo REENTRY-CHILD-DONE"',
            'if errorlevel 1 exit /b 81', 'echo PARENT-PHASE>' + parentMark, wait('parent'), 'if errorlevel 1 exit /b 82',
            'echo REENTRY-PARENT-DONE', 'exit /b 23', ''
        ].join('\r\n'), 'ascii');
        fs.copyFileSync(batch, out('reentry.cmd'));
        return [self, '/d', '/c', batch];
    }

    async function observe(group) {
        const ctl = new AbortController();
        const deadline = reentry ? 25000 : 20000;
        const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(name)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1' });
        if (!gui) Object.assign(env, observerJob);
        const argv = gui ? [image, group.slice('Local\\'.length)] : reentry ? reentryCommand(group) : shellArgs;
        let finished = false;
        let pinnedGui;
        const result = runOwned(observer, [launcher, stage, report, ...argv, '--observation-timeout-ms', String(deadline)], {
            cwd: stage, env, stdout: out('observer.log'), stderr: out('observer.err'), signal: ctl.signal, timeout: deadline + 10000
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { finished = true; });
        let selected;
        let workerPid;
        const phases = {};
        const witnessed = new Set();
        try {
            if (gui) assert(waitTestEvent(observer, group, 'ready', 12000), 'Native GUI did not acknowledge startup');
            const expires = Date.now() + 15000;
            let index = 0;
            while ((!finished || gui) && Date.now() < expires) {
                index++;
                const snapshot = out('snapshot-' + index + '.json');
                const reply = await runOwned(monitor, ['--tree-json'], {
                    cwd: stage, stdout: snapshot, stderr: out('snapshot-' + index + '.err'), timeout: 8000
                });
                if (reply.exit === 0) {
                    const rows = JSON.parse(read(snapshot));
                    const phase = reentry && (fs.existsSync(parentMark) ? 'parent' : fs.existsSync(childMark) ? 'child' : '');
                    const kind = phase === 'child' ? 5 - expectedKind : expectedKind;
                    const directory = gui ? 4 : 2;
                    const expected = (guiName ?? 'cmd.exe').toLowerCase();
                    const matches = rows.filter(row => row.category === directory && row.kind === kind &&
                        path.basename(row.image).toLowerCase() === expected);
                    if (reentry) assert(rows.filter(row => row.category === 2 && [2, 3].includes(row.kind)).length <= 1,
                        'Bitness-only reentry created a second native worker');
                    if (matches.length === 1) {
                        [selected] = matches;
                        if (workerWidth && !gui && !witnessed.has(selected.pid)) {
                            const carrier = path.join(binary, 'ntvwm.exe');
                            const hold = await pinTestProcess(observer, selected.pid, carrier, out('carrier-' + index + '.txt'));
                            try {
                                const observed = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'))
                                    .find(([pid]) => Number(pid) === selected.pid);
                                assert(observed && observed[1].toLowerCase() === carrier.toLowerCase() && hold.alive(),
                                    'Authenticated row does not refer to the staged native worker');
                                const actual = pe(observed[1]).machine;
                                const digest = hashFile(observed[1]);
                                assert.equal(actual, widths[workerWidth]);
                                assert.equal(digest, hashFile(carrier));
                                witnessed.add(selected.pid);
                                writeJson(out('carrier-' + index + '.json'), { PID: selected.pid, Image: observed[1], Machine: actual, Sha256: digest });
                            } finally {
                                await hold.close();
                            }
                        }
                        if (reentry && phase) {
                            assert(!workerPid || workerPid === selected.pid, 'Worker changed across actual native reentry');
                            workerPid = selected.pid;
                            if (!phases[phase]) signalTestEvent(observer, group, phase);
                            phases[phase] = kind;
                        }
                        if (!reentry || phases.child && phases.parent) break;
                    } else selected = undefined;
                }
                await delay(100);
            }
            assert(selected && (!reentry || phases.child && phases.parent), 'Missing authenticated native-machine projection');
            const { receipt, error } = await result;
            if (error) throw error;
            assert.equal(receipt.exit, 0, 'Native observer failed');
            const observed = read(report);
            assert.match(observed, /^result=exited\r?$/m);
            assert.match(observed, reentry ? /^exit=0x00000017\r?$/m : /^exit=0x00000000\r?$/m);
            if (gui) {
                assert(selected.actions === 0 && selected.depth === 0, 'Expected a detached read-only GUI node');
                pinnedGui = await pinTestProcess(observer, selected.pid, image, out('gui-target.txt'));
                const close = await runOwned(monitor, ['--close-node', '4', String(selected.pid)], {
                    cwd: stage, stdout: out('gui-close.txt'), stderr: out('gui-close.err'), timeout: 10000
                });
                assert.notEqual(close.exit, 0);
                assert.match(read(out('gui-close.err')) + read(out('gui-close.txt')),
                    new RegExp('^TerminateWorker pid=' + selected.pid + ' error=50\\r?$', 'm'));
                assert(pinnedGui.alive(), 'Management refusal ended the detached GUI');
                signalTestEvent(observer, group, 'release');
                assert.equal(await pinnedGui.exit(), 37, 'Detached GUI did not return 37');
            } else {
                const screen = read(report + '.console.txt');
                const markers = reentry ? ['REENTRY-CHILD-DONE', 'REENTRY-PARENT-DONE'] : ['MACHINE-BEGIN', 'MACHINE-END'];
                assert(screen.includes(markers[0]) && screen.indexOf(markers[1]) > screen.indexOf(markers[0]), 'Native output order changed');
            }
            writeJson(out('result.json'), { width, workerWidth, kind: expectedKind, reentry, gui: !!gui, stages: phases,
                pid: selected.pid, launcherExit: reentry ? 23 : 0, ...(gui ? { guiExit: 37, managementRefusal: 50 } : {}) });
            console.log('PASS actual ' + width + ' ' + (gui ? 'detached GUI' : reentry ? 'opposite-width reentry' : 'direct CMD'));
        } finally {
            if (gui) signalTestEvent(observer, group, 'release');
            if (!finished) ctl.abort();
            await result;
            if (pinnedGui) await pinnedGui.close();
            if (gui) {
                const expires = Date.now() + 5000;
                while (runtimePackageUsers(observer, stage).split(/\r?\n/).some(line =>
                    line.split('\t')[1]?.toLowerCase() === image.toLowerCase())) {
                    assert(Date.now() < expires, 'Detached GUI failed to retire after release');
                    await delay(100);
                }
            }
        }
    }

    if (gui) await withTestEventGroup(observer, ['ready', 'release'], observe);
    else if (reentry) await withTestEventGroup(observer, ['child', 'parent'], observe);
    else await observe();
}, { testFiles: fixtures, testBesideBinary: true, replaceTestFiles: true, retireOwnedUsers: true });
