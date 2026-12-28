import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, VddBinary, Observer, BuildRoot } = fixtureOptions(['PackageRoot', 'VddBinary', 'Observer', 'BuildRoot']);
const observer = fs.realpathSync(Observer);
const vdd = fs.realpathSync(VddBinary);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
assert.equal((await buildFixture(['x64', 'logon-environment'], { stdout: path.join(out, 'logon-environment-build.log') })).exit,
    0, 'Logon environment fixture build failed');
const environment = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
    path.join(out, 'environment-process.json'));

await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
    const provider = path.join(binary, 'export-test.dll');
    fs.copyFileSync(vdd, provider, fs.constants.COPYFILE_EXCL);
    const sha256 = hashFile(vdd);
    assert.equal(hashFile(provider), sha256);
    writeJson(path.join(out, 'vdd-hashes.json'), [{ path: vdd, sha256 }, { path: provider, sha256 }]);
    const bytes = Buffer.from(provider + '\0\0', 'ascii');
    assert.equal(bytes.toString('ascii'), provider + '\0\0', 'VDD path must be ASCII');
    const hex = bytes.toString('hex').match(/../g).join(',');
    const vddKey = '[HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\VirtualDeviceDrivers]';
    fs.writeFileSync(path.join(binary, 'NTVDM.REG'), 'Windows Registry Editor Version 5.00\r\n\r\n' +
        vddKey + '\r\n"VDD"=hex(7):' + hex + '\r\n', 'ascii');
    saveRuntimeManifest(stage, path.join(out, 'manifest.json'));

    const report = path.join(out, 'observer.txt');
    const trace = path.join(out, 'trace.txt');
    const env = Object.fromEntries(Object.entries(environment).filter(([key]) => !/^(PATH$|TEMP$|TMP$|MVDM_OBSERVER_)/i.test(key)));
    Object.assign(env, { TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...privateDesktop, NTVDM_EXPORT_TEST_TRACE: trace });
    const attempt = await runOwned(observer, [path.join(binary, 'run16.exe'), stage, report, '--wait',
        path.join(binary, 'MEM.EXE'), '--observation-timeout-ms', '40000'],
        { env, stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr'), timeout: 45000 });
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert.equal(attempt.exit, 0);
    assert(status.includes('result=exited') && status.includes('exit=0x00000000'), 'MEM did not exit successfully');
    const markers = [
        'PASS NTVDM export name/ordinal query/allocate/reallocate/free',
        'PASS failed reallocation preserves allocation and free space',
        'EVENT received break and matching SAS base',
        'PASS XP debug event writeback',
        'PASS XP debugger register round trip',
        'PASS export query at matching task termination',
    ];
    const log = fs.readFileSync(trace, 'latin1');
    assert.doesNotMatch(log, /^FAIL /m);
    for (const marker of markers) assert(log.includes(marker), 'Missing live VDD witness: ' + marker);
    writeJson(path.join(out, 'result.json'), { exit: 0, sha256, markers });
}, { retireOwnedUsers: true });

const summary = 'PASS live NTVDM VDD export witness and MEM completion';
fs.writeFileSync(path.join(out, 'result.txt'), summary + '\n');
console.log(summary);
