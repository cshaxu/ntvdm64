import { testRoot } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { withScratchDirectory, hashBytes, repo, runOwned } from '../../support/fixture-process.mjs';
import { groupFixture, cregFixture } from '../../addon/tools-exe/records.mjs';
import { bitmap, stream } from '../../addon/tools-exe/winlogo/fixture.mjs';

// Exercise real executable and filesystem boundaries once. L0 owns the
// malformed vectors, command grammar, binary layouts and multi-volume limits.
export function verifyTools() {
    return withScratchDirectory('cli', verify, testRoot('L1'));
}

async function verify(root) {
    assert(process.env.NTVDM_SUITE_DESKTOP);
    const at = name => path.join(root,name);
    const tools = new Set();
    async function invoke(id, args, success = true) {
        const file = id.includes('.') ? path.join(process.env.SystemRoot, 'System32', id)
            : path.join(repo, 'build/.ninja/addon', id, id + '.exe');
        const capture = {};
        const start = performance.now();
        const {exit} = await runOwned(file, args, {capture, timeout:30000});
        if (process.env.NTVDM_TRACE_ENTRY) console.log('CLI', id, 'ms', Math.round(performance.now() - start));
        assert.equal(exit === 0, success, [id,...args,exit,capture.stderr].join(' '));
        tools.add(id);
        return capture.stdout.trim();
    }

    const source = at('media');
    fs.mkdirSync(source);
    const ini = path.join(source,'PROGMAN.INI'), grp = path.join(source,'MAIN.GRP');
    fs.writeFileSync(grp,groupFixture());
    fs.writeFileSync(ini,'[Groups]\r\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
    assert.equal(await invoke('winpath',['discover','31',source]),'OLD_ROOT=O:\\OLD');
    const changed = at('中文.ini');
    const edit = [ini,changed,'set','Groups','Group1','C:\\WINDOWS\\MAIN.GRP'];
    await invoke('ini',edit);
    await invoke('ini',edit,false);
    assert.equal(await invoke('ini',['get',changed,'Groups','Group1']),edit.at(-1));

    await invoke('grp',['set',grp,'1','name','Updated']);
    const owner = grp+'.grp-tmp';
    fs.writeFileSync(owner,'owner',{flag:'wx'});
    await invoke('grp',['set',grp,'1','name','Refused'],false);
    assert.equal(fs.readFileSync(owner,'utf8'),'owner');
    assert.equal(await invoke('grp',['get',grp,'1','name']),'Updated');
    fs.unlinkSync(owner);

    const link = path.join(source,'EDITOR.LNK');
    const create = ['create',link,'--target','C:\\WINDOWS\\NOTEPAD.EXE'];
    await invoke('lnk',create);
    const original = fs.readFileSync(link);
    await invoke('lnk',create,false);
    assert.deepEqual(fs.readFileSync(link),original);
    const reg = path.join(source,'SYSTEM.DAT');
    const hive = cregFixture();
    fs.writeFileSync(reg,hive);
    const row = (await invoke('reg',['list',reg,'0','1'])).split(/\r?\n/)[1].split('\t');
    const script = at('change.tsv');
    fs.writeFileSync(script,'HIVE\t'+hashBytes(hive).toLowerCase()+'\n'+
        ['SET',row[1],row[2],row[2],row[5],'6e657700'].join('\t')+'\n');
    const candidate = at('candidate.dat');
    await invoke('reg',['batch',reg,candidate,script]);
    assert.match(await invoke('reg',['list',candidate,'0','1']),/\t6e657700/i);
    assert.deepEqual(fs.readFileSync(reg),hive);

    const image = bitmap(), compressed = at('IO.SYS'), logo = path.join(source,'LOGO.BMP');
    fs.writeFileSync(compressed,stream(image));
    await invoke('winlogo',[compressed,logo]);
    assert.deepEqual(fs.readFileSync(logo),image);

    const record = await invoke('reg.exe',['query','HKLM\\SYSTEM\\CurrentControlSet\\Control\\Nls\\CodePage','/v','OEMCP']);
    const [,oem] = /^\s*OEMCP\s+REG_SZ\s+(\d+)\s*$/m.exec(record);
    const pif = path.join(source,'RUN.PIF'), explicit = at('OEM.PIF');
    const title = new Map([['932','中'],['936','中'],['949','中'],['950','中'],['866','Ж'],['857','ü'],
        ['869','Ω'],['874','ก'],['720','م'],['737','Ω'],['775','ä'],['862','א'],['864','م']]).get(oem) ?? 'é';
    const fields = ['--title',title,'--program','C:\\APP.EXE','--directory','C:\\','--arguments','','--config','','--autoexec',''];
    await invoke('pif',['create',pif,...fields]);
    await invoke('pif',['create',explicit,...fields,'--codepage',oem]);
    const expected = fs.readFileSync(pif);
    assert.deepEqual(fs.readFileSync(explicit),expected);
    assert.equal(await invoke('hash',[pif]),hashBytes(expected));

    const packed = at('packed'), extracted = at('extracted');
    await invoke('cab',['pack',source,packed,'--cab-size','65536']);
    await invoke('cab',['extract',path.join(packed,'data01.cab'),extracted]);
    for (const name of fs.readdirSync(source))
        assert.deepEqual(fs.readFileSync(path.join(extracted,'files',name)),fs.readFileSync(path.join(source,name)),name);
    const szdd = at('RUN.PI_'), restored = at('RESTORED.PIF');
    await invoke('szdd',[pif,szdd]);
    await invoke('expand.exe',[szdd,restored]);
    assert.deepEqual(fs.readFileSync(restored),expected);
    assert.deepEqual(fs.readFileSync(pif),expected);
    console.log(JSON.stringify({tools:[...tools]}));
}
