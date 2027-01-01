import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { shellLinkPrefix } from '../../support/addon-format-evidence.mjs';
import { withScratchDirectory } from '../../support/fixture-process.mjs';
import { execFile } from '../../support/integration-process.mjs';

import { testRoot } from '../../support/output-path.mjs';
import { groupFixture, shccFixture } from '../../addon/tools-exe/records.mjs';

// Two SHCC keys in one bucket. Keep the value with the similar DBCS prefix
// independent of the path being relocated.
function registry(first, second) {
    const table = [[0,2,0,0], [4,0,0,0], [3,0,4,6], [0,0,5,7], [5,1,1,2], [6,1,1,5],
        [7,1,first.length,8], [1,1,second.length,10 + first.length]];
    return shccFixture(table, Buffer.concat([Buffer.from('\x09\0a\x0b\0b\x0d\0'), first, Buffer.from([15,0]), second]));
}

function snapshot(root) {
    return Object.fromEntries(fs.readdirSync(root, {recursive:true,withFileTypes:true})
        .filter(e => e.isFile()).map(e => {
            const file = path.join(e.parentPath,e.name);
            return [path.relative(root,file),fs.readFileSync(file)];
        }));
}

export function winpathChecks(bin, lease) {
    async function tool(name, ...args) {
        const { stdout } = await execFile(path.join(bin, name + '.exe'), args, { timeout: 30000, encoding: 'buffer' });
        return stdout;
    }
    const work = testRoot('L1');
    const cases = [['30',1252],['31',1252],['31',932],['32',936]];
    return [
        ...cases.map(([version, cp]) => lease(() => withScratchDirectory('reloc',
            root => relocate(tool,root,version,cp), work), 'winpath-' + version + '-' + cp)),
        lease(() => withScratchDirectory('links', root => verifyLinks(tool, path.join(root,'TEST.LNK')), work), 'winpath-links')
    ];
}

async function relocate(tool, root, version, cp) {
    const file = name => path.join(root,name);
    const args = ['--codepage',String(cp)];
    const seed = Buffer.concat([Buffer.from('C:\\'), cp === 932 ? Buffer.from('8141','hex') :
        cp === 936 ? Buffer.from('d6d0cec4','hex') : Buffer.from('OLD')]);
    const marker = cp === 932 ? Buffer.from('815c','hex') : Buffer.from('marker');
    const markerName = cp === 932 ? new TextDecoder('shift_jis').decode(marker) : 'marker';
    fs.writeFileSync(file(markerName + '.bin'), 'marker');
    const ini = prefix => Buffer.concat([Buffer.from('[Groups]\r\nGroup1='), prefix, Buffer.from('\\'), marker, Buffer.from('.bin\r\n')]);
    fs.writeFileSync(file('PROGMAN.INI'), ini(seed));
    const suffix = cp === 1252 ? '\\PROGRAM.EXE /x' : '\\RUN.EXE';
    const keep = cp === 932 ? Buffer.concat([Buffer.from('C:\\'), Buffer.from('8161','hex'), Buffer.from('\\KEEP.EXE')]) : Buffer.from('KEEP');
    if (version !== '30')
        fs.writeFileSync(file('REG.DAT'), registry(Buffer.concat([seed,Buffer.from(suffix)]), keep));
    if (cp === 936) {
        const old = await tool('winpath','discover',version,root,...args);
        assert.equal(old.toString('latin1').trimEnd(),'OLD_ROOT=' + seed.toString('latin1'));
    }
    const system = version === '31' && cp === 1252 && await programGroup(tool,file);
    const before = snapshot(root);
    await tool('winpath','apply',version,root,...args);
    assert.deepEqual(fs.readFileSync(file('PROGMAN.INI')),ini(Buffer.from(root)));
    if (version !== '30') {
        const rows = (await tool('reg','list',file('REG.DAT'),'0','3',...args)).toString('ascii').trimEnd().split(/\r?\n/);
        assert.equal(rows.pop(),'NEXT\tEND');
        assert.match(rows.shift(),/^HIVE\t/);
        assert.deepEqual(rows.map(line => {
            const [, , , key, name, value] = line.split('\t');
            return [Buffer.from(key,'hex').toString(), name, Buffer.from(value,'hex')];
        }), [['a','',Buffer.from(root+suffix)], ['b','',keep]]);
    } else {
        await assert.rejects(tool('winpath','undo','31',root), {code:1});
        assert(fs.statSync(file('.WINPATH/JOURNAL')).isFile());
    }
    if (system) await verifyProgramGroup(tool,root,file,system);
    await tool('winpath','undo',version,root,...(system ? args : []));
    assert.deepEqual(snapshot(root), before);
    assert(!fs.existsSync(file('.WINPATH')));
    console.log('PASS WINPATH',version,cp,'relocation and exact undo');
}

