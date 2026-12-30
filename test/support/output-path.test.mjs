import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { spawn, spawnSync } from 'node:child_process';
import { once } from 'node:events';
import { buildOwnedPath, checkedPath, claim, scratchDirectory, shortScratch } from './output-path.mjs';
import { capturedTool, repo, runOwned, withScratchDirectory } from './fixture-process.mjs';
import { freshGuestProbePath, guestWindowsPath, removeGuestProbeCopy } from '../integration/prepare-guest-probe-copy.mjs';
import { stagePackage, resetPackage, parkPackage } from '../integration/observation/stage-package.mjs';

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
        const check = (...options) => spawnSync('cmake', [...options, '-P', 'tools/build/OutputPath.cmake'], {
            cwd, ...capturedTool, encoding: 'utf8', env: { ...process.env, TMP: scratch }
        });
        assert.match(check().stderr, /Missing or linked test.ini/);
        for (const key of ['../other\nMaxMB=1', shortScratch + '/../bad\nMaxMB=1']) {
            fs.writeFileSync(ini, '[temp]\nPath=' + key + '\n\n' + profiles);
            const invalid = check();
            assert.equal(invalid.status, 1, invalid.stderr);
            assert.match(invalid.stderr, /Bad test.ini/);
        }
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
        // Exercise all malformed quotas with the same parser. The CLI cases
        // above cover both fatal exits for invalid syntax and unsafe paths.
        fs.writeFileSync(path.join(cwd, 'quotas.cmake'), `
            cmake_minimum_required(VERSION 4.4.1)
            include(tools/build/TempPolicy.cmake)
            set(root "\${NTVDM_TEMP}")
            file(READ test.ini config)
            foreach(limit IN ITEMS "0" "1.5" "1\\nMaxMB=2")
              string(REPLACE "MaxMB=1" "MaxMB=\${limit}" invalid "\${config}")
              file(WRITE bad.ini "\${invalid}")
              parse_temp_config(bad.ini)
              if(NOT NTVDM_TEMP STREQUAL "")
                message(FATAL_ERROR "Invalid quota accepted: \${limit}")
              endif()
            endforeach()`);
        const quotas = spawnSync('cmake', ['-P', 'quotas.cmake'], { cwd, ...capturedTool, encoding: 'utf8' });
        assert.equal(quotas.status, 0, quotas.stderr);
        fs.mkdirSync(path.join(cwd, 'build'));
        const stray = path.join(cwd,'build/stray.log');
        fs.writeFileSync(stray, 'keep');
        assert.match(check().stderr, /Non-cache build entry/);
        fs.unlinkSync(stray);
        for (const name of ['Fixtures', '.Tools', '.NINJA', '.ccache']) {
            const file = path.join(shortScratch, name, 'probe');
            assert.throws(() => checkedPath(file), /Read-only build inputs|Protected inputs/);
            assert.match(check('-DRECEIPT=' + file).stderr, /Protected input root/);
        }
        fs.mkdirSync(path.join(cwd, 'scratch/nested'), { recursive: true });
        fs.writeFileSync(path.join(cwd, 'scratch/a'), Buffer.alloc(500000));
        fs.writeFileSync(path.join(cwd, 'scratch/nested/b'), Buffer.alloc(500001));
        assert.match(check().stderr.replace(/\s+/g, ' '), /1000001 bytes, over 1 MB/);
        assert(!fs.existsSync(scratch));
    }));

test('output scope rejects escape, cache pollution, junctions and hard links before writing', async () => {
    const root = scratchDirectory('path-check');
    try {
        for (const file of [path.parse(shortScratch).root, path.join(shortScratch,'../other'), path.join(repo, 'src/probe'),
            path.join(root, 'NUL.txt'), path.join(root, 'result:stream'), path.join(root, 'result.')])
            assert.throws(() => checkedPath(file));
        assert.throws(() => buildOwnedPath(path.join(repo, 'build/.ninja/foreign')));
        assert.throws(() => checkedPath(path.join(repo, 'build/Fixtures/foreign'), { cache: true }));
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

for (const guest of [true, false]) test((guest ? 'setup' : 'scratch') + ' reclaims a killed owner', async () => {
    const task = scratchDirectory('owner-check');
    const setup = new URL('../integration/prepare-guest-probe-copy.mjs', import.meta.url);
    const paths = new URL('./output-path.mjs', import.meta.url);
    const init = guest
        ? "import {freshGuestProbePath,createGuestInstall} from '" + setup + "';" +
          "const dir=freshGuestProbePath('203');createGuestInstall(dir,process.argv[1]);"
        : "import {scratchDirectory,claim} from '" + paths + "'; import fs from 'node:fs';" +
          "const dir=scratchDirectory('work',process.argv[1]);fs.writeFileSync(dir+'/stale','x');" +
          "claim(dir+'.empty','scratch');const lease=claim(dir+'.partial','scratch');lease.save({id:'original'});" +
          "import assert from 'node:assert/strict';fs.renameSync=()=>{throw Error('interrupt')};assert.throws(()=>lease.save({id:'partial'}),/interrupt/);";
    const child = spawn(process.execPath, ['--input-type=module', '-e',
        init + "process.on('message',()=>{});process.send(dir);", task],
        { windowsHide: true, stdio: ['ignore', 'ignore', 'inherit', 'ipc'] });
    const exit = once(child, 'exit');
    const take = () => guest ? freshGuestProbePath('203') : scratchDirectory('work', task);
    let second, recovered;
    try {
        const [first] = await Promise.race([once(child, 'message'), exit.then(() => { throw Error('Early owner exit'); })]);
        second = take();
        assert.notEqual(second, first);
        if (!guest) {
            assert(fs.existsSync(path.join(first, 'stale')));
            assert.equal(claim(first + '.empty', 'scratch'), null);
        }
        child.kill();
        await exit;
        if (!guest) {
            claim(first + '.empty', 'scratch').release();
            const partial = claim(first + '.partial', 'scratch');
            assert.equal(partial.previous.id, 'original');
            partial.release();
            assert.throws(() => claim(first, 'guest'), /Unknown slot ownership/);
        }
        recovered = take();
        assert.equal(recovered, first);
        if (guest) assert(!fs.existsSync(first));
        else assert.deepEqual(fs.readdirSync(first), []);
    } finally {
        if (child.exitCode === null && child.signalCode === null) child.kill();
        await exit;
        if (guest) for (const dir of [second, recovered]) if (dir) removeGuestProbeCopy(dir, task);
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
