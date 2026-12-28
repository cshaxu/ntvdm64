import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../support/guest-archive.mjs';
import { packageBinaryRoot, runtimePackageUsers, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, LogRoot, NativeSurvivorFixture, XpGuestMedia = '0' } =
    fixtureOptions(['Observer', 'PackageRoot', 'LogRoot', 'NativeSurvivorFixture'], ['XpGuestMedia']);
const observer = fs.realpathSync(Observer);
const source = fs.realpathSync(PackageRoot);
const fixture = fs.realpathSync(NativeSurvivorFixture);
const delta = path.relative(fs.realpathSync(path.join(repo, 'build')), fixture);
assert(delta && !path.isAbsolute(delta) && !delta.split(path.sep).includes('..'), 'Fixture must stay below build');
assert(['0', '1'].includes(XpGuestMedia));
const binary = packageBinaryRoot(source);
for (const name of ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe']) {
    const file = path.join(binary, name);
    if (name !== 'ntvwm.exe' || fs.existsSync(file)) fs.accessSync(file, fs.constants.R_OK);
}
verifiedGuestCommandBanner(path.join(binary, 'COMMAND.COM'), XpGuestMedia === '1');

const prefix = buildOwnedPath(path.join(LogRoot, 'survivor'));
const name = 'native-surviving-client';
const report = prefix + '-' + name + '.txt';
const readText = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
const marker = 'NATIVE-PARENT-EXIT-37';
assert(!fs.existsSync(report), 'Use a fresh observation report');

async function observe(root, bin, program) {
    const args = [path.join(bin, 'run16.exe'), root, report, program, '--observe-console-input-text', 'survivor\r',
        '--observe-console-input-marker', marker, '--observation-timeout-ms', '20000'];
    const env = { ...process.env, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
    if (env.NTVDM_TRACE_ENTRY === 'images') env.MVDM_OBSERVER_PERFORMANCE = '1';
    delete env.MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC;
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    delete env.MVDM_OBSERVER_MILESTONE_INPUT;
    delete env.MVDM_TEST_FRAME_REPORT;

    const capture = {};
    let sample;
    try {
        const result = await runOwned(observer, args, {
            cwd: root, env, timeout: 55000, stdout: report + '.observer-out.txt', stderr: report + '.observer-err.txt',
            onSpawn(pid) {
                sample = runOwned(observer, ['--watch-frontends', root, String(pid)],
                    { capture, timeout: 56000 }).catch(error => ({ error }));
            }
        });
        assert.equal(result.exit, 0, 'Observer failed');
    } finally {
        const receipt = await sample;
        if (receipt?.error) throw receipt.error;
        assert.equal(receipt?.exit, 0, 'Frontend sampler failed');
    }
    const fields = Object.fromEntries(readText(report).split(/\r?\n/).flatMap(line => {
        const match = /^([a-z][a-z0-9-]*)=(.*)$/.exec(line);
        return match ? [[match[1], match[2]]] : [];
    }));
    assert.match(fields.pid, /^\d+$/);
    const image = path.join(bin, 'ntcon.exe').toLowerCase();
    const frontends = new Set();
    for (const line of capture.stdout.trim().split(/\r?\n/)) {
        const [pid, file] = line.split('\t');
        if (file?.toLowerCase() === image) frontends.add(Number(pid));
    }
    const [pid] = frontends;
    writeJson(report + '.frontend-pids.json', [...frontends]);
    assert(frontends.size === 1 && pid !== Number(fields.pid), 'Expected one observed independent frontend');
    const deadline = Date.now() + 10000;
    while (runtimePackageUsers(observer, root).split(/\r?\n/).some(line => line.startsWith(pid + '\t'))) {
        assert(Date.now() < deadline, 'Frontend did not retire after the surviving client completed');
        await delay(100);
    }
    assert.equal(fields.result, 'exited');
    assert.match(fields.exit, /^0x[0-9a-f]{1,8}$/i);
    assert.equal(Number(fields.exit), 37);
    assert.equal(fields['scripted-console-input'], 'delivered');
    assert.equal(fields['window-key-message-count'], '0 window-enter-count=0');
    assert.match(fields['window-key-failure'], /^none error=0 /);
    const screen = readText(report + '.console.txt').replace(/^\[\d+\]\s?/gm, '').replace(/\s/g, '').toUpperCase();
    assert.doesNotMatch(screen, /BADCOMMANDORFILENAME|ISNOTRECOGNIZEDASANINTERNALOREXTERNALCOMMAND/);
    for (const text of [marker, 'NATIVE-SURVIVOR-INPUT-OK']) assert(screen.includes(text), 'Missing Console marker ' + text);
    return Number(fields.exit);
}

const rows = [];
try {
    await withPhysicalRuntimeStage(source, observer, async (root, bin, retire) => {
        const tests = path.join(root, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        assert.equal(fs.realpathSync(tests).toLowerCase(), tests.toLowerCase(), 'Test directory is linked');
        const program = path.join(tests, 'SURVIVE.EXE');
        fs.copyFileSync(fixture, program, fs.constants.COPYFILE_EXCL);
        const started = Date.now();
        try {
            const actual = await observe(root, bin, program);
            rows.push({ Case: name, Expected: 37, Actual: actual, Report: report, Root: root,
                StartedMs: started, BodyMs: Date.now() - started, CleanupMs: 0 });
            console.log('PASS ' + name + ' ' + actual);
        } finally {
            const cleanup = Date.now();
            try {
                await retire();
                if (rows.length) rows[0].CleanupMs = Date.now() - cleanup;
            } finally {
                fs.unlinkSync(program);
            }
        }
    }, { retireOwnedUsers: true, serialRetirement: true });
} finally {
    writeJson(prefix + '-summary.json', rows);
}
