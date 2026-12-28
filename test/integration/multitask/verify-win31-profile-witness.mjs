import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const groups = {
    'DDEMAIN.GRP': 'WINFILE.EXE',
    'DDEACC.GRP': 'NOTEPAD.EXE',
    'DDEGAME.GRP': 'WINMINE.EXE',
    'DDESTART.GRP': null,
};

function verifyProfile(read) {
    const result = read('PATCH/APITEST.BIN');
    assert.equal(result.length, 18, 'Wrong profile witness size');
    const words = Array.from({ length: 9 }, (_, i) => result.readUInt16LE(i * 2));
    assert.equal(words[0], 1);
    assert.equal(words[2], 1);
    assert.notEqual(words[4], 0xffff);
    assert.deepEqual(words.slice(5), [0, 4, 0, 4], 'Incorrect file read/write counts');
    for (const name of ['PROGMAN.INI', 'PTEST.INI']) {
        assert.match(read(name).toString('latin1'), /^Group1=C:\\WINDOWS\\MAIN\.GRP[ \t]*\r?$/im, name);
    }
    assert.equal(read('PATCH/DIRECT.BIN').toString('ascii'), 'PASS');
    return { words, direct: 'PASS' };
}

async function verifyDde(read, log, grp) {
    const result = read('PATCH/DDE.BIN');
    assert.equal(result.length, 8);
    assert.equal(result.readUInt16LE(0), 6, 'Program Manager DDE did not finish');
    assert.equal(result.readUInt16LE(2), 7, 'Wrong DDE transaction count');
    const ini = read('PROGMAN.INI').toString('latin1');
    const entries = Array.from(ini.matchAll(/^Group\d+[ \t]*=[ \t]*([^\r\n]+)/gim), match => match[1].trimEnd().toUpperCase());
    for (const [name, item] of Object.entries(groups)) {
        assert(entries.includes('C:\\WINDOWS\\PATCH\\' + name), 'Unlinked DDE group: ' + name);
        read('PATCH/' + name);
        const dump = log(name + '.txt');
        assert.equal((await runOwned(grp, ['show', log(name)], { stdout: dump, timeout: 15000 })).exit, 0, name);
        if (item) assert(fs.readFileSync(dump, 'latin1').split(/\r?\n/).some(line => line.trimEnd().toUpperCase().endsWith(item)), 'Missing ' + item + ' in ' + name);
    }
    return { stage: result.readUInt16LE(0), transactions: result.readUInt16LE(2), groups: entries };
}

// Only the 3.1 /S gate runs these extra modes, after the unmodified desktop.
// An empty profile is a different starting state from the editor/grid cases.
export async function verifyWin31Profiles({ c, logs, boot, addon, installed }) {
    const win = path.join(c, 'WINDOWS');
    const guest = name => path.join(win, name);
    const grp = addon('GRP.EXE');
    const originals = ['WIN.INI','PROGMAN.INI','MAIN.GRP','ACCESSOR.GRP','GAMES.GRP','STARTUP.GRP']
        .map(name => path.join(installed, 'WINDOWS', name));
    const hashes = originals.map(hashFile);
    try {
        for (const suite of ['profile', 'format']) {
            const args = [path.join(repo, 'test/integration/verify-win31-groups.mjs'), '--suite', suite,
                suite === 'profile' ? '--install-root' : '--fixture-root', win, '--grp', grp,
                '--build-root', path.join(logs, 'groups-' + suite)];
            const result = await runOwned(process.execPath, args, {stdout:path.join(logs, 'groups-' + suite + '.txt'), timeout:60000});
            assert.equal(result.exit, 0, 'Program Manager groups: ' + suite);
        }
        for (const [witness, mode] of [['profile', '3'], ['dde', 's'], ['dde', '3']]) {
            const phase = witness + '-' + mode;
            const out = path.join(logs, phase);
            fs.mkdirSync(out);
            const log = name => path.join(out, name);
            const read = name => {
                const bytes = fs.readFileSync(guest(name));
                fs.writeFileSync(log(path.basename(name)), bytes, {flag:'wx'});
                return bytes;
            };
            assert(!fs.existsSync(guest('PTEST.INI')) || witness !== 'profile');
            fs.mkdirSync(guest('PATCH'));
            const image = witness.toUpperCase() + '.EXE';
            fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win31-matrix', image), guest('PATCH/' + image));
            execFileSync(addon('INI.EXE'), [guest('WIN.INI'), log('WIN.INI'), 'set', 'windows', 'run',
                'C:\\WINDOWS\\PATCH\\' + image], {timeout:30000});
            fs.copyFileSync(log('WIN.INI'), guest('WIN.INI'));
            fs.writeFileSync(guest('PROGMAN.INI'), '');
            assert.equal(fs.statSync(guest('PROGMAN.INI')).size, 0);
            fs.writeFileSync(path.join(c, 'PROBE.BAT'), '@echo off\r\ncd \\windows\r\nwin /' + mode +
                '\r\necho RETURNED>C:\\WINDOWS\\PATCH\\EXIT.TXT\r\nC:\\END.COM\r\n');
            await boot(phase, ({send}) => send('probe.bat\r'));
            assert.equal(read('PATCH/EXIT.TXT').toString('ascii').trim(), 'RETURNED');
            assert.equal(read('PATCH/BOOT.BIN').length, 0);
            const ready = read('PATCH/READY.BIN');
            assert.equal(ready.length, 10);
            assert.equal(ready.toString('ascii', 0, 4), 'W31C');
            const flags = ready.readUInt32LE(4), hwnd = ready.readUInt16LE(8);
            assert(hwnd);
            assert.equal(flags & 0x30, mode === '3' ? 0x20 : 0x10);
            const result = witness === 'profile' ? verifyProfile(read) : await verifyDde(read, log, grp);
            writeJson(log('result.json'), { witness, mode, flags, hwnd, result });
            // The next cold boot must never see the previous DOS files.
            fs.renameSync(guest('PATCH'), guest(witness.toUpperCase() + mode.toUpperCase()));
        }
    } finally {
        assert.deepEqual(originals.map(hashFile), hashes, 'Source installation changed');
    }
}
