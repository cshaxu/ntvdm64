import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';
import { buildMouseTools, createWindowsMouseWitness, watchWindowsScheduling } from './windows-scheduling.mjs';

const release = name => path.join(repo, 'assets/release', name);
const { PackageRoot, InstallSource, Observer, OutputRoot, MouseDriver = release('MOUSE.DRV'), DosReentry = '0', MouseOnly = '0' } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'], ['MouseDriver', 'DosReentry', 'MouseOnly']);
assert(['0', '1'].includes(DosReentry), 'Expected 0 or 1 for DosReentry');
const reentry = DosReentry === '1';
const mouseOnly = MouseOnly === '1';
assert(MouseOnly === '0' || (mouseOnly && !reentry), 'Use --mouse-only 1 separately from DOS reentry');
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const nativeCmd = path.join(process.env.SystemRoot, 'System32/cmd.exe');
const versionLog = path.join(out, 'host-version.txt');
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
assert.equal((await runOwned(nativeCmd, ['/d', '/c', 'ver'], { stdout: versionLog, timeout: 10000 })).exit, 0);
const hostVersion = fs.readFileSync(versionLog, 'utf8').trim();
assert(hostVersion, 'Missing host CMD version');
await buildMouseTools(out);
const rows = [];
const errors = [];
for (const multitask of mouseOnly ? [0] : [1, 0]) {
    const task = path.join(out, 'multitask' + multitask);
    const install = freshGuestProbePath('31', source);
    let copy;
    try {
        copy = await prepareGuestProbeCopy({ Version: '31', InstallSource: source, InstallRoot: install, OutputRoot: task,
            DriverImage: release('mltitask.386'), InstanceDriver: release('insignia.386'), MouseDriver });
        await verifyInstall(install, task, multitask);
    } catch (error) {
        errors.push(error);
    } finally {
        try {
            for (const file of copy?.Original ?? []) assert.equal(hashFile(copy.Source + file.path), file.sha256, 'Source changed: ' + file.path);
            if (copy) assert.equal(fs.readdirSync(source, { recursive: true, withFileTypes: true }).filter(file => file.isFile()).length,
                copy.Original.length, 'Source inventory changed');
        } finally {
            removeGuestProbeCopy(install, task, source);
        }
    }
}
if (errors.length) throw new AggregateError(errors, 'Win3.1 matrix failed; inspect ' + out);
console.log('PASS ' + rows.length + (mouseOnly ? ' Win3.1 mouse profiles' :
    reentry ? ' Win3.1 DOS reentry profiles' : ' Win3.1 controls including fullscreen and two DOS prompts'));

