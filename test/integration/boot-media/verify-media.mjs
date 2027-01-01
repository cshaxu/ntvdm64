import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';

function prepare(action, source, output) {
    const cmd = action === 'apply' ? 'APPLY.CMD' : 'UNAPPLY.CMD';
    const answers = path.join(path.dirname(output),'answers.txt');
    fs.writeFileSync(answers,source+'\r\n'+output+'\r\n');
    const fd=fs.openSync(answers,'r');
    try {
        execFileSync(process.env.ComSpec, ['/d','/c',cmd], {
            cwd:path.join(repo,'tools','win3x-setup'), stdio:[fd,'pipe','pipe']
        });
    } finally { fs.closeSync(fd); }
}
function verifyWin3(name, source, kit, work) {
    const read = (dir, file) => fs.readFileSync(path.join(dir,file),'latin1');
    const expand = (dir, file, out) => {
        execFileSync('expand.exe',[path.join(dir,file),path.join(work,out)]);
        return read(work,out);
    };
    const compressed = name !== 'pwin32';
    const mouse = name === 'ewin31' ? 'MOUSE.DR_' : 'MOUSE.DRV';
    const template = dir => compressed
        ? expand(dir,name === 'ewin31' ? 'SYSTEM.SR_' : 'SYSTEM.SRC',dir === source ? 'old' : 'new')
        : read(dir,'SYSTEM.SRC');
    assert.equal(compressed ? expand(kit,mouse,'mouse') : read(kit,mouse),read(path.join(repo,'assets/release'),'MOUSE.DRV'));
    const drivers = name === 'ewin30' ? /4:INSIGNIA\.386\r\n4:MLTITASK\.386\r\n/g :
        /    1:INSIGNIA\.386\r\n    1:MLTITASK\.386\r\n/g;
    const inf = read(kit,'SETUP.INF');
    assert.equal(inf.match(drivers)?.length,name === 'ewin30' ? 2 : 1);
    assert.equal(inf.replace(drivers,''),read(source,'SETUP.INF'));
    assert.equal(template(kit).replace('device=INSIGNIA.386\r\ndevice=MLTITASK.386\r\n',''),template(source));
}
function verifyMedia(name, source, root, destination, mark) {
    const before = inventory(source);
    mark?.('source');
    const work = fs.mkdtempSync(path.join(root, 'media-'));
    const kit = path.join(work, 'kit');
    const moved = destination;
    // Relocation vacates both the original staging and output names.
    const restored = kit;
    try {
        prepare('apply', source, kit);
        fs.renameSync(kit, moved);
        assert(!fs.existsSync(kit) && !fs.existsSync(kit + '.staging'));
        mark?.('apply');
        const files = inventory(moved);
        const drivers = ['insignia.386','mltitask.386'];
        const edits = ['setup.inf',name==='ewin31'?'mouse.dr_':'mouse.drv',name==='ewin31'?'system.sr_':'system.src'];
        const expected = [...edits,...edits.map(k=>k+'.bak'),...drivers,'patch',path.join('patch','undo.txt')];
        // Every original entry must survive. Check all remaining changes in one pass.
        for (const key of Object.keys(before)) assert(Object.hasOwn(files,key),key);
        assert.deepEqual(Object.keys(files).filter(k=>files[k]!==before[k]).sort(),expected.sort());
        for (const k of edits) assert.equal(files[k+'.bak'],before[k]);
        for (const file of drivers)
            assert.equal(files[file], hashFile(path.join(repo, 'assets/release', file)));
        verifyWin3(name,source,moved,work);
        assert.throws(()=>prepare('apply',moved,restored));
        assert(!fs.existsSync(restored));
        if (name === 'ewin30') {
            const backup = path.join(moved, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare('restore', moved, restored), e => e.stdout.toString().includes('Modified backup'));
            assert(!fs.existsSync(restored));
            fs.writeFileSync(backup, saved);
        }
        mark?.('checks');
        prepare('restore', moved, restored);
        mark?.('restore');
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        mark?.('compare');
        console.log(name, Object.keys(before).length, 'entries, restored');
    } finally {
        fs.rmSync(work, {recursive: true, force: true});
    }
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
    mark('cleanup');
    for (const [phase, ms] of Object.entries(durations)) console.log(name, phase, 'ms', ms);
}
