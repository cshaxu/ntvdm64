import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo, runOwned } from '../../support/fixture-process.mjs';
import { testMedia } from '../../support/test-media.mjs';
import { pinTestProcess, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';
import { waitTestEvent, withTestEventGroup } from '../observation/test-input-event.mjs';
import { verifyDosWowIsolation } from '../verify-dos-wow-isolation.mjs';

function volume(ctx, name, last = 'Z') {
    const d = ctx.disk(name);
    d.lines('CONFIG.SYS', 'SWITCHES=/F', 'LASTDRIVE=' + last, 'FILES=40', 'BUFFERS=10');
    return d;
}

function executable(d) {
    d.com('END');
    d.copy(path.join(repo, 'assets/test/host/x64/mixed-batch-cui.exe'), 'APP.EXE');
}

async function pinned(ctx, pid, action) {
    const worker = await pinTestProcess(ctx.observer, pid, path.join(ctx.bin, 'ntvdm.exe'));
    try { await action(worker); }
    finally { await worker.close(); }
}

// The guest polls a redirected sibling. Never write into a mounted disk.
async function hold(ctx, disk, tag, action) {
    const { home, launch, enter, waitFor } = ctx;
    const go = home.file('GO.TXT');
    assert(!fs.existsSync(go) && !disk.has('READY') && !disk.has('ACK'));
    await launch(tag, ['VDMBOOT.COM', disk.root], 35, {
        async interact(alive) {
            try {
                await enter(alive, disk);
                await waitFor(alive, function ready() { return disk.has('READY') && disk.read('READY') === 'YES'; });
                await action();
                assert(alive() && !disk.has('ACK'));
            } finally { home.lines('GO.TXT', tag); }
        }
    });
    assert.equal(disk.read('ACK'), tag);
    fs.unlinkSync(go);
}

function barrier(home) {
    return ['echo YES>READY', 'CHECK.COM ' + home.file('GO.TXT'), 'if errorlevel 1 goto fail',
        'type ' + home.root[0] + ':GO.TXT >ACK'];
}

export async function ownership(ctx, peer) {
    const { home, launch, worker } = ctx;
    const d = volume(ctx, 'WORK');
    const other = home.file('OTHER');
    fs.mkdirSync(other);
    home.lines('OTHER/GO.TXT', 'peer');
    const data = Buffer.alloc(33545);
    for (let i = 0; i < data.length; ++i) data[i] = (i * 43 + (i >> 9)) & 255;
    d.write('SEED.BIN', data);
    d.com('MOVE', 'ABORT', 'CHECK');
    for (const name of ['QBASIC.EXE', 'QBASIC.HLP']) d.copy(path.join(testMedia('DOS'), name), name);
    d.lines('USER.IN', 'XP-QBASIC-READ-WRITE');
    d.lines('USER.BAS', 'OPEN "C:\\USER.IN" FOR INPUT AS #1', 'LINE INPUT #1, a$', 'CLOSE #1',
        'OPEN "C:\\USER.OUT" FOR OUTPUT AS #1', 'PRINT #1, a$ + "-OK"', 'CLOSE #1',
        'PRINT "XP-QBASIC-EXEC-OK"', 'SYSTEM');
    const x = home.file('OUT');
    d.lines('AUTOEXEC.BAT', '@echo off', 'ver >VER.TXT', 'CHECK.COM', 'if errorlevel 1 goto fail',
        'if exist ' + d.file('CHECK.COM') + ' goto fail', 'echo INVALID>' + d.file('ALIAS'),
        'type ' + home.file('TOKEN') + ' >IN.TXT', 'md ' + x, 'cd ' + x, 'if errorlevel 1 goto fail',
        'copy /b IN.TXT ' + home.file('OUT/A.TXT'), 'ren ' + home.file('OUT/A.TXT') + ' B.TXT',
        'copy /b ' + x[0] + ':B.TXT BACK.TXT', 'del ' + home.file('OUT/B.TXT'), 'cd ' + home.root, 'rd ' + x,
        'if exist USER.OUT goto resume', 'QBASIC.EXE /RUN USER.BAS', 'if errorlevel 1 goto fail',
        'pause', ':resume', ...barrier(home), 'if exist KEPT\\SAVE.BIN goto reload',
        'md TEMP', 'copy /b SEED.BIN TEMP\\WORK.BIN', 'MOVE.COM', 'goto fail',
        ':reload', 'MOVE.COM READ', 'copy /b KEPT\\SAVE.BIN RESULT.BIN',
        'del KEPT\\SAVE.BIN', 'rd KEPT', 'MOVE.COM SETUP', ':fail', 'ABORT.COM');

    function check(token) {
        assert.equal(d.read('VER.TXT'), 'MS-DOS Version 6.22');
        assert.equal(d.read('IN.TXT'), token);
        assert.equal(d.read('BACK.TXT'), token);
        assert(!home.has('OUT') && !d.has('ALIAS'));
        assert.equal(fs.readFileSync(d.file('USER.OUT'), 'ascii'), 'XP-QBASIC-READ-WRITE-OK\r\n');
    }
    home.lines('TOKEN', 'one');
    await hold(ctx, d, 'owner', async () => pinned(ctx, await worker(), async proc => {
        await launch('busy', ['VDMBOOT.COM', d.root], 18, { live: true });
        assert(proc.alive());
        assert.equal(Number(await worker()), proc.pid);
        await peer(other);
        assert.equal(Number(await worker()), proc.pid);
    }));
    check('one');
    const saved = d.file('KEPT/SAVE.BIN');
    assert(!d.has('TEMP'));
    assert.deepEqual(fs.readdirSync(d.file('KEPT')), ['SAVE.BIN']);
    assert.deepEqual(fs.readFileSync(saved), data);
    const savedStat = fs.statSync(saved);
    assert.equal(savedStat.mode & 0o222, 0);
    assert.equal(savedStat.mtimeMs, new Date(2020, 0, 2, 12, 34, 56).getTime());
    home.lines('TOKEN', 'two');
    home.lines('GO.TXT', 'restart');
    await launch('restart', ['VDMBOOT.PIF', d.root], 35, { shared: true });
    check('two');
    assert.equal(d.read('ACK'), 'restart');
    assert.deepEqual(fs.readFileSync(d.file('RESULT.BIN')), data);
    assert(!d.has('KEPT'));
    d.lines('AUTOEXEC.BAT', 'ABORT.COM');
    await launch('abort', ['VDMBOOT.COM', d.root], 34);
    // The checkout path need not be representable as an 8.3 DOS path.
    home.com('EXIT37');
    await launch('return', ['EXIT37.COM'], 37);
}

export async function policy(ctx) {
    const { home, launch } = ctx;
    const d = volume(ctx, 'DENY', 'E');
    home.com('POLICY', 'ZERO');
    home.copy(home.file('VDMBOOT.COM'), 'RENAMED.COM');
    for (const app of ['VDMBOOT', 'RENAMED'])
        await launch(app, [app + '.COM', d.root], 32, { shared: true });
    await launch('extensionless', ['VDMBOOT', d.root], 32, { shared: true });
    await launch('missing', ['VDMBOOT.COM', home.file('MISSING')], 18);
    home.lines('DENY.BAT', '@echo off', 'POLICY.COM', 'if errorlevel 41 goto end', 'if not errorlevel 40 goto end',
        'VDMBOOT.COM', 'if errorlevel 8 goto end', 'if not errorlevel 7 goto end',
        'VDMBOOT.COM ' + d.root, 'if errorlevel 33 goto end', 'if errorlevel 32 echo PASS>DENIED',
        ':end', 'ZERO.COM');
    await launch('nested', ['COMMAND.COM', '/c', home.file('DENY.BAT')], 0);
    assert.equal(home.read('DENIED'), 'PASS');
}

// DOSONLY is a private PIF configuration, independent of shared/nested startup.
export async function dosOnly(ctx) {
    const { home, launch, bin } = ctx;
    const d = volume(ctx, 'DENY', 'E');
    home.com('POLICY');
    executable(d);
    d.lines('AUTOEXEC.BAT', '@echo off', 'APP.EXE ' + home.file('HOST') + ' DENY 37',
        'if errorlevel 38 goto dos', 'if errorlevel 37 goto end', ':dos', 'echo DENY>RESULT', ':end', 'END.COM');
    home.copy(path.join(bin, 'CONFIG.NT'), 'CONFIG.NT');
    fs.appendFileSync(home.file('CONFIG.NT'), '\r\nDOSONLY\r\n');
    async function restricted(tag, program, args, exit) {
        const pif = home.file(program + '.PIF');
        const result = await runOwned(path.join(repo, 'assets/release/addon.tools/PIF.EXE'), ['create', pif,
            '--title', program, '--program', home.file(program + '.COM'), '--directory', home.root,
            '--arguments', args, '--config', home.file('CONFIG.NT'), '--autoexec', path.join(bin, 'AUTOEXEC.NT'),
            '--close-on-exit'], { timeout: 10000 });
        assert.equal(result.exit, 0, result.stdout + result.stderr);
        await launch(tag, [pif], exit);
    }
    await restricted('lower', 'POLICY', '', 41);
    const app = home.file('APPS/POLICY.COM');
    fs.mkdirSync(path.dirname(app));
    home.copy(home.file('POLICY.COM'), 'APPS/POLICY.COM');
    await launch('profile-search', [app], 41);
    home.copy(path.join(repo, 'test/integration/observation/fixtures/standard-profile.pif'), 'APPS/POLICY.PIF');
    await launch('profile-local', [app], 40);
    await restricted('restricted', 'VDMBOOT', d.root, 0);
    assert.equal(d.read('RESULT'), 'DENY');
    assert(!home.has('HOST'));
}

export async function recovery(ctx) {
    const { stage, bin, home, launch, observer } = ctx;
    const d = volume(ctx, 'RECOVER', 'E');
    executable(d);
    const receipt = home.file('RUN.TXT');
    await verifyDosWowIsolation({ stage, binary: bin, observer, reader: ctx.reader, evidence: ctx.evidence,
        prefix: 'mixed' }, async ({ dos, wow, frontend, workerPids }) => {
        await withTestEventGroup(observer, ['R', 'G', 'D'], async (name, signal) => {
            d.lines('AUTOEXEC.BAT', '@echo off', 'APP.EXE ' + receipt + ' X hold ' + name, 'END.COM');
            await launch('loss', ['VDMBOOT.COM', d.root], 1223, {
                live: true,
                async interact() {
                    try {
                        assert(waitTestEvent(observer, name, 'R', 15000));
                        assert.equal(home.read('RUN.TXT'), 'X|bits=64|arg=' + name + '|hook=1');
                        assert(dos.alive() && wow.alive() && frontend.alive());
                        const active = workerPids();
                        assert(active.length === 3 && active.includes(dos.pid) && active.includes(wow.pid));
                        const victim = active.find(pid => pid !== dos.pid && pid !== wow.pid);
                        await pinned(ctx, victim, async proc => {
                            const stopped = await stopTestPackageProcess(observer, path.dirname(bin), 'worker', proc);
                            assert.equal(stopped.exit, 0, stopped.stderr);
                            assert.equal(await proc.exit(), 1223);
                        });
                    } finally { await signal('G'); }
                }
            });
            assert(waitTestEvent(observer, name, 'D', 10000));
            assert.equal(home.read('RUN.TXT').split(/\r?\n/).at(-1), 'GEND:X');
        });
        assert.deepEqual(new Set(workerPids()), new Set([dos.pid, wow.pid]));
        // This same limited-drive disk is the unrestricted DOSONLY control.
        d.lines('AUTOEXEC.BAT', '@echo off', 'APP.EXE ' + receipt + ' NEXT 37',
            'if errorlevel 38 goto end', 'if errorlevel 37 echo OK>PASS', ':end', 'END.COM');
        const pif = home.file('NEXT.PIF');
        home.copy(path.join(repo, 'test/integration/observation/fixtures/standard-profile.pif'), 'NEXT.PIF');
        const result = await runOwned(path.join(repo, 'assets/release/addon.tools/PIF.EXE'), ['update', pif,
            '--directory', home.root, '--program', home.file('VDMBOOT.COM'), '--arguments', d.root, '--close-on-exit'],
            { timeout: 10000 });
        assert.equal(result.exit, 0, result.stdout + result.stderr);
        await launch('pif', [pif], 0, { live: true });
        assert.equal(d.read('PASS'), 'OK');
        assert.equal(home.read('RUN.TXT').split(/\r?\n/).at(-1), 'NEXT|bits=64|arg=|hook=1');
    });
}
