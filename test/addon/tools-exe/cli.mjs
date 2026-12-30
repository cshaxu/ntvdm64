import assert from 'node:assert/strict';
import { capturedTool, hashFile, runOwned } from '../../support/fixture-process.mjs';
import { driverFor } from './files.mjs';

export const cliOptions = () => ({ ...capturedTool, env: { ...process.env } });

export function cli(remaining, limit, files) {
    const options = cliOptions();
    return async (file, args) => {
        if (files?.memory) {
            const {status, stdout, stderr} = files.spawnSync(file, args, {...options, timeout:remaining(limit)});
            return {exit:status, stdout:stdout.toString(), stderr:stderr.toString()};
        }
        const capture = {};
        const { exit } = await runOwned(file, args, { capture, env:options.env, timeout: remaining(limit) });
        return { exit, ...capture };
    };
}

// Integration uses the actual CLI on real files. Unit batches reset the
// parser as needed and exchange only byte vectors and changed outputs.
export async function cliCases(tool, vectors, remaining, limit = 10000, files) {
    const invoke = cli(remaining, limit, files);
    const batch = [];
    for (const item of vectors) {
        if (item.input && item.args[0] === 'list') files.fs.writeFileSync(item.args[1],item.input);
        if (files?.memory || (!files && !item.direct)) { batch.push(item); continue; }
        const start = performance.now();
        item.result = await invoke(tool, item.args);
        item.result.elapsedMs = performance.now() - start;
    }
    if (!batch.length) return hashFile(tool);
    const driver = driverFor(tool);
    const args = [String(limit), ...batch.flatMap(({args}) => [String(args.length), ...args])];
    const capture = {};
    if (files?.memory) {
        const result = files.spawnSync(tool, args, {...cliOptions(), timeout:remaining()}, true);
        assert.equal(result.status, 0, String(result.stderr));
        capture.stdout = result.stdout.toString();
        capture.stderr = result.stderr.toString();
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
    return hashFile(driver);
}
