import { addonPath } from '../../support/release-path.mjs';
import assert from 'node:assert/strict';
import { crc32 } from 'node:zlib';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { freshEvidence, fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';
import { verifyOriginalStreams, verifyCabinetRejection } from '../tools/setup/cabinet.mjs';
import { configureWindows, dlls, drivers, kit, runSetupScript as run } from './win9x-handoff.mjs';

const media = {pwin95:'WIN95_03.CAB', pwin98:'CATALOG4.CAB', pwinme:'BASE2.CAB'};
const release = file => addonPath(path.join(repo, 'assets/release'),file);

function handoff(work, moved, name) {
    const runtime = path.join(work, 'boot');
    const disk = path.dirname(moved);
    const win = path.join(disk, 'WINALT');
    const system = path.join(win, 'SYSTEM');
    fs.mkdirSync(system, {recursive:true});
    fs.mkdirSync(runtime);
    for (const file of ['VDMBOOT.COM','VDMFAT.DLL']) fs.copyFileSync(release(file),path.join(runtime,file));
    for (const file of ['IO.SYS','MSDOS.SYS','COMMAND.COM']) fs.writeFileSync(path.join(disk,file),file);
    for (const file of ['WIN.COM','WININIT.EXE','WININIT.INI']) fs.writeFileSync(path.join(win,file),file);
    const ini = path.join(win,'SYSTEM.INI');
    const original = '[boot]\r\nmouse.drv=mouse.drv\r\n[386Enh]\r\nmouse=*vmouse,msmouse.vxd\r\ndevice=KEEP.386\r\n';
    fs.writeFileSync(ini,original);
    const configure = guest => configureWindows(runtime,moved,disk,guest);
    assert.throws(()=>configure('D:\\WINALT'),e=>e.status===2 && /guest drive C/.test(e.stdout));
    assert.equal(fs.readFileSync(ini,'latin1'),original);
    if (name==='pwin95') {
        const conflict = path.join(runtime,'W9XTIMER.DLL');
        fs.writeFileSync(conflict,'keep');
        assert.throws(()=>configure('C:\\WINALT'),e=>e.status===4);
        assert.equal(fs.readFileSync(conflict,'ascii'),'keep');
        assert.equal(fs.readFileSync(ini,'latin1'),original);
        assert.deepEqual(fs.readdirSync(system),[]);
        assert(!fs.existsSync(path.join(runtime,'W9XLFN.DLL')));
        fs.unlinkSync(conflict);
    }
    configure('C:\\WINALT');
    const text = fs.readFileSync(ini,'latin1');
    assert.match(text,name==='pwinme'?/^mouse=VMD\.VXD\r?$/im:/^mouse=\*vmd\r?$/im);
    if (name==='pwinme') assert.equal(hashFile(path.join(system,'VMD.VXD')),hashFile(path.join(kit,'VMD.VXD')));
    configure('C:\\WINALT');
    assert.equal(fs.readFileSync(ini,'latin1'),text);
    assert.match(text,/^device=KEEP\.386\r?$/im);
    assert.deepEqual(text.split(/\r?\n/).filter(s=>/^device=/i.test(s)).map(s=>s.slice(7).toUpperCase())
        .filter(name=>drivers.includes(name)), drivers);
    for (const file of drivers) assert.equal(hashFile(path.join(system,file)),hashFile(release(file)));
    for (const file of dlls) {
        assert.equal(hashFile(path.join(runtime,file)),hashFile(release(file)));
        assert(!fs.existsSync(path.join(system,file)));
    }
    for (const file of ['IO.SYS','MSDOS.SYS','COMMAND.COM']) assert.equal(fs.readFileSync(path.join(disk,file),'ascii'),file);
    assert(!fs.existsSync(path.join(win,'PATCH')));
}

function verifyCrc(original, updated, source, moved) {
    let rows = 0, changed = 0, active = false;
    const expected = fs.readFileSync(original,'latin1').replace(/^[^\r\n]+/gm, line => {
        if (line.startsWith('[')) active = line.toLowerCase() === '[setup.cabs.crc]';
        if (!active || line.startsWith('[') || line.startsWith(';')) return line;
        const [, file, value] = /^([\w.-]+\.cab),(\d+)$/i.exec(line);
        assert.equal(crc32(fs.readFileSync(path.join(source,file))) & 65535, Number(value));
        const next = crc32(fs.readFileSync(path.join(moved,file))) & 65535;
        ++rows;
        if (next !== Number(value)) ++changed;
        return file + ',' + next;
    });
    assert.equal(rows,23);
    assert.equal(changed,1);
    assert.equal(fs.readFileSync(updated,'latin1'),expected);
}

function cabinets(name, source, moved, work) {
    const cab = (...args)=>execFileSync(release('CAB.EXE'),args,{stdio:'pipe',maxBuffer:8*1024*1024});
    const scan = cab('scan',moved).toString().toLowerCase();
    const mouse = fs.statSync(release('MOUSE.DRV')).size;
    for (const file of ['mini1.cab', {pwin95:'win95_10.cab',pwin98:'base6.cab',pwinme:'base2.cab'}[name]])
        assert(scan.includes('\t'+file+'\tmouse.drv\t'+mouse),file);
    for (const head of ['MINI.CAB',media[name],'PRECOPY1.CAB']) {
        const out = path.join(work,head+'-out');
        cab('extract',path.join(moved,head),out);
        const file = leaf=>path.join(out,'files',leaf);
        if (head!=='PRECOPY1.CAB') assert.equal(hashFile(file('mouse.drv')),hashFile(release('MOUSE.DRV')));
        else {
            const layout = fs.readFileSync(file(name==='pwin95'?'layout.inf':'layout2.inf'),'latin1');
            const disk = {pwin95:10,pwin98:6,pwinme:2}[name];
            const row = /^mouse\.drv\s*=\s*([^\r\n]+)/im.exec(layout)[1].split(',');
            assert.equal(Number(row[0]),disk);
            assert.equal(Number(row[2]),mouse);
            assert(!row[3]);
            const setup = fs.readFileSync(file('setupc.inf'),'latin1');
            assert.doesNotMatch(setup,/VDMBoot\.Files|device=(INSIGNIA|MLTITASK|W9XLFN|W9XTIMER)\.386/i);
            if (name==='pwin95') {
                assert.match(setup,/^CmdDelete=win\r?\nCmdAdd=win\.com,\/D:F\r?$/m);
                assert.doesNotMatch(setup,/^esdi_506\.pdr\r?$/im);
                assert.match(setup,/^\[ios\.files\]\r?$/im);
            }
        }
        if (head==='PRECOPY1.CAB' || (name==='pwin98' && head===media[name])) {
            const old = path.join(work,head+'-old');
            cab('extract',path.join(source,head),old);
            if (name==='pwinme') verifyCrc(path.join(old,'files/predrv.inf'),file('predrv.inf'),source,moved);
            assert.equal(hashFile(file('command.com')),hashFile(path.join(old,'files/command.com')));
        }
    }
}

function verify(name, source, root) {
    const start = performance.now();
    const before = inventory(source);
    const work = fs.mkdtempSync(path.join(root,'media-'));
    const copy = path.join(work,'copy');
    const moved = path.join(work,'disk/KIT');
    fs.mkdirSync(path.dirname(moved));
    fs.cpSync(source,copy,{recursive:true});
    if (name==='pwin95') {
        const backup = path.join(copy,'mini1.cab.bak');
        fs.writeFileSync(backup,'keep');
        assert.throws(()=>run(kit,'APPLY.CMD',copy),e=>e.status===4 && /Preserve existing/i.test(e.stdout));
        assert.equal(fs.readFileSync(backup,'ascii'),'keep');
        fs.unlinkSync(backup);
        assert.deepEqual(inventory(copy),before);
    }
    run(kit,'APPLY.CMD',copy);
    fs.renameSync(copy,moved);
    const after = inventory(moved);
    const changed = Object.keys(before).filter(k=>before[k]!==after[k]).sort();
    assert.deepEqual(changed,['mini1.cab', ...{
        pwin95:['precopy2.cab','win95_10.cab'], pwin98:['precopy3.cab','base6.cab'],
        pwinme:['precopy1.cab','base2.cab']
    }[name]].sort());
    for (const [key, digest] of Object.entries(before)) {
        if (after[key]===digest) continue;
        assert(key.endsWith('.cab') && after[key]);
        assert.equal(after[key+'.bak'],digest);
        verifyOriginalStreams(path.join(source,key),path.join(moved,key));
    }
    for (const f of [...drivers,...dlls]) assert.equal(hashFile(path.join(moved,'PATCH',f)),hashFile(release(f)));
    assert(!fs.existsSync(path.join(moved,'PATCH/WIN.CMD')));
    assert.throws(()=>run(kit,'APPLY.CMD',moved));
    cabinets(name,source,moved,work);
    handoff(work,moved,name);
    const extra = path.join(moved,'PATCH/USER.TXT');
    if (name==='pwin95') {
        const mini = path.join(moved,'mini1.cab');
        const bytes = fs.readFileSync(mini);
        fs.appendFileSync(mini,'x');
        assert.throws(()=>run(kit,'UNAPPLY.CMD',moved));
        fs.writeFileSync(mini,bytes);
        assert.deepEqual(inventory(moved),after);
        fs.renameSync(mini,path.join(moved,'PATCH/mini1.cab'));
        fs.writeFileSync(extra,'keep');
    }
    run(kit,'UNAPPLY.CMD',moved);
    if (name==='pwin95') {
        assert.equal(fs.readFileSync(extra,'ascii'),'keep');
        fs.unlinkSync(extra);
        fs.rmdirSync(path.dirname(extra));
    }
    assert.deepEqual(inventory(moved),before);
    assert.deepEqual(inventory(source),before);
    fs.rmSync(work,{recursive:true});
    console.log(name,'mouse, original COMMAND.COM, handoff and restoration passed',Math.round(performance.now()-start),'ms');
}

const {MediaRoot,RunRoot} = fixtureOptions(['MediaRoot','RunRoot']);
const root = freshEvidence('OutputRoot',['--output-root',RunRoot]);
await verifyCabinetRejection(repo,root);
for (const name of Object.keys(media)) verify(name,path.resolve(MediaRoot,name),root);
