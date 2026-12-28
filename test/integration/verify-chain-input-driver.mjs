import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const { Observer, Driver, EvidenceRoot } = fixtureOptions(['Observer', 'Driver', 'EvidenceRoot']);
const out = freshEvidence('EvidenceRoot', ['--evidence-root', path.resolve(repo, EvidenceRoot)]);
const observer = fs.realpathSync(Observer);
const driver = fs.realpathSync(Driver);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));

const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
Object.assign(env, ownedDesktop);
const results = [];
for (const name of ['selftest', 'selftest-missing']) {
    const report = path.join(out, name + '.txt');
    const observation = path.join(out, name + '-observer.txt');
    const result = await runOwned(observer, [driver, repo, observation, '--observation-timeout-ms', '15000', '--' + name, report],
        { cwd: repo, env, timeout: 22000, stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr') });
    const record = fs.readFileSync(observation, 'utf8');
    const screen = fs.readFileSync(observation + '.console.txt', 'utf8');
    const witness = fs.readFileSync(report, 'utf8');
    assert(result.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record), 'Driver selftest failed: ' + name);
    if (name === 'selftest') {
        assert(screen.includes('PASS INPUT-DRIVER-SELFTEST') && /^PASS visible-output-and-input/m.test(witness) && !witness.includes('FAIL'), 'Missing real input/output proof');
    } else {
        assert(screen.includes('PASS MISSING-PROMPT-REJECTED') && /^FAIL no visible ready marker/m.test(witness) && !/PASS|^READY/m.test(witness), 'Absent prompt was not rejected');
    }
    results.push({ name, result });
    console.log('PASS input-driver ' + name + ' (native Console fixture)');
}
writeJson(path.join(out, 'result.json'), results);
