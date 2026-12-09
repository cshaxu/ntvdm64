import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, repo, runOwned } from '../../support/fixture-process.mjs';

const { BuildRoot, LogPath } = fixtureOptions(['BuildRoot', 'LogPath']);
const buildRoot = path.join(repo, 'build');
const cache = new Set(['.ninja', '.ccache', '.tools']);

function within(root, target) {
    const relative = path.relative(root, target);
    return !!relative && !path.isAbsolute(relative) && relative.split(path.sep)
        .every(part => part !== '..' && !cache.has(part.toLowerCase()) && !/[ .:]$/.test(part));
}

function resolveOutput(root, destination) {
    const absolute = path.resolve(destination);
    assert(within(root, absolute), 'Output is outside its approved root: ' + destination);
    const existingRoot = fs.realpathSync(root);
    let ancestor = absolute;
    while (!fs.existsSync(ancestor)) ancestor = path.dirname(ancestor);
    const resolved = path.join(fs.realpathSync(ancestor), path.relative(ancestor, absolute));
    assert(within(existingRoot, resolved), 'Output resolves outside its approved root: ' + destination);
    return resolved;
}

const build = resolveOutput(buildRoot, BuildRoot);
const logRoot = [buildRoot, 'O:\\winnt\\Logs2', 'O:\\winnt\\logs'].find(root => within(root, path.resolve(LogPath)));
assert(logRoot, 'LogPath must use repository build or approved observation directory');
const log = resolveOutput(logRoot, LogPath);
const buildLog = path.join(build, 'build.log');
for (const output of [buildLog, log]) {
    const stat = fs.lstatSync(output, { throwIfNoEntry: false });
    assert(!stat || (stat.isFile() && stat.nlink === 1), 'Log must be a regular file: ' + output);
}
fs.mkdirSync(build, { recursive: true });
fs.mkdirSync(path.dirname(log), { recursive: true });
const built = await buildFixture(['x86', 'console-input-batch'], { stdout: buildLog, overwrite: true });
assert.equal(built.exit, 0, 'Batch fixture build failed; see ' + buildLog);
const result = await runOwned(path.join(repo, 'build/.ninja/fixtures-x86/console-input-batch.exe'), [],
    { stdout: log, overwrite: true });
assert.equal(result.exit, 0, 'Batch fixture failed; see ' + log);
process.stdout.write(fs.readFileSync(log));
