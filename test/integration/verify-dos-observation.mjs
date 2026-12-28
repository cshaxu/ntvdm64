import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { captureNtmonLiveView } from './observation/capture-ntmon-live-view.mjs';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const switches = new Set();
const args = process.argv.slice(2).filter(arg => {
    const key = arg.toLowerCase().replaceAll('-', '');
    if (!arg.startsWith('-') || !['command', 'nativefirst'].includes(key)) return true;
    assert(!switches.has(key), 'Repeated option: ' + arg);
    switches.add(key);
    return false;
});
const { RuntimeRoot, Observer, MonitorRpc, ProbeRoot, LogRoot, MonitorUi, Case: requested = 'Normal', DosOnly } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'MonitorRpc', 'ProbeRoot', 'LogRoot'], ['MonitorUi', 'Case', 'DosOnly'], args);
const Case = ['Normal', 'Reuse', 'Tsr', 'Exclusions'].find(name => name.toLowerCase() === requested.toLowerCase());
assert(Case, 'Unknown DOS observation case');
assert(DosOnly === undefined || ['0', '1'].includes(DosOnly), 'Invalid DOSONLY');
const nativeFirst = switches.has('nativefirst');
const command = switches.has('command') || nativeFirst || DosOnly !== undefined;
const log = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const at = name => path.join(log, name);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, at('environment.txt'));
const fixtures = fs.realpathSync(ProbeRoot);
const monitor = fs.realpathSync(MonitorRpc);
const ui = MonitorUi && fs.realpathSync(MonitorUi);
const testFiles = [monitor, ...(ui ? [ui] : [])];
assert(new Set(testFiles.map(file => path.basename(file).toLowerCase())).size === testFiles.length, 'Conflicting monitor fixture names');
await withPhysicalRuntimeStage(RuntimeRoot, observer, observe, {
    testFiles, testBesideBinary: true, replaceTestFiles: true, retireOwnedUsers: true
});