async function programGroup(tool, file) {
    const system = '; keep C:\\OLD\\comment !%&\r\n[s]\n  file = "C:\\OLD\\program.exe"  ; keep C:\\OLD\\comment\n' +
        'file=C:\\OLDish\\unchanged\n;file=C:\\OLD\\disabled.exe\nend=no-newline';
    fs.writeFileSync(file('SYSTEM.INI'), system);
    await tool('pif', 'create', file('TEST.PIF'), '--title', 'Test', '--program', 'C:\\OLD\\TEST.EXE', '--directory', 'C:\\OLD',
        '--arguments', '', '--config', 'C:\\OLD\\CONFIG.NT', '--autoexec', 'C:\\OLD\\AUTOEXEC.NT');
    fs.writeFileSync(file('MAIN.GRP'), groupFixture('"C:\\OLD\\CONTROL.EXE" /x C:\\OLDish', 1));
    return system;
}

async function verifyProgramGroup(tool, root, file, system) {
    const expected = system.replace('"C:\\OLD\\program.exe"', () => '"' + root + '\\program.exe"')
        .replace(';file=C:\\OLD\\disabled.exe', () => ';file=' + root + '\\disabled.exe');
    assert.equal(fs.readFileSync(file('SYSTEM.INI')).toString(), expected);
    assert.equal((await tool('grp', 'get', file('MAIN.GRP'), 1, 'program')).toString().trim(), '"' + root + '\\CONTROL.EXE" /x C:\\OLDish');
    const pif = (await tool('pif', 'show', file('TEST.PIF'))).toString().split(/\r?\n/);
    assert(pif.includes('PROGRAM=' + root + '\\TEST.EXE') && pif.includes('CONFIG=' + root + '\\CONFIG.NT'));

    const journal = file('.WINPATH/JOURNAL');
    const live = snapshot(root);
    const saved = fs.readFileSync(journal);
    fs.writeFileSync(journal, saved.subarray(0, -1));
    await assert.rejects(tool('winpath','undo','31',root), {code:1});
    fs.writeFileSync(journal, saved);
    assert.deepEqual(snapshot(root), live);
}

async function verifyLinks(tool, target) {
    await tool('lnk', 'create', target, '--target', 'C:\\OTHER\\APP.EXE', '--directory', 'C:\\ÄLD\\DIR',
        '--icon', 'C:\\ÄLDish\\ICON.ICO', '--description', 'preserve', '--arguments', 'argument');
    const before = fs.readFileSync(target);
    await tool('winpath', 'relocate-file', target, 'C:\\äld', 'D:\\NEW');
    const shown = (await tool('lnk', 'show', target)).toString('utf8').split(/\r?\n/);
    for (const field of ['TARGET=C:\\OTHER\\APP.EXE', 'DIRECTORY=D:\\NEW\\DIR',
        'ICON=C:\\ÄLDish\\ICON.ICO', 'DESCRIPTION=preserve', 'ARGUMENTS=argument']) assert(shown.includes(field), field);
    const after = fs.readFileSync(target);
    assert.deepEqual(shellLinkPrefix(after), shellLinkPrefix(before));
    await tool('winpath', 'relocate-file', target, 'Z:\\NOTFOUND', 'D:\\NEW');
    assert.deepEqual(fs.readFileSync(target), after);
    console.log('PASS LNK independent fields, Unicode case, prefix boundary, target structure and no-op identity');
}
