import { ownedDesktop, hiddenStartup } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from '../support/unit/unit-targets.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, LogPrefix, LogRoot, ExpectedKind = 'WIN32', Mode = 'both' } =
    fixtureOptions(['Observer', 'PackageRoot', 'LogPrefix', 'LogRoot'], ['ExpectedKind', 'Mode']);
assert(/^[a-z0-9-]+$/.test(LogPrefix) && ['WIN32', 'WIN64'].includes(ExpectedKind), 'Invalid prefix or monitor kind');
assert(['both', 'console', 'window'].includes(Mode), 'Invalid monitor mode');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = [];
for (const mode of Mode === 'both' ? ['console', 'window'] : [Mode]) {
    const report = path.join(out, LogPrefix + '-' + mode + '.txt');
    await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
        saveRuntimeManifest(root, report + '.manifest.json');
        const monitor = path.join(binary, 'ntmon.exe');
        const image = fs.readFileSync(monitor);
        const pe = image.readUInt32LE(60);
        assert(image.toString('ascii', 0, 2) === 'MZ' && image.readUInt32LE(pe) === 0x4550);
        assert.equal(image.readUInt16LE(pe + 4), ExpectedKind === 'WIN64' ? 0x8664 : 0x14c, 'Wrong monitor machine');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
        Object.assign(env, { ...ownedDesktop, MVDM_OBSERVER_BUFFER_COLUMNS: '120' });
        if (mode === 'window') env.MVDM_OBSERVER_WINDOW_INPUT = '1';
        const args = [path.join(binary, 'run16.exe'), root, report, '--observation-timeout-ms', '15000',
            '--observe-console-input-marker', ExpectedKind, '--observe-console-input-text', '\x1b', monitor, '--id=' + process.pid];
        const result = await runOwned(observer, args, {
            cwd: root, env, timeout: 25000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && receipt.includes('result=exited') && receipt.includes('exit=0x00000000') &&
            receipt.includes('scripted-console-input=delivered'), 'NTMON did not receive ESC and exit normally: ' + mode);
        const screen = fs.readFileSync(report + '.pre-input-console.txt.console.txt', 'utf8');
        assert(['NTVDM Task', 'CONSOLE', ExpectedKind].every(marker => screen.includes(marker)), 'Missing visible NTMON tree');
        assert.doesNotMatch(screen, /UNBOUND|MEMBERS=/);
        let frontend;
        if (mode === 'window') {
            const caf = fs.readFileSync(report + '.caf.txt', 'utf8').split(/\r?\n/);
            frontend = caf.find(line => /^caf-visible-window=1 frontend=\d+$/.test(line))?.split('=').at(-1);
            assert(frontend && caf.includes('window-input-owner=' + frontend) &&
                caf.includes('result=pass stage=verify-owner error=0'), 'Missing Window ownership witness');
            const input = fs.readFileSync(report + '.window-input.txt', 'utf8').split(/\r?\n/);
            assert(input.some(line => line.startsWith('frontend=' + frontend + ' input-delivered=1 ')) &&
                receipt.includes('window-key-message-count=2 window-enter-count=0') &&
                receipt.includes('window-key-failure=none error=0 message=257 key=27'), 'Missing owned Window ESC key pair');
        } else {
            assert(receipt.includes('window-key-message-count=0 window-enter-count=0'), 'Console unexpectedly used Window input');
        }
        results.push({ mode, kind: ExpectedKind, frontend, exit: 0, monitorSha256: hashFile(monitor) });
    }, { retireOwnedUsers: true });
    console.log('PASS actual NTMON ' + mode + ', ESC and direct exit 0');
}
// Exercise the current source renderer separately from the packaged EXE above.
if (Mode !== 'window') {
    const name = 'monitor-live-view-test.exe', session = 'monitor-session-test.exe', prefix = path.join(out, 'live');
    const build = await buildUnitTargets('x64', 'monitor', [name, session], prefix + '-build');
    assert.equal(build.exit, 0, 'Live NTMON fixture build failed');
    const fixture = path.resolve(repo, unitProductRoot('x64'), 'monitor', name);
    await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
        const report = prefix + '.txt', started = performance.now();
        const env = { ...process.env, ...ownedDesktop };
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, report,
            '--observation-timeout-ms', '15000', path.join(binary, name), '--id=' + process.pid, prefix], {
            cwd: root, env,
            timeout: 25000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        assert.equal(result.exit, 0);
        assert.match(fs.readFileSync(report, 'utf8'), /^exit=0x00000000\r?$/m);
        for (const suffix of ['main', 'modal']) assert(fs.statSync(prefix + '-' + suffix + '.bmp').size > 54);
        writeJson(prefix + '.json', { fixture: hashFile(fixture), elapsedMs: Math.round(performance.now() - started) });
        const log = path.join(out, 'session.txt');
        const standalone = await runOwned(observer, [path.join(path.dirname(fixture), session), root, log,
            '--observation-timeout-ms', '55000', binary], { cwd: root,
            env: { ...env, ...hiddenStartup }, timeout: 65000,
            stdout: log + '.stdout', stderr: log + '.stderr' });
        assert.equal(standalone.exit, 0);
        assert.match(fs.readFileSync(log, 'utf8'), /^exit=0x00000000\r?$/m);
        assert.match(fs.readFileSync(log + '.console.txt', 'utf8'), /PASS monitor restores exact input mode/);
    }, { testFiles: [fixture], testBesideBinary: true, retireOwnedUsers: true });
}
writeJson(path.join(out, 'result.json'), results);
