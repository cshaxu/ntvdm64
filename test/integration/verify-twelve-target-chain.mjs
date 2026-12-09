import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { packageBinaryRoot, requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { prepareFrontendChain } from './frontend-chain-plan.mjs';

const { Observer, BuildRoot, PackageRoot, ProcessPackageRoot, EvidenceRoot, LogRoot, LogPrefix, Cases = 'WDW-DWD,DDW-WWD' } =
    fixtureOptions(['Observer', 'BuildRoot', 'PackageRoot', 'EvidenceRoot'], ['ProcessPackageRoot', 'LogRoot', 'LogPrefix', 'Cases']);
const selected = Cases.split(',');
assert(selected.length && new Set(selected).size === selected.length &&
    selected.every(name => ['WDW-DWD', 'DDW-WWD'].includes(name)), 'Unknown or duplicate twelve-target case');
const evidence = freshEvidence('EvidenceRoot', ['--evidence-root', EvidenceRoot]);
const log = LogRoot ? buildOwnedPath(LogRoot) : evidence;
if (log !== evidence && !fs.existsSync(log)) fs.mkdirSync(log);
const prefix = LogPrefix ?? path.basename(evidence).toLowerCase();
assert(/^[a-z0-9-]+$/.test(prefix), 'Invalid log prefix');
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(evidence, 'environment.txt'));
if (ProcessPackageRoot) {
    const source = packageBinaryRoot(fs.realpathSync(PackageRoot));
    const processPackage = packageBinaryRoot(fs.realpathSync(ProcessPackageRoot));
    for (const name of ['run16.exe', 'ntcon.exe', 'ntvwm.exe', 'ntvdm.exe', 'ntsrv.exe', 'COMMAND.COM']) {
        assert.equal(hashFile(path.join(source, name)), hashFile(path.join(processPackage, name)), 'Process package differs: ' + name);
    }
}
const build = fs.realpathSync(BuildRoot);
const sourceNames = [
    ['frontend-chain-cui.exe', 'CTEST.EXE'], ['frontend-chain-gui.exe', 'GTEST.EXE'], ['frontend-chain-input.exe', 'CINPUT.EXE']
];
const files = sourceNames.map(([name, alias]) => {
    const target = path.join(evidence, alias);
    fs.copyFileSync(path.join(build, name), target, fs.constants.COPYFILE_EXCL);
    return target;
});
const read = file => fs.readFileSync(file, 'utf8');
const readLines = file => read(file).trimEnd().split(/\r?\n/);
const summary = [];
for (const Case of selected) {
    await withPhysicalRuntimeStage(ProcessPackageRoot ?? PackageRoot, observer, async (runtime, binary) => {
        const tests = path.join(binary, 'tests');
        saveRuntimeManifest(runtime, path.join(evidence, Case + '.manifest.json'));
        const [left, right] = Case.split('-');
        const kinds = 'GGG' + left + 'GGG' + right;
        const EventsPath = path.join(log, prefix + '-' + Case + '.events.txt');
        const report = path.join(log, prefix + '-' + Case + '.observer.txt');
        assert(!fs.existsSync(EventsPath) && !fs.existsSync(report), 'Use fresh log names');
        const gui = path.join(binary, 'GTEST.EXE');
        const { launcher, plan, stages, expected } = prepareFrontendChain({ kinds, binary, tests, evidence,
            events: EventsPath, gui, stem: Case + '-' });
        const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', TEMP: runtime, TMP: runtime };
        delete env.MVDM_OBSERVER_OWN_JOB;
        const result = await runOwned(observer, [launcher, runtime, report, '--observation-timeout-ms', '60000', '--wait', gui, plan, '1'],
            { env, timeout: 75000, stdout: report + '.stdout', stderr: report + '.stderr' });
        assert.equal(result.exit, 0, 'Observer failed for ' + Case);
        const outer = read(report);
        assert.match(outer, /^result=exited\r?$/m);
        assert(outer.split(/\r?\n/).includes('exit=0x' + expected[1].toString(16).padStart(8, '0')), 'Wrong direct exit');
        const events = readLines(EventsPath).map(line => {
            const row = /^(ENTER|RETURN) (\d+) ([GDW]) (\d+) (\d+) (\d+) (\d+) (\d+)$/.exec(line);
            assert(row, 'Invalid chain event: ' + line);
            return { phase: row[1], stage: Number(row[2]), kind: row[3], owner: Number(row[5]),
                generation: Number(row[6]), result: Number(row[8]) };
        });
        assert.deepEqual(events.map(row => row.phase + '-' + row.stage), [
            ...stages.map(stage => 'ENTER-' + stage), ...stages.slice().reverse().map(stage => 'RETURN-' + stage)
        ], 'Incomplete twelve-target nesting');
        const owners = [];
        for (const row of events) {
            assert.equal(row.kind, kinds[row.stage - 1], 'Target type changed');
            if (row.phase === 'RETURN') assert.equal(row.result, expected[row.stage], 'Wrong direct child result');
            if (row.kind === 'G') {
                assert(!row.owner && !row.generation, 'GUI inherited frontend membership');
                continue;
            }
            assert(row.owner && row.generation, 'Missing authenticated character identity');
            const group = row.stage <= 6 ? 0 : 1;
            owners[group] ??= [row.owner, row.generation];
            assert.deepEqual([row.owner, row.generation], owners[group], 'Frontend changed within character group');
            const label = row.stage + '-' + row.phase;
            const io = read(EventsPath + '.io-' + label);
            assert.doesNotMatch(io, /FAIL/);
            assert.match(io, /^PASS visible-output-and-input/m);
            assert(io.includes('READY READY-' + label) && io.includes('ACK ACK-' + label), 'Missing visible witness: ' + label);
        }
        assert(owners[0][0] !== owners[1][0], 'The two character groups shared a frontend');
        const topology = readLines(EventsPath + '.topology').map(line => {
            const row = /^TOPOLOGY (\d+) (\d+) (\d+)$/.exec(line);
            assert(row, 'Invalid topology row');
            return row.slice(1).map(Number);
        });
        for (const stage of stages) {
            const rows = topology.filter(row => row[0] === stage);
            assert(rows.length, 'Missing live topology at layer ' + stage);
            for (const [, count, first] of rows) {
                if (stage <= 3) assert.equal(count, 0, 'GUI prefix created a frontend');
                if (stage >= 7) assert.equal(first, owners[0][0], 'First frontend did not survive second segment');
            }
        }
        const frontends = new Set(owners.map(row => row[0]));
        const observerQuery = spawnSync(path.join(process.env.SystemRoot, 'System32/cscript.exe'), [
            '//NoLogo', path.join(repo, 'test/integration/observation/find-guest-copy-users.js'), runtime, String(process.pid), String(process.ppid)
        ], { windowsHide: true, encoding: 'utf8', timeout: 10000 });
        if (observerQuery.error) throw observerQuery.error;
        assert.equal(observerQuery.status, 0, 'Could not check for native frontend helpers');
        for (const line of observerQuery.stdout.trim().split(/\r?\n/).filter(Boolean)) {
            const info = /^PID=(\d+) parent=(\d+) image=(.*)$/.exec(line);
            assert(info, 'Malformed frontend query row');
            assert(!frontends.has(Number(info[2])) || !/\\ntcon\.exe$/i.test(info[3]), 'Unexpected child frontend helper');
        }
        const alive = () => runtimePackageUsers(observer, runtime).split(/\r?\n/).some(line => {
            const [pid, image] = line.split('\t');
            return frontends.has(Number(pid)) && image?.toLowerCase() === path.join(binary, 'ntcon.exe').toLowerCase();
        });
        const deadline = Date.now() + 15000;
        while (alive() && Date.now() < deadline) await delay(100);
        assert(!alive(), 'Owned frontend did not retire naturally');
        summary.push({ Case, EventsPath, frontends: owners, checkpoints: 12, normalRetirement: true });
        writeJson(path.join(evidence, 'summary.json'), summary);
        const validated = await runOwned(process.execPath, [path.join(repo, 'test/integration/observation/verify-twelve-chain-records.mjs'),
            '--evidence-root', evidence, '--layout', 'current'], {
            timeout: 10000, stdout: path.join(evidence, Case + '.records.log'), stderr: path.join(evidence, Case + '.records.err')
        });
        assert.equal(validated.exit, 0, 'DOS worker snapshot verification failed for ' + Case);
        console.log('PASS twelve-target nesting, isolated frontends, live DOS snapshots and natural retirement: ' + Case);
    }, { freshPackageIdentity: true, testFiles: files, bindTestIdentity: true, retireOwnedUsers: true });
}
