import assert from 'node:assert/strict';
import { performance } from 'node:perf_hooks';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { packageBinaryRoot, runtimePackageUsers } from '../observation/runtime-package.mjs';
import { runGuestCommand } from '../run-prepared-windows-desktop.mjs';

const pif = path.join(repo, 'assets/release/PIF.EXE');
const mouse = path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools');
const nativeCmd = path.join(process.env.SystemRoot, 'System32/cmd.exe');
const query = path.join(repo, 'test/integration/observation/find-guest-copy-users.js');

async function command(image, args, log, accepted = [0]) {
    const result = await runOwned(image, args, { stdout: log, timeout: 10000 });
    assert(accepted.includes(result.exit), image + ' returned ' + result.exit + ': ' + log);
    return result.exit;
}

export async function buildMouseTools(out) {
    const log = path.join(out, 'mouse-build.log');
    assert.equal((await buildFixture(['x64', 'private-mouse-tools'], { stdout: log })).exit, 0, 'Mouse fixture build failed: ' + log);
}

export async function prepareWindowsScheduling({ install, out, packageRoot, observer, route, multitask }) {
    const native = route === 'native';
    const expected = native && !multitask ? 'blocking' : 'nonblocking';
    const buildLog = path.join(out, 'profile-build.log');
    assert.equal((await buildFixture(['x86', 'win31-profile', install], { stdout: buildLog })).exit, 0, 'Profile fixture build failed');
    const rows = [...fs.readFileSync(buildLog, 'utf8').matchAll(/^NTVDM_PROFILE_BIN=([^\r\n]+)/gm)];
    assert.equal(rows.length, 1, 'Expected one profile output receipt');
    const cache = rows[0][1];
    const log = name => path.join(out, name);
    const guest = name => path.join(install, name);
    const patch = name => guest('PATCH/' + name);
    const commandCom = path.join(packageBinaryRoot(fs.realpathSync(packageRoot)), 'COMMAND.COM');
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', install, out, commandCom, 'COMMAND.COM'], out, 'stage-command.log');
    await runGuestCommand('prepare-test-inputs', ['-GuestRoot', install, out, path.join(cache, 'SCHED.COM'), 'SCHED.COM'], out, 'stage-sched.log');
    const shortcut = guest('DOSCHECK.PIF');
    await command(pif, ['create', shortcut, '--title', 'Scheduling prompt', '--program', patch('COMMAND.COM'),
        '--directory', install, '--arguments', '', '--config', '', '--autoexec', '', '--close-on-exit',
        '--w386-flags', '0x21002', '--min-memory', '128', '--max-memory', '640'], log('schedule-pif.log'));
    let hostVersion;
    if (native) {
        await command(nativeCmd, ['/d', '/c', 'ver'], log('host-version.txt'));
        hostVersion = fs.readFileSync(log('host-version.txt'), 'utf8').trim();
        assert(hostVersion, 'Host CMD version unavailable');
        await runGuestCommand('prepare-test-inputs', ['-GuestRoot', install, out,
            path.join(repo, 'test/integration/multitask/scheduling-witness.cmd'), 'SCHED.CMD'], out, 'stage-sched-cmd.log');
        await command(pif, ['update', shortcut, '--arguments', '/c ' + nativeCmd + ' /d /c ' + guest('SCHED.CMD')], log('schedule-native-pif.log'));
    }
    const controller = log('controller.exe');
    await runGuestCommand('prepare-test-inputs', [out, path.join(cache, native ? 'SCHEDULE.EXE' : 'INTERACT.EXE'), 'controller.exe'],
        out, 'stage-controller.log');
    const RuntimeWatch = watchWindowsScheduling({ install, out, observer, expected, route: native ? 'cmd.exe' : 'SCHED.COM', hostVersion });
    return { WindowsProbeImage: controller, RuntimeWatch };
}

