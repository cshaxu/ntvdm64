import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildEnvironment, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { packageBinaryRoot, requirePrivateDesktop, saveRuntimeManifest, verifiedPackageManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, ProviderBuildRoot, BuildRoot, FailureMode } =
    fixtureOptions(['PackageRoot', 'Observer', 'ProviderBuildRoot', 'BuildRoot', 'FailureMode']);
assert(['AttachFailure', 'MissingInit'].includes(FailureMode), 'Unknown WOW32 failure mode');
const source = fs.realpathSync(PackageRoot);
const observer = fs.realpathSync(Observer);
const expectedHash = verifiedPackageManifest(source).find(row => row.name.toLowerCase() === 'wow32.dll').sha256;
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const diagnostic = path.join(out, 'diagnostic');
const built = await runOwned(process.execPath, [path.join(repo, 'test/integration/observation/build-wow-diagnostic.mjs'),
    '--kind', FailureMode === 'AttachFailure' ? 'attach-failure' : 'missing-init',
    '--output-root', diagnostic, '--provider-build-root', ProviderBuildRoot],
    { stdout: path.join(out, 'build.log'), env: await buildEnvironment('x86'), timeout: 200000 });
assert.equal(built.exit, 0, 'Diagnostic provider build failed');
const provider = JSON.parse(fs.readFileSync(path.join(diagnostic, 'result.json'), 'utf8'));
assert.equal(provider.normalProvider, expectedHash, 'Different WOW32 build');
assert.equal(provider.failureMode, FailureMode);
assert.notEqual(provider.diagnosticProvider, expectedHash);
const rows = [];
const marker = FailureMode === 'AttachFailure' ? 'attach-failure' : 'attach\ndetach\n';

for (const mode of ['default', 'wait']) {
    await withPhysicalRuntimeStage(source, observer, async (stage, binary) => {
        const prefix = path.join(out, mode);
        const report = prefix + '-observer.txt';
        const attach = prefix + '-attach.txt';
        const unload = prefix + '-unload.txt';
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$|TEMP$|TMP$)/i.test(key)));
        Object.assign(env, { TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...privateDesktop, MVDM_TEST_WOW_ATTACH_MARKER: attach, MVDM_TEST_WOW_UNLOAD_MARKER: unload });
        const args = [path.join(binary, 'run16.exe'), stage, report];
        if (mode === 'wait') args.push('--wait');
        args.push(path.join(stage, 'SOL.EXE'), '--observation-timeout-ms', '40000');
        saveRuntimeManifest(stage, prefix + '-source-manifest.json');
        const staged = path.join(binary, 'WOW32.DLL');
        fs.copyFileSync(path.join(diagnostic, 'WOW32.DLL'), staged);
        assert.equal(hashFile(staged), provider.diagnosticProvider, 'Diagnostic provider identity mismatch');
        const attempt = await runOwned(observer, args, { env, stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 45000 });
        assert.equal(attempt.exit, 0, mode + ' observer failed');
        const record = fs.readFileSync(report, 'utf8').toLowerCase().split(/\r?\n/);
        assert(record.includes('result=exited') && record.includes('exit=0x0000045a'), mode + ' did not return ERROR_DLL_INIT_FAILED');
        const actual = fs.readFileSync(FailureMode === 'AttachFailure' ? attach : unload, 'ascii');
        assert.equal(actual, marker, 'Unexpected diagnostic provider marker');
        rows.push({ mode, failureMode: FailureMode, launcherExit: 1114, marker: actual });
    }, { retireOwnedUsers: true });
}
assert.equal(hashFile(path.join(packageBinaryRoot(source), 'WOW32.DLL')), expectedHash, 'Source provider changed');
writeJson(path.join(out, 'result.json'), { expectedHash, provider, cases: rows });
const summary = 'PASS real WOW32 ' + FailureMode + ': default and --wait return ERROR_DLL_INIT_FAILED';
fs.writeFileSync(path.join(out, 'result.txt'), summary + '\n');
console.log(summary);
