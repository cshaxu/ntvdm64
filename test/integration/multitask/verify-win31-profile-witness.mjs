import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { verifyWin31Groups } from '../verify-win31-groups.mjs';

const groups = {
    'DDEMAIN.GRP': 'WINFILE.EXE',
    'DDEACC.GRP': 'NOTEPAD.EXE',
    'DDEGAME.GRP': 'WINMINE.EXE',
    'DDESTART.GRP': null,
};

function verifyProfile(read) {
    const result = read('APITEST.BIN');
    assert.equal(result.length, 18, 'Wrong profile witness size');
    const words = Array.from({ length: 9 }, (_, i) => result.readUInt16LE(i * 2));
    assert.equal(words[0], 1);
    assert.equal(words[2], 1);
    assert.notEqual(words[4], 0xffff);
    assert.deepEqual(words.slice(5), [0, 4, 0, 4], 'Incorrect file read/write counts');
    for (const name of ['PROGMAN.INI', 'PTEST.INI']) {
        assert.match(read(name).toString('latin1'), /^Group1=C:\\WINDOWS\\MAIN\.GRP[ \t]*\r?$/im, name);
    }
    assert.equal(read('DIRECT.BIN').toString('ascii'), 'PASS');
    return { words, direct: 'PASS' };
}

async function verifyDde(read, log, grp, dir) {
    const result = read('DDE.BIN');
    assert.equal(result.length, 8);
    assert.equal(result.readUInt16LE(0), 6, 'Program Manager DDE did not finish');
    assert.equal(result.readUInt16LE(2), 7, 'Wrong DDE transaction count');
    const ini = read('PROGMAN.INI').toString('latin1');
    const entries = Array.from(ini.matchAll(/^Group\d+[ \t]*=[ \t]*([^\r\n]+)/gim), match => match[1].trimEnd().toUpperCase());
    for (const [name, item] of Object.entries(groups)) {
        assert(entries.includes('C:\\WINDOWS\\' + dir + '\\' + name), 'Unlinked DDE group: ' + name);
        read(name);
        const dump = log(name + '.txt');
        assert.equal((await runOwned(grp, ['show', log(name)], { stdout: dump, timeout: 15000 })).exit, 0, name);
        if (item) assert(fs.readFileSync(dump, 'latin1').split(/\r?\n/).some(line => line.trimEnd().toUpperCase().endsWith(item)), 'Missing ' + item + ' in ' + name);
    }
    return { stage: result.readUInt16LE(0), transactions: result.readUInt16LE(2), groups: entries };
}

// Re-enter the installed Windows from COMMAND.COM. Every invocation starts
// with an empty PROGMAN.INI and writes its own receipts before the next one.
const sessions = [['PROFILE','3','APIS3'], ['DDE','s','DDEST'], ['DDE','3','DDEEN']];
export function profileBatch(win, addon) {
    assert(!fs.existsSync(path.join(win,'PTEST.INI')));
    const lines = ['cd \\windows', 'copy progman.ini original.ini >nul'];
    for (const [name,mode,dir] of sessions) {
        fs.mkdirSync(path.join(win,dir));
        const image = fs.readFileSync(path.join(repo,'assets/test',name+'.EXE'));
        const base = 'C:\\WINDOWS\\PATCH\\';
        assert(image.includes(base));
        for(let i=image.indexOf(base); i!==-1; i=image.indexOf(base,i+base.length))
            image.write(dir,i+base.length-6,'ascii');
        fs.writeFileSync(path.join(win,dir+'.EXE'),image,{flag:'wx'});
        execFileSync(addon('INI.EXE'), [path.join(win,'WIN.INI'),path.join(win,dir+'.INI'),
            'set','windows','run','C:\\WINDOWS\\'+dir+'.EXE'],{timeout:30000});
        lines.push('copy '+dir+'.INI WIN.INI >nul','type nul >PROGMAN.INI',
            'win /'+mode, 'cd \\windows', 'copy PROGMAN.INI '+dir+' >nul',
            'echo RETURNED>'+dir+'\\EXIT.TXT');
    }
    lines.push('copy original.ini PROGMAN.INI >nul');
    return lines.join('\r\n')+'\r\n';
}

export async function verifyWin31Profiles({ c, logs, addon }) {
    const win = path.join(c, 'WINDOWS');
    const grp = addon('GRP.EXE');
    await verifyWin31Groups(win, grp, path.join(logs,'groups-profile'),60000);
    for (const [name, mode, dir] of sessions) {
        const witness = name.toLowerCase();
        const out = path.join(logs, witness + '-' + mode);
        fs.mkdirSync(out);
        const log = file => path.join(out,file);
        const read = file => {
            const folder = file === 'PTEST.INI' ? win : path.join(win, dir);
            const bytes = fs.readFileSync(path.join(folder,file));
            fs.writeFileSync(log(file),bytes,{flag:'wx'});
            return bytes;
        };
        assert.equal(read('EXIT.TXT').toString('ascii').trim(), 'RETURNED');
        assert.equal(read('BOOT.BIN').length, 0);
        const ready = read('READY.BIN');
        assert.equal(ready.length, 10);
        assert.equal(ready.toString('ascii', 0, 4), 'W31C');
        const flags = ready.readUInt32LE(4), hwnd = ready.readUInt16LE(8);
        assert(hwnd);
        assert.equal(flags & 0x30, mode === '3' ? 0x20 : 0x10);
        const result = witness === 'profile' ? verifyProfile(read) : await verifyDde(read, log, grp, dir);
        writeJson(log('result.json'), { witness, mode, flags, hwnd, result });
    }
}
