import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, Version, OutputRoot } = fixtureOptions(['PackageRoot', 'Observer', 'Version', 'OutputRoot']);
assert(['101', '203'].includes(Version));
const source = fs.realpathSync('O:/W' + Version);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const build = await buildFixture(['x86', 'guest-early'], { stdout: path.join(out, 'build.log') });
assert.equal(build.exit, 0, 'Early NE probe build failed');
const probe = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/early/WTIME.EXE');
await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), observer, async (stage, binary) => {
    assert.match(stage, /^O:\\tmp\\n64\\[0-9a-f]$/i);
    const win = path.join(stage, 'W' + Version);
    assert(!fs.existsSync(win));
    fs.cpSync(source, win, { recursive: true, filter(file) {
        assert(!fs.lstatSync(file).isSymbolicLink(), 'Linked guest input');
        return true;
    } });
    // Run the published adapter and launcher, not stale installed copies.
    const hook = path.join(win, 'PEHOOK16.EXE');
    fs.copyFileSync(path.join(repo, 'assets/release/pehook16.exe'), hook);
    fs.copyFileSync(path.join(repo, 'tools/win' + Version + '-setup/WIN.CMD'), path.join(win, 'PATCH/WIN.CMD'));
    fs.copyFileSync(path.join(repo, 'tools/common/ph16hlpr.cmd'), path.join(win, 'PATCH/ph16hlpr.cmd'));
    const marker = path.join(win, 'WTIME.BIN');
    assert(!fs.existsSync(marker));
    fs.copyFileSync(probe, path.join(win, 'WTIME.EXE'), fs.constants.COPYFILE_EXCL);
    const ini = path.join(win, 'WIN.INI');
    const profile = fs.readFileSync(ini, 'latin1');
    const startup = /^run=PEHOOK16\.EXE$/gim;
    assert.equal(profile.match(startup)?.length, 1, 'Unexpected startup list');
    fs.writeFileSync(ini, profile.replace(startup, '$& WTIME.EXE'), 'latin1');
    saveRuntimeManifest(stage, path.join(out, 'runtime-manifest.json'));
    const report = path.join(out, 'observer.txt');
    const args = [process.env.ComSpec, win, report, '/d', '/c', path.join(win, 'PATCH/WIN.CMD'),
        '--observation-timeout-ms', '45000', '--observe-console-input-marker',
        'DOSONLY [0=host commands, 1=guest DOS] (default 0):', '--observe-console-input-escaped', '\\r'];
    const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', MVDM_OBSERVER_SERIAL_NTVDM: path.join(binary, 'ntvdm.exe') };
    const now = () => performance.timeOrigin + performance.now();
    let start;
    const result = await runOwned(observer, args, { env, timeout: 60000, onSpawn: () => { start = now(); },
        stdout: report + '.stdout', stderr: report + '.stderr' });
    const end = now();
    const receipt = fs.readFileSync(report, 'utf8');
    const ready = fs.existsSync(marker) && fs.readFileSync(marker, 'ascii') === 'INIT';
    const at = ready && fs.statSync(marker).mtimeMs;
    const exited = result.exit === 0 && /^result=exited\r?$/m.test(receipt) && /^exit=0x00000000\r?$/m.test(receipt);
    writeJson(path.join(out, 'result.json'), { version: Version, probe: hashFile(probe), pehook16: hashFile(hook), ready, exited,
        observerToInitAppMs: ready ? at - start : null, initAppToObserverExitMs: ready && exited ? end - at : null });
    assert(ready && start <= at && at <= end, 'Missing fresh InitApp receipt');
    assert(exited, 'No normal launcher exit after ExitWindows request');
}, { retireOwnedUsers: true });
