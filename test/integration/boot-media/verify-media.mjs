import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';

function prepare(action, kit) {
    execFileSync(process.env.ComSpec, ['/d','/c',action + '.CMD'], {
        cwd:path.join(repo,'tools','windows-setup'), input:kit+'\r\n'
    });
}

function verifyWin3(name, kit, work) {
    const read = (dir, file) => fs.readFileSync(path.join(dir,file),'latin1');
    const expand = (dir, file, out) => {
        execFileSync('expand.exe',[path.join(dir,file),path.join(work,out)]);
        return read(work,out);
    };
    const compressed = name !== 'pwin32';
    const mouse = name === 'ewin31' ? 'MOUSE.DR_' : 'MOUSE.DRV';
    const system = name === 'ewin31' ? 'SYSTEM.SR_' : 'SYSTEM.SRC';
    const template = suffix => compressed
        ? expand(kit,system+suffix,suffix ? 'old' : 'new')
        : read(kit,system+suffix);
    assert.equal(compressed ? expand(kit,mouse,'mouse') : read(kit,mouse),read(path.join(repo,'assets/release/addon.drivers'),'MOUSE.DRV'));
    const disk = name === 'pwin32' ? 'D' : '8';
    const from = name === 'ewin30' ? '.\\PATCH' : 'PATCH';
    const prefix = (name === 'ewin30' ? '' : '    ') + disk + ':';
    const drivers = prefix + 'INSIGNIA.386\r\n' + prefix + 'MLTITASK.386\r\n';
    const inf = read(kit,'SETUP.INF');
    assert.equal(inf.split(drivers).length-1,name === 'ewin30' ? 2 : 1);
    assert.equal(inf.replaceAll(drivers,'').replace(disk+'='+from+',Patch,INSIGNIA.386\r\n',''),read(kit,'SETUP.INF.BAK'));
    assert.equal(template('').replace('device=INSIGNIA.386\r\ndevice=MLTITASK.386\r\n',''),template('.BAK'));
}

function checkConflicts(source, before) {
    const backup = path.join(source,'MOUSE.DRV.BAK');
    fs.writeFileSync(backup,'user',{flag:'wx'});
    assert.throws(()=>prepare('APPLY',source));
    assert.equal(fs.readFileSync(backup,'ascii'),'user');
    fs.unlinkSync(backup);
    const inf = path.join(source,'SETUP.INF');
    const saved = fs.readFileSync(inf);
    fs.writeFileSync(inf,'missing anchor');
    assert.throws(()=>prepare('APPLY',source));
    assert.equal(fs.readFileSync(inf,'ascii'),'missing anchor');
    fs.writeFileSync(inf,saved);
    assert.deepEqual(inventory(source),before);
}

function verifyMedia(name, source, root, kit, mark) {
    const before = inventory(source);
    mark('source');
    if (name === 'ewin30') checkConflicts(source,before);
    const original = fs.statSync(path.join(source,'SETUP.EXE'),{bigint:true}).ino;
    prepare('APPLY',source);
    fs.renameSync(source,kit);
    assert.equal(fs.statSync(path.join(kit,'SETUP.EXE'),{bigint:true}).ino,original);
    mark('apply');
    const work = fs.mkdtempSync(path.join(root,'media-'));
    try {
        const files = inventory(kit);
        const drivers = ['insignia.386','mltitask.386'];
        const edits = ['setup.inf',name==='ewin31'?'mouse.dr_':'mouse.drv',name==='ewin31'?'system.sr_':'system.src'];
        const expected = [...edits,...edits.map(k=>k+'.bak'),...drivers.map(f=>path.join('patch',f)),'patch',path.join('patch','undo.txt')];
        // Every original entry must survive. Check all remaining changes in one pass.
        for (const key of Object.keys(before)) assert(Object.hasOwn(files,key),key);
        assert.deepEqual(Object.keys(files).filter(k=>files[k]!==before[k]).sort(),expected.sort());
        for (const k of edits) assert.equal(files[k+'.bak'],before[k]);
        for (const file of drivers)
            assert.equal(files[path.join('patch',file)], hashFile(path.join(repo, 'assets/release/addon.drivers', file)));
        verifyWin3(name,kit,work);
        assert.throws(()=>prepare('APPLY',kit));
        if (name === 'ewin30') {
            const backup = path.join(kit, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare('UNAPPLY',kit), e => e.stdout.toString().includes('Modified backup'));
            fs.writeFileSync(backup, saved);
        }
        assert.deepEqual(inventory(kit),files);
        mark('checks');
    } finally {
        fs.rmSync(work, {recursive:true,force:true});
    }
    {
        const user = path.join(kit,'PATCH','USER.TXT');
        if (name === 'ewin30') fs.writeFileSync(user,'keep',{flag:'wx'});
        prepare('UNAPPLY',kit);
        if (name === 'ewin30') {
            assert.equal(fs.readFileSync(user,'ascii'),'keep');
            fs.unlinkSync(user);
            fs.rmdirSync(path.dirname(user));
        }
        assert.deepEqual(inventory(kit),before);
        console.log(name, Object.keys(before).length, 'entries restored in place');
    }
    prepare('APPLY',kit);
}

export function win3Archive(version) {
    const name = {30: 'ewin30', 31: 'ewin31', 32: 'pwin32'}[version];
    assert.equal(typeof name, 'string', 'Unknown Windows 3.x media version');
    return path.join(repo, 'assets/setups', name + '.zip');
}

export function prepareWin3Media(version, cwd, c) {
    const archive = win3Archive(version);
    const name = path.basename(archive, '.zip');
    const source = path.join(cwd, name);
    const durations = {};
    let previous = performance.now();
    function mark(phase) {
        const now = performance.now();
        durations[phase] = Math.round(now - previous);
        previous = now;
    }
    // Windows tar rejects the UTF-8 Chinese entry even when extracting HIMEM alone.
    execFileSync('powershell.exe', ['-NoProfile','-NonInteractive','-Command',[
        "$ErrorActionPreference='Stop'",
        'Add-Type -AssemblyName System.IO.Compression.FileSystem',
        '[IO.Compression.ZipFile]::ExtractToDirectory($env:KIT_ZIP,$pwd.Path)',
        version === '32' ? "[IO.File]::Copy((Join-Path $pwd.Path 'pwin32/HIMEM.SYS'),$env:HIMEM)" :
            "$dos=[IO.Compression.ZipFile]::OpenRead($env:DOS_ZIP);" +
            "try { [IO.Compression.ZipFileExtensions]::ExtractToFile($dos.GetEntry('pwin32/HIMEM.SYS'),$env:HIMEM); if ($env:MINI_VGA) { [IO.Compression.ZipFileExtensions]::ExtractToFile($dos.GetEntry('pwin32/VGA.DRV'),$env:MINI_VGA) } } finally { $dos.Dispose() }"
    ].join(';')], {cwd, env:{...process.env,
        KIT_ZIP:archive, MINI_VGA:version==='31'?path.join(c,'VGAMINI.DRV'):'',
        DOS_ZIP:win3Archive('32'), HIMEM:path.join(c,'HIMEM.SYS')}});
    mark('extract');
    verifyMedia(name, source, cwd, path.join(c, 'KIT'), mark);
    for (const [phase, ms] of Object.entries(durations)) console.log(name, phase, 'ms', ms);
}
