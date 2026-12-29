import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { remounts } from '../vdmboot/dos-family.mjs';

// Version as reported by COMMAND and by INT 21h AH=30h.
const kernels = {
    330: ['MS-DOS Version 3.30', 0x1e03], 500: ['5.00', 5], 622: ['MS-DOS Version 6.22', 0x1606],
    700: ['4.00.950', 7], 710: ['4.10.1998', 0x0a07], 800: [null, 8]
};

function verifyDrive(bytes, id, folder) {
    const word = pos => bytes.readUInt16LE(pos);
    const shell = id === '800';
    assert.equal(bytes.length, 112);
    assert.equal(bytes[0], 11, 'redirector stage');
    assert.equal(word(3), kernels[id][1]);
    assert.equal(bytes[5], 26);
    assert.equal(bytes[6], id === '330' ? 81 : 88);
    assert.equal(word(7), 0xc000);
    for (const pos of [11, 24, 28]) assert.notEqual(word(pos), 0);
    assert.equal(word(13), 437);
    assert.deepEqual([...bytes.subarray(15, 18)], [shell ? 128 : 0, id === '330' ? 255 : 0, +shell]);
    assert.equal(word(20), 0x70);
    assert.equal(bytes.readUInt32LE(30), 0xf000ed00);
    assert.equal(word(34), 65535);
    assert.equal(word(36), 5);
    assert.equal(bytes.toString('ascii', 38, 42), 'C' + id);
    if (shell) assert.equal(bytes.readUInt32LE(42), 1);
    else assert.equal(bytes.toString('ascii', 42, 46), 'C' + id);
    assert.equal(bytes.toString('ascii', 46, bytes.indexOf(0, 46)), folder.slice(3).toUpperCase());
}

export async function applications({ disk, launch, home, observer, log }, id, peer) {
    const c = disk('VOL' + id, id);
    const external = home.file('EXT');
    fs.mkdirSync(path.join(external, 'SUB'), { recursive: true });
    fs.writeFileSync(path.join(external, 'DATA.TXT'), 'C' + id);
    const boot = ['VDMBOOT.COM', c.root];
    const compact = id === '330', shell = id === '800';
    const remount = remounts.includes(id);
    const version = kernels[id][0];
    const marker = 'echo OK' + id + '>STAMP.TXT';
    const verify = compact ? ['CHECK.COM', 'if errorlevel 1 goto end'] : [];
    c.com('END');
    if (compact) {
        c.com('CHECK');
        c.lines('CONFIG.SYS', 'FILES=16', 'BUFFERS=8', 'LASTDRIVE=Z');
    }
    if (remount) {
        // One real reopen per boot layout. Packed IO.SYS first starts with
        // default settings, and ordinary FAT is covered by the 6.22 owner.
        c.lines('AUTOEXEC.BAT', '@echo off', 'ver >BASE.TXT', ...verify, marker, ':end', 'END.COM');
        await launch('mount-' + id, boot, 0);
        assert(c.read('BASE.TXT').includes(version));
        assert.equal(c.read('STAMP.TXT'), 'OK' + id);
    }
    if (!compact) c.lines('CONFIG.SYS', ...(peer ? ['SWITCHES=/F'] : []), 'FILES=16',
        'BUFFERS=10', 'LASTDRIVE=Z', ...(shell ? ['SHELL=C:\\KERNEL8.COM'] : []));
    c.com('NATIVE', 'PROBE', 'CHILD');
    c.write('PROBE.TXT', external);
    for (const [dir, file, arch] of [['APP', 'Native App.exe', 'x86'], ['BIN', 'P64.EXE', 'x64']]) {
        fs.mkdirSync(c.file(dir));
        c.copy(path.resolve(observer, '../../fixtures-' + arch + '/mixed-batch-cui.exe'), dir + '/' + file);
    }
    const expected = [];
    function invoke(label, bits, code) {
        expected.push(label + '|bits=' + bits + '|arg=two words|hook=1');
        return ' ' + home.file('HOST.TXT') + ' ' + label + ' ' + code + ' "two words"';
    }
    if (shell) c.com('KERNEL8');
    else c.lines('AUTOEXEC.BAT', '@echo off',
        ...(peer ? ['cd ' + peer, 'type ' + peer[0] + ':GO.TXT >PEER.TXT'] : []),
        'ver >VERSION.TXT', ...verify, ...(remount ? [] : [marker]), 'type STAMP.TXT >COPY.TXT',
        'path C:\\BIN', 'P64' + invoke('PATH', 64, 23),
        'if errorlevel 24 goto end', 'if not errorlevel 23 goto end',
        'NATIVE.COM', 'if errorlevel 1 goto end', 'PROBE.COM', ':end', 'END.COM');

    // Four command tails, including one real DOS child that must replace
    // the pending exit code of the previous host execution.
    const tails = Buffer.alloc(512);
    const commands = [invoke('ABS', 32, 37), invoke('UNREAD', 64, 44), '', invoke('REL', 64, 92)];
    for (const [n, cmd] of commands.entries()) {
        assert(cmd.length <= 126);
        tails.writeUInt8(cmd.length, 128 * n);
        tails.write(cmd + '\r', 128 * n + 1, 'ascii');
    }
    c.write('TAILS.BIN', tails);
    await launch('apps-' + id, boot, 0, { live: !!peer });
    if (peer) assert.equal(c.read('PEER.TXT'), 'peer');
    if (shell) assert.deepEqual([...fs.readFileSync(c.file('VERSION.BIN'))], [8, 0, 1, 0, 3]);
    else {
        assert(c.read('VERSION.TXT').includes(version));
        assert.equal(c.read('COPY.TXT'), 'OK' + id);
        assert.equal(c.read('STAMP.TXT'), 'OK' + id);
    }
    assert.deepEqual(home.read('HOST.TXT').split(/\r?\n/), expected);
    const result = fs.readFileSync(c.file('STATUS.BIN'));
    assert.equal(result.length, 36);
    assert.deepEqual(Array.from({ length: 10 }, (_, i) => result.readUInt16LE(2 * i)),
        [0, 37, 0, 0, 0, 11, 0, 0, 92, 0]);
    verifyDrive(fs.readFileSync(c.file('REPORT.BIN')), id, external);
    for (const file of ['STATUS.BIN', 'REPORT.BIN']) fs.copyFileSync(c.file(file), log(file));
}
