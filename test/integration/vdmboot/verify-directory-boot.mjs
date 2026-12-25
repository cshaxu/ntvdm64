import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { pinTestProcess } from '../observation/pinned-test-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, runtimeWorkerPid, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { verifyDosWowIsolation } from '../verify-dos-wow-isolation.mjs';

const { System32Root, BootRoot, DosRoot, Dos330Root, Observer, RunRoot, WindowReader } =
    fixtureOptions(['System32Root', 'BootRoot', 'DosRoot', 'Observer'], ['RunRoot', 'WindowReader', 'Dos330Root']);
const source = fs.realpathSync(System32Root);
const pkg = /^system32$/i.test(path.basename(source)) ? path.dirname(source) : source;
const observer = fs.realpathSync(Observer);
const reader = fs.realpathSync(WindowReader ?? path.join(path.dirname(observer), 'worker-window-snapshot.exe'));
assert.equal(path.basename(reader).toLowerCase(), 'worker-window-snapshot.exe');
const media = {
    'IO.SYS': 'E443D6FB7303CD341D59A260262AE2AA20029A54D8E8DAAC83C1D4EFA9042D75',
    'MSDOS.SYS': '6DB133420BF04DDBAFE310A720FAB934DB3E7DC9F5A53FC6692D5A01CBBC0D4E',
    'COMMAND.COM': '65FA71B0A34E91FEFFC31297FB5E24D40767C72FB513E46AAAC721BDA7836110'
};
const media330 = {
    'IO.SYS': '72409F20FE41E7DE729E5961DB8D634D85D69E3682ACE37317D0C5078A9000BF',
    'MSDOS.SYS': '09CD823F8817C87406FBFC3AAB49E39421E3EA90F815FF6D934A586AEEB56DCB',
    'COMMAND.COM': '1619D4E38E14CA649818A7BE9C15D181964FF8D59693CB5A7D98FFDE9A1811A7'
};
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
    fs.copyFileSync(probe, path.join(drive, 'CHECK.COM'));
    // Flush the DOS cache then request BIOS power off. INT 19h must fail distinctly.
    write(path.join(drive, 'END.COM'), Buffer.from('b40dcd21b80753bb0100b90300cd15cd19', 'hex'));
}

async function smallVolume(cwd, probe, logs, observe) {
    const drive = path.join(cwd, 'C330');
    prepareDrive(Dos330Root, drive, media330, probe);
    write(path.join(drive, 'CONFIG.SYS'), 'FILES=16\r\nBUFFERS=8\r\nLASTDRIVE=Z\r\n');
    write(path.join(drive, 'AUTOEXEC.BAT'), batch('ver >C:\\VER.TXT', 'C:\\CHECK.COM',
        'if errorlevel 1 goto done', 'echo PASSED>C:\\DONE.TXT', ':done', 'C:\\END.COM'));
    try {
        for (const name of ['small', 'small-reopen']) {
            await observe(name, ['VDMBOOT.COM', drive], 0);
            assert.equal(read(path.join(drive, 'VER.TXT')), 'MS-DOS Version 3.30');
            assert.equal(read(path.join(drive, 'DONE.TXT')), 'PASSED');
            for (const file of ['VER.TXT', 'DONE.TXT'])
                fs.renameSync(path.join(drive, file), path.join(logs, name + '-' + file));
        }
        for (const [file, hash] of Object.entries(media330))
            assert.equal(hashFile(path.join(drive, file)), hash, 'Guest system file changed ' + file);
    } catch (error) {
        saveFailure(cwd, drive, logs);
        throw error;
    }
}

function saveFailure(cwd, drive, logs) {
    const entries = [];
    for (const dir of [cwd, drive]) {
        for (const file of fs.readdirSync(dir)) {
            const src = path.join(dir, file);
            const stat = fs.lstatSync(src);
            entries.push(path.relative(cwd, src) + '\t' + stat.size);
            if (stat.isFile() && /^(VDMFAT\.LOG|(VER|DONE|DEM|BACK|READY|ACK|CHILD)\.TXT)$/i.test(file))
                fs.copyFileSync(src, path.join(logs, (dir === drive ? 'C-' : '') + file), fs.constants.COPYFILE_EXCL);
        }
    }
    write(path.join(logs, 'directory.txt'), entries.join('\n') + '\n');
}

