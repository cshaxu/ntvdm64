import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { Observer, BuildRoot, PackageRoot, LogPrefix, LogRoot } = fixtureOptions(
    ['Observer', 'BuildRoot', 'PackageRoot', 'LogPrefix', 'LogRoot']);
assert(/^[a-z0-9-]+$/.test(LogPrefix), 'Invalid log prefix');
const out = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const observer = fs.realpathSync(Observer);
const evidence = name => path.join(out, name);
requirePrivateDesktop(observer, evidence('environment.txt'));
const copy = (name, leaf) => {
    const original = path.join(fs.realpathSync(BuildRoot), name);
    const candidate = evidence(leaf);
    fs.copyFileSync(original, candidate, fs.constants.COPYFILE_EXCL);
    return candidate;
};
const files = [copy('frontend-chain-cui.exe', 'CTEST.EXE'), copy('frontend-chain-input.exe', 'CINPUT.EXE')];
const cases = 'DDWWDDWW';
const stages = Array.from({ length: cases.length }, (_, i) => i + 1);
const events = evidence(LogPrefix + '.events.txt');
const report = evidence(LogPrefix + '.observer.txt');
const patterns = /^(ENTER|RETURN) (\d+) ([DW]) (\d+) (\d+) (\d+) (\d+) (\d+)$/;
const snapshotPattern = /^RECORD (\d+) (\d+) (\d+) (\d+) (\d+) (.+)$/;
const read = name => fs.readFileSync(name, 'utf8');
const lines = name => read(name).trimEnd().split(/\r?\n/);
const crlf = values => values.join('\r\n') + '\r\n';

