// @tool-integration transaction
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { cmake } from './cmake.mjs';
import { capturedTool, repo, hashFile, withEvidence, withScratchDirectory } from './fixture-process.mjs';
import { testMedia } from './test-media.mjs';
import { performanceRun } from '../integration/observation/performance-evidence.mjs';

test('standalone and nested test lifetimes, retry and final delivery cleanup', () =>
    withScratchDirectory('delivery-check', async cwd => {
        const slot = path.join(cwd, 'scratch/current/delivery-0').replaceAll(path.sep, '/');
        const at = name => path.join(slot, name);
        function write(name, value) {
            fs.mkdirSync(path.dirname(name), { recursive: true });
            fs.writeFileSync(name, value);
        }
        for (const dir of ['tools/build', 'tools/audit']) fs.mkdirSync(path.join(cwd, dir), { recursive: true });
        for (const file of ['test.ini', 'tools/build/DeliveryRoot.cmake', 'tools/build/OutputPath.cmake',
            'tools/build/TempPolicy.cmake', 'tools/build/TempPolicy.mjs', 'tools/build/Test.cmake',
            'tools/build/DeliveryRetry.cmake', 'tools/build/DeliveryPackage.cmake', 'tools/build/TestSelection.cmake',
            'tools/build/Clear-BuildOutput.mjs', 'tools/audit/DeliveryEvidence.mjs',
            'tools/audit/DeliveryTiming.mjs'])
            fs.copyFileSync(path.join(repo, file), path.join(cwd, file));
        const run = (level, nested = false, fail = false, only = '', id = 'sample') => spawnSync(cmake,
            ['-DRUN=' + id, '-DLEVEL=' + level, '-DGATES=' + only,
                ...(level === 'L0' ? ['-DENTRY_CLOCK=' + new Date().toTimeString().slice(0,8) + '.00'] : []),
                '-P', only ? 'selection.cmake' : 'tools/build/Test.cmake'],
            { cwd, encoding: 'utf8', ...capturedTool, env: { ...process.env,
                NTVDM_DELIVERY_TEST_ROOT: nested ? slot : '', TEST_LEVEL: level, FAIL_FIXTURE: fail ? '1' : '' } });
        const fixture = `import fs from 'node:fs';
            const root = process.argv[process.argv.indexOf('--output-root') + 1];
            const data = JSON.stringify({passed:true, cases:[],
                ...(process.env.TEST_LEVEL === 'L0' && {queueReadyMs: Date.now() - 1, elapsedMs: 1})});
            if (process.argv.includes('--log-root') || process.env.NTVDM_DELIVERY_TEST_ROOT || process.env.FAIL_FIXTURE) {
                fs.mkdirSync(root, {recursive:true});
                fs.writeFileSync(root + '/checkpoint.json', data);
            } else console.log('unit-summary', data);
            if (process.env.FAIL_FIXTURE) process.exitCode = 7;`;
        // A nested L0 and a standalone L0 own different output locks but share the suite lock.
        write(path.join(cwd, 'test/support/unit/verify-audited-unit-checkpoint.mjs'), fixture + `
            import assert from 'node:assert/strict';
            import { spawnSync } from 'node:child_process';
            if (process.env.NTVDM_DELIVERY_TEST_ROOT) {
                const blocked = spawnSync(${JSON.stringify(cmake)},
                    ['-DLEVEL=L0', '-DRUN=other', '-P', 'tools/build/Test.cmake'],
                    { encoding: 'utf8', windowsHide: true, env: { ...process.env, NTVDM_DELIVERY_TEST_ROOT: '' } });
                assert.equal(blocked.status, 1, blocked.stderr);
                assert.match(blocked.stderr, /integration-suite/);
            }`);
        const units = path.join(cwd, 'scratch/current/standalone-units');
        const rejectedSmall = run('small', false, true);
        assert.equal(rejectedSmall.status, 1, rejectedSmall.stderr);
        assert.match(rejectedSmall.stderr, /Test failed \(7\)/);
        assert(!fs.existsSync(units));
        assert(!fs.existsSync(at('')));
        // L0 normalizes to small. Exercise successful standalone teardown
        // with another delivery pending and prove it did not allocate a slot.
        write(at('run.txt'), 'pending');
        write(at('backup/0'), 'original');
        const independent = run('L0');
        assert.equal(independent.status, 0, independent.stderr);
        assert.match(independent.stdout, /"selection":"small"/);
        assert.match(independent.stdout, /"measured":\{"base":\d+,"L0":1,"overhead":\d+,"complete":\d+\}/);
        assert(!fs.existsSync(units));
        assert.deepEqual(fs.readdirSync(path.dirname(slot)).filter(name => name.startsWith('delivery-')), ['delivery-0']);
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        assert.equal(fs.readFileSync(at('run.txt'), 'utf8'), 'pending');
        write(at('run.txt'), 'sample');
        write(at('published.txt'), 'published');
        write(path.join(cwd, 'tools/audit/Invoke-ProductVerification.mjs'), `
            import assert from 'node:assert/strict';
            const targeted = process.env.TEST_LEVEL === 'L2';
            const value = key => process.argv[process.argv.indexOf(key) + 1];
            assert.equal(value('--level'), 'large');
            assert.equal(process.argv.includes('--only-gates'), targeted);
            if (targeted) assert.equal(value('--only-gates'), 'L2');
            if (value('--runtime-root').endsWith('/winnt')) {
                const bin = value('--runtime-root') + '/system32/';
                assert(fs.existsSync(bin + 'COMMAND.COM'));
                assert.equal(value('--build-cache'), 'assets/release');
                const images = JSON.parse(fs.readFileSync('assets/release/product-system32-manifest.json'));
                assert.equal(images.length, 13);
                for (const {Name} of images)
                    assert.deepEqual(fs.readFileSync('assets/release/'+Name), fs.readFileSync(bin+Name));
                assert(!fs.existsSync(value('--runtime-root')+'/../cache'));
                assert.deepEqual(fs.readFileSync(value('--native-launcher')), fs.readFileSync(bin + 'run16.exe'));
            }
            assert.equal(process.argv.includes('--skip-unit-tests'), targeted);
        ` + fixture.replace('--output-root', '--log-root').replace('checkpoint.json', 'timings.json'));
        // Check the actual batch once. The independent release below only
        // needs distinct bytes per image to detect a swapped or missing copy.
        const runtime = testMedia('WINNT');
        const release = name => path.join(cwd, 'assets/release', name);
        const images = JSON.parse(fs.readFileSync(path.join(runtime, 'product-system32-manifest.json')));
        for (const row of images) {
            assert.equal(path.basename(row.Name), row.Name);
            write(release(row.Name), row.Name);
            row.Sha256 = hashFile(release(row.Name));
        }
        for (const file of ['release-manifest.json', 'product-system32-manifest.json'])
            write(release(file), JSON.stringify(images));
        write(release('nthook32-LICENSE.txt'), 'license');
        function addon(file) {
            write(release(file), file);
            return [{file, sha256: hashFile(release(file))}];
        }
        write(release('addon-manifest.json'), JSON.stringify({drivers: addon('test.sys'), utilities: addon('tool.exe')}));
        write(path.join(cwd, 'WINNT/system32/COMMAND.COM'), 'command');
        write(path.join(cwd, 'selection.cmake'), `
            cmake_minimum_required(VERSION 4.4.1)
            file(ARCHIVE_CREATE OUTPUT assets/WINNT.zip PATHS WINNT FORMAT zip)
            function(check_retry)
              include("tools/build/DeliveryRetry.cmake")
              set(original "head\\nlayer=all\\nsrc/main.c abc\\ntest/a.c abc")
              function(check state expected)
                delivery_delta("\${original}" "\${state}" actual)
                if(NOT actual STREQUAL expected)
                  message(FATAL_ERROR "Expected \${expected}, got \${actual}")
                endif()
              endfunction()
              check("head\\nlayer=all\\nsrc/main.c abc" tests)
              check("\${original}\\ntest/b.c abc" tests)
              check("\${original}\\ntools/build/worker/units.cmake abc" graph)
              check("\${original}\\nsrc/new.c abc" product)
              check("\${original}\\nunknown abc" product)
              check("other\\nlayer=all\\nsrc/main.c abc" product)
              check("head\\nlayer=F\\nsrc/main.c abc" product)
              check("head\\nlayer=all\\nsrc/main.c def" product)
              set(NTVDM_WORK .)
              set(out slot)
              set(LEVEL small)
              set(report slot/Full/unit-tests/checkpoint.json)
              file(MAKE_DIRECTORY current/locks slot/Full/unit-tests slot/backup)
              file(WRITE slot/inputs.txt "\${original}")
              file(WRITE slot/published.txt "live")
              file(WRITE slot/backup/index.txt "original")
              file(WRITE slot/level.txt "small")
              file(WRITE "\${report}" "old")
              file(SHA256 "\${report}" digest)
              file(WRITE slot/passed.txt "small \${digest}")
              refresh_tests("changed")
            endfunction()
            check_retry()
            include(tools/build/TestSelection.cmake)
            select_test_gates(medium "" "")
            if(selection_error OR NOT selection STREQUAL "--level;medium")
              message(FATAL_ERROR "Unexpected medium selection")
            endif()
            select_test_gates(targeted "dos-shell,win16-desktop" "")
            if(selection_error OR NOT selection STREQUAL "--level;large;--only-gates;dos-shell,win16-desktop;--skip-unit-tests;1")
              message(FATAL_ERROR "Unexpected named gate selection")
            endif()
            foreach(names IN ITEMS "L0,L3" "dos-shell,unit-tests")
              select_test_gates(targeted "\${names}" "")
              if(selection_error OR NOT selection STREQUAL "--level;large;--only-gates;\${names}")
                message(FATAL_ERROR "Explicit unit selection lost")
              endif()
            endforeach()
            foreach(level IN ITEMS small medium large)
              select_test_gates("\${level}" dos-shell "$ENV{NTVDM_DELIVERY_TEST_ROOT}")
              if(NOT selection_error STREQUAL "Only standalone targeted checks accept a gate list")
                message(FATAL_ERROR "Unexpected gate list acceptance for \${level}")
              endif()
            endforeach()
            select_test_gates(targeted "" "")
            if(NOT selection_error STREQUAL "Targeted checks require an explicit standalone gate list")
              message(FATAL_ERROR "Unexpected empty gate list acceptance")
            endif()
            include(tools/build/Test.cmake)`);
        const refused = run('targeted', true, false, 'dos-shell');
        assert.equal(refused.status, 1, refused.stderr);
        assert.match(refused.stderr.replace(/\s+/g, ' '), /Targeted checks require an explicit standalone gate list/);
        const read = p => fs.readFileSync(path.join(cwd, 'slot', p), 'utf8');
        assert.equal(read('published.txt'), 'live');
        assert.equal(read('backup/index.txt'), 'original');
        assert.equal(read('inputs.txt'), 'changed');
        assert.equal(read('attempt-1/Full/unit-tests/checkpoint.json'), 'old');
        assert.match(read('attempt-1/passed.txt'), /^small [a-f0-9]{64}$/);
        for (const p of ['passed.txt', 'Full', 'level.txt']) assert(!fs.existsSync(path.join(cwd, 'slot', p)));
        write(path.join(cwd, 'tools/build/guest-media.json'),
            JSON.stringify({archive_sha256: hashFile(path.join(cwd, 'assets/WINNT.zip'))}));
        // Exercise both the standalone release and L2 alias with one suite.
        // The published delivery below still takes the full large selection.
        const standalone = run('L2', false, false, '', '');
        assert.equal(standalone.status, 0, standalone.stderr);
        assert(!fs.existsSync(path.join(path.dirname(slot), 'standalone-tests')));
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        const failed = run('large', false, true);
        assert.match(failed.stderr, /Test failed \(7\)/);
        assert(!fs.existsSync(at('Full')));
        // Each invocation loads the real evidence entry with fresh arguments
        // in this contract's private worker. No child or mock suite is needed
        // to review an existing receipt.
        const entry = path.join(cwd, 'tools/audit/DeliveryEvidence.mjs');
        async function review(reason, action = 'finish', ...args) {
            const saved = process.argv;
            try {
                process.argv = [process.execPath, entry, action, slot, 'sample', ...args];
                await import(pathToFileURL(entry).href + '?' + reason);
            } finally { process.argv = saved; }
        }
        const rejected = (reason, pattern) => assert.rejects(review(reason), pattern);
        write(at('Full/timings.json'), '{"passed":true,"cases":[]}');
        await review('targeted', 'standalone', 'targeted', '0');
        assert(!fs.existsSync(at('Full')));
        assert.equal(fs.readFileSync(at('backup/0'), 'utf8'), 'original');
        const nested = run('small', true);
        assert.equal(nested.status, 0, nested.stderr);
        const report = at('Full/unit-tests/checkpoint.json');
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
        const { prepareBuildCleanup } = await import(pathToFileURL(path.join(cwd, 'tools/build/Clear-BuildOutput.mjs')));
        const backup = at('backup/0');
        const frozen = file => fs.utimesSync(file, 1700000000, 1700000000);
        const prepare = () => prepareBuildCleanup({
            target: ['current/delivery-0'], tasksExited: true, apply: true,
            ownershipManifest(rows) {
                const summary = rows.pop();
                return {
                    targets: [{path: summary.Path, inventorySha256: summary.InventorySha256, owner: slot, reason: 'test'}],
                    reviewedFiles: rows.map(row => ({path: row.Path, sha256: row.Sha256, reason: 'test'}))
                };
            }
        });
        frozen(backup);
        await assert.rejects(prepare()(true, () => { throw Error('quota refused'); }), /quota refused/);
        assert.equal(fs.readFileSync(backup, 'utf8'), 'original');
        const empty = at('backup/empty.stdout');
        write(empty, '');
        const beforeGrowth = prepare();
        write(empty, 'new diagnostic');
        await assert.rejects(async () => beforeGrowth(true), /Target changed during preflight/);
        assert.equal(fs.readFileSync(empty, 'utf8'), 'new diagnostic');
        fs.unlinkSync(empty);
        const beforeRewrite = prepare();
        write(backup, 'replaced');
        frozen(backup);
        assert.throws(beforeRewrite, /Target changed during preflight/);
        await assert.rejects(async () => beforeRewrite(true), /Target changed during preflight/);
        assert.equal(fs.readFileSync(backup, 'utf8'), 'replaced');
        write(backup, 'original');
        frozen(at('backup'));
        const beforeAddition = prepare();
        write(at('backup/new'), 'unexpected');
        frozen(at('backup'));
        assert.throws(beforeAddition, /Target changed during preflight/);
        assert.equal(fs.readFileSync(report, 'utf8').trim(), '{"passed":true,"cases":[]}');
        fs.unlinkSync(at('backup/new'));
        // This checkout-relative namesake is outside the configured workspace.
        const namesake = path.join(cwd, 'current/delivery-0/run.txt');
        write(namesake, 'unrelated');
        await review('done');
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
