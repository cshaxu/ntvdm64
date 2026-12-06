import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, runOwned } from '../../observation/fixture-process.mjs';

export async function withShortSetupStage(run) {
    const scratch = fs.realpathSync('O:/tmp');
    const stage = fs.mkdtempSync(path.join(scratch, 'p'));
    try {
        return await run(stage);
    } finally {
        assert.equal(path.dirname(fs.realpathSync(stage)).toLowerCase(), scratch.toLowerCase(), 'Stage outside O:/tmp');
        fs.rmSync(stage, { recursive: true });
    }
}

export function runSetupCommand(setup, args, { out, name, cwd, env, stdin }) {
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(setup, args)], {
        cwd, env, stdin, timeout: 30000, windowsVerbatimArguments: true,
        stdout: path.join(out, name + '.log'), stderr: path.join(out, name + '.err')
    });
}
