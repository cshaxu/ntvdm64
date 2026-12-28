import { ownedDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from './runtime-package.mjs';

const { Observer, OutputRoot, Case = 'All' } = fixtureOptions(['Observer', 'OutputRoot'], ['Case']);
const cases = {
    Prepend: {
        image: 'console-prepend-native.exe', timeout: 10000,
        markers: ['order=0041 0042 0043', 'PASS: native historical VDM input prepends']
    },
    Inheritance: {
        image: 'frontend-capability-inheritance.exe', timeout: 45000,
        markers: ['PASS direct inheritance, restricted rights, completion=37',
            'PASS CMD inheritance, restricted rights, completion=37',
            'PASS nested CMD inheritance, restricted rights, completion=37',
            'PASS inherited visible membership -> hidden helper -> CMD child',
            'PASS helper death=99, native child survives with hidden Console']
    },
    WowHidden: {
        image: 'wow-console-native.exe', timeout: 20000,
        markers: ['PASS: no-window Console I/O and independent GUI visibility (0)']
    }
};
assert(Case === 'All' || Object.hasOwn(cases, Case), 'Unknown native Console case');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const built = await buildFixture(['x86', 'native-payload-probes'], { stdout: path.join(out, 'build.log') });
assert.equal(built.exit, 0, 'Native console reference fixtures failed to build');
const fixtures = path.join(repo, 'build/.ninja/fixtures-x86');
const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|COMSPEC$)/i.test(key)));
Object.assign(env, { ...ownedDesktop,
    COMSPEC: path.join(process.env.SystemRoot, 'System32/cmd.exe') });
const results = [];
for (const selected of Case === 'All' ? Object.keys(cases) : [Case]) {
    const { image, timeout, markers } = cases[selected];
    const report = path.join(out, selected + '.txt');
    const exe = path.join(fixtures, image);
    const sha256 = hashFile(exe);
    const result = await runOwned(observer, [exe, out, report, '--observation-timeout-ms', String(timeout)], {
        cwd: out, env, timeout: timeout + 15000, stdout: report + '.stdout', stderr: report + '.stderr'
    });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    const screen = fs.readFileSync(report + '.console.txt', 'utf8');
    assert.equal(hashFile(exe), sha256, 'Native reference changed during the test');
    assert(result.exit === 0 && lines.includes('result=exited'), 'Native console observation did not complete: ' + selected);
    if (selected === 'Prepend' && lines.includes('exit=0x00000002')) {
        const reason = screen.includes('UNAVAILABLE: WriteConsoleInputVDMW') ? 'missing API' : 'prepend rejected';
        assert(reason === 'missing API' || (screen.includes('UNAVAILABLE: original prepend rejected') &&
            screen.includes('order=0042 0043')), 'No valid unsupported-host witness');
        results.push({ case: selected, status: 'unavailable', exit: 2, reason, sha256 });
        console.log('UNAVAILABLE historical Console prepend: ' + reason);
    } else {
        assert(lines.includes('exit=0x00000000'), 'Native reference failed: ' + selected);
        for (const marker of markers) assert(screen.includes(marker), 'Missing native witness: ' + marker);
        results.push({ case: selected, status: 'pass', exit: 0, markers, sha256 });
        console.log('PASS native Console ' + selected);
    }
}
writeJson(path.join(out, 'result.json'), results);
if (results.some(row => row.status === 'unavailable')) process.exitCode = 2;
