import { entryTime, largeLimit } from '../../tools/audit/DeliveryTiming.mjs';
import { execFile, execFileSync, spawnSync } from 'node:child_process';
import { promisify } from 'node:util';
import path from 'node:path';
import { release, version } from 'node:os';
import { fileURLToPath } from 'node:url';

const repo = fileURLToPath(new URL('../../', import.meta.url));
const launcher = path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe');
const options = { windowsHide: true, timeout: 10000 };

// Cover the suite, targeted retries and direct Node integration entry points.
// Verify inheritance in a real child before any guest or observer can start.
export function ensureDesktop(suite = false) {
    const entry = process.argv[1] && path.relative(repo, process.argv[1]).replaceAll('\\', '/');
    if (suite || /^test\/integration\//i.test(entry)) {
        if (!process.env.NTVDM_SUITE_DESKTOP) {
            const {NTVDM_TEST_CLOCK: clock, NTVDM_TEST_LEVEL: level} = process.env;
            const timeout = clock && level === 'large' ?
                Math.max(1, entryTime(clock, Date.now()) + largeLimit - Date.now()) : undefined;
            const child = spawnSync(launcher, [process.execPath, ...process.execArgv, ...process.argv.slice(1)],
                { stdio: 'inherit', windowsHide: true, timeout });
            if (child.error?.code === 'ETIMEDOUT') {
                console.error('Hard timeout: Large');
                process.exit(124);
            }
            if (child.error) throw child.error;
            if (child.status === 125) console.error('Cannot start isolated integration desktop');
            process.exit(child.status ?? 1);
        }
        // Verify the actual child before any guest. Only the suite needs a fresh Console.
        const start = performance.now();
        execFileSync(launcher, [suite ? '--check-console' : '--verify'], options);
        if (suite) console.log(JSON.stringify({desktopCheckMs: Math.round(performance.now() - start)}));
    }
}

// Qualify the launcher once per build identity. An outer private desktop
// contains even the intentional window-escape test.
export async function qualifyDesktop(limit) {
    const {inputProofKey, invalidateProof, loadProof, saveProof} = await import('./proof.mjs');
    const domain = 'suite-desktop';
    const key = inputProofKey(domain, [release(), version(), process.env.SESSIONNAME],
        [launcher, import.meta.filename, 'tools/build/test-inputs.mjs', 'test/support/proof.mjs']);
    if (loadProof(key) === true) return;
    invalidateProof(domain);
    const run = promisify(execFile);
    const checks = ['--check-dedicated', '--check-implicit', '--test-window'];
    while (checks.length) {
        const batch = checks.splice(0, limit);
        const results = await Promise.allSettled(batch.map(check => run(launcher, [launcher, launcher, check], options)));
        for (const result of results) if (result.status === 'rejected') throw result.reason;
    }
    saveProof(key, true);
}

ensureDesktop();
