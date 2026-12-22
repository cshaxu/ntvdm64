import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { buildOwnedPath, checkedPath, claim, scratchDirectory } from './output-path.mjs';
import { repo, runOwned } from './fixture-process.mjs';
import { freshGuestProbePath, guestWindowsPath, removeGuestProbeCopy } from '../integration/prepare-guest-probe-copy.mjs';
import { stagePackage, parkPackage } from '../integration/observation/stage-package.mjs';

test('output scope rejects escape, cache pollution, junctions and hard links before writing', async () => {
    const root = scratchDirectory('path-check');
    try {
        for (const file of ['O:/tmp/other', 'O:/tmp/n64/../other', path.join(repo, 'src/probe'),
            path.join(root, 'NUL.txt'), path.join(root, 'result:stream'), path.join(root, 'result.')])
            assert.throws(() => checkedPath(file));
        assert.throws(() => buildOwnedPath(path.join(repo, 'build/.ninja/foreign')));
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

test('slot claims retry a disappearing or empty lock and reject unknown records', () => {
    const root = scratchDirectory('claim-check');
    const slot = path.join(root, 'slot');
    const lease = claim(slot, 'scratch');
    const read = fs.readdirSync;
    let attempts = 0;
    try {
        fs.readdirSync = () => {
            if (++attempts === 1) throw Object.assign(Error('released'), {code: 'ENOENT'});
            return attempts === 2 ? [] : ['unknown'];
        };
        assert.throws(() => claim(slot.toUpperCase(), 'scratch'), /Incomplete slot ownership/);
        assert.equal(attempts, 3);
    } finally {
        fs.readdirSync = read;
        lease.release();
        fs.rmdirSync(root);
    }
});

test('early Windows installs use fixed names, decimal concurrency and immediate reuse', () => {
    const task = scratchDirectory('early-windows-check');
    try {
        for (const version of ['101', '203', '30', '31']) {
            const base = path.resolve('O:/tmp/n64/w' + version);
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

test('a terminated Windows setup owner leaves its original slot recoverable', async () => {
    const task = scratchDirectory('setup-owner-check');
    const module = new URL('../integration/prepare-guest-probe-copy.mjs', import.meta.url).href;
    const child = spawn(process.execPath, ['--input-type=module', '-e',
        "import {freshGuestProbePath,createGuestInstall} from '" + module + "';" +
        "const dir=freshGuestProbePath('203');createGuestInstall(dir,process.argv[1]);" +
        "process.on('message',()=>{});process.send(dir);", task],
    { windowsHide: true, stdio: ['ignore', 'ignore', 'inherit', 'ipc'] });
    const exit = once(child, 'exit');
    let second, recovered;
    try {
        const [first] = await Promise.race([once(child, 'message'), exit.then(() => { throw Error('Early owner exit'); })]);
        second = freshGuestProbePath('203');
        assert.notEqual(second, first);
        child.kill();
        await exit;
        recovered = freshGuestProbePath('203');
        assert.equal(recovered, first);
        assert(!fs.existsSync(first));
    } finally {
        if (child.exitCode === null && child.signalCode === null) child.kill();
        await exit;
        if (second) removeGuestProbeCopy(second, task);
        if (recovered) removeGuestProbeCopy(recovered, task);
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
                assert.equal(path.dirname(path.dirname(first)).toLowerCase(), 'o:\\tmp\\n64');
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

test('only a live owner permits a second slot and a terminated owner is reclaimed', async () => {
    const root = scratchDirectory('owner-check');
    const module = new URL('./output-path.mjs', import.meta.url).href;
    const child = spawn(process.execPath, ['--input-type=module', '-e',
        "import { scratchDirectory } from '" + module + "'; import fs from 'node:fs';" +
        "const dir=scratchDirectory('work',process.argv[1]);fs.writeFileSync(dir+'/stale','x');" +
        "process.on('message',()=>{});process.send(dir);", root],
    { windowsHide: true, stdio: ['ignore', 'ignore', 'inherit', 'ipc'] });
    const exit = once(child, 'exit');
    try {
        const [first] = await Promise.race([once(child, 'message'), exit.then(() => { throw Error('Early owner exit'); })]);
        const second = scratchDirectory('work', root);
        assert.notEqual(first, second);
        assert(fs.existsSync(path.join(first, 'stale')));
        child.kill();
        await exit;
        assert.equal(scratchDirectory('work', root), first);
        assert.deepEqual(fs.readdirSync(first), []);
    } finally {
        if (child.exitCode === null && child.signalCode === null) child.kill();
        await exit;
        fs.rmSync(root, { recursive: true });
    }
});

test('a new runtime overwrites matching files in place and drops obsolete inputs', () => {
    const source = scratchDirectory('overwrite-check');
    const options = { runtimeImages: ['run16.exe'] };
    const file = name => path.join(source, name);
    const stage = () => stagePackage(source, options, () => assert.fail('Unexpected pre-existing package in unit test'));
    let current;
    try {
        fs.writeFileSync(file('run16.exe'), 'long first payload');
        fs.writeFileSync(file('obsolete'), 'old');
        current = stage();
        const first = current.root;
        const image = path.join(first, 'run16.exe');
        const id = fs.statSync(image, { bigint: true }).ino;
        fs.writeFileSync(path.join(first, 'temporary'), 'old result');
        parkPackage(first);
        current = null;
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
        const copy = fs.copyFileSync;
        try {
            fs.copyFileSync = () => { throw Error('interrupted package copy'); };
            assert.throws(stage, /interrupted package copy/);
        } finally { fs.copyFileSync = copy; }
        assert(!fs.existsSync(first));
        current = stage();
        assert.equal(current.root, first);
    } finally {
        if (current) parkPackage(current.root);
        fs.rmSync(source, { recursive: true });
    }
});
