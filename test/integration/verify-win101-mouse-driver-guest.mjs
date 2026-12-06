import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { DriverBuild, PackageInput, Observer, BuildRoot, Provider = 'Mock' } =
    fixtureOptions(['DriverBuild', 'PackageInput', 'Observer', 'BuildRoot'], ['Provider']);
const probes = {
    Mock: ['M101TEST.COM', 'MOUSE101-MOCK-36-PASS'],
    Real: ['M101REAL.COM', 'MOUSE101-REAL-11-PASS'],
};
assert(Object.hasOwn(probes, Provider), 'Expected Mock or Real INT 33h provider');
const [name, marker] = probes[Provider];
const observer = fs.realpathSync(Observer);
const driver = path.join(fs.realpathSync(DriverBuild), name);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const image = path.join(out, name);
fs.copyFileSync(driver, image, fs.constants.COPYFILE_EXCL);

await withPhysicalRuntimeStage(PackageInput, observer, async (stage, binary) => {
    const report = path.join(out, 'guest.txt');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
        PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') });
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), binary, report,
        path.join(stage, 'tests', name), '--observation-timeout-ms', '20000'], {
        env, stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr'), timeout: 30000,
    });
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    const screen = fs.readFileSync(report + '.console.txt', 'latin1');
    assert.equal(result.exit, 0);
    assert(status.includes('result=exited') && status.includes('exit=0x00000000'), 'Guest driver witness did not exit successfully');
    assert(screen.includes(marker) && !/MOUSE101-(MOCK|REAL)-FAIL/.test(screen), 'Guest mouse provider contract failed');
    writeJson(path.join(out, 'result.json'), { provider: Provider, marker, fixtureSha256: hashFile(image), exit: 0 });
}, { freshPackageIdentity: true, testFiles: [image], retireOwnedUsers: true });
console.log('PASS ' + marker + ' through CCPU');
