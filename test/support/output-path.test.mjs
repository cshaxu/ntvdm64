// @tool-integration isolated: replaces node:fs methods
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { cmake } from './cmake.mjs';
import { execFileSync, spawn, spawnSync } from 'node:child_process';
import { once } from 'node:events';
import { checkedPath, claim, scratchDirectory, shortScratch, retireInterruptedSlots, identity } from './output-path.mjs';
import { capturedTool, repo, runOwned, withScratchDirectory } from './fixture-process.mjs';
import { freshGuestProbePath, guestWindowsPath, removeGuestProbeCopy } from '../integration/prepare-guest-probe-copy.mjs';
import { stagePackage, resetPackage, parkPackage } from '../integration/observation/stage-package.mjs';

test('interrupted scratch recovery respects both batch identity and live owners', () => {
    const id = 'recovery-' + process.pid;
    const dir = path.join(shortScratch, 'current', id);
    const lease = claim(dir, 'scratch');
    assert(lease && !lease.previous && !fs.existsSync(dir));
    fs.mkdirSync(dir);
    lease.save({id:identity(dir), attemptId:id});
    try {
        retireInterruptedSlots(id);
        assert(fs.existsSync(dir));
    } finally {
        lease.release(true);
    }
    retireInterruptedSlots(id + '-other');
    assert(fs.existsSync(dir));
    retireInterruptedSlots(id);
    assert(!fs.existsSync(dir));
});

test('expired suite kills a blocked leader and its owned descendant', () => {
    const child = [
        "const {spawn}=require('node:child_process')",
        "const peer=spawn(process.execPath,['-e','setInterval(()=>{},1000)'],{stdio:'ignore',windowsHide:true})",
        "require('node:fs').writeSync(1,String(peer.pid))",
        "import('./tools/audit/SuiteDeadline.mjs').then(m=>{m.startWatch();Atomics.wait(new Int32Array(new SharedArrayBuffer(4)),0,0)})"
    ].join(';');
    const clock = new Date(Date.now() - 5000).toTimeString().slice(0,8) + '.00';
    const result = spawnSync(path.join(repo,'build/.ninja/fixtures-x64/suite-desktop.exe'),
        [process.execPath,'-e',child], {cwd:repo, timeout:3000, windowsHide:true, encoding:'utf8',
            env:{...process.env, NTVDM_TRACE_ENTRY:undefined, NTVDM_TEST_CLOCK:clock, NTVDM_TEST_PROFILE:'hot'}});
    assert.ifError(result.error);
    assert.match(result.stderr,/Hard timeout: base/);
    assert.notEqual(result.status,0);
    assert.match(result.stdout,/^[1-9]\d*$/);
    assert.throws(()=>process.kill(Number(result.stdout),0), {code:'ESRCH'});
});

test('suite desktop catches transient writes', () => {
    execFileSync(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'),
        ['--check-files'], {windowsHide:true});
});

