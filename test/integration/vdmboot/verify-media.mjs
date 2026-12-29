import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { freshEvidence, fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';

const media = { win3:['ewin30','ewin31','pwin32'], win9x:['pwin95','pwin98','pwinme'] };
const win3 = name => media.win3.includes(name);
function prepare(product, name, action, source, output) {
    const cmd = action === 'apply' ? 'APPLY.CMD' : 'UNAPPLY.CMD';
    const answers = path.join(path.dirname(output),'answers.txt');
    fs.writeFileSync(answers,source+'\r\n'+output+'\r\n');
    const fd=fs.openSync(answers,'r');
    try {
        execFileSync(process.env.ComSpec, ['/d','/c',cmd], {
            cwd:path.join(win3(name)?repo:product,'tools',win3(name)?'win3x-setup':'win9x-setup'), stdio:[fd,'pipe','pipe']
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
function verify9x(name, kit, work, files, before) {
    const [inf,sys] = {pwin95:['precopy2.cab','win95_10.cab'],
        pwin98:['precopy3.cab','base6.cab'],pwinme:['precopy1.cab','base2.cab']}[name];
    const edits = ['mini1.cab',inf,sys];
    const expected = [...edits,...edits.map(k=>k+'.bak'),'insignia.386','mltitask.386','w9xlfn.386','patch',path.join('patch','undo.txt')];
    assert.deepEqual(Object.keys(files).filter(k=>files[k]!==before[k]).sort(),expected.sort());
    for (const k of edits) assert.equal(files[k+'.bak'],before[k]);
    const cab = (...args)=>execFileSync(path.join(repo,'assets/release/CAB.EXE'),args,{stdio:'pipe'});
    const scan=cab('scan',kit).toString();
    const size=fs.statSync(path.join(repo,'assets/release/MOUSE.DRV')).size;
    for(const file of ['mini1.cab',sys]) assert(scan.toLowerCase().includes('\t'+file+'\tmouse.drv\t'+size));
    cab('extract',path.join(kit,'PRECOPY1.CAB'),path.join(work,'pre'));
    const read=file=>fs.readFileSync(path.join(work,'pre/files',file),'latin1');
    const setup=read('setupc.inf');
    if (name==='pwin95') {
        assert.match(setup,/^CmdDelete=win\r?\nCmdAdd=win\.com,\/D:F\r?$/m);
        assert.doesNotMatch(setup,/^esdi_506\.pdr\r?$/im);
        assert.match(setup,/^\[ios\.files\]\r?$/im);
    }
    assert.match(setup,/^CopyFiles\s*=\s*NewWin\.Shared.*,\s*VDMBoot\.Files\s*$/m);
    assert.match(setup,/^\[VDMBoot.Files\]\r?\nINSIGNIA\.386\r?\nMLTITASK\.386\r?\nW9XLFN\.386/m);
    for(const driver of ['INSIGNIA.386','MLTITASK.386','W9XLFN.386']) {
        assert(setup.includes('system.ini,386Enh,,"device='+driver+'"'));
        assert(read('layout.inf').includes(driver+'=0,,'+fs.statSync(path.join(kit,driver)).size));
    }
}

function verifyMedia(name, source, root, product, destination, mark) {
    const before = inventory(source);
    mark?.('source');
    const work = fs.mkdtempSync(path.join(root, 'media-'));
    const kit = path.join(work, 'kit');
    const moved = destination ?? path.join(work, 'other');
    // Relocation vacates both the original staging and output names.
    const restored = win3(name) ? kit : path.join(work, 'restored');
    try {
        prepare(product, name, 'apply', source, kit);
        fs.renameSync(kit, moved);
        assert(!fs.existsSync(kit) && !fs.existsSync(kit + '.staging'));
        mark?.('apply');
        const files = inventory(moved);
        for (const file of ['setup.exe','command.com']) assert.equal(files[file], before[file]);
        for (const file of ['setup.cmd','win.cmd','setup.pif','autoexec.bat','config.sys'])
            assert.equal(files[file], before[file]);
        for (const file of ['insignia.386','mltitask.386',...(win3(name)?[]:['w9xlfn.386'])])
            assert.equal(files[file], hashFile(path.join(product, 'assets/release', file)));
        if (win3(name)) {
            verifyWin3(name,source,moved,work);
            const edits = ['setup.inf',name==='ewin31'?'mouse.dr_':'mouse.drv',name==='ewin31'?'system.sr_':'system.src'];
            const expected = [...edits,...edits.map(k=>k+'.bak'),'insignia.386','mltitask.386','patch',path.join('patch','undo.txt')];
            assert.deepEqual(Object.keys(files).filter(k=>files[k]!==before[k]).sort(),expected.sort());
            for (const k of edits) assert.equal(files[k+'.bak'],before[k]);
            assert.throws(()=>prepare(product,name,'apply',moved,restored));
            assert(!fs.existsSync(restored));
        }
        else verify9x(name,moved,work,files,before);
        if (name === 'ewin30') {
            const backup = path.join(moved, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare(product, name, 'restore', moved, restored), e => e.stdout.toString().includes('Modified backup'));
            assert(!fs.existsSync(restored));
            fs.writeFileSync(backup, saved);
        }
        mark?.('checks');
        prepare(product, name, 'restore', moved, restored);
        mark?.('restore');
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        mark?.('compare');
        if (!win3(name)) {
            const changes = fs.readFileSync(path.join(moved, 'PATCH/UNDO.TXT'), 'utf8');
            fs.writeFileSync(path.join(root, name + '.txt'), changes);
        }
        console.log(name, Object.keys(before).length, 'entries, restored');
    } finally {
        fs.rmSync(work, {recursive: true, force: true});
    }
}

export function win3Archive(version) {
    const name = version === '32' ? 'pwin32' : 'ewin' + version;
    assert(win3(name));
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
    verifyMedia(name, source, cwd, repo, path.join(c, 'KIT'), mark);
    mark('cleanup');
    for (const [phase, ms] of Object.entries(durations)) console.log(name, phase, 'ms', ms);
}

if (import.meta.main) {
    const { MediaRoot, RunRoot, AddonRoot } = fixtureOptions(['MediaRoot', 'RunRoot'], ['AddonRoot']);
    const root = freshEvidence('OutputRoot',['--output-root',RunRoot]);
    const product=AddonRoot ? root : repo;
    if(AddonRoot) {
        fs.cpSync(path.join(repo,'tools/win9x-setup'),path.join(root,'tools/win9x-setup'),{recursive:true});
        const bin=path.join(root,'assets/release');
        fs.mkdirSync(bin,{recursive:true});
        for(const file of ['ini.exe','cab.exe','hash.exe','mouse.drv','mltitask.386','insignia.386','w9xlfn.386']) {
            const from=['insignia.386','w9xlfn.386'].includes(file)
                ?path.join(AddonRoot,path.parse(file).name):path.join(repo,'assets/release');
            fs.copyFileSync(path.join(from,file),path.join(bin,file));
        }
    }
    for (const name of media.win9x)
        verifyMedia(name, path.resolve(MediaRoot, name), root, product);
}