export function createWindowsMouseWitness(install, out, observer) {
    let mouseStep = 0, inputAttempt = 0;
    const log = name => path.join(out, name);
    const patch = name => path.join(install, 'PATCH', name);
    return {
        complete: () => mouseStep === 2,
        async sample(stage, binary, observerPid) {
            const signal = ['MREADY.BIN', 'MDOWN.BIN'][mouseStep];
            if (!signal || !fs.existsSync(patch(signal))) return;
            const frontend = path.join(binary, 'ntcon.exe').toLowerCase();
            const candidates = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'))
                .filter(([, image]) => image?.toLowerCase() === frontend);
            assert.equal(candidates.length, 1, 'Expected one staged frontend at ' + signal);
            const button = 1 - mouseStep;
            const exit = await command(path.join(mouse, 'probe.exe'), [candidates[0][0], 'NTVDMConsoleTest-' + observerPid,
                path.join(mouse, 'mouse-hook.dll'), String(16 * button), String(8 * button), String(button), log(signal + '.mouse.txt')],
                log(signal + '-attempt-' + (++inputAttempt) + '.log'), [0, 71]);
            if (exit === 0) ++mouseStep;
        },
        verify() {
            assert.equal(mouseStep, 2, 'Missing actual frontend mouse input');
        }
    };
}

export function watchWindowsScheduling({ install, out, observer, expected, route, hostVersion }) {
    const log = name => path.join(out, name);
    const patch = name => path.join(install, 'PATCH', name);
    const samples = [];
    const mouseWitness = createWindowsMouseWitness(install, out, observer);
    let started, released = false, run16;
    const running = patch('SCHED.RUN');
    const done = patch('SCHED.END');
    const heartbeat = patch('SCHED.HB');
    const completed = patch('EXEC.TXT');
    const bytes = () => fs.statSync(heartbeat, { throwIfNoEntry: false })?.size ?? 0;
    const RuntimeWatch = {
        async sample(stage, binary, observerPid) {
            if (!released && fs.existsSync(running)) {
                assert(!fs.existsSync(done), 'Child returned before observer release');
                if (route && !run16) {
                    await command(path.join(path.dirname(nativeCmd), 'cscript.exe'),
                        ['//NoLogo', query, path.join(binary, 'run16.exe'), route], log('scheduling-process.txt'));
                    run16 = fs.readFileSync(log('scheduling-process.txt'), 'utf8').trim();
                    if (!run16) fs.unlinkSync(log('scheduling-process.txt'));
                }
                started ??= performance.now();
                samples.push({ ms: performance.now() - started, bytes: bytes() });
                if (samples.at(-1).ms >= 3000) {
                    fs.writeFileSync(patch('SCHED.GO'), 'release', { flag: 'wx' });
                    released = true;
                }
            }
            await mouseWitness.sample(stage, binary, observerPid);
        },
        verify() {
            const after = bytes();
            const progress = samples.length >= 3 && samples.at(-1).bytes > samples[0].bytes;
            const passed = Boolean(released && fs.existsSync(done) && samples[0]?.bytes > 0 &&
                after > samples.at(-1).bytes && progress === (expected === 'nonblocking') && (!route || run16) && mouseWitness.complete());
            writeJson(log('scheduling.json'), { expected, samples, after, released, run16, mouseComplete: mouseWitness.complete(), passed });
            assert(passed, 'Guest scheduling contract failed: ' + expected);
            const result = fs.readFileSync(completed, 'utf8');
            if (hostVersion) {
                const start = fs.readFileSync(running, 'utf8').trim();
                writeJson(log('native-owner.json'), { expected: hostVersion, started: start, completed: result.trim() });
                assert.equal(start, hostVersion, 'Wrong start program');
                assert.equal(result.trim(), hostVersion, 'Wrong completed native program');
            } else {
                assert.equal(fs.readFileSync(running, 'utf8').trim(), 'DOS', 'Wrong start program');
                assert.equal(result.trim(), 'S14_OK', 'Wrong completed DOS program');
            }
        }
    };
    return RuntimeWatch;
}
