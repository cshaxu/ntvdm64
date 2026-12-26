import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';

const { MediaRoot, RunRoot, EarlyOnly, AddonRoot } = fixtureOptions(['MediaRoot', 'RunRoot'], ['EarlyOnly','AddonRoot']);
function inventory(dir) {
    const result = {};
    for (const name of fs.readdirSync(dir, { recursive: true })) {
        const file = path.join(dir, name);
        result[name.toLowerCase()] = fs.statSync(file).isDirectory() ? '/' : hashFile(file);
    }
    return result;
}
function patch(name, command, dir) {
    execFileSync(process.env.ComSpec, ['/d', '/c', command + '.CMD'], {
        cwd: path.join(repo, 'tools', name.slice(1) + '-setup'), input: dir + '\r\n\r\n', stdio: 'pipe'
    });
}
const win3 = name => ['ewin30','ewin31','pwin32'].includes(name);
function prepare(name, action, source, output) {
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
const root = path.resolve(RunRoot);
fs.mkdirSync(root);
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
for (const name of ['ewin101','ewin203','ewin30','ewin31','pwin32','pwin95','pwin98','pwinme']) {
    const early = name === 'ewin101' || name === 'ewin203';
    if (EarlyOnly && !early) continue;
    const source = path.resolve(MediaRoot, name);
    const before = inventory(source);
    const work = fs.mkdtempSync(path.join(root, 'media-'));
    const kit = path.join(work, 'kit');
    const moved = path.join(work, 'other');
    const restored = path.join(work, 'restored');
    try {
        if (early) {
            fs.cpSync(source, kit, {recursive:true});
            patch(name, 'APPLY', kit);
            const once = inventory(kit);
            patch(name, 'APPLY', kit);
            assert.deepEqual(inventory(kit), once);
        } else prepare(name, 'apply', source, kit);
        fs.renameSync(kit, moved);
        const files = inventory(moved);
        if (early) {
            const additions = ['mouse.drv','mouse.drv.bak','patch',
                ...['setup.cmd','win.cmd','ph16hlpr.cmd','pehook16.exe','pif.exe','setver.exe','hash.exe','ini.exe']
                    .map(file => path.join('patch',file))];
            assert.deepEqual(Object.keys(files).filter(k => files[k] !== before[k]).sort(), additions.sort());
            assert.equal(files['mouse.drv.bak'], before['mouse.drv']);
            assert.equal(files[path.join('patch','pehook16.exe')], hashFile(path.join(repo,'assets/release/pehook16.exe')));
        }
        for (const file of ['setup.exe','command.com']) assert.equal(files[file], before[file]);
        for (const file of ['setup.cmd','win.cmd','setup.pif','autoexec.bat','config.sys'])
            assert.equal(files[file], before[file]);
        for (const file of early ? ['mouse.drv'] : ['insignia.386','mltitask.386',...(win3(name)?[]:['w9xlfn.386'])])
            assert.equal(files[file], hashFile(path.join(early||win3(name)?repo:product, 'assets/release', file)));
        if (win3(name)) {
            verifyWin3(name,source,moved,work);
            const edits = ['setup.inf',name==='ewin31'?'mouse.dr_':'mouse.drv',name==='ewin31'?'system.sr_':'system.src'];
            const expected = [...edits,...edits.map(k=>k+'.bak'),'insignia.386','mltitask.386','patch',path.join('patch','undo.txt')];
            assert.deepEqual(Object.keys(files).filter(k=>files[k]!==before[k]).sort(),expected.sort());
            for (const k of edits) assert.equal(files[k+'.bak'],before[k]);
            assert.throws(()=>prepare(name,'apply',moved,restored));
            assert(!fs.existsSync(restored));
        }
        if (!early && !win3(name)) verify9x(name,moved,work,files,before);
        if (name === 'ewin30') {
            const backup = path.join(moved, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare(name, 'restore', moved, restored), e => e.stdout.toString().includes('Modified backup'));
            assert(!fs.existsSync(restored));
            fs.writeFileSync(backup, saved);
        }
        if (early) {
            fs.cpSync(moved, restored, {recursive:true});
            patch(name, 'UNAPPLY', restored);
        } else prepare(name, 'restore', moved, restored);
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        if (early || win3(name)) fs.renameSync(moved, path.join(root,name));
        else {
            const changes = fs.readFileSync(path.join(moved, 'PATCH/UNDO.TXT'), 'utf8');
            fs.writeFileSync(path.join(root, name + '.txt'), changes);
        }
        console.log(name, Object.keys(before).length, 'entries, restored');
    } finally {
        fs.rmSync(work, {recursive: true, force: true});
    }
}
