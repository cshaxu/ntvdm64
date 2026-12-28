import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, LogRoot, PackageObserver, Program, WindowCloseControl = '0' } =
    fixtureOptions(['PackageRoot', 'Observer', 'LogRoot'], ['WindowCloseControl', 'PackageObserver', 'Program']);
assert(/^[01]$/.test(WindowCloseControl), 'Expected --window-close-control 0 or 1');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
const build = fs.realpathSync(path.join(repo, 'build'));
const relative = path.relative(build, observer);
assert(relative && !relative.startsWith('..' + path.sep) && relative !== '..' && !path.isAbsolute(relative),
    'Require a build-owned terminal observer');
const close = WindowCloseControl === '1';
const marker = 'S36-PROBE window-caf <' + (close ? 'using-window-close-control' : 'attached-input') + '>';
const programs = ['cmd.exe', 'COMMAND.COM'];
assert(!Program || programs.includes(Program));
const packageObserver = fs.realpathSync(PackageObserver ??
    path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const cleared = /^(MVDM_CAF_|MVDM_TEST_INITIAL_COMMAND$|MVDM_TEST_WINDOW_CLOSE_CONTROL$|MVDM_TEST_WINDOW_ATTACHED_KEYS$|PATH$)/i;
const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !cleared.test(key)));
Object.assign(env, { MVDM_CAF_THREE_PROBE: '1', MVDM_CAF_REAL_RECORDS: '1',
    MVDM_CAF_RELEASE_DELAY: '20', MVDM_CAF_DELAY_SECOND_ONLY: '1' });
env[close ? 'MVDM_TEST_WINDOW_CLOSE_CONTROL' : 'MVDM_TEST_WINDOW_ATTACHED_KEYS'] = '1';
const results = [];
try {
    // Reuse the parked image files only after retiring the preceding program.
    for (const name of Program ? [Program] : programs) {
        await withPhysicalRuntimeStage(PackageRoot, packageObserver, async (stage, binary) => {
            const raw = path.join(out, name + '.raw');
            const result = await runOwned(observer, ['80', '30', raw, '--s38-window-reentry'], {
                cwd: stage, env: { ...env, TEST_RUNTIME_ROOT: stage, MVDM_TEST_INITIAL_COMMAND: name,
                    PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') }, timeout: 120000,
                stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr')
            });
            const observed = fs.existsSync(raw) && fs.readFileSync(raw, 'utf8').includes(marker);
            results.push({ name, ...result, marker: observed });
        }, { retireOwnedUsers: true });
    }
} finally {
    writeJson(path.join(out, 'result.json'), { observerSha256: hashFile(observer), close, cases: results });
}
assert(results.length === (Program ? 1 : 2) && results.every(result => result.exit === 0 && result.marker),
    'Console source handoff failed; see ' + out);
console.log('PASS selected CUI input after repeated source entry');
