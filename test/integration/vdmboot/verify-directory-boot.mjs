import { dosJourneys, familyMedia, dos622 as media } from './dos-family.mjs';
import { verifyPolicy } from './policy.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { spawnSync, ownedDesktop } from '../../support/integration-process.mjs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { signalTestEvent, waitTestEvent, withTestEventGroup } from '../observation/test-input-event.mjs';
import { pinTestProcess, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';
import { requirePrivateDesktop, runtimeWorkerPid, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { verifyDosWowIsolation } from '../verify-dos-wow-isolation.mjs';

const { System32Root, BootRoot, DosRoot, Dos330Root, DosFamilyRoot, Observer, RunRoot, WindowReader, Journey } =
    fixtureOptions(['System32Root', 'BootRoot', 'DosRoot', 'Observer', 'Dos330Root', 'DosFamilyRoot'], ['RunRoot', 'WindowReader', 'Journey']);
const source = fs.realpathSync(System32Root);
const pkg = /^system32$/i.test(path.basename(source)) ? path.dirname(source) : source;
const observer = fs.realpathSync(Observer);
const reader = fs.realpathSync(WindowReader ?? path.join(path.dirname(observer), 'worker-window-snapshot.exe'));
assert.equal(path.basename(reader).toLowerCase(), 'worker-window-snapshot.exe');
const media330 = {
    'IO.SYS': '72409F20FE41E7DE729E5961DB8D634D85D69E3682ACE37317D0C5078A9000BF',
    'MSDOS.SYS': '09CD823F8817C87406FBFC3AAB49E39421E3EA90F815FF6D934A586AEEB56DCB',
    'COMMAND.COM': '1619D4E38E14CA649818A7BE9C15D181964FF8D59693CB5A7D98FFDE9A1811A7'
};
const fixture = name => path.join(repo, 'assets/test', name);
const stageCom = (folder, file) => fs.copyFileSync(fixture(file), path.join(folder, file), fs.constants.COPYFILE_EXCL);
const read = file => fs.readFileSync(file, 'utf8').trim();
const write = (file, data) => fs.writeFileSync(file, data, { flag: 'wx' });
const batch = (...lines) => ['@echo off', ...lines, ''].join('\r\n');

function prepareDrive(root, drive, files, probe) {
    fs.mkdirSync(drive);
    for (const [file, hash] of Object.entries(files)) {
        const dest = path.join(drive, file);
        fs.copyFileSync(path.join(root, file), dest, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(dest), hash, 'Unexpected DOS input ' + file);
    }
    if (probe) fs.copyFileSync(probe, path.join(drive, 'CHECK.COM'));
    // Flush the DOS cache then request BIOS power off. INT 19h must fail distinctly.
    stageCom(drive, 'END.COM');
}

const quick622 = 'SWITCHES=/F\r\n'; // Skip the DOS startup-key delay on generated 6.22 disks.
const versions = new Map([['330', [null, 'C330', media330]],
    ...familyMedia.map(row => [row[1].slice(1), row])]);

function unchanged(drive, files) {
    for (const [file, hash] of Object.entries(files))
        assert.equal(hashFile(path.join(drive, file)), hash, 'Guest system file changed ' + file);
}

// The version receipt is produced on an original unconfigured boot for
// 5.0 and 7.x. Carry the mounted volume into the configured EXEC session.
async function firstBoot(dir, logs, observe, label) {
    const small = label === 'C330';
    const boot = ['VDMBOOT.COM', dir];
    const config = path.join(dir, 'CONFIG.SYS');
    const auto = path.join(dir, 'AUTOEXEC.BAT');
    const check = ['ver >C:\\VER.TXT', 'C:\\CHECK.COM', 'if errorlevel 1 goto done',
        'echo PASSED>C:\\DONE.TXT', ':done'];
    if (small) {
        stageCom(dir, 'CHECK.COM');
        write(config, 'FILES=16\r\nBUFFERS=8\r\nLASTDRIVE=Z\r\n');
    }
    const commands = small ? check : ['ver >C:\\VER.TXT', 'echo ' + label + '>C:\\MARK.TXT'];
    write(auto, batch(...commands, 'C:\\END.COM'));
    await observe(label, boot, 0);
    const ver = read(path.join(dir, 'VER.TXT'));
    if (small) {
        assert.equal(ver, 'MS-DOS Version 3.30');
        assert.equal(read(path.join(dir, 'DONE.TXT')), 'PASSED');
        for (const file of ['VER.TXT', 'DONE.TXT'])
            fs.renameSync(path.join(dir, file), path.join(logs, label + '-' + file));
        return check;
    }
    assert(ver.includes({ C500: '5.00', C700: '4.00.950', C710: '4.10.1998' }[label]), ver);
    assert.equal(read(path.join(dir, 'MARK.TXT')), label);
    assert(!fs.existsSync(path.join(dir, 'READ.TXT')));
    return ['type C:\\MARK.TXT >C:\\READ.TXT'];
}

async function native(cwd, logs, observe, [version, label, files], peer) {
    const name = peer ? 'peer' : 'native-' + label;
    const dir = path.join(cwd, 'N' + label.slice(1));
    const receipt = path.join(cwd, label + '.TXT');
    const shell = label === 'C800';
    const root = version ? path.join(DosFamilyRoot, version, 'extras', 'baselines', 'targets')
        : (peer ? DosRoot : Dos330Root);
    prepareDrive(root, dir, files);
    try {
        // The 6.22 peer must read through the redirector before any EXEC.
        const prelude = peer ? ['cd ' + peer, 'type ' + peer[0] + ':GO.TXT >C:\\ACK.TXT']
            : shell ? [] : await firstBoot(dir, logs, observe, label);
        const sibling = path.join(cwd, 'D' + label.slice(1));
        fs.mkdirSync(path.join(sibling, 'SUB'), { recursive: true });
        write(path.join(sibling, 'DATA.TXT'), label);
        stageCom(dir, 'PROBE.COM');
        write(path.join(dir, 'PROBE.TXT'), sibling);
        fs.mkdirSync(path.join(dir, 'BIN'));
        fs.mkdirSync(path.join(dir, 'APP'));
        for (const [arch, image] of [['x86', 'APP/Native App.exe'], ['x64', 'BIN/P64.EXE']]) {
            const fixture = path.join(path.dirname(observer), '..', 'fixtures-' + arch, 'mixed-batch-cui.exe');
            fs.copyFileSync(fixture, path.join(dir, image), fs.constants.COPYFILE_EXCL);
        }
        stageCom(dir, 'NATIVE.COM');
        stageCom(dir, 'CHILD.COM');
        const expected = [];
        function args(step, bits, code) {
            const id = label + '-' + step;
            expected.push(id + '|bits=' + bits + '|arg=two words|hook=1');
            return ' ' + receipt + ' ' + id + ' ' + code + ' "two words"';
        }
        if (label !== 'C330') {
            write(path.join(dir, 'CONFIG.SYS'), (peer ? quick622 : '') + 'LASTDRIVE=Z\r\nFILES=16\r\nBUFFERS=10\r\n'
                + (shell ? 'SHELL=C:\\KERNEL8.COM\r\n' : ''));
        }
        if (shell) stageCom(dir, 'KERNEL8.COM');
        else {
            fs.writeFileSync(path.join(dir, 'AUTOEXEC.BAT'), batch(...prelude, 'path C:\\BIN', 'RUNME.BAT'));
            write(path.join(dir, 'RUNME.BAT'), batch('P64' + args('path', 64, 23),
                'if errorlevel 24 goto probe', 'if errorlevel 23 echo PASSED>C:\\BATCH.TXT',
                ':probe', 'C:\\NATIVE.COM RETURN', 'C:\\PROBE.COM', 'C:\\END.COM'));
        }
        const tails = Buffer.alloc(512);
        [args('first', 32, 37), args('discard', 64, 44), '', args('last', 64, 92)].forEach((tail, index) => {
            assert(tail.length <= 126);
            tails[index * 128] = tail.length;
            tails.write(tail + '\r', index * 128 + 1, 'ascii');
        });
        write(path.join(dir, 'TAILS.BIN'), tails);
        const start = Date.now();
        try {
            await observe(name, ['VDMBOOT.COM', dir], 0);
        } finally {
            for (const file of [receipt, path.join(dir, 'STATUS.BIN'), path.join(dir, 'BATCH.TXT')])
                if (fs.existsSync(file)) write(path.join(logs, name + '-' + path.basename(file)), fs.readFileSync(file));
        }
        const times = fs.statSync(receipt);
        console.log(name, 'native span ms', Math.round(times.mtimeMs - times.birthtimeMs));
        console.log(name, 'return ms', Math.round(Date.now() - times.mtimeMs));
        if (peer) assert.equal(read(path.join(dir, 'ACK.TXT')), 'peer');
        const status = fs.readFileSync(path.join(dir, 'STATUS.BIN'));
        console.log(name, status.toString('hex'), fs.existsSync(receipt) ? read(receipt) : 'no native receipt');
        assert.equal(status.length, 36);
        console.log(name, 'first receipt ms', Math.round(times.birthtimeMs - start));
        console.log(name, 'BIOS ticks for first/discard/DOS child/last',
            [20,24,28,32].map(offset => status.readInt32LE(offset)));
        assert.deepEqual(status.subarray(0,20), Buffer.from([0,0, 37,0, 0,0, 0,0, 0,0, 11,0, 0,0, 0,0, 92,0, 0,0]), name);
        assert.deepEqual(read(receipt).split(/\r?\n/), expected, name);
        if (!shell) assert.equal(read(path.join(dir, 'BATCH.TXT')), 'PASSED');
        if (shell) {
            const identity = Buffer.from([8, 0, 1, 0, 3]);
            assert.deepEqual(fs.readFileSync(path.join(dir, 'BOOT1.BIN')), identity);
            assert(!fs.existsSync(path.join(dir, 'BOOT2.BIN')));
            await observe('redirect-' + label, ['VDMBOOT.COM', dir], 0);
            assert.deepEqual(fs.readFileSync(path.join(dir, 'BOOT2.BIN')), identity);
        } else if (label === 'C330') {
            assert.equal(read(path.join(dir, 'VER.TXT')), 'MS-DOS Version 3.30');
            assert.equal(read(path.join(dir, 'DONE.TXT')), 'PASSED');
        } else if (!peer) assert.equal(read(path.join(dir, 'READ.TXT')), label);
        checkRedirect(dir, sibling, label, shell, logs);
        unchanged(dir, files);
    } catch (error) {
        saveFailure(cwd, dir, logs);
        throw error;
    }
}

function checkRedirect(dir, sibling, label, shell, logs) {
    const name = 'redirect-' + label;
    const result = fs.readFileSync(path.join(dir, 'REPORT.BIN'));
    write(path.join(logs, name + '.bin'), result);
    console.log(name, result.subarray(0, 46).toString('hex'), result.subarray(46).toString().split('\0')[0]);
    assert.equal(result[0], 11, name + ' operation');
    assert.equal(result.length, 112);
    const word = offset => result.readUInt16LE(offset);
    assert.equal(word(3), { C330: 0x1e03, C500: 5, C622: 0x1606, C700: 7, C710: 0xa07, C800: 8 }[label]);
    assert.equal(result[5], 26);
    assert.equal(result[6], label === 'C330' ? 0x51 : 0x58);
    assert.equal(word(7), 0xc000);
    assert(word(11) && word(24) && word(28));
    assert.equal(word(13), 437);
    assert.equal(result[15], shell ? 128 : 0);
    assert.equal(result[16], label === 'C330' ? 255 : 0);
    assert.equal(result[17], shell ? 1 : 0);
    assert.equal(word(20), 0x70);
    assert.equal(result.readUInt32LE(30), 0xf000ed00);
    assert.equal(word(34), 0xffff);
    assert.equal(word(36), 5);
    assert.equal(result.toString('ascii', 38, 42), label);
    if (shell) assert.equal(result.readUInt32LE(42), 1);
    else assert.equal(result.toString('ascii', 42, 46), label);
    assert.equal(result.toString('ascii', 46).split('\0')[0], sibling.slice(3).toUpperCase());
}

function saveFailure(cwd, drive, logs) {
    const entries = [];
    for (const dir of [cwd, drive]) {
        for (const file of fs.readdirSync(dir)) {
            const src = path.join(dir, file);
            const stat = fs.lstatSync(src);
            entries.push(path.relative(cwd, src) + '\t' + stat.size);
            if (stat.isFile() && /^(VDMFAT\.LOG|(VER|MARK|READ|DONE|DEM|BACK|READY|ACK|CHILD)\.TXT)$/i.test(file))
                fs.copyFileSync(src, path.join(logs, (dir === drive ? 'C-' : '') + file), fs.constants.COPYFILE_EXCL);
        }
    }
    write(path.join(logs, 'directory.txt'), entries.join('\n') + '\n');
}

async function heldBoot(name, logs, drive, observe, during, payload) {
    const go = path.join(path.dirname(drive), 'GO.TXT');
    const ready = path.join(drive, 'READY.TXT');
    const ack = path.join(drive, 'ACK.TXT');
    const boot = ['VDMBOOT.COM', drive];
    // DOS owns C while mounted. Release it through a distinct redirected file.
    const prelude = payload ? [...payload, 'cd ' + path.dirname(go), 'if errorlevel 1 goto fail']
        : ['C:\\CHECK.COM', 'if errorlevel 1 goto fail'];
    fs.writeFileSync(path.join(drive, 'AUTOEXEC.BAT'), batch(...prelude,
        'echo READY>C:\\READY.TXT',
        'C:\\CHECK.COM ' + go, 'if not exist ' + go + ' goto fail', 'type ' + (payload ? go[0] + ':GO.TXT' : go) + ' >C:\\ACK.TXT', 'C:\\END.COM', ':fail', 'C:\\ABORT.COM'));
    assert(!fs.existsSync(ready) && !fs.existsSync(ack) && !fs.existsSync(go));
    let finished = false;
    const failures = [];
    const owner = observe(name, boot, 0).then(() => null, error => error).finally(() => { finished = true; });
    try {
        const deadline = Date.now() + 15000;
        while (!finished) {
            if (fs.existsSync(ready) && read(ready) === 'READY') break;
            assert(Date.now() < deadline, 'DOS owner did not reach READY');
            await delay(50);
        }
        assert(!finished, 'Owner stopped before contention');
        await during(boot);
        assert(!finished && !fs.existsSync(ack), 'Owner exited before release');
    } catch (error) { failures.push(error); }
    try { write(go, name + '\r\n'); }
    catch (error) { failures.push(error); }
    const failure = await owner;
    if (failure) failures.push(failure);
    if (failures.length === 1) throw failures[0];
    if (failures.length) throw new AggregateError(failures, 'Concurrent boot failed');
    assert.equal(read(ack), name);
    fs.renameSync(ack, path.join(logs, name + '-ack.txt'));
    fs.renameSync(ready, path.join(logs, name + '-ready.txt'));
    fs.unlinkSync(go);
}

async function callerLoss(stage, cwd, bin, logs, observe) {
    const root = path.join(cwd, 'D');
    const record = path.join(cwd, 'N');
    const auto = path.join(root, 'AUTOEXEC.BAT');
    prepareDrive(DosRoot, root, media);
    write(path.join(root, 'CONFIG.SYS'), quick622 + 'LASTDRIVE=Z\r\nFILES=16\r\nBUFFERS=10\r\n');
    fs.copyFileSync(path.join(path.dirname(observer), 'mixed-batch-cui.exe'), path.join(root, 'P.EXE'));
    await withTestEventGroup(observer, ['R', 'G', 'D'], async group => {
        write(auto, batch('C:\\P.EXE ' + record + ' X hold ' + group, 'C:\\END.COM'));
        const pending = observe('loss', ['VDMBOOT.COM', root], 1223).then(() => null, error => error);
        try {
            assert(waitTestEvent(observer, group, 'R', 15000), 'Native child did not start');
            assert.equal(read(record), 'X|bits=64|arg=' + group + '|hook=1');
            const pin = await pinTestProcess(observer, runtimeWorkerPid(observer, stage),
                path.join(bin, 'ntvdm.exe'), path.join(logs, 'caller.txt'));
            try {
                assert.equal((await stopTestPackageProcess(observer, stage, 'worker', pin,
                    path.join(logs, 'loss-stop.txt'))).exit, 0);
                assert.equal(await pin.exit(), 1223);
            } finally { await pin.close(); }
        } finally {
            signalTestEvent(observer, group, 'G');
            const error = await pending;
            if (error) throw error;
        }
        assert(waitTestEvent(observer, group, 'D', 10000), 'Native child did not complete');
        assert.equal(read(record).split(/\r?\n/).at(-1), 'GEND:X');
    });
    fs.writeFileSync(auto, batch('C:\\P.EXE ' + record + ' NEXT 37',
        'if errorlevel 38 goto done', 'if errorlevel 37 echo OK>C:\\OK.TXT', ':done', 'C:\\END.COM'));
    const pif = path.join(cwd, 'BOOT.PIF');
    fs.copyFileSync(path.join(repo, 'test/integration/observation/fixtures/standard-profile.pif'), pif);
    const result = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['update', pif, '--program',
        path.join(cwd, 'VDMBOOT.COM'), '--directory', cwd, '--arguments', root, '--close-on-exit'],
        { stdout: path.join(logs, 'pif.log'), timeout: 10000 });
    assert.equal(result.exit, 0);
    await observe('successor', ['BOOT.PIF'], 0);
    assert.equal(read(path.join(root, 'OK.TXT')), 'OK');
    assert.equal(read(record).split(/\r?\n/).at(-1), 'NEXT|bits=64|arg=|hook=1');
}

async function verifyOwner(stage, bin, logs, drive, observe, payload) {
    const cwd = path.dirname(drive);
    const sub = path.join(cwd, 'SECOND');
    fs.mkdirSync(sub);
    write(path.join(sub, 'GO.TXT'), 'peer\r\n');
    await heldBoot('first', logs, drive, observe, async boot => {
        const pid = runtimeWorkerPid(observer, stage);
        const worker = await pinTestProcess(observer, pid, path.join(bin, 'ntvdm.exe'), path.join(logs, 'owner-worker.txt'));
        try {
            await observe('contender', boot, 18);
            assert(worker.alive(), 'Contender displaced the owner');
            assert.equal(runtimeWorkerPid(observer, stage), pid);
            await native(cwd, logs, observe, [null, 'C622', media], sub);
            assert.equal(runtimeWorkerPid(observer, stage), pid);
        } finally { await worker.close(); }
    }, payload);
}

async function reopen(drive, logs, observe) {
    const go = path.join(path.dirname(drive), 'GO.TXT');
    const ack = path.join(drive, 'ACK.TXT');
    write(go, 'REOPEN\r\n');
    await observe('second', ['VDMBOOT.COM', drive], 0);
    assert.equal(read(ack), 'REOPEN');
    fs.renameSync(ack, path.join(logs, 'reopen-ack.txt'));
    fs.renameSync(path.join(drive, 'READY.TXT'), path.join(logs, 'reopen-ready.txt'));
    fs.unlinkSync(go);
}

async function persist(drive, observe) {
    const data = Buffer.alloc(32768 + 777);
    for (let i = 0; i < data.length; ++i) data[i] = (i * 43 + (i >> 9)) & 255;
    write(path.join(drive, 'SEED.BIN'), data);
    stageCom(drive, 'MOVE.COM');
    fs.writeFileSync(path.join(drive, 'AUTOEXEC.BAT'), batch(
        'if exist C:\\KEPT\\SAVE.BIN goto read', 'md C:\\TEMP',
        'copy /b C:\\SEED.BIN C:\\TEMP\\WORK.BIN', 'C:\\MOVE.COM', 'C:\\ABORT.COM',
        ':read', 'C:\\MOVE.COM READ', 'copy /b C:\\KEPT\\SAVE.BIN C:\\RESULT.BIN',
        'del C:\\KEPT\\SAVE.BIN', 'rd C:\\KEPT', 'C:\\MOVE.COM SETUP', 'C:\\ABORT.COM'));
    const boot = ['VDMBOOT.COM', drive];
    await observe('warm-reboot', boot, 35);
    const saved = path.join(drive, 'KEPT', 'SAVE.BIN');
    assert(!fs.existsSync(path.join(drive, 'TEMP')));
    assert.deepEqual(fs.readdirSync(path.dirname(saved)), ['SAVE.BIN']);
    assert.deepEqual(fs.readFileSync(saved), data);
    const stat = fs.statSync(saved);
    assert.equal(stat.mode & 0o222, 0, 'Missing DOS read-only attribute');
    assert.equal(stat.mtimeMs, new Date(2020, 0, 2, 12, 34, 56).getTime());
    await observe('cold-read-setup-reboot', boot, 35);
    assert.deepEqual(fs.readFileSync(path.join(drive, 'RESULT.BIN')), data);
    assert(!fs.existsSync(path.dirname(saved)), 'Directory remained after RD');
}

async function owner(stage, bin, cwd, drive, logs, observe) {
    for (const name of ['QBASIC.EXE', 'QBASIC.HLP'])
        fs.copyFileSync(path.join(stage, name), path.join(drive, name), fs.constants.COPYFILE_EXCL);
    write(path.join(drive, 'QBTEST.IN'), 'XP-QBASIC-READ-WRITE\r\n');
    write(path.join(drive, 'QBTEST.BAS'), [
        'OPEN "C:\\QBTEST.IN" FOR INPUT AS #1', 'LINE INPUT #1, value$', 'CLOSE #1',
        'OPEN "C:\\QBTEST.OUT" FOR OUTPUT AS #1', 'PRINT #1, value$ + "-OK"', 'CLOSE #1',
        'PRINT "XP-QBASIC-EXEC-OK"', 'SYSTEM', ''
    ].join('\r\n'));
    const payload = ['ver >C:\\VER.TXT', 'C:\\CHECK.COM',
        'if errorlevel 1 goto fail', 'if exist ' + drive + '\\CHECK.COM goto fail',
        'echo NO>' + drive + '\\ALIAS.TXT', 'type ' + cwd + '\\TOKEN.TXT >C:\\DEM.TXT',
        'md ' + cwd + '\\PROBE', 'cd ' + cwd + '\\PROBE', 'if errorlevel 1 goto fail',
        'copy /b C:\\DEM.TXT ' + cwd + '\\PROBE\\OUT.TXT',
        'ren ' + cwd + '\\PROBE\\OUT.TXT BACK.TXT', 'copy /b ' + cwd[0] + ':BACK.TXT C:\\BACK.TXT',
        'del ' + cwd + '\\PROBE\\BACK.TXT', 'cd ' + cwd, 'rd ' + cwd + '\\PROBE',
        'if exist C:\\QBTEST.OUT goto passed', 'C:\\QBASIC.EXE /RUN C:\\QBTEST.BAS',
        'if errorlevel 1 goto fail', 'pause', ':passed', 'echo PASSED>C:\\DONE.TXT'];
    for (const name of ['first', 'second']) {
        const token = path.join(cwd, 'TOKEN.TXT');
        write(token, name + '\r\n');
        if (name === 'first') {
            await verifyOwner(stage, bin, logs, drive, observe, payload);
            assert.match(read(path.join(logs, name + '.txt.screen')), /XP-QBASIC-EXEC-OK/);
        } else await reopen(drive, logs, observe);
        assert.equal(fs.readFileSync(path.join(drive, 'QBTEST.OUT'), 'ascii'), 'XP-QBASIC-READ-WRITE-OK\r\n');
        assert.equal(read(path.join(drive, 'VER.TXT')), 'MS-DOS Version 6.22');
        assert.equal(read(path.join(drive, 'DONE.TXT')), 'PASSED');
        assert.equal(read(path.join(drive, 'DEM.TXT')), name);
        assert.equal(read(path.join(drive, 'BACK.TXT')), name);
        assert(!fs.existsSync(path.join(cwd, 'PROBE')));
        assert(!fs.existsSync(path.join(drive, 'ALIAS.TXT')), 'DEM wrote into the mounted volume');
        for (const file of ['VER.TXT', 'DONE.TXT', 'DEM.TXT', 'BACK.TXT'])
            fs.renameSync(path.join(drive, file), path.join(logs, name + '-' + file));
        fs.unlinkSync(token);
    }
}

async function admission(cwd, drive, bin, observe) {
    fs.copyFileSync(path.join(cwd, 'VDMBOOT.COM'), path.join(cwd, 'OTHER.COM'), fs.constants.COPYFILE_EXCL);
    await observe('shared', ['VDMBOOT.COM', drive], 32, false);
    await observe('shared-renamed', ['OTHER.COM', drive], 32, false);
    await observe('missing-root', ['VDMBOOT.COM', path.join(cwd, 'MISSING')], 18);
    await verifyPolicy(cwd, bin, observe, dir => prepareDrive(DosRoot, dir, media), observer, drive);
}

async function recovery(stage, bin, cwd, drive, logs, observe) {
    await callerLoss(stage, cwd, bin, logs, observe);
    // The coexistence observer keeps its broker alive across worker loss.
    // End this session at the owned stage retirement boundary.
    await verifyDosWowIsolation({ stage, binary: bin, observer, reader, evidence: logs, prefix: 'isolation' },
        ({ dos, wow, frontend, workerPids }) => heldBoot('coexist', logs, drive, observe, async () => {
            const live = workerPids();
            assert(dos.alive() && wow.alive() && frontend.alive());
            assert(live.length === 3 && live.includes(dos.pid) && live.includes(wow.pid));
            write(path.join(logs, 'coexist-workers.txt'), live.join('\n') + '\n');
        }));
}

await withEvidence('vdmboot', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
    const probe = fixture('CHECK.COM');

    await withPhysicalRuntimeStage(pkg, observer, async (stage, bin, _retire, requireEmpty, frontendPid) => {
        const cwd = path.join(stage, 'BOOT');
        fs.mkdirSync(cwd);
        for (const name of ['VDMBOOT.COM', 'VDMFAT.DLL']) {
            const flat = path.join(BootRoot, name);
            const file = fs.existsSync(flat) ? flat : path.join(BootRoot, path.parse(name).name, name);
            fs.copyFileSync(file, path.join(cwd, name), fs.constants.COPYFILE_EXCL);
            console.log(name, hashFile(path.join(cwd, name)));
        }
        async function observe(name, args, expected, dedicated = true) {
            const start = performance.now();
            const report = path.join(logs, name + '.txt');
            const capture = {};
            const pending = runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report,
                '--id=' + process.pid, ...args, ...(dedicated ? ['--dedicated-console'] : []),
                '--observation-timeout-ms', '30000'], {
                cwd, capture, timeout: 45000,
                env: { ...process.env, ...ownedDesktop,
                    MVDM_OBSERVER_SERIAL_NTVDM: path.join(bin, 'ntvdm.exe') }
            });
            if (name === 'first') {
                const snapshot = path.join(path.dirname(observer), 'console-live-snapshot.exe');
                const screen = report + '.screen';
                const deadline = Date.now() + 30000;
                let finished = false, frontend;
                pending.then(() => finished = true, () => finished = true);
                while (!finished && Date.now() < deadline) {
                    await delay(120);
                    if (!frontend || frontend === '0') frontend = await frontendPid();
                    if (frontend === '0') continue;
                    const result = spawnSync(snapshot, [frontend, screen], {timeout:5000});
                    if (result.status !== 0 || !/XP-QBASIC-EXEC-OK/.test(read(screen))) continue;
                    spawnSync(snapshot, [frontend, screen, 'setup-keys', '\r'], {timeout:5000});
                    break;
                }
            }
            const result = await pending.finally(() => {
                if (capture.stdout) write(report + '.out', capture.stdout);
                if (capture.stderr) write(report + '.err', capture.stderr);
            });
            assert.equal(result.exit, 0, 'Observer failed ' + report);
            const text = read(report);
            assert.match(text, dedicated ? /^container=dedicated-console$/m : /^container=console-owning-nondebug$/m);
            assert.match(text, /^result=exited$/m, report);
            assert.equal(Number(/^exit=(0x[\da-f]+)$/im.exec(text)?.[1]), expected, report);
            if (name !== 'contender' && name !== 'coexist' && name !== 'peer')
                await requireEmpty();
            console.log(name, 'launch ms', Math.round(performance.now() - start));
        }

        const selected = Journey ? [Journey] : dosJourneys;
        for (const id of selected) {
            assert(dosJourneys.includes(id), 'Unknown VDMBOOT journey ' + id);
            if (versions.has(id)) {
                await native(cwd, logs, observe, versions.get(id));
                continue;
            }
            const volume = path.join(cwd, 'C' + id.toUpperCase());
            prepareDrive(DosRoot, volume, media, probe);
            stageCom(volume, 'ABORT.COM');
            write(path.join(volume, 'CONFIG.SYS'), quick622 + 'FILES=40\r\nBUFFERS=10\r\nLASTDRIVE=Z\r\n');
            try {
                switch (id) {
                case 'policy': await admission(cwd, volume, bin, observe); break;
                case 'owner': await owner(stage, bin, cwd, volume, logs, observe); break;
                case 'recovery': await recovery(stage, bin, cwd, volume, logs, observe); break;
                case '622':
                    await persist(volume, observe);
                    fs.writeFileSync(path.join(volume, 'AUTOEXEC.BAT'), batch('C:\\ABORT.COM'));
                    await observe('abort', ['VDMBOOT.COM', volume], 34);
                    stageCom(cwd, 'EXIT37.COM');
                    await observe('ordinary-dos', ['EXIT37.COM'], 37);
                    break;
                }
                unchanged(volume, media);
            } catch (error) {
                saveFailure(cwd, volume, logs);
                throw error;
            }
        }
    }, { retireOwnedUsers: true });
});