async function heldBoot(name, logs, drive, observe, during) {
    const go = path.join(path.dirname(drive), 'GO.TXT');
    const ready = path.join(drive, 'READY.TXT');
    const ack = path.join(drive, 'ACK.TXT');
    const boot = ['VDMBOOT.COM', drive];
    // DOS owns C while mounted. Release it through a distinct redirected file.
    fs.writeFileSync(path.join(drive, 'AUTOEXEC.BAT'), batch('C:\\CHECK.COM', 'if errorlevel 1 goto fail', 'echo READY>C:\\READY.TXT',
        'C:\\CHECK.COM ' + go, 'if not exist ' + go + ' goto fail', 'type ' + go + ' >C:\\ACK.TXT', 'C:\\END.COM', ':fail', 'C:\\ABORT.COM'));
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

async function sameRoot(stage, bin, logs, drive, observe) {
    await heldBoot('owner', logs, drive, observe, async boot => {
        const pid = runtimeWorkerPid(observer, stage);
        const worker = await pinTestProcess(observer, pid, path.join(bin, 'ntvdm.exe'), path.join(logs, 'owner-worker.txt'));
        try {
            await observe('contender', boot, 18);
            assert(worker.alive(), 'Contender displaced the owner');
            assert.equal(runtimeWorkerPid(observer, stage), pid);
        } finally { await worker.close(); }
    });
    const go = path.join(path.dirname(drive), 'GO.TXT');
    const ack = path.join(drive, 'ACK.TXT');
    write(go, 'REOPEN\r\n');
    await observe('reopen', ['VDMBOOT.COM', drive], 0);
    assert.equal(read(ack), 'REOPEN');
    fs.renameSync(ack, path.join(logs, 'reopen-ack.txt'));
    fs.renameSync(path.join(drive, 'READY.TXT'), path.join(logs, 'reopen-ready.txt'));
    fs.unlinkSync(go);
}

await withEvidence('vdmboot', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
    const probe = path.join(logs, 'CHECK.COM');
    const assembled = await runOwned('nasm.exe', ['-f', 'bin', path.join(repo, 'test/integration/vdmboot/bootcheck.asm'),
        '-o', probe], { stdout: path.join(logs, 'nasm.log') });
    assert.equal(assembled.exit, 0, 'Cannot assemble DOS boot probe');

    await withPhysicalRuntimeStage(pkg, observer, async (stage, bin) => {
        const cwd = path.join(stage, 'BOOT');
        const drive = path.join(cwd, 'C');
        fs.mkdirSync(cwd);
        for (const name of ['VDMBOOT.COM', 'VDMFAT.DLL']) {
            const flat = path.join(BootRoot, name);
            const file = fs.existsSync(flat) ? flat : path.join(BootRoot, path.parse(name).name, name);
            fs.copyFileSync(file, path.join(cwd, name), fs.constants.COPYFILE_EXCL);
            console.log(name, hashFile(path.join(cwd, name)));
        }
        if (Dos330Root) await smallVolume(cwd, probe, logs, observe);
        prepareDrive(DosRoot, drive, media, probe);
        write(path.join(drive, 'ABORT.COM'), Buffer.from('cd19', 'hex'));
        write(path.join(drive, 'CONFIG.SYS'), 'FILES=40\r\nBUFFERS=10\r\nLASTDRIVE=Z\r\n');
        write(path.join(drive, 'AUTOEXEC.BAT'), batch('ver >C:\\VER.TXT', 'C:\\CHECK.COM',
            'if errorlevel 1 goto done', 'type ' + cwd + '\\TOKEN.TXT >C:\\DEM.TXT',
            'md ' + cwd + '\\PROBE', 'cd ' + cwd + '\\PROBE', 'if errorlevel 1 goto done',
            'copy /b C:\\DEM.TXT ' + cwd + '\\PROBE\\OUT.TXT',
            'ren ' + cwd + '\\PROBE\\OUT.TXT BACK.TXT', 'copy /b ' + cwd[0] + ':BACK.TXT C:\\BACK.TXT',
            'del ' + cwd + '\\PROBE\\BACK.TXT', 'cd ' + cwd, 'rd ' + cwd + '\\PROBE',
            'echo PASSED>C:\\DONE.TXT', ':done', 'C:\\END.COM'));

        async function observe(name, args, expected, dedicated = true) {
            const report = path.join(logs, name + '.txt');
            const result = await runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report,
                '--id=' + process.pid, ...args, ...(dedicated ? ['--dedicated-console'] : []),
                '--observation-timeout-ms', '30000'], {
                cwd, stdout: report + '.out', stderr: report + '.err', timeout: 45000,
                env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
                    MVDM_OBSERVER_SERIAL_NTVDM: path.join(bin, 'ntvdm.exe') }
            });
            assert.equal(result.exit, 0, 'Observer failed ' + report);
            const text = read(report);
            assert.match(text, dedicated ? /^container=dedicated-console$/m : /^container=console-owning-nondebug$/m);
            assert.match(text, /^result=exited$/m, report);
            assert.equal(Number(/^exit=(0x[\da-f]+)$/im.exec(text)?.[1]), expected, report);
            if (name !== 'contender' && name !== 'coexist')
                assert.equal(runtimePackageUsers(observer, stage), '', 'Stage users after ' + name);
            console.log(name, 'launcher exit', expected);
        }

        try {
            fs.copyFileSync(path.join(cwd, 'VDMBOOT.COM'), path.join(cwd, 'OTHER.COM'), fs.constants.COPYFILE_EXCL);
            await observe('shared', ['VDMBOOT.COM', drive], 32, false);
            await observe('shared-renamed', ['OTHER.COM', drive], 32, false);
            await observe('missing-argument', ['VDMBOOT.COM'], 7);
            await observe('missing-root', ['VDMBOOT.COM', path.join(cwd, 'MISSING')], 18);
            write(path.join(cwd, 'CHILD.BAT'), batch('VDMBOOT.COM ' + drive, 'if errorlevel 33 goto done',
                'if errorlevel 32 echo REFUSED>CHILD.TXT', ':done', 'ZERO.COM'));
            write(path.join(cwd, 'ZERO.COM'), Buffer.from('b8004ccd21', 'hex'));
            await observe('nested', ['COMMAND.COM', '/c', path.join(cwd, 'CHILD.BAT')], 0);
            assert.equal(read(path.join(cwd, 'CHILD.TXT')), 'REFUSED');
            for (const name of ['first', 'second']) {
                const token = path.join(cwd, 'TOKEN.TXT');
                write(token, name + '\r\n');
                await observe(name, ['VDMBOOT.COM', drive], 0);
                assert.equal(read(path.join(drive, 'VER.TXT')), 'MS-DOS Version 6.22');
                assert.equal(read(path.join(drive, 'DONE.TXT')), 'PASSED');
                assert.equal(read(path.join(drive, 'DEM.TXT')), name);
                assert.equal(read(path.join(drive, 'BACK.TXT')), name);
                assert(!fs.existsSync(path.join(cwd, 'PROBE')));
                for (const file of ['VER.TXT', 'DONE.TXT', 'DEM.TXT', 'BACK.TXT'])
                    fs.renameSync(path.join(drive, file), path.join(logs, name + '-' + file));
                fs.unlinkSync(token);
            }
            fs.writeFileSync(path.join(drive, 'AUTOEXEC.BAT'), batch('C:\\ABORT.COM'));
            await observe('abort', ['VDMBOOT.COM', drive], 34);
            await sameRoot(stage, bin, logs, drive, observe);
            write(path.join(cwd, 'EXIT37.COM'), Buffer.from('b8254ccd21', 'hex'));
            await observe('ordinary-dos', ['EXIT37.COM'], 37);
            await verifyDosWowIsolation({ stage, binary: bin, observer, reader, evidence: logs, prefix: 'isolation' },
                ({ dos, wow, frontend, workerPids }) => heldBoot('coexist', logs, drive, observe, async () => {
                    const live = workerPids();
                    assert(dos.alive() && wow.alive() && frontend.alive());
                    assert(live.length === 3 && live.includes(dos.pid) && live.includes(wow.pid));
                    write(path.join(logs, 'coexist-workers.txt'), live.join('\n') + '\n');
                }));
            for (const [file, hash] of Object.entries(media))
                assert.equal(hashFile(path.join(drive, file)), hash, 'Guest system file changed ' + file);
        } catch (error) {
            saveFailure(cwd, drive, logs);
            throw error;
        }
    }, { retireOwnedUsers: true, removeOnExit: true });
});
