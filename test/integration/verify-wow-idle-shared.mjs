import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case, IdleHost, IdleProbe, PeerProbe, PrebuiltGuestRoot, PrebuiltProbeSha256, PrebuiltPeerSha256, BuildOnly = '0' } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot', 'Case'], ['IdleHost', 'IdleProbe', 'PeerProbe', 'PrebuiltGuestRoot', 'PrebuiltProbeSha256', 'PrebuiltPeerSha256', 'BuildOnly', 'CompilerDriver', 'Nasm']);
assert(['cbt', 'dialog', 'shared', 'separate'].includes(Case), 'Unknown idle case');
const observer = fs.realpathSync(Observer);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const workersCase = ['shared', 'separate'].includes(Case);
const separate = Case === 'separate';
const buildOnly = BuildOnly === '1';
assert(['0', '1'].includes(BuildOnly) && (!buildOnly || workersCase), 'Build-only applies to worker scenarios');
if (!buildOnly) requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const cbt = Case === 'cbt';
const identities = Case === 'dialog' && !PeerProbe;
const peerName = workersCase ? 'IDLPEER' : cbt ? 'CBTPROB' : 'CDLPROBE';
const files = workersCase ? await prepareWorkers() : await prepareSibling();
if (buildOnly) {
    writeJson(path.join(out, 'build-result.json'), { nativeBuildPassed: true, guestRuntimeExecuted: false, case: Case, inputs: files });
    console.log('PASS idle worker preparation');
} else {
    const result = await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
        const tests = path.join(root, 'tests');
        const [host, idle, peer] = files.map(({ name, sha256 }) => {
            const file = path.join(tests, name);
            assert.equal(hashFile(file), sha256);
            return file;
        });
        saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
        const report = path.join(out, 'observer.txt');
        const native = path.join(out, 'native.txt');
        const trace = path.join(out, 'lifetime.txt');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
            !/^(?:MVDM_OBSERVER_|MVDM_WOW_WINDOW_TRACE_PATH$|PATH$|TEMP$|TMP$)/i.test(key)));
        Object.assign(env, { TEMP: root, TMP: root, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...ownedDesktop, MVDM_WOW_WINDOW_TRACE_PATH: trace });
        if (workersCase) env.MVDM_WOW_DISPATCH_TRACE_PATH = path.join(out, 'dispatch.txt');
        const target = separate ? [path.join(bin, 'run16.exe'), tests, report, '--wait', host] : [host, tests, report];
        const args = [...target, idle, peer, native, ...(separate ? [trace] : []), path.join(bin, 'ntvdm.exe'),
            '--observation-timeout-ms', workersCase ? '30000' : '50000'];
        const observed = await runOwned(observer, args, { cwd: tests, env, timeout: workersCase ? 40000 : 55000,
            stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr') });
        const record = fs.readFileSync(report, 'utf8');
        assert(observed.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record),
            'Host or observer failed');
        const hostTrace = fs.readFileSync(native, 'utf8');
        if (workersCase) {
            const checks = verifyWorkerPair(root, tests, hostTrace, fs.readFileSync(trace, 'latin1'));
            return { case: Case, inputs: files, observer: observed, ...checks };
        }
        assert(hostTrace.includes('peer-exited registrar-still-running') && hostTrace.includes('result=0 error=0'), 'Missing overlap/exit evidence');
        const registrar = checkpoint(root, tests, 'IDLPROBE', 22);
        const bytes = checkpoint(root, tests, peerName, cbt ? 0 : identities ? 28 : 24);
        const row = registrar.subarray(registrar.length - 22);
        assert.equal(row.toString('ascii', 0, 4), 'IDL1');
        assert.deepEqual(words(row, 4, 2), [2, 0]);
        assert(row.readUInt16LE(8) > 0, 'No registrar idle callback');
        assert.deepEqual(words(row, 10, 2), [16, 1]);
        const task = row.readUInt16LE(14);
        assert(task > 0);
        const peerTask = cbt ? verifyCbt(bytes) : verifyDialog(bytes);
        const retirement = verifyRetirement(fs.readFileSync(trace, 'utf8'), task, peerTask);
        if (identities) verifyIdentities(bytes, checkpoint(root, tests, 'CDLID', 64), retirement.worker);
        return { case: Case, inputs: files, observer: observed, ...retirement };
    }, { testFiles: files.map(row => row.file), retireOwnedUsers: true });
    writeJson(path.join(out, 'result.json'), result);
    console.log('PASS ' + Case + ' worker/task retirement and surviving idle callback');
}


