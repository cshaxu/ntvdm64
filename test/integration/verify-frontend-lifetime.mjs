import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const options = fixtureOptions(['Observer', 'PackageRoot', 'EvidenceRoot', 'LogPrefix'],
    ['FixtureRoot', 'ExpandedFaults', 'Window', 'Cases']);
assert.match(options.LogPrefix, /^[a-z0-9-]+$/i, 'Invalid log prefix');
for (const flag of ['ExpandedFaults', 'Window']) {
    assert(options[flag] === undefined || ['0', '1'].includes(options[flag]), flag + ' must be 0 or 1');
}
const expanded = options.ExpandedFaults === '1';
const window = options.Window === '1';
const modes = ['normal', 'frontend', 'launcher', 'worker'];
const requested = options.Cases?.toLowerCase().split(',') ?? modes;
assert(requested.every(name => modes.includes(name)), 'Unknown frontend lifetime case');
const cases = modes.filter(name => requested.includes(name));
const observer = fs.realpathSync(options.Observer);
const fixtures = fs.realpathSync(options.FixtureRoot ?? path.join(repo, 'build/.ninja/fixtures-x64'));
const fixture = path.join(fixtures, 'NOIOLIFE.EXE');
const guest = path.join(fixtures, 'guest-probes/frontend-lifetime/NOIO.COM');
const out = freshEvidence('EvidenceRoot', ['--evidence-root', options.EvidenceRoot]);
const markers = ['NIOREADY', 'NIOGO', 'NIODONE', 'NIOPID', 'NIOROOT', 'NIOMEM'];
writeJson(path.join(out, 'inputs.json'), [fixture, guest, observer].map(image => ({ image, sha256: hashFile(image) })));
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));

const rows = [];
for (const name of cases) {
    const report = path.join(out, options.LogPrefix + '-' + name + '.txt');
    const assertions = report + '.assertions.txt';
    const mode = name === 'normal' ? '--normal' : '--' + name + '-loss';
    const args = [mode, ...(expanded ? ['--isolation'] : [])];
    await withPhysicalRuntimeStage(options.PackageRoot, observer, async stage => {
        const logs = path.join(stage, 'logs');
        fs.mkdirSync(logs);
        saveRuntimeManifest(stage, report + '.manifest.json');
        const env = { ...process.env, ...privateDesktop, MVDM_LIFETIME_RESULT: assertions };
        delete env.MVDM_OBSERVER_OWN_JOB;
        delete env.MVDM_LIFETIME_WINDOW;
        if (window) env.MVDM_LIFETIME_WINDOW = '1';
        const timeout = expanded ? 45000 : 30000;
        try {
            const result = await runOwned(observer, [
                path.join(stage, 'tests/NOIOLIFE.EXE'), stage, report, '--observation-timeout-ms', String(timeout), ...args
            ], {
                timeout: timeout + 15000, env, stdout: report + '.observer.txt', stderr: report + '.observer.err'
            });
            assert.equal(result.exit, 0, 'Observer failed for ' + name);
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Fixture failed for ' + name);
            const facts = fs.readFileSync(assertions, 'utf8');
            assert.match(facts, /^PASS /m, 'Missing lifecycle witness');
            if (window) assert(facts.includes('tested frontend has actual visible Window before lifecycle transition'),
                'Missing actual Window before lifecycle transition');
            if (expanded) assert(facts.includes('distinct unrelated character frontend and native target survive'),
                'Missing unrelated-session survival assertion');
            rows.push({ name, exit: result.exit, facts: facts.trim().split(/\r?\n/) });
            console.log('PASS frontend lifetime ' + name);
        } finally {
            for (const marker of markers) {
                const source = path.join(logs, marker);
                if (fs.existsSync(source)) fs.copyFileSync(source, path.join(out, name + '-' + marker), fs.constants.COPYFILE_EXCL);
            }
        }
    }, { testFiles: [fixture, guest], retireOwnedUsers: true });
}
writeJson(path.join(out, 'results.json'), { expanded, window, rows });
