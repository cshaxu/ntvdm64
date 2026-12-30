import { stageEditors } from './windowed-editors.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

const { DriverImage = path.join(repo, 'assets/release/mltitask.386'), PackageRoot, InterruptObserver, Observer, InstallSource,
    InstallRoot, OutputRoot, FirstExit = 'Native', SaveWitness = '0', DosOnly = '0', MouseMenu = '0',
    FirstDosBeforeSecond = '0', ExplicitVmd = '0', MouseCalloutBridge, RegistrySnapshotMonitor,
    InstanceDriver = path.join(repo, 'assets/release/insignia.386') } =
    fixtureOptions(['PackageRoot', 'InterruptObserver', 'Observer', 'InstallSource', 'OutputRoot'],
        ['DriverImage', 'InstallRoot', 'FirstExit', 'SaveWitness', 'DosOnly', 'MouseMenu', 'FirstDosBeforeSecond',
            'ExplicitVmd', 'MouseCalloutBridge', 'RegistrySnapshotMonitor', 'InstanceDriver']);
assert(['Native', 'Dos'].includes(FirstExit), 'First exit must be Native or Dos');
assert([SaveWitness, DosOnly, MouseMenu, FirstDosBeforeSecond, ExplicitVmd].every(value => /^[01]$/.test(value)), 'Switch expects 0 or 1');
const guestOnly = DosOnly === '1';
const save = SaveWitness === '1';
const mouseMenu = MouseMenu === '1';
const staged = FirstDosBeforeSecond === '1';
assert(!guestOnly || (!save && !staged), 'DOSONLY requires its dedicated editor controller');
assert(guestOnly || !RegistrySnapshotMonitor, 'No-payload registry assertion requires DOSONLY');

const install = path.resolve(InstallRoot ?? freshGuestProbePath('31', InstallSource));
const out = path.resolve(OutputRoot);
const packageRoot = fs.realpathSync(PackageRoot);
assert(!fs.existsSync(install) && !fs.existsSync(out), 'Use fresh guest and evidence paths');
const patch = name => path.join(install, 'PATCH', name);
const log = name => path.join(out, name);
const text = file => fs.readFileSync(file, 'latin1');
const mode = '386-dosonly' + DosOnly;
const marker = patch('EDITORS.BIN');

function verifyGuestOnly(screens) {
    if (RegistrySnapshotMonitor) {
        const records = JSON.parse(text(log('runtime/' + mode + '.registry.json')));
        const workers = records.filter(row => row.category === 2);
        assert.equal(workers.length, 1, 'Expected one guest worker');
        assert.equal(workers[0].kind, 0, 'Unexpected native worker in DOSONLY');
        assert.equal(records.filter(row => row.category === 1).length, 1, 'Expected one root frontend');
        assert(records.every(row => [1, 2].includes(row.category)), 'DOSONLY admitted a host task or VM frontend');
    }
    for (const label of ['Save As', 'Exit']) assert(screens.includes(label), 'Missing DOS editor menu item: ' + label);
    assert.doesNotMatch(text(log('trace.txt')), /^7 /m, 'DOSONLY admitted a host command');
    assert.match(screens, /cannot be run in DOS mode|requires Microsoft Windows|must be run under Win32/i, 'Missing native executable DOS refusal');
    return { dosonly: 1, guestEditorMenu: true, mouseMenu, hostCommandAdmissions: 0, hostRegistryVerified: Boolean(RegistrySnapshotMonitor),
        normalExit: true };
}