async function verifyInstall(install, task, multitask) {
    const pif = path.join(install, 'DOSCHECK.PIF');
    const patched = name => path.join(install, 'PATCH', name);
    const log = name => path.join(task, name);
    const buildLog = log('profile-build.log');
    assert.equal((await buildFixture(['x86', 'win31-profile', install], { stdout: buildLog })).exit, 0, 'Profile witness build failed');
    const cache = /^NTVDM_PROFILE_BIN=([^\r\n]+)/m.exec(fs.readFileSync(buildLog, 'utf8'))?.[1];
    assert(cache, 'Profile build receipt missing');
    const stageGuest = async (name, file, target = name) => runGuestCommand('prepare-test-inputs',
        ['-GuestRoot', install, task, file, target], task, 'stage-' + target + '.log');
    const stageController = async (name, target) => {
        await runGuestCommand('prepare-test-inputs', [task, path.join(cache, name), target], task, 'stage-' + target + '.log');
        return log(target);
    };
    const checkedRun = async (exe, args, receipt) => assert.equal((await runOwned(exe, args,
        { stdout: receipt, timeout: 120000 })).exit, 0, 'Fixture failed: ' + receipt);
    const update = (label, file, args) => checkedRun(release('PIF.EXE'), ['update', file, ...args], log(label + '-pif.log'));
    const flags = async label => {
        const receipt = log(label + '-flags.txt');
        await checkedRun(release('PIF.EXE'), ['show', pif], receipt);
        const field = /^W386\.FLAGS=0x([a-f0-9]+)\r?$/im.exec(fs.readFileSync(receipt, 'utf8'));
        assert(field, 'DOS prompt flags missing');
        return String((Number.parseInt(field[1], 16) & ~8) | 2);
    };

    const managed = ['WIN.COM', 'SYSTEM/DOSX.EXE', 'SYSTEM/KRNL386.EXE', 'SYSTEM/WIN386.EXE'];
    const hashes = managed.map(name => hashFile(path.join(install, name)));
    await runGuestCommand('select-guest-launch', [install, task, '31', '0', '1', 'install'], task, 'prepare.log');
    assert.deepEqual(managed.map(name => hashFile(path.join(install, name))), hashes, 'Profile changed an original guest image');
    await checkedRun(process.execPath, [path.join(repo, 'test/integration/verify-win31-groups.mjs'),
        '--suite', 'profile', '--install-root', install, '--build-root', log('program-groups')], log('program-groups.log'));
    assert(!fs.existsSync(pif) && !fs.existsSync(patched('EXEC.TXT')), 'Prompt fixture already exists');
    const mouse = ['MREADY.BIN', 'MDOWN.BIN'];

    async function runCase(name, label, options, outputs = [], validate) {
        const enhanced = name.startsWith('386-');
        const selected = log(label);
        const row = { multitask: enhanced ? multitask : 0, configuredMultitask: multitask, name, label };
        rows.push(row);
        try {
            for (const file of outputs) assert(!fs.existsSync(patched(file)), 'Stale fixture: ' + file);
            await runGuestCommand('select-guest-launch', [install, task, '31', name.slice(-1),
                String(row.multitask), 'select', enhanced ? '2' : '1', label], task, 'select-' + label + '.log');
            assert.equal(hashFile(path.join(install, 'SYSTEM/MOUSE.DRV')), hashFile(MouseDriver), 'Unexpected mouse driver');
            for (const file of ['INSIGNIA.386', 'MLTITASK.386']) {
                assert.equal(hashFile(patched(file)), hashFile(release(file)), 'Unexpected driver ' + file);
            }
            const observed = await runPreparedWindowsDesktop({ PackageRoot, InstallRoot: install, Observer: observer, Case: name,
                OutputRoot: selected, ...options(selected) });
            if (validate) validate(selected, observed);
            row.passed = true;
        } catch (error) {
            row.passed = false;
            row.error = error.message;
            errors.push(error);
        } finally {
            fs.mkdirSync(selected, { recursive: true });
            for (const file of outputs) {
                if (fs.existsSync(patched(file))) fs.renameSync(patched(file), path.join(selected, file));
            }
            writeJson(path.join(out, 'matrix.json'), rows);
        }
    }

    if (mouseOnly) {
        const image = await stageController('MOUSE.EXE', 'mouse-check.exe');
        for (const name of ['std-dosonly1', '386-dosonly1']) {
            await runCase(name, name, selected => ({
                WindowsProbeImage: image, RuntimeWatch: createWindowsMouseWitness(install, selected, observer)
            }), mouse);
        }
        return;
    }
    await stageGuest('DOSCHECK.PIF', path.join(install, 'DOSPRMPT.PIF'));
    await stageGuest('S14.CMD', path.join(repo, 'test/integration/multitask/scheduling-witness.cmd'));
    await stageGuest('SCHED.COM', path.join(cache, 'SCHED.COM'));
    const controller = await stageController(reentry ? 'INTERACT.EXE' : 'SCHEDULE.EXE', 'prompt-check.exe');
    const schedule = [...mouse, 'EXEC.TXT', 'SCHED.RUN', 'SCHED.GO', 'SCHED.END', 'SCHED.HB'];
    for (const name of reentry ? ['386-dosonly0'] : ['std-dosonly0', 'std-dosonly1', '386-dosonly0', '386-dosonly1']) {
        const enhanced = name.startsWith('386-');
        if (multitask && !enhanced) {
            await runCase(name, name, () => ({}));
            continue;
        }
        const native = name.endsWith('0') && !reentry;
        const arg = reentry ? '' : '/c ' + (native ? nativeCmd + ' /d /c ' + path.join(install, 'S14.CMD') : path.join(install, 'SCHED.COM'));
        const expected = !enhanced || (native && !multitask) ? 'blocking' : 'nonblocking';
        const overrides = reentry ? ['--w386-flags', await flags(name)] : [];
        await update(name, pif, ['--title', 'Scheduling prompt', '--directory', install, '--arguments', arg, ...overrides]);
        await runCase(name, name, selected => ({ WindowsProbeImage: controller, RuntimeWatch: watchWindowsScheduling({
            install, out: selected, observer, expected, route: reentry ? 'SCHED.COM' : undefined, hostVersion: native ? hostVersion : undefined
        }) }), schedule);
    }
    if (reentry) return;

    const fullscreen = await stageController('PROMPT.EXE', 'prompt-fullscreen.exe');
    const windowed = await flags('fullscreen');
    await stageGuest('FULLKEY.COM', path.join(cache, 'FULLKEY.COM'));
    await update('fullscreen', pif, ['--arguments', '/c ' + path.join(install, 'FULLKEY.COM'), '--w386-flags', windowed]);
    for (const name of ['386-dosonly1', '386-dosonly0']) {
        await runCase(name, name + '-fullscreen', selected => ({
            WindowsProbeImage: fullscreen, FullscreenKey: true, RuntimeWatch: createWindowsMouseWitness(install, selected, observer)
        }), [...mouse, 'EXEC.TXT', 'FULL.RUN'], (selected, observed) => {
            assert.match(fs.readFileSync(observed.observer, 'utf8'), /^window-key-message-count=6 window-enter-count=1\r?$/m);
            assert(fs.existsSync(patched('EXEC.TXT')), 'Missing DOS keyboard receipt');
            assert.match(fs.readFileSync(observed.observer + '.caf.txt', 'utf8'), /caf-visible-window=1/);
        });
    }

    await stageGuest('DOSPAIR.PIF', pif);
    for (const id of ['A', 'B']) {
        const image = 'RUN' + id + '.COM';
        await stageGuest(image, path.join(cache, image));
        await update('pair-' + id, id === 'A' ? pif : path.join(install, 'DOSPAIR.PIF'),
            ['--title', 'S14 prompt ' + id, '--w386-flags', windowed, '--arguments', '/c ' + path.join(install, image)]);
    }
    const pair = await stageController('PAIR.EXE', 'prompt-pair.exe');
    await runCase('386-dosonly1', '386-dosonly1-pair', selected => ({
        WindowsProbeImage: pair, PromptPair: true, RuntimeWatch: createWindowsMouseWitness(install, selected, observer)
    }), [...mouse, 'A.RUN', 'B.RUN', 'A.END', 'B.END', 'A.FOC', 'B.REQ', 'B.FOC', 'B.KEY'], () => {
        const ids = ['A', 'B'].map(id => {
            const receipt = fs.readFileSync(patched(id + '.END'));
            assert(receipt.length === 5 && receipt[0] === id.charCodeAt(0) && !receipt.readUInt16LE(3),
                'Invalid completion or inherited mouse callback for ' + id);
            return receipt.readUInt16LE(1);
        });
        assert(ids.every(Boolean) && ids[0] !== ids[1], 'Expected two distinct DOS VM IDs');
    });
}
