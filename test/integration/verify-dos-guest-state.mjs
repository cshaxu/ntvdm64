import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest } from './observation/runtime-package.mjs';
import { prepareProbeBatch, probeScreens } from './dos/probe-batch.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';

const { PackageRoot, Observer, OutputRoot, Suite = 'all', Case } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot'], ['Suite', 'Case']);
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
requirePrivateDesktop(observer, path.join(root, 'environment.txt'));

const debugCases = [
    { name: 'WATCH.COM', marker: 'S38_DEBUG_SCALAR_RMW_STRING_STACK_CODE_OK' },
    { name: 'DBGFREE.BAT', marker: 'S38_DEBUG_EXIT_OBSERVATION_END', handles: '00000' },
    // Unchanged DOSX leaves implicit-exit slots allocated.
    { name: 'DBGLIFE.BAT', marker: 'S38_DEBUG_EXIT_OBSERVATION_END', handles: '0123', exit: '00000001' }
];
const group = {
    int21: ['low', 'high'].flatMap(mode => ['direct', 'nested'].map(route => ({
        name: mode + '-' + route, source: 'INT21-' + mode + '.COM', file: 'D38F.COM',
        cwd: 'stage', route, limit: 25000, profileInput: true,
        validate({ screen, tests }) {
            assert.equal(screen.split('S38_INT21_IO_STATE_FAILURE_CLEANUP_OK').length - 1, 1, mode + ': INT21 cleanup');
            assert.doesNotMatch(screen, /S38_INT21_FAIL|S38_FAIL_INT21/);
            assert.equal(screen.split('S38_INT21_HIGH_BUFFER_CHUNKS_EOF_CLEANUP_OK').length - 1,
                Number(mode === 'high'), mode + ': INT21 high buffer');
            assert(!fs.existsSync(path.join(tests, 'D38IO.TMP')), 'Guest did not delete its test file');
        }
    }))),
    debug: debugCases.map(item => ({
        name: item.name, cwd: 'stage', route: 'command', limit: 25000, profileInput: true, exit: item.exit,
        validate({ screen }) {
            assert(screen.includes(item.marker), 'Missing debug witness: ' + item.marker);
            assert.doesNotMatch(screen, /S38_FAIL/);
            if (item.handles) assert.equal([...screen.matchAll(/S38_DEBUG_EXIT_HANDLE=(\d)/g)].map(m => m[1]).join(''), item.handles);
            if (item.exit) assert.match(screen, /^\[\d+\] S38_DEBUG_EXIT_ALLOCATION_FAILED stage=A\r?$/m);
            else assert.doesNotMatch(screen, /ALLOCATION_FAILED/);
        }
    })),
    mouse: [
        { name: 'GraphicsVisibility', source: 'MCVIDEO.COM', marker: 'CURSOR-VIDEO-PASS' },
        { name: 'State', source: 'MSTATE.COM', marker: 'MOUSE-STATE-PASS' },
        { name: 'VisibilityCount', source: 'MCCOUNT.COM', marker: 'CURSOR-COUNT-PASS' }
    ],
    pic: ['control', 'reinit'].map(name => ({
        name, source: 'PICIRQ.COM', args: name === 'reinit' ? 'R' : '', marker: 'PIC-REAL-IRQ0-PASS'
    })),
    devices: [{ name: 'Modules', source: 'VDDIO.COM', wait: true, limit: 25000 }],
    serial: ['direct', 'nested'].map(route => ({
        name: route, source: 'S45VCD.COM', cwd: 'stage', route, limit: 30000, wait: true
    })),
    dem: ['NoDelete', 'NoPressure', 'Deleted'].map(name => ({
        name, source: 'DEM-' + name + '.COM', marker: 'DEM-RESET-CONTINUED'
    }))
};

assert(Suite === 'all' || Object.hasOwn(group, Suite), 'Expected a guest state suite: ' + Object.keys(group).join(', '));
assert(!Case || (Suite !== 'all' && group[Suite].some(row => row.name.toLowerCase() === Case.toLowerCase())), 'Unknown suite case');
const selected = Object.entries(group).filter(([suite]) => Suite === 'all' || suite === Suite)
    .flatMap(([suite, rows]) => rows.filter(row => !Case || row.name.toLowerCase() === Case.toLowerCase())
        .map(row => ({ ...row, suite })));
