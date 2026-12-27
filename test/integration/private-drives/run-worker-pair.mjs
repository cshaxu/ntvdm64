import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { findPackageProcess, pinTestProcess, stageProcessRows } from '../observation/pinned-test-process.mjs';
import { observer } from './observe-private-dos.mjs';

const { PackageRoot, OutputRoot, ProbeRoot } = fixtureOptions(['PackageRoot', 'OutputRoot'], ['ProbeRoot']);
const packageRoot = fs.realpathSync(PackageRoot);
const evidence = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const runner = fileURLToPath(new URL('./run-dos.mjs', import.meta.url));
const read = file => JSON.parse(fs.readFileSync(file, 'utf8'));
const record = (name, data) => writeJson(path.join(evidence, name), data);
const cases = ['A', 'B'].map(id => ({ id, gate: path.join(evidence, id + '.go'), done: false }));

for (const item of cases) {
    const args = [runner, '--package-root', packageRoot, '--skip-build',
        ...(ProbeRoot ? ['--probe-root', ProbeRoot] : []), '--subst-check', '--subst-release-gate', item.gate];
    item.finish = runOwned(process.execPath, args, {
        stdout: path.join(evidence, item.id + '.out'), stderr: path.join(evidence, item.id + '.err'), timeout: 120000,
        onSpawn: pid => record(item.id + '.process.json', { pid, start: new Date().toISOString(), args })
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { item.done = true; });
}

async function result(item) {
    const outcome = await item.finish;
    if (outcome.error) throw outcome.error;
    assert.equal(outcome.receipt.exit, 0, 'Worker runner failed: ' + item.id);
    const details = read(path.join(item.output, 'result.json'));
    assert(details.passed && details.workerExitObserved && !fs.existsSync(item.stage),
        'Mapped result, pinned exit and clean stage required for ' + item.id);
}

try {
    const deadline = Date.now() + 75000;
    while (!cases.every(item => fs.existsSync(item.gate + '.ready.json'))) {
        assert(!cases.some(item => item.done) && Date.now() < deadline, 'Both held workers must publish readiness');
        await delay(75);
    }
    for (const item of cases) {
        Object.assign(item, read(item.gate + '.ready.json'));
        const row = findPackageProcess(stageProcessRows(item.stage), path.join(item.stage, 'system32'), 'ntvdm.exe');
        item.worker = await pinTestProcess(observer, row.pid, row.image, path.join(evidence, item.id + '.worker.txt'));
        assert(!fs.existsSync(path.join(item.stage, 'drivec/RESULT.TXT')), 'Worker completed before release');
        item.run16Id = read(path.join(item.output, 'instance.json')).run16Id;
        record(item.id + '.live.json', { role: item.id, pid: item.worker.pid, stage: item.stage,
            output: item.output, run16Id: item.run16Id, time: new Date().toISOString() });
    }
    const [first, second] = cases;
    assert.notEqual(first.worker.pid, second.worker.pid);
    assert.notEqual(first.run16Id, second.run16Id);
    assert(first.worker.alive() && second.worker.alive(), 'The workers did not overlap');
    fs.writeFileSync(first.gate, 'release');
    const firstDeadline = Date.now() + 25000;
    while (!first.done) {
        assert(Date.now() < firstDeadline && second.worker.alive(), 'First worker did not finish while second remained held');
        await delay(50);
    }
    await result(first);
    await first.worker.exit();
    assert(second.worker.alive() && !second.done && !fs.existsSync(path.join(second.stage, 'drivec/RESULT.TXT')),
        'Second worker did not remain held');
    record('first-completed.json', { firstExited: true, secondAlive: true, secondResultAbsent: true, time: new Date().toISOString() });
    fs.writeFileSync(second.gate, 'release');
    await result(second);
    await second.worker.exit();
    assert(!fs.existsSync('R:\\'), 'Host R leaked');
    const summary = 'PASS overlapping DOS workers, ordered independent release, mapped results and cleanup\n';
    fs.writeFileSync(path.join(evidence, 'result.txt'), summary);
    process.stdout.write(summary);
} finally {
    for (const item of cases) fs.writeFileSync(item.gate, 'release');
    await Promise.all(cases.map(item => item.finish));
    await Promise.all(cases.map(item => item.worker?.close()));
}
