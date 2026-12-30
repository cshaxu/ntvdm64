import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { DriverBuild, PackageRoot, Observer, BuildRoot, Case = 'all' } =
    fixtureOptions(['DriverBuild', 'PackageRoot', 'Observer', 'BuildRoot'], ['Case']);
const cases = {
    mock: { image: 'M31TEST.COM', marker: 'M31MOCK:PASS 68 checks', checks: 68, verdict: 'mock-verdict.json',
        role: 'CCPU40-guest-mock-not-real-DPMI-or-Windows-pass' },
    'prior-pm': { image: 'M31PM.COM', marker: 'M31PM:PASS 71 checks', checks: 71, verdict: 'prior-pm-verdict.json',
        role: 'CCPU40-mock-prior-PM-owner-not-real-DPMI' },
    reentry: { image: 'M31REENT.COM', marker: 'M31REENT:PASS 73 checks', checks: 73, verdict: 'reentry-verdict.json',
        role: 'CCPU40-mock-nested-provider' },
    context: { image: 'M31CTX.COM', marker: 'M31CTX:PRESERVED-ALL-32BIT-GPRS', verdict: 'context-verdict.json',
        role: 'CCPU40-mock-registers-and-foreign-DS', source: 'win31_mouse_callback_context.asm' },
    real: { image: 'M31REAL.COM', marker: 'M31PM:PASS 16 checks', checks: 16, verdict: 'real-verdict.json',
        role: 'DOSX-INT33-not-Windows-UI', source: 'win31_mouse_driver_real.asm' },
};
assert(Case === 'all' || Object.hasOwn(cases, Case), 'Unknown mouse mock case');
const driver = fs.realpathSync(DriverBuild);
const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), driver);
assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Build-owned driver fixture required');
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = [];
for (const name of Case === 'all' ? Object.keys(cases) : [Case]) {
    const { image, marker, checks, verdict, role, source = 'win31_mouse_driver_guest.asm' } = cases[name];
    const input = fs.realpathSync(path.join(driver, image));
    assert.equal(path.dirname(input).toLowerCase(), driver.toLowerCase(), 'Linked mouse probe');
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const fixture = path.join(stage, 'tests', image);
        const fixtureSha256 = hashFile(input);
        assert.equal(hashFile(fixture), fixtureSha256, 'Mouse probe changed on staging');
        const report = path.join(out, name + '-observation.txt');
        saveRuntimeManifest(stage, path.join(out, name + '-manifest.json'));
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...ownedDesktop });
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), stage, report, fixture,
            '--observation-timeout-ms', '10000'], { cwd: stage, env, timeout: 20000,
            stdout: report + '.stdout', stderr: report + '.stderr' });
        const observed = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        assert(result.exit === 0 && observed.includes('result=exited') && observed.includes('exit=0x00000000') &&
            screen.includes(marker), 'Guest mouse probe did not complete: ' + name);
        const row = { name, role, fixtureSha256, checks, completed: true, exitCode: 0,
            source: 'src/addon/test/dos/observation/' + source };
        writeJson(path.join(out, verdict), row);
        results.push(row);
        console.log(marker);
    }, { testFiles: [input], retireOwnedUsers: true });
}
writeJson(path.join(out, 'result.json'), results);