test('test.ini rejects missing, redirected and over-budget outputs before creating scratch', () =>
    withScratchDirectory('quota-check', async root => {
        const cwd = path.join(root, 'checkout');
        const tools = path.join(cwd, 'tools/build');
        fs.mkdirSync(tools, { recursive: true });
        for (const file of ['OutputPath.cmake', 'TempPolicy.cmake', 'TempPolicy.mjs'])
            fs.copyFileSync(path.join(repo, 'tools/build', file), path.join(tools, file));
        const scratch = path.join(cwd, 'scratch/current');
        const ini = path.join(cwd, 'test.ini');
        const profiles = fs.readFileSync(path.join(repo, 'test.ini'), 'utf8').replaceAll('\r\n','\n').split('\n\n').slice(1).join('\n\n');
        const check = (...options) => spawnSync(cmake, [...options, '-P', 'tools/build/OutputPath.cmake'], {
            cwd, ...capturedTool, encoding: 'utf8', env: { ...process.env, TMP: scratch }
        });
        assert.match(check().stderr, /Missing or linked test.ini/);
        fs.writeFileSync(ini, '[temp]\nPath=' + shortScratch + '/../bad\nMaxMB=1\n\n' + profiles);
        const invalid = check();
        assert.equal(invalid.status, 1, invalid.stderr);
        assert.match(invalid.stderr, /Bad test.ini Path/);
        const other = path.join(root, 'alternate (1)+', 'nested');
        const setRoot = root => fs.writeFileSync(ini, '[temp]\nPath=' + root + '\nMaxMB=1\n\n' + profiles);
        setRoot(other);
        const valid = fs.readFileSync(ini, 'utf8');
        fs.writeFileSync(ini, valid.replace(/L5=\d+/, 'L5=0'));
        assert.match(check().stderr, /Bad test.ini/);
        const module = pathToFileURL(path.join(tools, 'TempPolicy.mjs'));
        await assert.rejects(import(module + '?invalid'), /Invalid test.ini/);
        fs.writeFileSync(ini, valid.replace(/L5=\d+/, 'L5=123'));
        const result = check();
        assert.equal(result.status, 0, result.stderr);
        assert(result.stdout.replaceAll('/', '\\').trim().endsWith(other));
        const { workRoot, budgets } = await import(module);
        assert.equal(budgets.cold.L5, 123000);
        assert.equal(workRoot, other);
        setRoot(shortScratch);
        const protectedRoots = ['Fixtures', '.Tools', '.NINJA', '.ccache'];
        for (const name of protectedRoots)
            assert.throws(() => checkedPath(path.join(shortScratch, name, 'probe')), /Read-only build inputs|Protected inputs/);
        const batch = spawnSync(cmake, ['-Dprotected=' + protectedRoots.join(';'),
            '-P', path.join(repo, 'test/support/output-rejections.cmake')], { cwd, ...capturedTool, encoding: 'utf8' });
        assert.equal(batch.status, 1, batch.stderr);
        assert.match(batch.stderr, /Non-cache build entry/);
        fs.unlinkSync(path.join(cwd, 'build/stray.log'));
        assert.match(check('-DRECEIPT=' + path.join(shortScratch, protectedRoots[0], 'probe')).stderr,
            /Protected input root/);
        fs.mkdirSync(path.join(cwd, 'scratch/nested'), { recursive: true });
        fs.writeFileSync(path.join(cwd, 'scratch/a'), Buffer.alloc(500000));
        fs.writeFileSync(path.join(cwd, 'scratch/nested/b'), Buffer.alloc(500001));
        assert.match(check().stderr.replace(/\s+/g, ' '), /1000001 bytes, over 1 MB/);
        assert(!fs.existsSync(scratch));
    }));

test('output scope rejects escape, cache pollution, junctions and hard links before writing', async () => {
    const root = scratchDirectory('path-check');
    try {
        const sentinel = path.join(root, 'keep.txt');
        const link = path.join(root, 'link');
        const alias = path.join(root, 'alias');
        fs.writeFileSync(sentinel, 'keep');
        fs.linkSync(sentinel, link);
        await assert.rejects(runOwned(process.execPath, ['--version'], { stdout: link, overwrite: true }), /Linked/);
        assert.equal(fs.readFileSync(sentinel, 'utf8'), 'keep');
        fs.symlinkSync(root, alias, 'junction');
        assert.throws(() => scratchDirectory('bad', alias), /Linked/);
        fs.unlinkSync(alias);
        assert.throws(() => scratchDirectory('keep', root + '/missing/../../../../src'));
        fs.mkdirSync(path.join(root, 'unowned'));
        assert.throws(() => scratchDirectory('unowned', root), /Unowned/);
        assert(!fs.existsSync(path.join(root, 'unowned1')));
    } finally { fs.rmSync(root, { recursive: true }); }
});

test('a live lock excludes case aliases until release even before the first receipt', () => {
    const root = scratchDirectory('claim-check'), dir = path.join(root, 'slot');
    const lease = claim(dir, 'guest');
    try { assert.equal(claim(dir.toUpperCase(), 'guest'), null); }
    finally { lease.release(); fs.rmdirSync(root); }
});

test('early Windows installs use fixed names, decimal concurrency and immediate reuse', () => {
    const task = scratchDirectory('early-windows-check');
    try {
        for (const version of ['101', '203', '30', '31']) {
            const base = path.resolve(shortScratch, 'w' + version);
            const slots = [];
            try {
                for (let i = 0; i <= (version === '101' ? 10 : 1); i++) {
                    const dir = freshGuestProbePath(version);
                    slots.push(dir);
                    assert(dir.startsWith(base) && /^(?:[1-9]\d*)?$/.test(dir.slice(base.length)));
                    assert.equal(new Set(slots).size, slots.length);
                }
                const [first] = slots;
                removeGuestProbeCopy(first, task);
                slots[0] = freshGuestProbePath(version);
                assert(Number(slots[0].slice(base.length)) <= Number(first.slice(base.length)));
            } finally {
                for (const dir of slots) removeGuestProbeCopy(dir, task);
            }
        }
    } finally { fs.rmSync(task, {recursive: true}); }
});

