import { vectorInput } from '../vector-input.mjs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { capturedTool, hashFile, runOwned } from '../../support/fixture-process.mjs';

// All product commands in a group use the same environment. Snapshot it once
// instead of enumerating the native Windows environment for every spawn.
export const cliOptions = () => ({ ...capturedTool, env: { ...process.env } });

export function cli(remaining, limit) {
    const env = { ...process.env };
    return async (file, args) => {
        const capture = {};
        const { exit } = await runOwned(file, args, { capture, env, timeout: remaining(limit) });
        return { exit, ...capture };
    };
}

// Boundary vectors still launch the real EXE. The other vectors exercise
// its linked object with separate watchdogs inside the group deadline.
export async function cliCases(tool, vectors, remaining, limit = 10000) {
    const invoke = cli(remaining, limit);
    const batch = [];
    for (const item of vectors) {
        if (!item.direct) { batch.push(item); continue; }
        const start = performance.now();
        item.result = await invoke(tool, item.args);
        item.result.elapsedMs = performance.now() - start;
    }
    const driver = path.resolve(path.dirname(tool), '..', path.parse(tool).name + '-cases.exe');
    const capture = {};
    const inputs = batch.filter(row => row.input !== undefined).map(row => row.input);
    const stdin = inputs.length ? vectorInput(inputs) : undefined;
    const { exit } = await runOwned(driver, [String(limit), ...batch.flatMap(({args}) => [String(args.length), ...args])],
        { capture, stdin, timeout: remaining() });
    assert.equal(exit, 0, driver + '\n' + capture.stdout + capture.stderr);
    const parts = capture.stdout.split(/\t(\d+)\t(\d+)\t(\d+\.\d+)\r?\n/);
    assert.equal(parts.pop(), '');
    assert.equal(parts.length, 4 * batch.length);
    for (const [index, item] of batch.entries()) {
        const offset = 4 * index;
        assert.equal(Number(parts[offset + 1]), index);
        const elapsedMs = Number(parts[offset + 3]);
        assert(elapsedMs < limit, 'Addon CLI deadline: ' + item.args.join(' '));
        item.result = { stdout: parts[offset], stderr: capture.stderr, exit: Number(parts[offset + 2]), elapsedMs };
    }
    return hashFile(driver);
}