async function prepareSibling() {
    const peerFixture = cbt ? 'guest-probes/shell/CBTPROB.EXE' : 'guest-probes/idle/CDLPROBE.EXE';
    const peerHash = cbt ? 'C133EEF5D498F91D2C06B80DB83DEA480129D2CECD24DFFC516141EBD8E4A7B6' :
        identities ? 'A5CEDF1EBCB004CCA8D20F249925D3BA8033624348762FC6BAE76C910FFC70C8' :
        '406D84F9E4EA04CD269045B354E95C47A342C986E0400A2C4F6A58DC818D3A02';
    if (!IdleHost || !IdleProbe || identities) await build('wow-idle-probes');
    if (cbt && !PeerProbe) await build('win16-shell-probes');

    return [
        stageInput('IDLEHOST.EXE', IdleHost, 'wow-idle-tasks.exe',
            IdleHost && '8723024DF07355208DFE42D3251920A6687247A32CD65C9530A3FDEC2E533929'),
        stageInput('IDLPROBE.EXE', IdleProbe, 'guest-probes/idle/shared/IDLPROBE.EXE',
            'D8A2B4374D399691F6B968F22F1C52AD51C67E6200D26DFA28A2AF64F34D0E71'),
        stageInput(peerName + '.EXE', PeerProbe, peerFixture, peerHash),
        ...(identities ? [stageInput('CDLHOST.DLL', null, 'guest-probes/idle/CDLHOST.DLL')] : [])
    ];
}

async function build(target) {
    assert.equal((await buildFixture(['x86', target], { stdout: path.join(out, target + '.log') })).exit, 0, target + ' failed');
}

function stageInput(name, prebuilt, relative, expected) {
    const source = fs.realpathSync(prebuilt ?? path.join(cache, relative));
    const file = path.join(out, name);
    fs.copyFileSync(source, file, fs.constants.COPYFILE_EXCL);
    const sha256 = hashFile(file);
    if (expected) assert.equal(sha256, expected, 'Unexpected fixture identity: ' + name);
    return { name, file, sha256 };
}

function checkpoint(root, tests, name, size) {
    const candidate = path.join(tests, name + '.BIN');
    const target = path.join(out, name + '.bin');
    fs.copyFileSync(fs.existsSync(candidate) ? candidate : path.join(root, name + '.BIN'), target, fs.constants.COPYFILE_EXCL);
    const bytes = fs.readFileSync(target);
    if (size) assert(bytes.length >= size && bytes.length % size === 0, 'Incomplete checkpoint: ' + name);
    return bytes;
}

function words(buffer, offset, count) {
    return Array.from({ length: count }, (_, index) => buffer.readUInt16LE(offset + index * 2));
}

function verifyDialog(bytes) {
    const row = bytes.subarray(identities ? -28 : -24);
    assert.equal(row.toString('ascii', 0, 4), identities ? 'CDL3' : 'CDL2');
    assert.deepEqual(words(row, 4, 6), [2, 0, 17, 16, 17, 1]);
    const task = row.readUInt16LE(16);
    assert(task > 0);
    return task;
}

// USER16 can resolve the same low word to a new HWND generation. Require
// native evidence of destruction even when the guest reports IsWindow=TRUE.
function verifyIdentities(bytes, records, worker) {
    assert.equal(bytes.length, 19 * 28); // initial, owner, 16 closes, final live dialog
    assert.equal(records.length, 32 * 64);
    const task = bytes.readUInt16LE(16), thread = records.readUInt32LE(32);
    assert(thread > 0);
    let reused = 0;
    for (let round = 1; round <= 16; ++round) {
        const row = bytes.subarray((round + 1) * 28);
        assert.equal(row.toString('ascii', 0, 4), 'CDL3');
        assert.deepEqual(words(row, 4, 7), [1, 0, round, round, round, 0, task]);
        const [handle, destroyed, live] = words(row, 18, 3);
        assert(handle && destroyed);
        const operation = live ? 3 : 2;
        const pair = (round - 1) * 128;
        const record = offset => Array.from({ length: 12 }, (_, i) => records.readUInt32LE(offset + i * 4));
        const before = record(pair), after = record(pair + 64);
        assert.equal(before[3] & 0xffff, handle);
        assert(before[6]);
        assert.deepEqual(before, [0x31444943, 1, handle, before[3], 0, 0, before[6], worker, thread, thread, worker, 0x447a0001]);
        assert.deepEqual(after.slice(0, 6), [0x31444943, operation, handle, after[3], before[3], 0]);
        assert.deepEqual(after.slice(7, 9), [worker, thread]);
        assert.equal(after[11], 0x447a0000 | operation);
        if (live) {
            assert((after[3] & 0xffff) === handle && after[3] !== before[3] && after[6]);
            ++reused;
        }
        assert.deepEqual(words(row, 24, 2), [round, reused]);
    }
    assert.equal(bytes.readUInt16LE(18 * 28 + 16), task);
    assert.deepEqual(words(bytes, 18 * 28 + 24, 2), [16, reused]);
}

