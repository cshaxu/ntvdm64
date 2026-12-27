import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, buildFixture, fixtureOptions, repo, runOwned } from '../../support/fixture-process.mjs';

const { BuildRoot, LogPath } = fixtureOptions(['BuildRoot', 'LogPath']);
const build = buildOwnedPath(BuildRoot);
fs.mkdirSync(build);
const log = buildOwnedPath(LogPath);
const buildLog = path.join(build, 'build.log');
for (const output of [buildLog, log]) {
    const stat = fs.lstatSync(output, { throwIfNoEntry: false });
    assert(!stat || (stat.isFile() && stat.nlink === 1), 'Log must be a regular file: ' + output);
}
const built = await buildFixture(['x86', 'console-input-batch'], { stdout: buildLog, overwrite: true });
assert.equal(built.exit, 0, 'Batch fixture build failed; see ' + buildLog);
const result = await runOwned(path.join(repo, 'build/.ninja/fixtures-x86/console-input-batch.exe'), [],
    { stdout: log, overwrite: true });
assert.equal(result.exit, 0, 'Batch fixture failed; see ' + log);
process.stdout.write(fs.readFileSync(log));
