import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from './fixture-process.mjs';

const { NativeBuild, LogRoot } = fixtureOptions(['NativeBuild', 'LogRoot']);
const build = fs.realpathSync(NativeBuild);
const log = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const results = [];

async function run(name, args = [], report) {
    const executable = path.join(build, name + '-test.exe');
    const result = await runOwned(executable, args, {
        stdout: path.join(log, name + '.stdout.txt'), stderr: path.join(log, name + '.stderr.txt'),
        timeout: report ? 120000 : 30000
    });
    assert.equal(result.exit, 0, name + ' failed; see ' + log);
    if (report) assert(fs.existsSync(report), 'Fixture omitted report: ' + name);
    results.push({ case: name, exit: 0 });
}

for (const name of ['frontend-session-arguments', 'frontend-window-library', 'frontend-window-controller',
    'frontend-window-keyboard', 'frontend-window-mouse']) {
    await run(name);
}
const report = path.join(log, 'console-frame-failure.txt');
await run('console-frame-failure', ['--private-desktop-full', report], report);
writeJson(path.join(log, 'results.json'), results);
console.log('PASS AMD64 frontend controls and frame failure');