function verifyDualEditors(screens) {
    const frames = screens.split(/(?=^VM=)/m).filter(frame => frame.startsWith('VM='));
    const native = frames.find(frame => frame.includes('New File') && frame.includes('Exit'));
    const dos = frames.find(frame => frame.includes('Save As') && frame.includes('Exit') && !frame.includes('New File'));
    assert(native && dos, 'Both editors must report their actual File menus');
    const nativeVm = /^VM=(\w+)/.exec(native)?.[1];
    const dosVm = /^VM=(\w+)/.exec(dos)?.[1];
    assert(nativeVm && dosVm && nativeVm !== dosVm, 'Editor menus must belong to distinct guest VMs');
    if (staged && mouseMenu) assert(fs.readFileSync(patch('MENUSTG.BIN')).readUInt32LE() >= 3,
        'First DOS editor menu did not reopen after the second VM appeared');
    assert.equal(fs.readFileSync(patch('DONE.BIN')).readUInt32LE(), 2, 'Both commands must complete');
    if (save) {
        for (const [name, expected] of [['A.TXT', 'aaa'], ['B.TXT', 'bbb']]) {
            assert.equal(text(patch(name)).trim(), expected, 'Wrong saved contents: ' + name);
            fs.copyFileSync(patch(name), log(name));
        }
    }
    return { firstExit: FirstExit, nativeVm, dosVm, menus: true, completed: 2, mouseMenu, mouseExitVerified: mouseMenu,
        saveVerified: save, firstDosBeforeSecond: staged, stagedMenuFrames: staged && mouseMenu };
}

let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '31', DriverImage, InstallSource, InstallRoot: install, OutputRoot: out,
        InterruptObserver, InstanceDriver });
    const callout = MouseCalloutBridge ? fs.realpathSync(MouseCalloutBridge) : '-';
    await runGuestCommand('prepare-win31-editors', [install, out, packageRoot, callout, SaveWitness,
        FirstDosBeforeSecond, ExplicitVmd, DosOnly], out, 'editor-profile.log');
    assert.equal(hashFile(path.join(packageRoot, 'system32/COMMAND.COM')), hashFile(patch('COMMAND.COM')), 'COMMAND copy mismatch');
    stageEditors(patch);
    const controller = log('controller.exe');
    await runGuestCommand('build-win31-editor', [controller, install, MouseMenu, DosOnly, SaveWitness,
        FirstExit === 'Dos' ? '1' : '0', FirstDosBeforeSecond], out, 'controller-build.log', 300000);
    const keep = new Set(['SYSTEMROOT', 'WINDIR', 'COMSPEC', 'PATHEXT', 'SYSTEMDRIVE', 'NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE', 'PROCESSOR_IDENTIFIER', 'OS']);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => keep.has(key.toUpperCase())));
    Object.assign(env, {
        MVDM_COMPLETION_COUNT: patch('DONE.BIN'), MVDM_PROMPT_READERS: patch('READERS.BIN'),
        MVDM_SCREEN_TRACE: log('screens.txt'), MVDM_EDITORS_READY: marker, MVDM_REAL_COMMAND: '1',
        MVDM_CONTINUATION_TRACE: log('trace.txt'),
    });
    if (guestOnly) Object.assign(env, { MVDM_GUEST_SCREEN: log('screens.txt'), MVDM_READ_TOTAL: patch('TOTAL.BIN') });
    if (staged && mouseMenu) env.MVDM_MENU_SEQUENCE = patch('MENUSTG.BIN');
    const receipt = await runPreparedWindowsDesktop({ PackageRoot: packageRoot, InstallRoot: install, Observer,
        OutputRoot: log('runtime'), Case: mode, WindowsProbeImage: controller, TimeoutMs: 90000, ObserverEnvironment: env,
        RegistrySnapshotMonitor, RegistrySnapshotMarker: RegistrySnapshotMonitor ? marker : undefined });
    assert(receipt.normalExit, 'Editor controller did not exit Windows normally');
    const screens = text(log('screens.txt'));
    writeJson(log('editor-result.json'), guestOnly ? verifyGuestOnly(screens) : verifyDualEditors(screens));
} finally {
    try {
        if (copy) {
            const files = fs.readdirSync(copy.Source, { recursive: true, withFileTypes: true }).filter(entry => entry.isFile());
            assert.equal(files.length, copy.Original.length, 'Original installation inventory changed');
            for (const row of copy.Original) assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Original changed: ' + row.path);
        }
    } finally {
        removeGuestProbeCopy(install, out, InstallSource);
    }
}
console.log(guestOnly ? 'PASS DOSONLY editor and native refusal' : 'PASS dual Win31 editor menu and exit');