const includes = suite => selected.some(row => row.suite === suite);
// The VCD query needs no output and must run before other DPMI clients.
// The EXEC parent checks its termination kind and exact exit before INT21.
const nested = ['serial', 'int21'].flatMap(suite => selected.filter(row => row.suite === suite && row.route === 'nested'));
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes');
const usesGuestApi = suite => suite === 'mouse' || suite === 'devices';
for (const target of new Set(selected.filter(row => row.suite !== 'serial' && row.suite !== 'pic').map(({ suite }) => usesGuestApi(suite) ? 'guest-dos-api' : 'guest-profiles'))) {
    const built = await buildFixture(['x86', target], { stdout: path.join(root, 'build-' + target + '.txt') });
    assert.equal(built.exit, 0, 'Guest fixture build failed: ' + target);
}

if (includes('mouse') || includes('dem') || includes('pic') || nested.length > 1) {
    const batch = await buildFixture(['x86', 'cpu-guest-probes'], { stdout: path.join(root, 'build-batch.txt') });
    assert.equal(batch.exit, 0, 'DOS batch parent build failed');
}

if (includes('serial')) {
    const host = await buildFixture(['x64', 'serial-port-mask'], { stdout: path.join(root, 'build-serial-mask.txt') });
    assert.equal(host.exit, 0, 'Host serial oracle build failed');
    const oracle = path.join(repo, 'build/.ninja/fixtures-x64/serial-port-mask.exe');
    const maskFile = path.join(root, 'serial-mask.txt');
    const observed = await runOwned(oracle, [], { stdout: maskFile, timeout: 10000 });
    assert.equal(observed.exit, 0, 'Host serial oracle failed');
    const mask = fs.readFileSync(maskFile, 'utf8').trim();
    assert(/^[0-9]+$/.test(mask) && Number(mask) <= 511, 'Invalid COM1-COM9 bit mask');
    const probe = await buildFixture(['x86', 'serial-discovery', mask], { stdout: path.join(root, 'build-serial-guest.txt') });
    assert.equal(probe.exit, 0, 'Serial discovery fixture build failed');
    writeJson(path.join(root, 'serial-inputs.json'), { mask: Number(mask), oracleSha256: hashFile(oracle) });
}

function probePath({ suite, source }) {
    const folder = { serial: 'serial-discovery', pic: 'cpu-integration' }[suite] ?? (usesGuestApi(suite) ? 'api' : 'profiles');
    return path.join(cache, folder, source);
}

function testInputs(row, out) {
    const { suite } = row;
    if (suite === 'debug') {
        const lifetime = fs.readFileSync(path.join(repo, 'test/integration/dpmi/dpmi_debug_lifetime.bat'), 'ascii')
            .replace(/\r?\n/g, '\r\n').trimEnd();
        const explicit = lifetime.replaceAll('LIFE.COM', 'LIFEFREE.COM');
        const files = ['WATCH.COM', 'LIFE.COM', 'LIFEFREE.COM'].map(name => path.join(cache, 'profiles', name));
        if (row.name === 'WATCH.COM') return [files[0]];
        // A failing WATCH or explicit release must not be hidden by the final
        // implicit-exit probe. Require each transition before advancing.
        const batch = row.cases ? [
            '@echo off', 'tests\\WATCH.COM', 'if errorlevel 1 goto end', 'echo #1#',
            explicit, 'if errorlevel 1 goto end', 'echo #2#', lifetime, ':end'
        ].join('\r\n') : row.name === 'DBGFREE.BAT' ? explicit : lifetime;
        const file = path.join(out, row.name);
        fs.writeFileSync(file, batch + '\r\n', { flag: 'wx', encoding: 'ascii' });
        return [file, ...files];
    }
    if (row.cases) return prepareProbeBatch(out, row.name, row.cases.map(item => ({
        file: probePath(item),
        args: item.args
    })), row.cwd === 'stage' ? 'tests\\' : '');
    const source = probePath(row);
    if (!row.file) return [source];
    const file = path.join(out, row.file);
    fs.copyFileSync(source, file, fs.constants.COPYFILE_EXCL);
    return [file];
}

