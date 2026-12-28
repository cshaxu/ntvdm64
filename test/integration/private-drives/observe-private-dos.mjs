import { observerJob } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

export const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');

export function stageDos(packageRoot, testFiles, run, removeOnExit = false) {
    return withPhysicalRuntimeStage(packageRoot, observer, run, {
        testFiles, retireOwnedUsers: true, removeOnExit
    });
}

export async function observeDos(stage, binary, log, guest, { args: guestArgs = [], environment = {}, forceDos = true } = {}) {
    const report = path.join(log, 'observer.txt');
    const args = [path.join(binary, 'run16.exe'), stage, report, '--wait', ...(forceDos ? [path.join(binary, 'FORCEDOS.EXE')] : []),
        path.join(stage, 'tests', guest), ...guestArgs, '--observation-timeout-ms', '30000'];
    const result = await runOwned(observer, args, {
        stdout: path.join(log, 'observer.log'), stderr: path.join(log, 'observer.err'), timeout: 45000,
        env: { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...observerJob, ...environment }
    });
    writeJson(path.join(log, 'run.json'), { ...result, arguments: args });
    assert.equal(result.exit, 0, 'Version or volume observer failed: ' + report);
    assert.match(fs.readFileSync(report, 'utf8'), /^result=exited\r?$/m, 'DOS program did not return');
}
