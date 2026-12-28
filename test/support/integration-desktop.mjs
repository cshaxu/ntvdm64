import { execFileSync, spawnSync } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = fileURLToPath(new URL('../../', import.meta.url));
// Cover the suite, targeted retries and direct Node integration entry points.
// Verify inheritance in a real child before any guest or observer can start.
export function ensureDesktop(suite = false, buildEnv, inherited) {
    const entry = process.argv[1] && path.relative(repo, process.argv[1]).replaceAll('\\', '/');
    if (suite || /^test\/integration\//i.test(entry) || entry === 'test/support/unit/verify-audited-unit-checkpoint.mjs') {
        const launcher = path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe');
        if (!process.env.NTVDM_SUITE_DESKTOP) {
            execFileSync(process.env.ComSpec || 'cmd.exe', ['/d', '/c', 'tools\\build-fixtures.cmd x64 suite-desktop'],
                { cwd: repo, windowsHide: true, windowsVerbatimArguments: true, env: buildEnv });
            const child = spawnSync(launcher, [process.execPath, ...process.execArgv, ...process.argv.slice(1)],
                { stdio: 'inherit', windowsHide: true, env: { ...process.env, ...inherited } });
            if (child.error) throw child.error;
            if (child.status === 125) console.error('Cannot start isolated integration desktop');
            process.exit(child.status ?? 1);
        }
        execFileSync(launcher, ['--verify'], { windowsHide: true });
        if (suite) {
            const options = { windowsHide: true, timeout: 10000 };
            execFileSync(launcher, ['--check-console'], options);
            for (const check of ['--check-dedicated', '--check-implicit', '--test-window'])
                execFileSync(launcher, [launcher, check], options);
        }
    }
}

// Direct entry points and standalone L0 share the same bootstrap.
ensureDesktop();