async function observeDevices(stage, binary, tests, out, running) {
    const receipt = path.join(tests, 'VDD.DAT');
    const done = path.join(tests, 'VDD.GO');
    const deadline = Date.now() + 15000;
    while (fs.statSync(receipt, { throwIfNoEntry: false })?.size !== 3) {
        assert(Date.now() < deadline, 'Guest device queries did not return');
        await Promise.race([delay(50), running.then(() => { throw new Error('Guest exited before device receipt'); })]);
    }
    const worker = path.join(binary, 'ntvdm.exe');
    const rows = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'));
    const matches = rows.filter(([, image]) => image?.toLowerCase() === worker.toLowerCase());
    assert.equal(matches.length, 1, 'Expected one owned DOS worker for the device witness');
    const [[pid]] = matches;
    assert.match(pid, /^[1-9]\d*$/);
    const images = [];
    for (const name of ['VJOY.DLL', 'VCDEX.DLL']) {
        const module = path.join(binary, name);
        const result = await runOwned(observer, ['--observe-worker-module', pid, worker, module],
            { stdout: path.join(out, name + '.txt'), timeout: 5000 });
        assert.equal(result.exit, 0, 'Missing staged DOS device module: ' + name);
        images.push({ name, sha256: hashFile(module) });
    }
    const data = fs.readFileSync(receipt);
    assert.equal(data.length, 3, 'Incomplete device query');
    writeJson(path.join(out, 'devices.json'), { workerPid: Number(pid), images,
        gameportValue: data[0], opticalDrives: data.readUInt16LE(1) });
    fs.writeFileSync(done, '', { flag: 'wx' });
}

async function testCase(session, row, out) {
    const { suite } = row;
    const testFiles = testInputs(row, out);
    const name = row.file ?? row.source ?? row.name;
    const spec = row.exit ?? '00000000';
    const report = path.join(out, 'report.txt');
    await session(testFiles, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        const image = path.join(tests, name);
        const sources = testFiles.map(file => ({ file, sha256: hashFile(file) }));
        if (row.cases?.some(item => item.suite === 'pic')) {
            const inputs = [path.join(repo, 'test/integration/observation/pic_reset_eoi_guest.asm'),
                path.join(cache, 'cpu-integration/PICIRQ.COM'), observer];
            writeJson(path.join(out, 'guest-inputs.json'), inputs.map(file => ({ file, sha256: hashFile(file) })));
            for (const {file, sha256} of sources) assert.equal(hashFile(path.join(tests, path.basename(file))), sha256);
        }
        const args = [path.join(binary, 'run16.exe'), row.cwd === 'stage' ? stage : tests, report];
        if (row.wait) args.push('--wait');
        if (row.route === 'nested') args.push('COMMAND.COM', '/c', 'COMMAND.COM', '/c', 'tests\\' + name);
        else if (row.route === 'command') args.push('COMMAND.COM', '/c', image);
        else args.push((suite === 'int21' || suite === 'serial') ? 'tests\\' + name : image);
        const limit = row.limit ?? 60000;
        args.push('--observation-timeout-ms', String(limit));
        const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...ownedDesktop,
            MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
        if (row.profileInput) env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        if (suite === 'int21') {
            env.MVDM_OBSERVER_SHORT_HISTORY = '1';
            assert(!fs.existsSync(path.join(tests, 'D38IO.TMP')), 'Guest test file must initially be absent');
        }
        saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
        writeJson(path.join(out, 'inputs.json'), sources);
        const owner = new AbortController();
        const running = runOwned(observer, args, { cwd: stage, env, timeout: limit + 15000, signal: owner.signal,
            stdout: report + '.stdout', stderr: report + '.stderr' });
        if (row.devices) {
            try { await observeDevices(stage, binary, tests, out, running); }
            catch (error) { owner.abort(); await running.catch(() => {}); throw error; }
        }
        const result = await running;
        writeJson(path.join(out, 'observer-process.json'), { ...result, args });
        assert.equal(result.exit, 0, 'Observer failed');
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(status.includes('result=exited') && status.includes('exit=0x' + spec), 'Wrong guest exit');
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        row.validate?.({ screen, tests });
        if (row.cases) {
            // MCVIDEO erases its initial tag. The debug script starts with WATCH.
            const untagged = row.cases[0].name === 'GraphicsVisibility' || suite === 'debug';
            const screens = probeScreens(untagged ? '#0#' + screen : screen, row.cases.length);
            row.cases.forEach((item, i) => {
                const output = screens[i];
                // The second INT21 client's 5Bh create-new also proves the first removed D38IO.TMP.
                if (item.validate) return item.validate({ screen: output, tests });
                if (item.suite === 'serial') return; // VCD mask checked by the guest, exit checked by EXEC.
                if (item.suite === 'devices') return; // live module and 3-byte device receipt above
                assert.equal(output.split(item.marker).length - 1, 1, item.name + ': expected one ' + item.marker);
                assert.doesNotMatch(output, /PIC-REAL-IRQ0-STOPPED|DEM-RESET-(?:NO-MORE|PROBE-FAILED)|(?:CURSOR-VIDEO|CURSOR-COUNT|MOUSE-STATE)-(?:FAIL|UNAVAILABLE)/);
                if (item.suite === 'dem') assert.match(output, /ANCHOR=S12[ABC]\.TMP RETURNED=S12[ABC]\.TMP/);
                if (item.name === 'State') assert.match(output.slice(0, output.indexOf(item.marker)), /SUM=([0-9A-F]{2}) SAVED=\1/);
            });
        }
    });
    return spec;
}