async function observe(stage, binary) {
    saveRuntimeManifest(stage, at('stage-manifest.json'));
    const fixture = path.join(stage, 'tests/OBS');
    fs.mkdirSync(fixture, { recursive: true });
    const transfer = (source, name) => fs.copyFileSync(path.join(fixtures, source), path.join(fixture, name), fs.constants.COPYFILE_EXCL);
    transfer(Case === 'Reuse' ? 'P2.COM' : Case === 'Exclusions' ? 'PN.COM' : 'P.COM', 'P.COM');
    transfer(Case === 'Tsr' ? 'TSR.COM' : 'C.COM', 'C.COM');
    transfer('F.COM', 'F.COM');
    const parent = path.join(fixture, 'P.COM');
    const shell = path.join(binary, 'COMMAND.COM');
    let entry = parent;
    if (nativeFirst) {
        entry = path.join(fixture, 'B.BAT');
        const template = fs.readFileSync(path.join(repo, 'test/integration/dos/dos-observation-resume.bat'), 'ascii');
        fs.writeFileSync(entry, template.replace('@NATIVE_CMD@', path.join(process.env.SystemRoot, 'System32/cmd.exe'))
            .replace(/\r?\n/g, '\r\n'), { encoding: 'ascii', flag: 'wx' });
    }
    let target = command ? [shell, '/c', entry] : [entry];
    if (DosOnly !== undefined) target = [await profile(binary, fixture, shell, entry)];
    const tool = path.join(binary, path.basename(monitor));
    const report = at('observer.txt');
    const abort = new AbortController();
    let ended = false;
    const launched = runOwned(observer, [path.join(binary, 'run16.exe'), fixture, report, ...target,
        '--observation-timeout-ms', '20000'], { env: { ...process.env, ...privateDesktop },
        cwd: fixture, stdout: report + '.stdout', timeout: 25000, signal: abort.signal
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { ended = true; });
    const childIndex = Case === 'Exclusions' ? 4 : 1;
    const afterIndex = childIndex + 1;
    let worker, rows = [];
    let retained = false;
    try {
        await until(10000, () => {
            rows = readJournal(fixture).rows;
            assert(!ended || rows.length >= afterIndex, 'Guest ended before actual child witness');
            return rows.length >= afterIndex;
        }, 'Actual child journal did not arrive');
        assert(rows.length === afterIndex && rows[0].Role === 'R' && rows[childIndex].Role === 'C' &&
            rows[childIndex].Parent === rows[0].PSP, 'Actual DOS EXEC/PSP witness absent');
        if (Case === 'Exclusions') {
            assert.deepEqual(rows.slice(1, 4).map(row => [row.Stage, row.Result]), [[10, 2], [11, 0], [12, 0]],
                'Failed, load-only, and overlay operations not observed');
        }
        const workers = (await query(tool, ['--tree-json'], 'workers')).filter(row => row.category === 2 && row.kind === 0);
        assert(workers.length === 1 && workers[0].stack === 1, 'Internal EXEC changed Direct stack');
        worker = workers[0];
        const directPsp = command ? rows[0].Parent : rows[0].PSP;
        const childPsp = rows[childIndex].PSP;
        let direct, program, child, created;
        await until(5000, async () => {
            created = await trace('created');
            direct = created.nodes.filter(row => row.relation === 1 && row.psp === directPsp);
            program = created.nodes.filter(row => row.psp === rows[0].PSP && row.state !== 2);
            child = created.nodes.filter(row => row.relation === 2 && row.psp === childPsp && row.state !== 2);
            return direct.length === 1 && child.length === 1;
        }, 'Direct and Observed facts were not published');
        assert(program.length === 1 && child[0].parent === program[0].node && child[0].source === 3,
            'Real root/child PSP association wrong or missing');
        if (command) assert(program[0].relation === 2 && program[0].parent === direct[0].node,
            'COMMAND internal EXEC invented a Direct record or lost parent');
        if (Case === 'Exclusions') assert.equal(created.nodes.length, command ? 3 : 2,
            'Failed, load-only, or overlay test created a fake active task');
        if (nativeFirst) {
            const ack = path.join(fixture, 'N.OK');
            assert(fs.existsSync(ack) && fs.readFileSync(ack, 'ascii').includes('S4-NATIVE-RETURN') &&
                created.nodes.filter(row => row.state !== 2).length === 3, 'Native shell-out/resume or active occurrence isolation not proved');
        }
        if (ui) await captureNtmonLiveView({ Probe: path.join(binary, path.basename(ui)), Observer: observer, WorkerId: worker.pid, OutputRoot: log });

        release('GO0');
        const required = Case === 'Reuse' ? 5 : afterIndex + 1;
        await until(5000, () => { rows = readJournal(fixture).rows; return rows.length >= required; }, 'Child completion journal did not arrive');
        assert(rows.length === required && (rows[afterIndex].Result & 255) === 7, 'Actual child completion/result absent');
        let old, finished;
        await until(5000, async () => {
            finished = await trace('finished');
            old = finished.nodes.filter(row => row.node === child[0].node);
            return Case === 'Tsr' || old.length === 0;
        }, 'Terminated DOS child retained as history');
        if (Case === 'Tsr') assert((rows[2].Result >>> 8) === 3 && old.length === 1 && old[0].state === 3,
            'TSR return was falsely presented as terminal EXIT');
        if (Case === 'Reuse') {
            const last = finished.nodes.filter(row => row.relation === 2 && row.psp === rows[3].PSP);
            assert(rows[3].Role === 'F' && rows[3].PSP === rows[1].PSP && !last.length,
                'Actual PSP reuse/result failed or ended occurrence retained');
        }
        assert(!ended, 'Observed child completion completed Direct early');
        release('GO1');
        if (Case === 'Tsr') {
            await until(5000, async () => !(await trace('root-returned')).nodes.some(row => row.node === program[0].node),
                'TSR retained ended root');
            assert(!ended, 'TSR changed original launcher wait contract');
            retained = true;
        } else {
            const completed = await Promise.race([launched, delay(5000, null, { ref: false })]);
            assert(completed, 'Actual root completion stranded');
            if (completed.error) throw completed.error;
            const expected = command && !nativeFirst ? '00000000' : '00000025';
            const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(completed.receipt.exit === 0 && status.includes('result=exited') && status.includes('exit=0x' + expected),
                'Actual baseline Direct completion changed');
        }
        console.log('PASS actual DOS ' + Case + ' PSP/parent/exit facts' + (retained ? '; original TSR wait retained' : ''));
    } finally {
        try {
            const { bytes, rows } = readJournal(fixture);
            if (rows.length) {
                fs.writeFileSync(at('journal.bin'), bytes, { flag: 'wx' });
                writeJson(at('journal.json'), rows);
            }
        } finally {
            try {
                release('GO0');
                release('GO1');
            } finally {
                if (!ended) await Promise.race([launched, delay(3000, null, { ref: false })]);
                if (!ended) abort.abort();
                await launched;
            }
        }
    }

    function release(name) {
        fs.writeFileSync(path.join(fixture, name), Buffer.from([1]));
    }
    function trace(name) {
        return query(tool, ['--trace-json', String(worker.pid)], name, true);
    }
}

async function query(tool, args, name, repeat = false) {
    const file = at(name + '.json');
    const result = await runOwned(tool, args, { stdout: file, cwd: path.dirname(tool), overwrite: repeat, timeout: 10000 });
    assert.equal(result.exit, 0, 'Actual monitor RPC failed: ' + name);
    return JSON.parse(fs.readFileSync(file, 'utf8'));
}

function readJournal(fixture) {
    let bytes;
    try { bytes = fs.readFileSync(path.join(fixture, 'J.BIN')); }
    catch (error) {
        if (['ENOENT', 'EBUSY'].includes(error.code)) return { rows: [] };
        throw error;
    }
    const rows = [];
    for (let offset = 0; offset + 10 <= bytes.length; offset += 10) {
        assert.equal(bytes.readUInt16LE(offset), 0x4344, 'This invocation journal corrupt');
        rows.push({ Role: String.fromCharCode(bytes[offset + 2]), Stage: bytes[offset + 3],
            PSP: bytes.readUInt16LE(offset + 4), Parent: bytes.readUInt16LE(offset + 6), Result: bytes.readUInt16LE(offset + 8) });
    }
    return { bytes, rows };
}

async function until(timeout, ready, error) {
    const deadline = Date.now() + timeout;
    do {
        if (await ready()) return;
        await delay(20);
    } while (Date.now() < deadline);
    throw new Error(error);
}

async function profile(binary, fixture, shell, entry) {
    const pif = path.join(fixture, 'P.PIF'), config = path.join(fixture, 'CONFIG.NT');
    const lines = fs.readFileSync(path.join(binary, 'config.nt'), 'ascii').split(/\r?\n/)
        .filter(line => !/^\s*dosonly\s*$/i.test(line));
    if (DosOnly === '1') lines.push('dosonly');
    fs.writeFileSync(config, lines.join('\r\n') + '\r\n', { encoding: 'ascii', flag: 'wx' });
    const result = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['create', pif,
        '--title', 'DOS observation', '--program', shell, '--directory', fixture, '--arguments', '/c ' + entry,
        '--config', config, '--autoexec', path.join(binary, 'autoexec.nt'), '--close-on-exit',
        '--w386-max-xms', '65535', '--w386-flags', '0x1003', '--nt31-flags', '1'],
        { stdout: at('pif.log'), timeout: 15000 });
    assert.equal(result.exit, 0, 'Cannot create observation profile');
    fs.copyFileSync(pif, at('P.PIF'));
    fs.copyFileSync(config, at('CONFIG.NT'));
    return pif;
}
