import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import path from 'node:path';
import { buildFixture, repo } from '../../support/fixture-process.mjs';
import { testProcessDescendants } from './pinned-test-process.mjs';

export async function buildWindowInspector(out) {
    const log = path.join(out, 'window-inspector-build.txt');
    const result = await buildFixture(['x64', 'window-inspector'], { stdout: log });
    assert.equal(result.exit, 0, 'Window inspector build failed: ' + log);
    return path.join(repo, 'build/.ninja/fixtures-x64/window-inspector.exe');
}

export function readPrivateDesktopWindows(inspector, owner, actions = 0, descendants) {
    assert(Number.isInteger(owner) && owner > 0, 'Expected a private desktop owner PID');
    const desktop = 'NTVDMConsoleTest-' + owner;
    const processes = [owner, ...(descendants ?? testProcessDescendants(owner).map(row => row.pid))];
    const result = spawnSync(inspector, [desktop, String(actions), ...processes.map(String)], {
        encoding: 'utf8', windowsHide: true, timeout: 10000
    });
    if (result.error) throw result.error;
    // The observer can still be creating the desktop or can have just closed it.
    if (result.status === 2 && /^desktop-error=2\r?$/m.test(result.stderr)) return undefined;
    assert.equal(result.status, 0, 'Window inspection failed: ' + result.stderr.trim());
    const encoded = result.stdout.trim();
    assert.match(encoded, /^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/,
        'Malformed window inspection response');
    return Buffer.from(encoded, 'base64').toString('utf8');
}