test('setup and scratch reclaim a killed owner', async () => {
    const task = scratchDirectory('owner-check');
    const setup = new URL('../integration/prepare-guest-probe-copy.mjs', import.meta.url);
    const paths = new URL('./output-path.mjs', import.meta.url);
    const marker = path.join(shortScratch, 'Owner' + process.pid);
    // One abrupt exit releases both reservations and the incomplete receipts.
    const child = spawn(process.execPath, ['--input-type=module', '-e', `
        import {freshGuestProbePath,createGuestInstall} from '${setup}';
        import {scratchDirectory,claim} from '${paths}';
        import fs from 'node:fs';
        import assert from 'node:assert/strict';
        const setupDir=freshGuestProbePath('203');
        createGuestInstall(setupDir,process.argv[1]);
        const dir=scratchDirectory('work',process.argv[1]);
        fs.writeFileSync(dir+'/stale','x');
        claim(dir+'.empty','scratch');
        const lease=claim(dir+'.partial','scratch');
        lease.save({id:'original'});
        fs.renameSync=()=>{throw Error('interrupt')};
        assert.throws(()=>lease.save({id:'partial'}),/interrupt/);
        process.on('message',()=>{});
        process.send({setupDir,dir});
    `, task, path.join(marker, 'in-use.exe')], { windowsHide: true, stdio: ['ignore', 'ignore', 'inherit', 'ipc'] });
    const exit = once(child, 'exit');
    let second, recovered;
    try {
        const [{setupDir,dir}] = await Promise.race([once(child, 'message'), exit.then(() => { throw Error('Early owner exit'); })]);
        const users = execFileSync(path.join(process.env.SystemRoot, 'System32/cscript.exe'),
            ['//NoLogo', path.join(repo, 'test/integration/observation/find-guest-copy-users.js'),
                marker.toUpperCase(), String(process.pid), String(process.ppid)], capturedTool);
        assert(String(users).includes('PID=' + child.pid + ' '));
        second = freshGuestProbePath('203');
        assert.notEqual(second, setupDir);
        assert.notEqual(scratchDirectory('work', task), dir);
        assert(fs.existsSync(path.join(dir, 'stale')));
        assert.equal(claim(dir + '.empty', 'scratch'), null);
        child.kill();
        await exit;
        claim(dir + '.empty', 'scratch').release();
        const partial = claim(dir + '.partial', 'scratch');
        assert.equal(partial.previous.id, 'original');
        partial.release();
        assert.throws(() => claim(dir, 'guest'), /Unknown slot ownership/);
        recovered = freshGuestProbePath('203');
        assert.equal(recovered, setupDir);
        assert(!fs.existsSync(setupDir));
        assert.equal(scratchDirectory('work', task), dir);
        assert.deepEqual(fs.readdirSync(dir), []);
    } finally {
        if (child.exitCode === null && child.signalCode === null) child.kill();
        await exit;
        for (const dir of [second, recovered]) if (dir) removeGuestProbeCopy(dir, task);
        fs.rmSync(task, {recursive: true});
    }
});

test('Win95, Win98 and Me reserve independent C: roots and preserve DOS paths', () => {
    const task = scratchDirectory('mapped-drive-check');
    try {
        for (const [version, name] of [['95', 'w95c'], ['98', 'w98c'], ['me', 'wmec']]) {
            const win = path.join(task, name, 'WINDOWS');
            fs.mkdirSync(path.join(win, 'PATCH'), {recursive: true});
            fs.writeFileSync(path.join(win, 'PATCH/ROOT.DOS'), 'C:\\WINDOWS\r\n');
            const first = freshGuestProbePath(version, win);
            const second = freshGuestProbePath(version, win);
            let reused;
            try {
                assert.equal(guestWindowsPath(first), 'C:\\WINDOWS');
                assert.equal(guestWindowsPath(second), 'C:\\WINDOWS');
                assert.equal(path.dirname(path.dirname(first)).toLowerCase(), path.resolve(shortScratch).toLowerCase());
                assert(path.basename(path.dirname(first)).startsWith(name));
                assert.notEqual(first, second);
                removeGuestProbeCopy(first, task, win);
                reused = freshGuestProbePath(version, win);
                const index = dir => Number(path.basename(path.dirname(dir)).slice(name.length));
                assert(index(reused) <= index(first));
            } finally {
                removeGuestProbeCopy(reused ?? first, task, win);
                removeGuestProbeCopy(second, task, win);
            }
        }
    } finally { fs.rmSync(task, {recursive: true}); }
});

