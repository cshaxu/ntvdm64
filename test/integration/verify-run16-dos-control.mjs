import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../support/guest-archive.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withReadOnlyRuntime } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, LogRoot } = fixtureOptions(['Observer', 'PackageRoot', 'LogRoot']);
const out = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
writeJson(path.join(out, 'inputs.json'), [observer, fileURLToPath(import.meta.url)]
    .map(file => ({ Path: file, Hash: hashFile(file), Algorithm: 'SHA256' })));

for (const [control, expected] of [['c', 0], ['break', 1]]) {
    const report = path.join(out, control + '.txt');
    await withReadOnlyRuntime(PackageRoot, observer, async (root, binary) => {
        saveRuntimeManifest(root, path.join(out, control + '-manifest.json'));
        const command = path.join(binary, 'COMMAND.COM');
        const banner = verifiedGuestCommandBanner(command, true);
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, report, command,
            '--observation-timeout-ms', '20000', '--observe-console-input-text', 'ver\rmem\rexit\r'], {
            cwd: root, timeout: 30000, stdout: report + '.observer.stdout.txt', stderr: report + '.observer.stderr.txt',
            env: { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
                ...ownedDesktop, MVDM_OBSERVER_SEND_CONTROL: control }
        });
        assert.equal(result.exit, 0, 'Control observer failed: ' + control);
        assert.equal(fs.readFileSync(report + '.generated-control.txt', 'utf8').trim(), 'generated-control=' + expected);
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        for (const line of ['result=exited', 'exit=0x00000001', 'scripted-console-input=delivered']) {
            assert(status.includes(line), 'COMMAND did not consume input and exit: ' + line);
        }
        // Restoring the physical Console can queue WINDOW_BUFFER_SIZE_EVENT.
        // Every residual record must be accounted for, with no key left.
        const remaining = status.find(line => line.startsWith('scripted-console-input-remaining='));
        assert.equal(remaining, 'scripted-console-input-remaining=' +
            status.filter(line => line === 'remaining-event=4').length);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        const compact = screen.replace(/\s/g, '');
        assert(screen.includes(banner), 'Missing original COMMAND banner');
        assert.match(compact, /MicrosoftWindows\[Version/i);
        assert.match(compact, /bytesavailableXMSmemory/i);
        assert.doesNotMatch(compact, /Badcommandorfilename|illegalinstruction/i);
    });
    const receipt = 'PASS DOS ' + control + ' real control event, VER/MEM output and original exit 1';
    fs.writeFileSync(path.join(out, control + '-result.txt'), receipt + '\n');
    console.log(receipt);
}
