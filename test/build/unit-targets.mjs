import assert from 'node:assert/strict';
import path from 'node:path';
import { cmdLine, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';

export function buildUnitTargets(architecture, graph, targets, prefix) {
    assert(['x86', 'x64'].includes(architecture));
    assert(['ctest', 'fixtures', 'worker', 'wow32'].includes(graph));
    assert(targets.length && targets.every(target => /^[a-zA-Z0-9_.-]+$/.test(target)));
    const script = path.join(repo, 'tools/test/build-unit-targets.cmd');
    const executable = process.env.ComSpec ?? 'cmd.exe';
    const args = ['/d', '/v:off', '/s', '/c', cmdLine(script, [architecture, graph, ...new Set(targets)])];
    return runOwned(executable, args, {
        stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 600000, windowsVerbatimArguments: true,
        onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable, args, cwd: repo})
    });
}
