import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BaselineFixture, CandidateFixture, ObserverExecutable, BuildRoot, Rounds = '8' } =
    fixtureOptions(['BaselineFixture', 'CandidateFixture', 'ObserverExecutable', 'BuildRoot'], ['Rounds']);
assert(/^\d+$/.test(Rounds) && Number(Rounds) >= 1 && Number(Rounds) <= 32, 'Rounds must be from 1 to 32');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(ObserverExecutable);
const results = [];
try {
    for (const [version, input] of [['baseline', BaselineFixture], ['candidate', CandidateFixture]]) {
        const source = fs.realpathSync(input);
        const out = path.join(root, version);
        fs.mkdirSync(out);
        const file = name => path.join(out, name);
        const fixture = file('fixture.exe');
        const map = file('fixture.map');
        const conventionalMap = path.join(path.dirname(source), path.parse(source).name + '.map');
        const sourceMap = fs.existsSync(conventionalMap) ? conventionalMap : source + '.map';
        // The fixture derives its native child launch inputs from this basename.
        fs.copyFileSync(source, fixture, fs.constants.COPYFILE_EXCL);
        fs.copyFileSync(sourceMap, map, fs.constants.COPYFILE_EXCL);
        const names = [source, sourceMap, fixture, map, observer, fileURLToPath(import.meta.url),
            fileURLToPath(new URL('./wow_exception_observer.c', import.meta.url))];
        const inputs = names.map(name => ({ path: name, sha256: hashFile(name) }));
        fs.writeFileSync(file('inputs.csv'), ['"Algorithm","Hash","Path"', ...inputs.map(row =>
            '"SHA256","' + row.sha256 + '","' + row.path.replaceAll('"', '""') + '"'), ''].join('\n'));
        for (let round = 1; round <= Number(Rounds); round++) {
            const prefix = 'round-' + round;
            const log = file('debug-' + round + '.txt');
            const stderr = file(prefix + '.stderr.txt');
            const command = ['--exe', fixture, '--verify', log];
            const observed = await runOwned(observer, command, {
                cwd: out, stdout: file(prefix + '.stdout.txt'), stderr, timeout: 135000,
                onSpawn: pid => writeJson(file(prefix + '.process.json'), {
                    pid, start: new Date().toISOString(), image: observer, command, timeoutSeconds: 135
                })
            });
            fs.writeFileSync(file(prefix + '.observer-exit.txt'), String(observed.exit) + '\n');
            assert.equal(observed.exit, 0, 'Observer failed before a trustworthy fixture verdict');
            const events = fs.readFileSync(log, 'utf8');
            const pid = /^create pid=(\d+) image=.*[\\/]fixture\.exe\r?$/m.exec(events)?.[1];
            assert(pid, 'Missing exact fixture process identity');
            const exit = new RegExp('^exit pid=' + pid + ' code=([0-9a-fA-F]{8})\\r?$', 'm').exec(events)?.[1];
            assert(exit, 'No normal debugger-observed fixture process completion');
            const output = fs.readFileSync(stderr, 'utf8');
            const complete = exit === '00000000' && [
                'WOW_USER_TASK_LIFECYCLE errors=0 native_direct=5', 'WOW_NATIVE_RECEIVER_EXIT_RETURN held=0 ',
                'WOW_NATIVE_RECEIVER_EXIT_RETURN held=1 '
            ].every(marker => output.includes(marker));
            results.push({ version, round, processId: pid, fixtureExit: exit, complete,
                heapCorruption: events.toLowerCase().includes('code=c0000374') });
        }
        for (const input of inputs) assert.equal(hashFile(input.path), input.sha256, 'Sealed diagnostic input changed: ' + input.path);
    }
    writeJson(path.join(root, 'results.json'), results);
    fs.writeFileSync(path.join(root, 'limits.txt'), 'Native fixture under debugger. All expected workload markers are required.\n');
    assert(results.every(row => row.complete), 'Observed native fixture failure');
    fs.writeFileSync(path.join(root, 'exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(root, 'failure.txt'), error.stack + '\n');
    fs.writeFileSync(path.join(root, 'exit.txt'), '1\n');
    throw error;
}