// Plan by startup contract. DOSX debug slots leak on implicit exit, so that
// sequence must run last. The plain EXEC group starts with the video reset
// and checks device modules live. IRQ control restores INT 08h before the
// final reset witness, so that no later client inherits a reinitialized PIC.
const launches = selected.filter(row => row.route === 'direct');
if (nested.length === 1) launches.push(nested[0]);
else if (nested.length) launches.push({ suite: 'int21', name: 'PROBES.COM', cwd: 'stage', route: 'nested',
    profileInput: true, wait: nested.some(item => item.wait), limit: Math.max(...nested.map(item => item.limit)), cases: nested });
const debug = selected.filter(row => row.suite === 'debug');
if (debug.length === 1) launches.push(debug[0]);
else if (debug.length) launches.push({ suite: 'debug', name: 'DEBUG.BAT', cwd: 'stage', route: 'command',
    profileInput: true, exit: debug.at(-1).exit, limit: 25000, cases: debug });
const plain = ['mouse', 'dem', 'devices', 'pic'].flatMap(suite => selected.filter(row => row.suite === suite));
if (plain.length) {
    const devices = includes('devices');
    if (plain.length === 1 && devices) launches.push({ ...plain[0], devices });
    else launches.push({ suite: 'plain', name: 'PROBES.COM', devices, wait: devices || includes('pic'), cases: plain });
}

const outcomes = [];
await withDosProbeSession(packageRoot, observer, async session => {
    for (const row of launches) {
        const out = path.join(root, row.suite + '-' + row.name);
        fs.mkdirSync(out);
        try {
            const guestExit = await testCase(session, row, out);
            for (const { suite, name, exit } of row.cases ?? [row]) {
                outcomes.push({ suite, name, guestExit: exit ?? '00000000', launcherExit: guestExit, result: 'pass' });
                console.log('PASS ' + suite + '/' + name);
            }
        } catch (error) {
            for (const { suite, name } of row.cases ?? [row])
                outcomes.push({ suite, name, result: 'fail', error: error.message });
            console.error('FAIL ' + row.suite + '/' + row.name + ': ' + error.message);
        }
        writeJson(path.join(root, 'results.json'), outcomes);
    }
});
assert.deepEqual(outcomes.map(row => row.suite + '/' + row.name).sort(),
    selected.map(row => row.suite + '/' + row.name).sort(), 'DOS launch plan changed coverage');
if (outcomes.some(row => row.result === 'fail')) process.exitCode = 1;
