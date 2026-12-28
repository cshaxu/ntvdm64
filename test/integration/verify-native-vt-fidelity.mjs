import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const { BuildRoot, Observer, Verifier } = fixtureOptions(['BuildRoot', 'Observer'], ['Verifier']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const scratch = path.join(out, 'tmp');
fs.mkdirSync(scratch);
const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|TEMP$|TMP$)/i.test(key)));
Object.assign(env, { TEMP: scratch, TMP: scratch, ...ownedDesktop });
const logs = (name, timeout) => ({ env, timeout, stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr') });

const builds = [];
async function build(architecture, target) {
    const result = await buildFixture([architecture, target], logs('build-' + architecture + '-' + target, 300000));
    assert.equal(result.exit, 0, target + ' failed for ' + architecture);
    builds.push({ architecture, target, ...result });
}

if (!Verifier) await build('x64', 'native-vt-verifier');
const frontend = path.join(repo, 'build/.ninja/msvc-x64-release/frontend');
const verifier = path.join(out, 'verify.exe');
fs.copyFileSync(Verifier ?? path.join(frontend, 'native-vt-fidelity.exe'), verifier, fs.constants.COPYFILE_EXCL);
const results = [];
for (const architecture of ['x64', 'x86']) {
    await build(architecture, 'native-vt-producer');
    const producer = path.join(out, 'producer-' + architecture + '.exe');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-' + architecture, 'native-vt-producer.exe'), producer, fs.constants.COPYFILE_EXCL);
    const observation = path.join(out, 'observer-' + architecture + '.txt');
    const report = path.join(out, 'result-' + architecture + '.txt');
    const processResult = await runOwned(observer, [verifier, out, observation, report, producer,
        '--observation-timeout-ms', '60000'], { ...logs('verify-' + architecture, 90000), cwd: out });
    const record = fs.readFileSync(observation, 'utf8');
    const witness = fs.readFileSync(report, 'utf8');
    assert(processResult.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record),
        architecture + ' verifier failed');
    const assertions = witness.match(/^RESULT checks=([1-9]\d*) failures=0\r?$/m);
    assert(assertions, architecture + ' VT fidelity assertions failed');
    results.push({ architecture, processResult, checks: Number(assertions[1]), producerSha256: hashFile(producer) });
    console.log('PASS Console frame, pixels and file/pipe bytes for ' + architecture);
}
writeJson(path.join(out, 'result.json'), { verifierSha256: hashFile(verifier), observerSha256: hashFile(observer), builds, results });
