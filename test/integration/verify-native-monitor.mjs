import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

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
        Object.assign(env, { MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', MVDM_OBSERVER_BUFFER_COLUMNS: '120' });
        if (mode === 'window') env.MVDM_OBSERVER_WINDOW_INPUT = '1';
        const args = [path.join(binary, 'run16.exe'), root, report, '--observation-timeout-ms', '15000',
            '--observe-console-input-marker', 'CONSOLE', '--observe-console-input-text', '\x1b', monitor];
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
    }, { freshPackageIdentity: true, retireOwnedUsers: true });
    console.log('PASS actual NTMON ' + mode + ', ESC and direct exit 0');
}
writeJson(path.join(out, 'result.json'), results);
