import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { Observer, Harness, PackageRoot, LogRoot, Targets, Mode = 'SelfDelete', MonitorRpc, InheritPath = '0',
    Prefix = 'handoff', ProcessPackageRoot } = fixtureOptions(['Observer', 'PackageRoot', 'LogRoot'],
    ['Harness', 'Targets', 'Mode', 'MonitorRpc', 'InheritPath', 'Prefix', 'ProcessPackageRoot']);
assert(['SelfDelete', 'ExternalClose', 'NaturalExit', 'ManagedHandoff'].includes(Mode), 'Unknown CAF close mode');
assert(/^[01]$/.test(InheritPath) && /^[a-z0-9-]+$/.test(Prefix), 'Invalid PATH option or log prefix');
const direct = Mode === 'ManagedHandoff';
const targets = (Targets ?? (direct ? 'command' : 'cmd,command,ntmon')).split(',');
assert(targets.every(name => ['cmd', 'command', 'ntmon'].includes(name)) && new Set(targets).size === targets.length);
assert(!(direct || Mode === 'NaturalExit') || !targets.includes('ntmon'), 'Mode requires explicit cmd/command targets');
const observer = fs.realpathSync(Observer);
const harness = direct ? observer : fs.realpathSync(Harness ?? path.join(repo, 'build/.ninja/fixtures-x64/console-handoff-pty.exe'));
const peer = direct || Mode === 'ExternalClose' ? fs.realpathSync(MonitorRpc) : undefined;
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const baseEnv = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
    !/^MVDM_OBSERVER_/i.test(key) && !(!direct && InheritPath === '0' && /^PATH$/i.test(key))));
const results = [];
for (const target of targets) {
    const report = path.join(out, Prefix + '-' + target + '.txt');
    try {
        await withPhysicalRuntimeStage(ProcessPackageRoot ?? PackageRoot, observer, async (runtime, bin) => {
            // The guest COMMAND prompt renders its path in uppercase.
            const root = direct ? runtime : runtime.toUpperCase();
            const binary = direct ? bin : bin.toUpperCase();
            const launcher = path.join(binary, 'run16.exe');
            const env = { ...baseEnv, MVDM_OBSERVER_POST_EXIT_MS: direct ? '5000' : '1000',
                MVDM_OBSERVER_CAF_HOLD: '1', MVDM_OBSERVER_WINDOW_INPUT: '1', MVDM_OBSERVER_CAF_OWNED_CONSOLE: '1',
                MVDM_OBSERVER_CAF_OUTER_COMMAND: '"' + launcher + '" ' + target + '\r' };
            if (!direct) env.MVDM_OBSERVER_SELF_PACE = '1';
            if (Mode === 'SelfDelete') env.MVDM_OBSERVER_CAF_SELF_NTMON = '1';
            if (Mode === 'NaturalExit') env.MVDM_OBSERVER_CAF_EXIT_IN_WINDOW = '1';
            if (target === 'ntmon') env.MVDM_OBSERVER_CAF_DIRECT_NTMON = '1';
            if (peer) env.MVDM_OBSERVER_MANAGEMENT_CLOSE_TOOL = path.join(binary, path.basename(peer));
            if (!direct && InheritPath === '0') env.PATH = binary + ';' + path.join(process.env.SystemRoot, 'System32');
            saveRuntimeManifest(runtime, report + '.manifest.json');
            const system = path.join(process.env.SystemRoot, 'System32');
            const args = direct ? [path.join(system, 'cmd.exe') + ' /d /q /k', root, report,
                '--observation-timeout-ms', '30000'] : [observer, root, report, path.join(system, 'conhost.exe')];
            const result = await runOwned(harness, args, { env, timeout: direct ? 35000 : 60000,
                stdout: report + '.stdout', stderr: report + '.stderr' });
            assert.equal(result.exit, 0, 'CAF harness failed: ' + target);
            const caf = fs.readFileSync(report + '.caf.txt', 'utf8');
            if (Mode === 'NaturalExit') {
                assert.match(caf, /^caf-natural-exit-returned=1 input-mode=0x[0-9a-f]+ echo=1 cell=\d+,\d+ frontend-alive=1/m);
            } else {
                assert.match(caf, Mode === 'SelfDelete' ? /self-ntmon-confirmed=1/ : /^management-console-close-exit=0x00000000\r?$/m);
                assert.match(caf, /^management-close-complete=1\b/m);
                assert.match(caf, direct ? /^echo-before-enter=1 echo-after-enter=[01]/m : /^echo-before-enter=1/m);
                if (direct) {
                    assert.match(caf, /^caf-visible-window=1\b/m);
                    assert.match(fs.readFileSync(report, 'utf8'), /^result=exited\r?$/m);
                } else assert.match(caf, /active-echo-before-enter=1/);
            }
            results.push({ target, ...result, passed: true });
        }, { freshPackageIdentity: true, ...(peer ? { testFiles: [peer], bindTestIdentity: true, replaceTestFiles: true } : {}),
            retireOwnedUsers: true });
        console.log('PASS CAF ' + Mode + ' ' + target);
    } catch (error) {
        results.push({ target, passed: false, error: error.message });
    }
    writeJson(path.join(out, 'result.json'), { mode: Mode, harnessSha256: hashFile(harness),
        observerSha256: hashFile(observer), results });
}
assert(results.every(result => result.passed), 'CAF handoff failed; see ' + out);
