import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { cmake } from './cmake.mjs';
import { capturedTool, repo, hashFile, withEvidence, withScratchDirectory } from './fixture-process.mjs';
import { performanceRun } from '../integration/observation/performance-evidence.mjs';

test('standalone and nested test lifetimes, retry and final delivery cleanup', () =>
    withScratchDirectory('delivery-check', async cwd => {
        const slot = path.join(cwd, 'scratch/current/delivery-0').replaceAll(path.sep, '/');
        const at = name => path.join(slot, name);
        function write(name, value) {
            fs.mkdirSync(path.dirname(name), { recursive: true });
            fs.writeFileSync(name, value);
        }
        write(path.join(cwd, 'temp.ini'), fs.readFileSync(path.join(repo, 'temp.ini')));
        for (const file of ['build/DeliveryRoot.cmake', 'build/OutputPath.cmake', 'build/TempPolicy.cmake', 'build/TempPolicy.mjs', 'build/Test.cmake', 'build/LayerScope.cmake',
            'build/Clear-BuildOutput.mjs', 'audit/DeliveryEvidence.mjs']) {
            const relative = 'tools/' + file;
            write(path.join(cwd, relative), fs.readFileSync(path.join(repo, relative)));
        }
        const run = (level, nested = false, fail = false, only = '') => spawnSync(cmake,
            ['-DRUN=sample', '-DLEVEL=' + level, '-DGATES=' + only, '-P', 'tools/build/Test.cmake'],
            { cwd, encoding: 'utf8', ...capturedTool, env: { ...process.env,
                NTVDM_DELIVERY_TEST_ROOT: nested ? slot : '', TEST_LEVEL: level, FAIL_FIXTURE: fail ? '1' : '' } });
        const fixture = `import fs from 'node:fs';
            const root = process.argv[process.argv.indexOf('--output-root') + 1];
            fs.mkdirSync(root, {recursive:true});
            fs.writeFileSync(root + '/checkpoint.json', '{"passed":true,"cases":[]}');
            if (process.env.FAIL_FIXTURE) process.exitCode = 7;`;
        write(path.join(cwd, 'test/support/unit/verify-audited-unit-checkpoint.mjs'), fixture);
        const units = path.join(cwd, 'scratch/current/standalone-units');
        for (const fail of [false, true]) {
            const result = run('small', false, fail);
            assert.equal(result.status, fail ? 1 : 0, result.stderr);
            if (fail) assert.match(result.stderr, /Test failed \(7\)/);
            assert(!fs.existsSync(units));
            assert(!fs.existsSync(at('')));
        }
        write(at('run.txt'), 'pending');
        write(at('backup/0'), 'original');
        // A different run ID must not let a second suite bypass the shared budget.
        write(path.join(cwd, 'busy.cmake'), [
            'unset(ENV{NTVDM_DELIVERY_TEST_ROOT})',
            'file(LOCK "scratch/current/locks/integration-suite.lock" GUARD PROCESS TIMEOUT 0)',
            'execute_process(COMMAND "${CMAKE_COMMAND}" -DLEVEL=L0 -DRUN=other -P tools/build/Test.cmake',
            '  RESULT_VARIABLE status ERROR_VARIABLE message)',
            'if(status EQUAL 0 OR NOT message MATCHES "integration-suite")',
            '  message(FATAL_ERROR "Unexpected second suite: ${message}")',
            'endif()'
        ].join('\n'));
        const blocked = spawnSync(cmake, ['-P', 'busy.cmake'], {cwd, ...capturedTool, encoding: 'utf8'});
        assert.equal(blocked.status, 0, blocked.stderr);
        const independent = run('L0');
        assert.equal(independent.status, 0, independent.stderr);
        assert(!fs.existsSync(units));
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        assert.equal(fs.readFileSync(at('run.txt'), 'utf8'), 'pending');
        write(at('run.txt'), 'sample');
        write(at('published.txt'), 'published');
        write(path.join(cwd, 'tools/audit/Invoke-ProductVerification.mjs'), `
            import assert from 'node:assert/strict';
            const level = process.env.TEST_LEVEL, targeted = level === 'targeted' || level === 'L2';
            const value = key => process.argv[process.argv.indexOf(key) + 1];
            assert.equal(value('--level'), targeted ? 'large' : level);
            assert.equal(process.argv.includes('--only-gates'), targeted);
            if (targeted) assert.equal(value('--only-gates'), level === 'L2' ? 'L2' : 'rpc,host-contracts');
            assert.equal(process.argv.includes('--skip-unit-tests'), level === 'L2');
        ` + fixture.replace('--output-root', '--log-root').replace('checkpoint.json', 'timings.json'));
        const failed = run('large', false, true);
        assert.match(failed.stderr, /Test failed \(7\)/);
        assert(!fs.existsSync(at('Full')));
        for (const level of ['large', 'medium', 'targeted', 'L2']) {
            const result = run(level, false, false, level === 'targeted' ? 'rpc,host-contracts' : '');
            assert.equal(result.status, 0, result.stderr);
            assert(!fs.existsSync(at('Full')));
        }
        for (const level of ['small', 'medium', 'large', 'targeted'])
            assert.notEqual(run(level, true, false, 'rpc').status, 0);
        assert.notEqual(run('targeted').status, 0);
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        const nested = run('small', true);
        assert.equal(nested.status, 0, nested.stderr);
        const report = at('Full/unit-tests/checkpoint.json');
        // Exercise each refusal against the same tree, then run the real CLI for final cleanup.
        const finish = [path.join(cwd, 'tools/audit/DeliveryEvidence.mjs'), 'finish', slot, 'sample'];
        async function rejected(reason, pattern) {
            const saved = process.argv;
            try {
                process.argv = [process.execPath, ...finish];
                await assert.rejects(import(pathToFileURL(finish[0]).href + '?' + reason), pattern);
            } finally { process.argv = saved; }
        }
        write(at('attempt-1/backup/0'), 'retry');
        write(at('level.txt'), 'small');
        write(at('passed.txt'), 'small ' + hashFile(report).toLowerCase());
        for (const name of ['times', 'built', 'addons']) write(at(name + '.txt'), 'record');
        await rejected('unsynchronized', /ENOENT.*synchronized[.]txt/);
        write(at('synchronized.txt'), 'a'.repeat(40));
        fs.appendFileSync(report, ' ');
        await rejected('receipt', { code: 'ERR_ASSERTION', actual: fs.readFileSync(at('passed.txt'), 'utf8') });
        assert(fs.existsSync(at('backup/0')));
        write(at('passed.txt'), 'small ' + hashFile(report).toLowerCase());
        write(at('unknown.txt'), 'preserve');
        await rejected('unknown', /Unexpected delivery input/);
        assert(fs.existsSync(at('attempt-1/backup/0')));
        fs.unlinkSync(at('unknown.txt'));

        fs.linkSync(at('backup/0'), at('Full/alias'));
        try { await rejected('linked', /Hard link refused/); }
        finally { fs.unlinkSync(at('Full/alias')); }
        // This checkout-relative namesake is outside the configured workspace.
        const namesake = path.join(cwd, 'current/delivery-0/run.txt');
        write(namesake, 'unrelated');
        const done = spawnSync(process.execPath, finish, { cwd, ...capturedTool, encoding: 'utf8' });
        assert.equal(done.status, 0, done.stderr);
        assert(!fs.existsSync(at('')));
        assert.equal(fs.readFileSync(namesake, 'utf8'), 'unrelated');
    }));

test('performance scratch is isolated, released on failure and immediately reusable', async () => {
    let prior;
    await assert.rejects(performanceRun('wow-latency', 'BuildRoot', undefined, async dir => {
        prior = dir;
        await withScratchDirectory('wow-latency', async other => assert.notEqual(other, dir));
        fs.writeFileSync(path.join(dir, 'partial'), 'x');
        throw Error('probe timeout');
    }), /probe timeout/);
    assert(!fs.existsSync(prior));
    await performanceRun('wow-latency', 'BuildRoot', undefined, async dir => {
        assert.equal(dir, prior);
        fs.writeFileSync(path.join(dir, 'summary.json'), '[]');
    });
    assert(!fs.existsSync(prior));
});

test('only explicit outputs survive a probe for a downstream reader', () =>
    withScratchDirectory('evidence-check', async owner => {
        for (const dest of [undefined, path.join(owner, 'report')]) {
            const file = await withEvidence('probe-check', dest, root => {
                const report = path.join(root, 'result.json');
                fs.writeFileSync(report, '{}');
                return report;
            });
            assert.equal(fs.existsSync(file), Boolean(dest));
        }
    }));
