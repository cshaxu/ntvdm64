import { startsIndicator, faultWitness } from './w9x-indicator.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from './runtime-package.mjs';
import { guestWindowsPath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';
import { buildMouseTools, createWindowsMouseWitness } from '../multitask/windows-scheduling.mjs';

const { PackageRoot, InstallSource, Observer, OutputRoot, MouseDriver, Multitask } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'Observer', 'OutputRoot', 'MouseDriver', 'Multitask']);
assert(['0', '1'].includes(Multitask));
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const log = name => path.join(out, name);
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const release = name => path.join(repo, 'assets/release', name);
const image = log('controller.exe');
requirePrivateDesktop(observer, log('environment.txt'));
await buildMouseTools(out);
const task = log('copy');
const { Destination: install } = await prepareGuestProbeCopy({ Version: '95', InstallSource: source, OutputRoot: task,
    DriverImage: release('mltitask.386'), InstanceDriver: release('insignia.386'), MouseDriver });
try {
    const guest = guestWindowsPath(install);
    const patch = name => path.join(install, 'PATCH', name);
    await runGuestCommand('select-guest-launch', [install, task, '95', '0', Multitask, 'install'], out, 'select.log');
    const system = fs.readFileSync(path.join(install, 'SYSTEM.INI'), 'latin1');
    const vmd = /^mouse=(.+)$/im.exec(system)?.[1].trim();
    assert(vmd);
    const mouse = /^mouse\.drv=(.+)$/im.exec(system)?.[1].trim();
    assert.equal(mouse?.toLowerCase(), 'mouse.drv');
    const installed = hashFile(path.join(install, 'SYSTEM/MOUSE.DRV'));
    assert.equal(installed, hashFile(MouseDriver));
    const active = system.toLowerCase().split(/\r?\n/).map(line => line.trim());
    assert.equal(active.includes('device=' + path.join(guest, 'PATCH/MLTITASK.386').toLowerCase()), Multitask === '1');
    const waitIndicator = startsIndicator(install, release(''));
    const compiled = await runOwned('nasm.exe', ['-f', 'bin', '-DW31_INSTALL="' + guest + '"',
        ...(waitIndicator ? ['-DMV_WAIT_INDICATOR'] : []), '-DW31_EDITOR_ACTIONS="w9x-mouse.inc"', '-DW31_EDITOR_DATA="w9x-mouse.inc"',
        'win31_startup_contract.asm', '-o', image], { cwd: import.meta.dirname, stdout: log('assemble.log'), stderr: log('assemble.err') });
    assert.equal(compiled.exit, 0, 'Mouse witness assembly failed');
    const files = ['MREADY.BIN', 'MDOWN.BIN', 'MUP.BIN'];
    for (const name of files) assert(!fs.existsSync(patch(name)), 'Stale receipt ' + name);
    const faults = faultWitness(install, out);
    const matrix = await runPreparedWindowsDesktop({ PackageRoot, InstallRoot: install, Observer: observer,
        Case: '386-dosonly0', Windows95: true, WindowsProbeImage: image, OutputRoot: log('runtime'),
        RuntimeWatch: createWindowsMouseWitness(install, out, observer), TimeoutMs: 180000,
        TimeoutSurface: path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools/surface.exe')
    }).finally(() => {
        for (const name of files) if (fs.existsSync(patch(name))) fs.copyFileSync(patch(name), log(name));
        faults();
    });
    const states = files.map((name, i) => {
        const bytes = fs.readFileSync(patch(name));
        assert.equal(bytes.length, 6);
        assert.equal(bytes.readUInt16LE(4), i === 1 ? 0x8000 : 0);
        return { x: bytes.readInt16LE(), y: bytes.readInt16LE(2), pressed: Boolean(bytes.readUInt16LE(4)) };
    });
    assert(states[0].x !== states[1].x || states[0].y !== states[1].y);
    writeJson(log('result.json'), { source, installed, vmd, Multitask, waitIndicator, states, matrix });
    console.log('PASS', source, installed, vmd, Multitask, states, matrix);
} finally {
    removeGuestProbeCopy(install, task, source);
}
