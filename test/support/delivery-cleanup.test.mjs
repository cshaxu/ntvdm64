import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { cmake } from './cmake.mjs';
import { repo, hashFile, withEvidence, withScratchDirectory } from './fixture-process.mjs';
import { performanceRun } from '../integration/observation/performance-evidence.mjs';

test('standalone and nested test lifetimes, retry and final delivery cleanup', () =>
    withScratchDirectory('delivery-check', async cwd => {
        const slot = 'build/current/delivery-0';
        const at = name => path.join(cwd, slot, name);
        function write(name, value) {
            fs.mkdirSync(path.dirname(name), { recursive: true });
            fs.writeFileSync(name, value);
        }
        for (const file of ['build/DeliveryRoot.cmake', 'build/OutputPath.cmake', 'build/Test.cmake',
            'build/Clear-BuildOutput.mjs', 'audit/DeliveryEvidence.mjs']) {
            const relative = 'tools/' + file;
            write(path.join(cwd, relative), fs.readFileSync(path.join(repo, relative)));
        }
        const run = (level, nested = false, fail = false) => spawnSync(cmake,
            ['-DRUN=sample', '-DLEVEL=' + level, '-P', 'tools/build/Test.cmake'],
            { cwd, encoding: 'utf8', windowsHide: true, env: { ...process.env,
                NTVDM_DELIVERY_TEST_ROOT: nested ? slot : '', FAIL_FIXTURE: fail ? '1' : '' } });
        const fixture = `import fs from 'node:fs';
            const root = process.argv[process.argv.indexOf('--output-root') + 1];
            fs.mkdirSync(root, {recursive:true});
            fs.writeFileSync(root + '/checkpoint.json', '{"passed":true,"cases":[]}');
            if (process.env.FAIL_FIXTURE) process.exitCode = 7;`;
        write(path.join(cwd, 'test/support/unit/verify-audited-unit-checkpoint.mjs'), fixture);
        for (const fail of [false, true]) {
            const result = run('small', false, fail);
            assert.equal(result.status, fail ? 1 : 0, result.stderr);
            if (fail) assert.match(result.stderr, /Test failed \(7\)/);
            assert(!fs.existsSync(at('')));
        }
        write(at('run.txt'), 'sample');
        write(at('published.txt'), 'published');
        write(at('backup/0'), 'original');
        write(path.join(cwd, 'tools/audit/Invoke-ProductVerification.mjs'),
            fixture.replace('--output-root', '--log-root').replace('checkpoint.json', 'timings.json'));
        const failed = run('large', false, true);
        assert.match(failed.stderr, /Test failed \(7\)/);
        assert(!fs.existsSync(at('Full')));
        const large = run('large');
        assert.equal(large.status, 0, large.stderr);
        assert(!fs.existsSync(at('Full')));
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        const nested = run('small', true);
        assert.equal(nested.status, 0, nested.stderr);
        const report = at('Full/unit-tests/checkpoint.json');
        const finish = () => spawnSync(process.execPath,
            ['tools/audit/DeliveryEvidence.mjs', 'finish', slot, 'sample'], { cwd, windowsHide: true, encoding: 'utf8' });
        write(at('attempt-1/backup/0'), 'retry');
        write(at('level.txt'), 'small');
        write(at('passed.txt'), 'small ' + hashFile(report).toLowerCase());
        for (const name of ['times', 'built', 'addons']) write(at(name + '.txt'), 'record');
        assert.notEqual(finish().status, 0);
        write(at('synchronized.txt'), 'a'.repeat(40));
        fs.appendFileSync(report, ' ');
        assert.notEqual(finish().status, 0);
        assert(fs.existsSync(at('backup/0')));
        write(at('passed.txt'), 'small ' + hashFile(report).toLowerCase());
        write(at('unknown.txt'), 'preserve');
        assert.match(finish().stderr, /Unexpected delivery input/);
        assert(fs.existsSync(at('attempt-1/backup/0')));
        fs.unlinkSync(at('unknown.txt'));

        fs.linkSync(at('backup/0'), at('Full/alias'));
        try { assert.match(finish().stderr, /Hard link refused/); }
        finally { fs.unlinkSync(at('Full/alias')); }
        const done = finish();
        assert.equal(done.status, 0, done.stderr);
        assert(!fs.existsSync(at('')));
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
