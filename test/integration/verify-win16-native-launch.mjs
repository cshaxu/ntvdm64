import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { packageBinaryRoot, requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, OriginalModule } = fixtureOptions(
    ['PackageRoot', 'Observer', 'BuildRoot'], ['OriginalModule']);
const packageRoot = fs.realpathSync(PackageRoot);
const observer = fs.realpathSync(Observer);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
try {
    const original = fs.realpathSync(OriginalModule ?? path.join(packageBinaryRoot(packageRoot), 'WINOLDAP.MOD'));
    assert.equal(hashFile(original), '506718E946B08B485E637DCCD62BD786B242618045DFD2F51E8FD6DE830A29DD',
        'Original XP WINOLDAP identity mismatch');
    requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    const preparation = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
        'win16', '--output-root', out, '--name', 'WOACALL'], {
        stdout: path.join(out, 'prepare.log'), timeout: 300000
    });
    assert.equal(preparation.exit, 0, 'Guest probe preparation failed');
    const probe = path.join(out, 'WOACALL.EXE');
    const log = path.join(out, 'observer.txt');
    const inputs = [probe, original, fileURLToPath(import.meta.url)].map(file => ({ file, sha256: hashFile(file) }));
    writeJson(path.join(out, 'inputs.json'), inputs);
    const env = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
        path.join(out, 'environment-process.json'));
    await withPhysicalRuntimeStage(packageRoot, observer, async (runtime, binary) => {
        const tests = path.join(runtime, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        fs.copyFileSync(probe, path.join(tests, 'WOACALL.EXE'));
        fs.copyFileSync(original, path.join(binary, 'WINOLDAP.MOD'));
        saveRuntimeManifest(runtime, path.join(out, 'product-system32-manifest.json'));
        const run = await runOwned(observer, [path.join(binary, 'run16.exe'), tests, log, '--wait',
            path.join(tests, 'WOACALL.EXE'), '--observation-timeout-ms', '40000'], {
            stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr'), timeout: 45000,
            env: { ...env, TEMP: runtime, TMP: runtime, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
                ...privateDesktop }
        });
        writeJson(path.join(out, 'observer-process.json'), run);
        assert.equal(run.exit, 0, 'WinExec observer failed');
        const report = path.join(out, 'RESULT.BIN');
        fs.copyFileSync(path.join(tests, 'RESULT.BIN'), report);
        const bytes = fs.readFileSync(report);
        assert(bytes.length === 8 && bytes.toString('ascii', 0, 4) === 'WOA1', 'Invalid guest report');
        const native = path.join(tests, 'CHILD.TXT');
        const nativeReport = fs.existsSync(native) ? fs.readFileSync(native, 'utf8') : null;
        if (nativeReport !== null) fs.copyFileSync(native, path.join(out, 'CHILD.TXT'));
        const row = { originalModule: original, explicitMediaOverride: Boolean(OriginalModule), winExec: bytes.readUInt16LE(4),
            finalModuleUsage: bytes.readUInt16LE(6), nativeReport, observerExit: run.exit };
        writeJson(path.join(out, 'guest-report.json'), row);
        assert(row.winExec > 31 && row.finalModuleUsage === 0 && row.nativeReport?.trim() === 'WOA-NATIVE',
            'Original WINOLDAP chain failed');
        const observed = fs.readFileSync(log, 'utf8');
        assert(/^result=exited\r?$/m.test(observed) && /^exit=0x00000000\r?$/m.test(observed), 'Guest did not retire normally');
    }, { retireOwnedUsers: true });
    fs.writeFileSync(path.join(out, 'result.txt'), 'PASS original WINOLDAP launch, native output and module retirement\n');
    fs.writeFileSync(path.join(out, 'result.exit'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), error.stack + '\n');
    fs.writeFileSync(path.join(out, 'result.exit'), '1\n');
    throw error;
}
