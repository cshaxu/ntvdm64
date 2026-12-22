import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { guestWindowsPath, freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';
import { buildMouseTools, prepareWindowsScheduling } from './windows-scheduling.mjs';

const { PackageRoot, InstallSource, Observer, OutputRoot, DosReentry = '0', NativeScheduling = '0', RestartCheck = '0' } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'], ['DosReentry', 'NativeScheduling', 'RestartCheck']);
for (const value of [DosReentry, NativeScheduling, RestartCheck]) assert(['0', '1'].includes(value), 'Expected option value 0 or 1');
const native = NativeScheduling === '1';
const dos = DosReentry === '1';
const schedule = native || dos;
const restart = RestartCheck === '1';
assert(!native || !dos, 'Select one scheduling child type');
assert(!restart || !schedule, 'Restart control requires the startup and exit witness');
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const release = name => path.join(repo, 'assets/release', name);
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
if (schedule) await buildMouseTools(out);
const activeMouse = /^mouse\.drv=(.+)\r?$/im.exec(fs.readFileSync(path.join(source, 'SYSTEM.INI'), 'latin1'))?.[1]?.trim();
assert(activeMouse, 'Missing installed Win95 mouse driver setting');
const patchMouse = activeMouse.toLowerCase().endsWith('\\patch\\mouse.drv');
assert(patchMouse || activeMouse.toLowerCase() === 'mouse.drv', 'Unexpected Win95 mouse driver target');
const rows = [];
const errors = [];
for (const dosonly of schedule ? [0] : [0, 1]) {
    for (const multitask of [0, 1]) {
        const task = path.join(out, 'dos' + dosonly + '-multitask' + multitask);
        const install = freshGuestProbePath('95', source);
        const row = { dosonly, instanceDriver: true, multitask, startup: false, normalExit: false, exitAccepted: false,
            knownExitOne: false, restartVerified: false, editorInteraction: 'pending' };
        rows.push(row);
        try {
            await prepareGuestProbeCopy({ Version: '95', InstallSource: source, InstallRoot: install, OutputRoot: task,
                DriverImage: release('mltitask.386'), InstanceDriver: release('insignia.386'), MouseDriver: patchMouse ? undefined : release('MOUSE.DRV') });
            if (patchMouse) {
                const selected = /^mouse\.drv=(.+)\r?$/im.exec(fs.readFileSync(path.join(install, 'SYSTEM.INI'), 'latin1'))?.[1];
                assert.equal(selected?.trim().toLowerCase(), path.join(install, 'PATCH/MOUSE.DRV').toLowerCase(), 'Mouse setting escaped the staged installation');
                await runGuestCommand('prepare-test-inputs', ['-GuestPatch', install, task, release('MOUSE.DRV'), 'MOUSE.DRV'], task, 'stage-mouse.log');
            }
            const mouse = path.join(install, patchMouse ? 'PATCH' : 'SYSTEM', 'MOUSE.DRV');
            assert.equal(hashFile(mouse), hashFile(release('MOUSE.DRV')), 'Wrong released mouse driver');
            await runGuestCommand('select-guest-launch', [install, task, '95', String(dosonly), String(multitask), 'install'], task, 'select.log');
            for (const name of ['PIF.EXE', 'INI.EXE']) {
                assert.equal(hashFile(path.join(install, 'PATCH', name)), hashFile(release(name)), 'Wrong released launcher tool: ' + name);
            }
            const enabled = fs.readFileSync(path.join(install, 'SYSTEM.INI'), 'latin1').split(/\r?\n/)
                .map(line => line.trim().toLowerCase());
            for (const [name, active] of [['INSIGNIA.386', true], ['MLTITASK.386', Boolean(multitask)]]) {
                assert.equal(enabled.includes(('device=' + path.join(guestWindowsPath(install), 'PATCH', name)).toLowerCase()), active, 'Unexpected enabled driver: ' + name);
            }
            const runtime = schedule ? await prepareWindowsScheduling({
                install, out: task, packageRoot: PackageRoot, observer, route: native ? 'native' : 'dos', multitask
            }) : {};
            const options = { PackageRoot, InstallRoot: install, Observer: observer, Case: '386-dosonly' + dosonly, Windows95: true, TimeoutMs: 90000 };
            const observed = await runPreparedWindowsDesktop({ ...options, ...runtime, OutputRoot: path.join(task, 'startup') });
            Object.assign(row, { startup: observed.probeStarted && observed.progmanAndMode, normalExit: observed.normalExit,
                exitAccepted: observed.exitAccepted, knownExitOne: observed.knownExitOne });
            if (restart) {
                await runPreparedWindowsDesktop({ ...options, OutputRoot: path.join(task, 'restart') });
                row.restartVerified = true;
            }
            row.passed = true;
        } catch (error) {
            errors.push(error);
            row.error = error.message;
            const record = path.join(task, 'startup/matrix-results.json');
            if (fs.existsSync(record)) {
                const [observed] = JSON.parse(fs.readFileSync(record, 'utf8'));
                row.startup = Boolean(observed.probeStarted && observed.progmanAndMode);
                row.normalExit = Boolean(observed.normalExit);
            }
            row.passed = false;
        } finally {
            try {
                if (schedule) {
                    for (const name of ['SCHED.RUN', 'SCHED.END', 'SCHED.HB', 'EXEC.TXT', 'MREADY.BIN', 'MDOWN.BIN']) {
                        const marker = path.join(install, 'PATCH', name);
                        if (fs.existsSync(marker)) fs.copyFileSync(marker, path.join(task, name));
                    }
                }
            } finally {
                try {
                    removeGuestProbeCopy(install, task, source);
                } finally {
                    writeJson(path.join(out, 'matrix.json'), rows);
                }
            }
        }
    }
}
if (errors.length) throw new AggregateError(errors, 'Win95 matrix failed; inspect ' + path.join(out, 'matrix.json'));
console.log('PASS ' + rows.length + ' Win95 ' + (native ? 'native scheduling' : dos ? 'DOS reentry scheduling' :
    restart ? 'startup, natural exit and restart' : 'startup and natural exit') + ' controls');
