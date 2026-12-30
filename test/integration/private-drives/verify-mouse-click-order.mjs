import { captureSurface } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { runtimePackageUsers } from '../observation/runtime-package.mjs';
import { observer } from './observe-private-dos.mjs';
import { runSetupStage2 } from './run-setup-stage2.mjs';

const { InstalledRoot, PackageRoot, OutputRoot, DosMode = '1' } = fixtureOptions(
    ['InstalledRoot', 'PackageRoot', 'OutputRoot'], ['DosMode']);
assert(/^[01]$/.test(DosMode), 'Invalid DOSONLY mode');
const evidence = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const out = name => path.join(evidence, name);
const runRoot = out('run');
const mouse = path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools');
const probe = path.join(mouse, 'probe.exe');
const hook = path.join(mouse, 'mouse-hook.dll');
const surface = path.join(mouse, 'surface.exe');
const witness = path.join(repo, 'build/.ninja/fixtures-x86/win95-mouse_click/MCLICK.EXE');
const digest = file => ({ Path: file, Hash: hashFile(file), Algorithm: 'SHA256' });
writeJson(out('inputs.json'), [probe, hook, surface, witness].map(digest));

const controller = new AbortController();
let completed = false;
const observation = runSetupStage2({
    InstalledRoot, PackageRoot, CompatDriver: path.join(repo, 'assets/release/w9xcore.sys'),
    WitnessExe: witness, PackageProfile: true, SourcePackage: true, IgnoreSerialWarnings: true,
    ManualWitness: true, Relaunch: true, DosMode, OutputRoot: runRoot, TimeoutMs: '420000'
}, { signal: controller.signal }).then(value => ({ value }), error => ({ error })).finally(() => { completed = true; });

const deadline = Date.now() + 360000;
async function waitFor(find, message) {
    while (!completed && Date.now() < deadline) {
        const result = find();
        if (result) return result;
        await delay(250);
    }
    const outcome = completed ? await observation : undefined;
    if (outcome?.error) throw outcome.error;
    throw new Error(message);
}
function readWhenPresent(file) {
    if (!fs.existsSync(file)) return undefined;
    try { return JSON.parse(fs.readFileSync(file, 'utf8')); }
    catch (error) { if (error instanceof SyntaxError) return undefined; throw error; }
}