test('a new runtime overwrites matching files in place and drops obsolete inputs', () => {
    const source = scratchDirectory('overwrite-check');
    const slotRoot = scratchDirectory('overwrite-slots');
    const options = { runtimeImages: ['run16.exe'], slotRoot };
    const file = name => path.join(source, name);
    const stage = () => stagePackage(source, options, () => assert.fail('Unexpected pre-existing package in unit test'));
    let current, sibling;
    try {
        fs.writeFileSync(file('run16.exe'), 'long first payload');
        options.nativePeers = [path.join(repo, 'assets/test/host/CARHOST.DLL')];
        options.testFiles = [path.join(repo, 'assets/test/host/frontend-gui-boundary-test.exe')];
        sibling = stage();
        assert(fs.existsSync(path.join(sibling.root, 'CARHOST.DLL')));
        assert(fs.existsSync(path.join(sibling.root, 'tests/frontend-gui-boundary-test.exe')));
        delete options.nativePeers;
        options.testFiles = [path.join(repo, 'assets/DOS.zip')];
        assert.throws(stage, /outside build/);
        delete options.testFiles;
        fs.writeFileSync(file('obsolete'), 'old');
        current = stage();
        const first = current.root;
        const image = path.join(first, 'run16.exe');
        const id = fs.statSync(image, { bigint: true }).ino;
        const receipt = path.join(first, '.ntvdm64-test-stage.json');
        const before = fs.readFileSync(receipt, 'utf8');
        fs.writeFileSync(path.join(first, 'temporary'), 'first case');
        resetPackage(first);
        assert.equal(fs.readFileSync(receipt, 'utf8'), before);
        assert(!fs.existsSync(path.join(first, 'temporary')));
        fs.writeFileSync(path.join(first, 'temporary'), 'old result');
        // A reader outside the package can outlive its last product user.
        const reader = fs.openSync(image, 'r');
        try {
            parkPackage(first);
            current = null;
            assert(!fs.existsSync(path.join(first, '.ntvdm64-test-stage.json')));
            assert(!fs.existsSync(path.join(first, 'temporary')));
        } finally { fs.closeSync(reader); }
        fs.writeFileSync(file('run16.exe'), 'new');
        fs.unlinkSync(file('obsolete'));
        current = stage();
        assert.equal(current.root, first);
        assert.equal(fs.statSync(image, { bigint: true }).ino, id);
        assert.equal(fs.readFileSync(image, 'utf8'), 'new');
        assert(!fs.existsSync(path.join(first, 'obsolete')));
        assert(!fs.existsSync(path.join(first, 'temporary')));
        parkPackage(first);
        current = null;
        // An earlier slot becomes free while this package remains leased.
        assert.notEqual(sibling.root, first);
        parkPackage(sibling.root, true);
        sibling = null;
        const { copyFileSync, rmdirSync } = fs;
        let removed;
        try {
            fs.copyFileSync = () => { throw Error('interrupted package copy'); };
            current = stage();
            assert.equal(current.root, first);
            assert.equal(fs.statSync(image, { bigint: true }).ino, id);
            parkPackage(first);
            current = null;
            // An equal-size, changed image must still take the write path.
            fs.writeFileSync(image, 'old');
            fs.rmdirSync = dir => {
                rmdirSync(dir);
                // The lease still excludes other processes at this point.
                assert(!fs.existsSync(dir));
                removed = dir;
            };
            assert.throws(stage, /interrupted package copy/);
        } finally { Object.assign(fs, { copyFileSync, rmdirSync }); }
        assert.equal(removed, first);
        current = stage();
        assert.equal(fs.readFileSync(path.join(current.root, 'run16.exe'), 'utf8'), 'new');
    } finally {
        if (sibling) parkPackage(sibling.root, true);
        if (current) parkPackage(current.root, true);
        fs.rmdirSync(slotRoot);
        fs.rmSync(source, { recursive: true });
    }
});
