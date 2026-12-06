import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from './fixture-process.mjs';

const { NativeBuild, LogRoot, Observer } = fixtureOptions(['NativeBuild', 'LogRoot'], ['Observer']);
const build = fs.realpathSync(NativeBuild);
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const log = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const results = [];

async function run(name, args = [], { report, console = false } = {}) {
    const executable = path.join(build, name + '-test.exe');
    const observation = path.join(log, name + '.observation.txt');
    const result = await runOwned(console ? observer : executable,
        console ? [executable, build, observation, ...args, '--observation-timeout-ms', '20000'] : args, {
            stdout: path.join(log, name + '.stdout.txt'), stderr: path.join(log, name + '.stderr.txt'),
            env: console ? { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' } : process.env, timeout: 30000
        });
    assert.equal(result.exit, 0, name + ' failed; see ' + log);
    if (console) {
        const output = fs.readFileSync(observation, 'utf8').split(/\r?\n/);
        assert(output.includes('result=exited') && output.includes('exit=0x00000000'), 'Console fixture failed: ' + name);
    }
    if (report) assert(fs.existsSync(report), 'Fixture omitted report: ' + name);
    results.push({ case: name, exit: 0 });
}

for (const name of ['frontend-session-arguments', 'frontend-window-library', 'frontend-window-controller',
    'frontend-window-keyboard', 'frontend-window-mouse', 'console-pointer-contract', 'console-frontend', 'console-video']) {
    await run(name);
}
const handoff = path.join(log, 'text-handoff.txt');
await run('frontend-text-handoff', [handoff], { report: handoff, console: true });
for (const name of ['console-channel-lifetime', 'console-frame-failure']) {
    const report = path.join(log, name + '.txt');
    await run(name, ['--private-desktop-full', report], { report });
}
writeJson(path.join(log, 'results.json'), results);
console.log('PASS eleven AMD64 frontend fixtures');