await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, evidence('stage-manifest.json'));
    const launcher = path.join(binary, 'run16.exe');
    const originalCommand = path.join(binary, 'COMMAND.COM');
    const probe = path.join(binary, 'CTEST.EXE');
    const brokerImage = path.join(binary, 'ntsrv.exe');
    const frontendImage = path.join(binary, 'ntcon.exe');
    const tests = path.join(runtime, 'tests');
    fs.mkdirSync(tests, { recursive: true });
    const plan = path.join(tests, 'CHAIN.INI');
    const batchPath = stage => path.join(tests, 'C' + String(stage).padStart(2, '0') + '.BAT');
    const expected = [0];
    const commands = [''];
    for (const stage of stages.slice().reverse()) {
        const dos = cases[stage - 1] === 'D';
        expected[stage] = dos ? 0 : stage === stages.length ? 37 : expected[stage + 1];
        commands[stage] = dos ? launcher + ' ' + originalCommand + ' /c ' + batchPath(stage) :
            launcher + ' ' + probe + ' ' + plan + ' ' + stage;
    }
    const ini = ['[chain]', 'kinds=' + cases, 'report=' + events];
    for (const stage of stages) {
        ini.push('[' + stage + ']', 'command=' + commands[stage]);
        if (cases[stage - 1] !== 'D') continue;
        const phase = label => [
            launcher + ' ' + probe + ' ' + plan + ' ' + stage + ' ' + label,
            'if errorlevel 1 goto fail', 'echo READY-' + stage + '-' + label, 'pause',
            'echo ACK-' + stage + '-' + label, 'pause'
        ];
        const batch = batchPath(stage);
        fs.writeFileSync(batch, crlf(['@echo off', 'echo GUEST-STAGE-' + stage + '-ENTER', ...phase('ENTER'),
            commands[stage + 1], 'if errorlevel ' + (expected[stage + 1] + 1) + ' goto fail',
            'if not errorlevel ' + expected[stage + 1] + ' goto fail', ...phase('RETURN'),
            'echo GUEST-STAGE-' + stage + '-RETURN', 'goto end', ':fail', 'echo CHAIN-FAIL-' + stage, ':end']), 'ascii');
        fs.copyFileSync(batch, evidence(path.basename(batch)));
    }
    fs.writeFileSync(plan, '\uFEFF' + crlf(ini), 'utf16le');
    fs.copyFileSync(plan, evidence('CHAIN.INI'));
    writeJson(evidence('inputs.json'), [...files, probe, launcher, brokerImage].map(file => ({ file, sha256: hashFile(file) })));
    const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', TEMP: runtime, TMP: runtime };
    delete env.MVDM_OBSERVER_OWN_JOB;
    const launched = await runOwned(observer, [launcher, tests, report, '--observation-timeout-ms', '60000',
        originalCommand, '/c', batchPath(1)], { env, timeout: 75000, stdout: report + '.stdout', stderr: report + '.stderr' });
    assert.equal(launched.exit, 0, 'Observer failed');
    const result = read(report);
    assert.match(result, /^result=exited\r?$/m);
    assert.match(result, /^exit=0x00000000\r?$/m);
    const rows = lines(events).map(line => {
        const row = patterns.exec(line);
        assert(row, 'Invalid event: ' + line);
        return { phase: row[1], stage: Number(row[2]), kind: row[3], owner: Number(row[5]),
            generation: Number(row[6]), result: Number(row[8]) };
    });
    assert.deepEqual(rows.map(row => row.phase + '-' + row.stage), [
        ...stages.map(stage => 'ENTER-' + stage), ...stages.slice().reverse().map(stage => 'RETURN-' + stage)
    ], 'Incomplete or reordered eight-target nesting');
    const [{ owner, generation }] = rows;
    assert(owner && generation);
    for (const row of rows) {
        assert.equal(row.owner, owner, 'Frontend changed within continuous chain');
        assert.equal(row.generation, generation, 'Frontend generation changed');
        assert.equal(row.kind, cases[row.stage - 1]);
        if (row.phase === 'RETURN') assert.equal(row.result, expected[row.stage], 'Wrong direct result');
        const label = row.stage + '-' + row.phase;
        const io = read(events + '.io-' + label);
        assert.doesNotMatch(io, /FAIL/);
        assert.match(io, /^PASS visible-output-and-input/m);
        assert(io.includes('READY READY-' + label) && io.includes('ACK ACK-' + label), 'Missing visible checkpoint: ' + label);
    }

    const identities = [];
    let epoch;
    for (const [index, stage] of [1, 2, 5, 6].entries()) {
        let task;
        for (const phase of ['ENTER', 'RETURN']) {
            const [first, ...snapshot] = lines(events + '.records-' + stage + '-' + phase);
            const currentEpoch = /^EPOCH (\d+)$/.exec(first)?.[1];
            assert(currentEpoch, 'Missing epoch');
            epoch ??= currentEpoch;
            assert.equal(currentEpoch, epoch, 'Broker changed during chain');
            const records = snapshot.map(line => {
                const row = snapshotPattern.exec(line);
                assert(row, 'Invalid record: ' + line);
                return { pid: row[1], task: row[2], kind: Number(row[3]), state: Number(row[4]), depth: Number(row[5]), image: row[6] };
            });
            const dos = records.filter(row => row.kind === 0);
            const native = records.filter(row => row.kind === 2);
            assert.equal(dos.length, 1);
            assert.equal(native.length, 1);
            assert(dos[0].depth === index + 1 && dos[0].state === 2 && /\\COMMAND\.COM$/i.test(dos[0].image),
                'Original DOS stack mismatch');
            if (!identities.length) identities.push(dos[0].pid, native[0].pid);
            assert.deepEqual([dos[0].pid, native[0].pid], identities, 'Worker replaced across intervals');
            if (phase === 'ENTER') task = dos[0].task;
            else assert.equal(dos[0].task, task, 'Parent DOS task was not restored');
        }
    }

    const users = () => runtimePackageUsers(observer, runtime).split(/\r?\n/).filter(Boolean).map(line => line.split('\t'));
    const sameImage = (a, b) => a?.toLowerCase() === b.toLowerCase();
    const reported = /^direct-child pid=(\d+) name=ntsrv\.exe .* path=([^\r\n]+)$/im.exec(result);
    assert(reported && sameImage(reported[2], brokerImage), 'Missing owned broker identity');
    const ownedBroker = () => users().some(([pid, image]) => pid === reported[1] && sameImage(image, brokerImage));
    assert(ownedBroker(), 'Missing original broker before final snapshot');
    const final = events + '.completed';
    const pinLog = evidence('broker-pin.txt');
    const control = new AbortController();
    let ended = false;
    const pinned = runOwned(observer, ['--wait-exact-process-exit', reported[1], brokerImage], {
        signal: control.signal, timeout: 30000, stdout: pinLog, stderr: pinLog + '.err'
    }).then(() => undefined, () => undefined).finally(() => { ended = true; });
    try {
        const deadline = Date.now() + 5000;
        const pinRecord = () => fs.existsSync(pinLog) && read(pinLog).includes('pinned pid=' + reported[1] + ' created=');
        while (!pinRecord() && !ended && Date.now() < deadline) await delay(25);
        assert(pinRecord() && !ended && ownedBroker(), 'Original broker was not pinned before final snapshot');
        const queried = await runOwned(probe, ['--snapshot', final], { timeout: 10000, stdout: final + '.stdout', stderr: final + '.stderr' });
        assert.equal(queried.exit, 0, 'Final service snapshot failed');
        assert(!ended && ownedBroker() && !/^exit=/m.test(read(pinLog)), 'Pinned broker retired during final snapshot');
    } finally {
        if (!ended) control.abort();
        await pinned;
    }
    const [first, ...finalRows] = lines(final + '.records-1-RETURN');
    if (first) assert.equal(first, 'EPOCH ' + epoch, 'Final broker identity changed');
    for (const line of finalRows) {
        const row = snapshotPattern.exec(line);
        assert(row, 'Invalid final record');
        if (['0', '2'].includes(row[3])) assert(row[4] === '8' && row[5] === '0' && row[6] === '<EMPTY>', 'Unfinished final worker');
    }
    const deadline = Date.now() + 15000;
    const liveFrontend = () => users().some(([pid, image]) => pid === String(owner) && sameImage(image, frontendImage));
    while (liveFrontend() && Date.now() < deadline) await delay(100);
    assert(!liveFrontend(), 'Empty frontend did not retire');
    writeJson(evidence('result.json'), { passed: true, cases, checkpoints: rows.length, owner, generation, epoch, naturalFrontendRetirement: true });
    console.log('PASS DDWWDDWW: real input/output, frontend continuity, DOS task restore and retirement');
}, { freshPackageIdentity: true, testFiles: files, bindTestIdentity: true, retireOwnedUsers: true });
