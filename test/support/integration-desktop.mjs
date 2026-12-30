import { execFile, execFileSync, spawnSync } from 'node:child_process';
import { promisify } from 'node:util';
import path from 'node:path';
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

const repo = fileURLToPath(new URL('../../', import.meta.url));
// Cover the suite, targeted retries and direct Node integration entry points.
// Verify inheritance in a real child before any guest or observer can start.
export function ensureDesktop(suite = false, inherited, limit = 1) {
    const entry = process.argv[1] && path.relative(repo, process.argv[1]).replaceAll('\\', '/');
    if (suite || /^test\/integration\//i.test(entry)) {
        const launcher = path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe');
        if (!process.env.NTVDM_SUITE_DESKTOP) {
            if (!fs.existsSync(launcher)) throw Error('Missing isolated desktop launcher: ' + launcher);
            const child = spawnSync(launcher, [process.execPath, ...process.execArgv, ...process.argv.slice(1)],
                { stdio: 'inherit', windowsHide: true, env: { ...process.env, ...inherited } });
            if (child.error) throw child.error;
            if (child.status === 125) console.error('Cannot start isolated integration desktop');
            process.exit(child.status ?? 1);
        }
        // check_console verifies isolation before allocating its console.
        if (!suite) execFileSync(launcher, ['--verify'], { windowsHide: true, stdio: [0, 'pipe', 'pipe'] });
        if (suite) {
            const start = performance.now();
            const options = { windowsHide: true, timeout: 10000 };
            const units = process.argv.includes('--output-root') || !process.argv.includes('--skip-unit-tests');
            execFileSync(launcher, [units ? '--check-files' : '--check-console'], options);
            return checkChildren(launcher, options, limit).then(() =>
                console.log(JSON.stringify({desktopCheckMs: Math.round(performance.now() - start)})));
        }
    }
}

async function checkChildren(launcher, options, limit) {
    // After verifying the parent desktop, each probe owns a separate child job.
    const run = promisify(execFile);
    const checks = ['--check-dedicated', '--check-implicit', '--test-window'];
    while (checks.length) {
        const batch = checks.splice(0, limit);
        const results = await Promise.allSettled(batch.map(check => run(launcher, [launcher, check], options)));
        for (const result of results) if (result.status === 'rejected') throw result.reason;
    }
}

// Suite entries prepare their compiler environments before calling this.
ensureDesktop();
