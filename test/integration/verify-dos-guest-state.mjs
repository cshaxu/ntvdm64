import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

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
            assert.match(screen, /S38_INT21_IO_STATE_FAILURE_CLEANUP_OK/);
            assert.doesNotMatch(screen, /S38_INT21_FAIL/);
            if (mode === 'high') assert.match(screen, /S38_INT21_HIGH_BUFFER_CHUNKS_EOF_CLEANUP_OK/);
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
        { name: 'State', source: 'MSTATE.COM', marker: 'MOUSE-STATE-PASS' },
        { name: 'VisibilityCount', source: 'MCCOUNT.COM', marker: 'CURSOR-COUNT-PASS' },
        { name: 'GraphicsVisibility', source: 'MCVIDEO.COM', marker: 'CURSOR-VIDEO-PASS' }
    ].map(item => ({
        ...item, cwd: 'stage',
        validate({ screen }) {
            assert(screen.includes(item.marker), 'Missing mouse witness: ' + item.marker);
            if (item.name === 'State') assert.match(screen, /SUM=([0-9A-F]{2}) SAVED=\1/);
        }
    })),
    devices: [{ name: 'Modules', source: 'VDDIO.COM', wait: true, limit: 25000 }],
    serial: ['direct', 'nested'].map(route => ({
        name: route, source: 'S45VCD.COM', cwd: 'stage', route, limit: 30000, wait: true
    })),
    dem: ['NoDelete', 'NoPressure', 'Deleted'].map(name => ({
        name, source: 'DEM-' + name + '.COM', file: 'DEMRESET.COM',
        validate({ screen }) { assert.match(screen, /DEM-RESET-CONTINUED/); }
    }))
};

assert(Suite === 'all' || Object.hasOwn(group, Suite), 'Expected a guest state suite: ' + Object.keys(group).join(', '));
assert(!Case || (Suite !== 'all' && group[Suite].some(row => row.name.toLowerCase() === Case.toLowerCase())), 'Unknown suite case');
const selected = Suite === 'all' ? Object.entries(group) : [[Suite, group[Suite].filter(
    row => !Case || row.name.toLowerCase() === Case.toLowerCase())]];
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes');
const usesGuestApi = suite => suite === 'mouse' || suite === 'devices';
for (const target of new Set(selected.filter(([suite]) => suite !== 'serial').map(([suite]) => usesGuestApi(suite) ? 'guest-api' : 'guest-profiles'))) {
    const built = await buildFixture(['x86', target], { stdout: path.join(root, 'build-' + target + '.txt') });
    assert.equal(built.exit, 0, 'Guest fixture build failed: ' + target);
}

if (selected.some(([suite]) => suite === 'serial')) {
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

function testInputs(suite, row, out) {
    if (suite === 'serial') return [path.join(cache, 'serial-discovery', row.source)];
    if (suite === 'debug') {
        const source = path.join(repo, 'test/integration/dpmi/dpmi_debug_lifetime.bat');
        const batch = fs.readFileSync(source, 'ascii').replace(/\r?\n/g, '\r\n');
        const implicit = path.join(out, 'DBGLIFE.BAT');
        const explicit = path.join(out, 'DBGFREE.BAT');
        fs.writeFileSync(implicit, batch, 'ascii');
        fs.writeFileSync(explicit, batch.replaceAll('LIFE.COM', 'LIFEFREE.COM'), 'ascii');
        return [implicit, explicit, ...['WATCH.COM', 'LIFE.COM', 'LIFEFREE.COM'].map(name => path.join(cache, 'profiles', name))];
    }
    const source = path.join(cache, usesGuestApi(suite) ? 'api' : 'profiles', row.source);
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
    writeJson(path.join(out, 'devices.json'), { workerPid: Number(pid), images,
        gameportValue: data[0], opticalDrives: data.readUInt16LE(1) });
    fs.writeFileSync(done, '', { flag: 'wx' });
}

async function testCase(suite, row, out) {
    const testFiles = testInputs(suite, row, out);
    const name = row.file ?? row.source ?? row.name;
    const spec = row.exit ?? '00000000';
    const report = path.join(out, 'report.txt');
    await withPhysicalRuntimeStage(packageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        const image = path.join(tests, name);
        const args = [path.join(binary, 'run16.exe'), row.cwd === 'stage' ? stage : tests, report];
        if (row.wait) args.push('--wait');
        if (row.route === 'nested') args.push('COMMAND.COM', '/c', 'COMMAND.COM', '/c', 'tests\\' + name);
        else if (row.route === 'command') args.push('COMMAND.COM', '/c', image);
        else args.push((suite === 'int21' || suite === 'serial') ? 'tests\\' + name : image);
        const limit = row.limit ?? 60000;
        args.push('--observation-timeout-ms', String(limit));
        const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
            MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
        if (row.profileInput) env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        if (suite === 'int21') {
            env.MVDM_OBSERVER_SHORT_HISTORY = '1';
            assert(!fs.existsSync(path.join(tests, 'D38IO.TMP')), 'Guest test file must initially be absent');
        }
        saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
        writeJson(path.join(out, 'inputs.json'), testFiles.map(file => ({ file, sha256: hashFile(file) })));
        const owner = new AbortController();
        const running = runOwned(observer, args, { cwd: stage, env, timeout: limit + 15000, signal: owner.signal,
            stdout: report + '.stdout', stderr: report + '.stderr' });
        if (suite === 'devices') {
            try { await observeDevices(stage, binary, tests, out, running); }
            catch (error) { owner.abort(); await running.catch(() => {}); throw error; }
        }
        const result = await running;
        writeJson(path.join(out, 'observer-process.json'), { ...result, args });
        assert.equal(result.exit, 0, 'Observer failed');
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(status.includes('result=exited') && status.includes('exit=0x' + spec), 'Wrong guest exit');
        row.validate?.({ screen: fs.readFileSync(report + '.console.txt', 'utf8'), tests });
    }, { testFiles, freshPackageIdentity: true, retireOwnedUsers: true });
    return spec;
}

const outcomes = [];
for (const [suite, cases] of selected) {
    for (const row of cases) {
        const out = path.join(root, suite + '-' + row.name);
        fs.mkdirSync(out);
        try {
            const guestExit = await testCase(suite, row, out);
            outcomes.push({ suite, name: row.name, guestExit, result: 'pass' });
            console.log('PASS ' + suite + '/' + row.name);
        } catch (error) {
            outcomes.push({ suite, name: row.name, result: 'fail', error: error.message });
            console.error('FAIL ' + suite + '/' + row.name + ': ' + error.message);
        }
        writeJson(path.join(root, 'results.json'), outcomes);
    }
}
if (outcomes.some(row => row.result === 'fail')) process.exitCode = 1;