let result;
try {
    const owner = await waitFor(() => readWhenPresent(path.join(runRoot, 'run.json')), 'Guest observer did not start');
    const stage = fs.readFileSync(path.join(runRoot, 'stage.txt'), 'utf8').trim();
    const drive = path.join(stage, 'drivec');
    const expected = path.join(stage, 'system32/ntcon.exe').toLowerCase();
    const frontend = await waitFor(() => {
        const peers = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(Boolean)
            .map(line => line.split('\t')).filter(([, image]) => image.toLowerCase() === expected);
        assert(peers.length <= 1, 'Expected one owned frontend');
        return peers[0]?.[0];
    }, 'No owned frontend');
    const desktop = 'NTVDMConsoleTest-' + owner.pid;
    async function action(file, tag, ...args) {
        const receipt = await runOwned(file, [frontend, desktop, ...args], {
            cwd: stage, stdout: out(tag + '.log'), stderr: out(tag + '.err'), timeout: 10000
        });
        assert.equal(receipt.exit, 0, 'Private desktop action failed: ' + tag);
    }
    const frame = async label => assert((await captureSurface(surface, frontend, desktop)).length, label);
    const state = () => {
        const stateFile = path.join(drive, 'CALCST.BIN');
        try {
            const bytes = fs.readFileSync(stateFile);
            if (bytes.length === 40 && bytes.readUInt32LE(0) === 0x43414c43) return Array.from({ length: 10 },
                (_, index) => bytes.readInt32LE(index * 4));
        } catch (error) {
            if (!['ENOENT', 'EPERM', 'EBUSY'].includes(error.code)) throw error;
        }
    };
    // Preserve the settled-shell allowance before sending the quick input pairs.
    await delay(60000);
    assert(!completed, 'Guest observer retired during desktop startup');
    await frame('before-launch');
    async function rawKey(name, scan, value, down, mods = 0) {
        const tag = 'key-' + name + '-' + down;
        await action(probe, tag, hook, '--key', String(scan), String(value), String(down), String(mods), out(tag + '.txt'));
    }
    async function key(name, scan, value, mods = 0) {
        await rawKey(name, scan, value, 1, mods);
        await rawKey(name, scan, value, 0, mods);
    }
    async function launchCalculator(attempt) {
        await key(attempt + '-welcome', 1, 196609);
        await rawKey(attempt + '-ctrl', 29, 196612, 1, 1);
        await key(attempt + '-start', 1, 196609, 1);
        await rawKey(attempt + '-ctrl', 29, 196612, 0);
        await delay(350);
        await key(attempt + '-run', 19, 82);
        await delay(350);
        const driveLetter = fs.readFileSync(path.join(drive, 'WINDOWS/PATCH/ROOT.DOS'), 'ascii').trim()[0].toUpperCase();
        const scans = [30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44];
        const letter = (label, value) => key(label, scans[value.charCodeAt(0) - 65], value.charCodeAt(0));
        await letter(attempt + '-drive', driveLetter);
        await rawKey(attempt + '-shift', 42, 196611, 1, 4);
        await key(attempt + '-colon', 39, 59, 4);
        await rawKey(attempt + '-shift', 42, 196611, 0);
        await key(attempt + '-slash', 43, 92);
        for (const [index, ch] of [...'WITNESS.EXE'].entries()) {
            if (ch === '.') await key(attempt + '-dot', 52, 46);
            else await letter(attempt + '-letter-' + index + '-' + ch, ch);
        }
        await key(attempt + '-enter', 28, 131073);
    }
    await launchCalculator('start');
    const initialLaunchDeadline = Date.now() + 15000;
    while (!state()?.[3] && !completed && Date.now() < initialLaunchDeadline) await delay(250);
    if (!completed && !state()?.[3]) {
        // An additional startup dialog can take the first Escape. Save the private desktop before retrying.
        await frame('before-launch-retry');
        await launchCalculator('retry');
    }
    await waitFor(() => state()?.[3], 'No live Calculator witness');

    const input = (tag, dx, dy, buttons) => action(probe, tag + '-input', hook,
        String(dx), String(dy), String(buttons), out(tag + '-input.txt'));
    const current = () => {
        const frame = state();
        assert(frame?.[3], 'Calculator witness stopped');
        return frame;
    };
    async function snapshot(tag, expectedState) {
        await delay(500);
        const receipt = current();
        assert.equal(receipt[2], expectedState, 'Wrong button state after ' + tag);
        writeJson(out(tag + '-state.json'), receipt);
        await frame(tag);
    }

    await input('enter', 0, 0, 0);
    await delay(300);
    const corner = current();
    await input('corner', corner[8], corner[9], 0);
    for (const tag of ['target', 'correct']) {
        await delay(300);
        const cursor = current();
        await input(tag, cursor[6] - cursor[4], cursor[7] - cursor[5], 0);
    }
    await snapshot('before', 0);
    for (let attempt = 1; attempt <= 6; ++attempt) {
        await input('quick' + attempt, '--click', 0, 1);
        await snapshot('quick' + attempt, 0);
    }
    await input('held-down', 0, 0, 1);
    await snapshot('held-down', 1);
    await delay(500);
    await input('held-up', 0, 0, 0);
    await snapshot('held-up', 0);
    fs.copyFileSync(path.join(drive, 'CALCLOG.TXT'), out('calculator.txt'));
    assert.match(fs.readFileSync(out('calculator.txt'), 'utf8'), /display=\s*7777777\.?(?:\r?\n|$)/,
        'Calculator did not receive seven clicks');
    writeJson(out('tested-worker.json'), digest(path.join(stage, 'system32/ntvdm.exe')));
    result = { passed: true, quickPairs: 6, heldPairs: 1, display: '7777777', dosMode: DosMode,
        scope: 'Normalized frontend input on the actual Calculator' };
} finally {
    controller.abort();
    const outcome = await observation;
    if (outcome.error) throw outcome.error;
    fs.copyFileSync(path.join(runRoot, 'cleanup.json'), out('cleanup.json'));
}
assert(result, 'Missing Calculator result');
writeJson(out('result.json'), result);
console.log('PASS seven Calculator clicks, including held release, DOSONLY=' + DosMode);
