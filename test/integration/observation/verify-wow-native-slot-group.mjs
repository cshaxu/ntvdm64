import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { ProviderBuildRoot, WorkerBuildRoot, BuildRoot } = fixtureOptions(['ProviderBuildRoot', 'WorkerBuildRoot', 'BuildRoot']);
const provider = fs.realpathSync(ProviderBuildRoot);
const worker = fs.realpathSync(WorkerBuildRoot);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const file = name => path.join(root, name);
const entry = 'test/integration/observation/verify-wow-task-lifecycle.mjs';
const inputs = [
    'src/wow32-dll', 'src/non-mvdm', 'src/compat', 'src/mvdm-host/wow32', 'src/ntvdm-exe', 'src/lib-win32', 'src/lib', 'src/kvm',
    'test/integration/wow-class', 'test/support', 'test/mvdm-host', 'tools/build/wow32', 'tools/build/worker',
    'tools/build/SourceProjection.cmake', 'tools/build-fixtures.cmd', entry,
    'test/integration/observation/verify-wow-menus.mjs', 'test/integration/observation/verify-wow-task-host.mjs',
    'test/integration/observation/verify-wow-native-slot-group.mjs'
];

const gitFiles = flags => execFileSync('git.exe', ['-C', repo, 'ls-files', '-z', ...flags, '--', ...inputs],
    { encoding: 'utf8', timeout: 30000, maxBuffer: 16 * 1024 * 1024, windowsHide: true }).split('\0').filter(Boolean);
const inventory = files => files.map(file => ({ file, sha256: hashFile(file) }));
const csv = value => '"' + value.replaceAll('"', '""') + '"';
const writeHashes = (name, rows) => fs.writeFileSync(file(name), ['"Algorithm","Hash","Path"',
    ...rows.map(({file, sha256}) => '"SHA256",' + csv(sha256) + ',' + csv(file)), ''].join('\n'));

try {
    const deleted = new Set(gitFiles(['-d']));
    fs.writeFileSync(file('deleted-inputs.txt'), [...deleted].join('\n') + '\n');
    const paths = [...new Set(gitFiles(['-co', '--exclude-standard']))].sort().filter(name => !deleted.has(name));
    const sources = inventory(paths.map(name => path.join(repo, name)));
    const artifacts = inventory([path.join(provider, 'wow32.dll'), path.join(worker, 'ntvdm.exe')]);
    writeHashes('source-sha256.csv', sources);
    writeHashes('artifact-sha256.csv', artifacts);
    const rows = ['window-borrow', 'native-dispatch-gate', 'window-procedure', 'class-client', 'class-query', 'class-procedure',
        'class-lifetime', 'native-creation', 'standard-class', 'task-lifecycle', 'process-retirement', 'dialog-lifecycle',
        'native-send', 'native-nested', 'native-foreign', 'native-indirect'].map(name => [name, name]);
    rows.push(['creation-unwind', 'native-creation', '--creation-unwind', '1'],
        ['init-rollback', 'task-lifecycle', '--init-rollback', '1'], ['graph-negative', 'graph-snapshot']);
    const results = [];
    for (const [name, kind, ...flags] of rows) {
        const begin = performance.now();
        const args = [path.join(repo, entry), '--build-root', file(name), '--case', kind, ...flags];
        const result = await runOwned(process.execPath, args, {
            stdout: file(name + '.stdout.txt'), stderr: file(name + '.stderr.txt'), timeout: 900000,
            onSpawn: pid => writeJson(file(name + '.process.json'), {
                pid, start: new Date().toISOString(), command: [process.execPath, ...args], timeoutSeconds: 900
            })
        });
        fs.writeFileSync(file(name + '.exit.txt'), String(result.exit) + '\n');
        results.push({ name, exit: result.exit, elapsedSeconds: (performance.now() - begin) / 1000 });
        writeJson(file('results.json'), results);
        console.log(name + ' exit=' + result.exit);
    }
    for (const row of [...sources, ...artifacts]) assert.equal(hashFile(row.file), row.sha256, 'Frozen input changed: ' + row.file);
    const failed = results.filter(row => row.exit !== 0).length;
    writeJson(file('summary.json'), { cases: results.length, failed, scope: 'supplemental native/real CCPU fixture' });
    fs.writeFileSync(file('exit.txt'), String(failed) + '\n');
    process.exitCode = Number(failed !== 0);
} catch (error) {
    fs.writeFileSync(file('failure.txt'), error.stack + '\n');
    fs.writeFileSync(file('exit.txt'), '1\n');
    throw error;
}