function verifyCbt(bytes) {
    assert.equal(bytes.length, 600);
    const expected = [[0, 0, 0, 0, 0, 0, 0, 0, 0], [1, 0, 2, 2, 1, 0, 2, 0, 0],
        [2, 0, 3, 3, 1, 1, 2, 0, 0], [4, 0, 4, 4, 1, 1, 3, 1, 1]];
    for (const [index, fields] of expected.entries()) {
        const offset = index * 22;
        assert.equal(bytes.toString('ascii', offset, offset + 4), 'CBT1');
        assert.deepEqual(words(bytes, offset + 4, fields.length), fields);
    }
}

function verifyRetirement(trace, task, peerTask) {
    const retirements = Array.from(trace.matchAll(/^(\d+) TaskRetirement .*task=([0-9a-f]{8}) stage=complete status=0\r?$/gim));
    const registrar = retirements.filter(match => parseInt(match[2], 16) === task);
    const peer = retirements.filter(match => peerTask === undefined ? parseInt(match[2], 16) !== task : parseInt(match[2], 16) === peerTask);
    assert.equal(registrar.length, 1, 'Registrar retirement must be unique');
    assert.equal(peer.length, 1, 'Peer retirement must be unique');
    assert(registrar[0] !== peer[0] && registrar[0][1] === peer[0][1], 'Expected distinct retirements in one worker');
    const taskHex = task.toString(16).padStart(8, '0');
    assert.match(trace.slice(peer[0].index), new RegExp('TaskRetirement .*task=' + taskHex + ' stage=idle-dispatch status=0', 'i'),
        'No idle callback from the surviving registrar');
    return { worker: Number(peer[0][1]), registrar: task, peer: parseInt(peer[0][2], 16), survivingIdle: true };
}

async function prepareWorkers() {
    assert(!(IdleHost || IdleProbe || PeerProbe), 'Use prebuilt guest input options for worker cases');
    const signed = [PrebuiltProbeSha256, PrebuiltPeerSha256];
    if (PrebuiltGuestRoot || signed.some(Boolean)) {
        assert(PrebuiltGuestRoot && signed.every(value => /^[0-9a-f]{64}$/i.test(value ?? '')),
            'Prebuilt guests require a directory and both SHA-256 hashes');
    }
    await build(PrebuiltGuestRoot ? 'wow-idle-hosts' : 'wow-idle-probes');
    const mode = separate ? 'separate' : 'shared';
    const host = stageInput('IDLEHOST.EXE', undefined, 'wow-idle-' + (separate ? 'workers' : 'tasks') + '.exe');
    const probes = ['IDLPROBE.EXE', 'IDLPEER.EXE'].map((name, index) => stageInput(name,
        PrebuiltGuestRoot && path.join(PrebuiltGuestRoot, name), 'guest-probes/idle/' + mode + '/' + name,
        signed[index]?.toUpperCase()));
    if (!PrebuiltGuestRoot) {
        for (const name of ['first.lst', 'peer.lst']) {
            fs.copyFileSync(path.join(cache, 'guest-probes/idle', mode, name), path.join(out, name), fs.constants.COPYFILE_EXCL);
        }
    }
    return [host, ...probes];
}

