import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { scratchDirectory, buildOwnedPath, fixtureOptions, hashFile, repo, runOwned } from '../../../support/fixture-process.mjs';

const { Fixture, WorkRoot } = fixtureOptions(['Fixture'], ['WorkRoot']);
const fixture = fs.realpathSync(Fixture);
const work = scratchDirectory('pif', WorkRoot ? path.dirname(buildOwnedPath(path.join(WorkRoot, 'pif'))) : undefined);
const directories = [];
const logs = [];
const results = [];
let passed = false;
try {
    let cwd = work;
    for (let i = 0; i < 8; ++i) {
        cwd = path.join(cwd, 'longpath');
        directories.push(cwd);
    }
    fs.mkdirSync(cwd, { recursive: true });
    const hash = hashFile(fixture);
    for (const [name, cwd, args] of [['normal', work, []], ['long-directory', directories.at(-1), ['--expect-long-startdir']]]) {
        const stdout = path.join(work, name + '.stdout.txt'), stderr = path.join(work, name + '.stderr.txt');
        logs.push(stdout, stderr);
        const result = await runOwned(fixture, args, { cwd, stdout, stderr, timeout: 30000 });
        assert.equal(result.exit, 0, 'PIF caller fixture failed: ' + stdout);
        results.push({ name, exit: result.exit, witness: fs.readFileSync(stdout, 'utf8').trim() });
    }
    assert.equal(hashFile(fixture), hash);
    passed = true;
} finally {
    if (passed) {
        for (const dir of directories.reverse()) fs.rmdirSync(dir);
        for (const log of logs) fs.unlinkSync(log);
        fs.rmdirSync(work);
    } else console.error('PIF fixture evidence retained at ' + work);
}
console.log(JSON.stringify({ result: 'pass', cases: results, removed: true }));
