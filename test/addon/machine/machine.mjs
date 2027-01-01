import assert from 'node:assert/strict';
import path from 'node:path';
import { buildEnvironment, repo, runOwned }
    from '../../support/fixture-process.mjs';

export const machineBuild = path.join(repo, 'build/.ninja/win95-machine-tests');
export const machine = path.join(machineBuild, 'win95-machine-tests.exe');

export async function buildMachine(archive, out, capture) {
    const env = await buildEnvironment('x64');
    const build = await runOwned(path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe'),
        ['-DFIXTURE_BUILD=' + machineBuild, '-DFIXTURE_TARGET=win95-machine-tests',
            '-DUNICORN_ARCHIVE=' + archive, '-P', path.join(repo, 'tools/build/BuildFixtureGraph.cmake')],
        { capture, env, stdout: path.join(out, 'build.txt'),
            stderr: path.join(out, 'build.stderr'), timeout: 180000 });
    assert.equal(build.exit, 0, 'Machine fixture build failed: ' + (capture ? out : path.join(out, 'build.txt')));
    return build;
}
