import { capturedTool, runOwned } from '../../support/fixture-process.mjs';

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
