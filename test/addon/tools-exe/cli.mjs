import path from 'node:path';
import assert from 'node:assert/strict';
import { capturedTool, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { driverFor, toolFiles, toolSession } from './files.mjs';

export const cliOptions = () => ({ ...capturedTool, env: { ...process.env } });

export function cli(remaining, limit, files) {
    const options = cliOptions();
    return async (file, args) => {
        if (files?.memory) {
            const vector = {args};
            await cliCases(file, [vector], remaining, limit, files);
            return vector.result;
        }
        const capture = {};
        const { exit } = await runOwned(file, args, { capture, env:options.env, timeout: remaining(limit) });
        return { exit, ...capture };
    };
}

// Reuse one built parser for the byte-only parts of a real-media test.
// Each new sample owns a fresh file table, independent of all earlier cases.
export async function withFileVectors(name, action) {
    const tool = path.join(repo, 'build/.ninja/addon', name, name + '.exe');
    const session = toolSession();
    function bind(file, bytes, limit) {
        const files = toolFiles(true, session);
        files.fs.writeFileSync(file, bytes);
        const invoke = cli(() => limit, limit, files);
        return {
            read: () => files.fs.readFileSync(file),
            run: args => invoke(tool, args.map(String))
        };
    }
    try { return await action(bind); }
    finally { await session.close(); }
}

// Physical transactions still invoke the release tool.
export async function cliCases(tool, vectors, remaining, limit = 10000, files) {
    const invoke = cli(remaining, limit, files);
    const batch = [];
    for (const item of vectors) {
        if (item.input && item.args[0] === 'list') files.fs.writeFileSync(item.args[1],item.input);
        if (files?.memory || (!files?.fs && !item.direct)) { batch.push(item); continue; }
        const start = performance.now();
        item.result = await invoke(tool, item.args);
        item.result.elapsedMs = performance.now() - start;
    }
    if (!batch.length) return hashFile(tool);
    const driver = driverFor(tool);
    const args = [path.parse(tool).name.toLowerCase(), String(limit), ...batch.flatMap(({args}) => [String(args.length), ...args])];
    const capture = {};
    if (files?.batch) {
        Object.assign(capture, await files.batch(tool, args, remaining()));
    } else {
        const {exit} = await runOwned(driver, args, {capture, timeout:remaining()});
        assert.equal(exit, 0, driver + '\n' + capture.stdout + capture.stderr);
    }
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
    return capture.driverSha256 ?? hashFile(driver);
}