function verifyWorkerPair(root, tests, native, trace) {
    const overlap = separate ? 'first-exited peer-still-running' : 'peer-exited registrar-still-running';
    assert(native.includes(overlap), 'Missing live peer observation');
    const size = separate ? 16 : 22;
    const tasks = ['IDLPROBE', 'IDLPEER'].map((name, peer) => {
        const bytes = checkpoint(root, tests, name, size);
        const records = bytes.length / size;
        assert(records >= 3 && (!separate || records === 3), 'Incomplete ' + name);
        for (let index = 0; index < records; ++index) {
            const offset = index * size;
            assert.equal(bytes.toString('ascii', offset, offset + 4), 'IDL1');
            assert.deepEqual(words(bytes, offset + 4, 2), [index === 0 ? 0 : index === records - 1 ? 2 : 1, 0]);
        }
        const row = bytes.subarray(bytes.length - size);
        const [idles, ticks, restored, task] = words(row, 8, 4);
        assert(task && restored === (!separate && peer ? 2 : 1) &&
            ticks === (separate ? (peer ? 12 : 2) : (peer ? 4 : 16)), 'Invalid restoration or ticks: ' + name);
        assert(!separate && peer ? idles === 0 : idles > 0, 'Wrong idle callback ownership: ' + name);
        return { name, task: task.toString(16).padStart(8, '0').toUpperCase(), ticks, idles,
            cross: separate ? 0 : row.readUInt16LE(16),
            crossTask: separate ? null : row.readUInt16LE(18).toString(16).padStart(8, '0').toUpperCase() };
    });
    // The native checkpoint records a byte offset. Read the trace as Latin-1
    // so unrelated non-ASCII text does not change the offset.
    const idles = Array.from(trace.matchAll(/^(\d+) TaskRetirement .*task=([0-9a-f]{8}) stage=idle-dispatch status=0\r?$/gim));
    const pids = [...new Set(idles.map(match => match[1]))];
    if (separate) return verifySeparateWorkers(native, trace.length, idles, pids, tasks);
    assert(pids.length === 1 && tasks[0].task !== tasks[1].task, 'Expected distinct tasks in the same worker');
    assert(tasks[0].cross > 0 && tasks[0].crossTask === tasks[1].task, 'Missing registrar callback executing on peer');
    const completed = tasks.map(({ task }) => {
        const matches = Array.from(trace.matchAll(new RegExp('^' + pids[0] + ' TaskRetirement .*task=' + task +
            ' stage=complete status=0\\r?$', 'gim')));
        const callbacks = idles.filter(row => row[2].toUpperCase() === task);
        assert(matches.length === 1, 'Missing unique task retirement');
        assert(callbacks.every(row => row.index < matches[0].index), 'Idle callback after retirement');
        assert(callbacks.length, 'Missing taskman dispatch');
        return matches[0].index;
    });
    assert(idles.some(row => row[2].toUpperCase() === tasks[0].task && row.index > completed[1]),
        'Registrar did not idle after peer retirement');
    return { tasks, worker: Number(pids[0]), survivingIdle: true };
}

function verifySeparateWorkers(native, traceLength, idles, pids, tasks) {
    assert.equal(pids.length, 2, 'Expected two actual idle worker processes');
    const exits = Array.from(native.matchAll(/^worker-exited pid=(\d+) exit=0 (?:peer=\d+ trace_bytes=\d+|final=1)\r?$/gm));
    assert.equal(exits.length, 2, 'Missing actual worker exit evidence');
    const workers = pids.map(pid => {
        const ids = [...new Set(idles.filter(row => row[1] === pid).map(row => row[2].toUpperCase()))];
        assert(ids.length === 1 && tasks.some(({ task }) => task === ids[0]), 'Unexpected worker/task pair');
        const startCount = Array.from(native.matchAll(new RegExp('^worker-observed pid=' + pid + ' created=', 'gm'))).length;
        assert(exits.filter(row => row[1] === pid).length === 1 && startCount === 1, 'Worker identity/exit mismatch');
        return { pid: Number(pid), task: ids[0], exit: 0 };
    });
    const first = native.match(/^worker-exited pid=(\d+) exit=0 peer=(\d+) trace_bytes=(\d+)/m);
    assert(first && first[1] !== first[2] && pids.includes(first[1]) && pids.includes(first[2]), 'Missing independent surviving peer');
    const offset = Number(first[3]);
    assert(offset <= traceLength && idles.some(row => row.index >= offset && row[1] === first[2]), 'No peer callback after first process exit');
    assert(!idles.some(row => row.index >= offset && row[1] === first[1]), 'Guest idle callback after its process exited');
    return { tasks, workers, survivingIdle: true };
}
