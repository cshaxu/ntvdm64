import { addonPath } from '../../support/release-path.mjs';
import assert from 'node:assert/strict';
import { crc32 } from 'node:zlib';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { freshEvidence, fixtureOptions, repo } from '../../support/fixture-process.mjs';
import { identity, inventory, patchInventory, verifyReplacements } from '../tools/setup/media-inventory.mjs';
import { verifyOriginalStreams } from '../tools/setup/cabinet.mjs';
import { drivers } from './win9x-handoff.mjs';

const media = {pwin95:'WIN95_03.CAB', pwin98:'CATALOG4.CAB', pwinme:'BASE2.CAB'};
const release = file => addonPath(path.join(repo, 'assets/release'),file);

const kit = path.join(repo,'tools/windows-setup');
function run(cwd, script, folder) {
    execFileSync(process.env.ComSpec, ['/d','/c',script], {
        cwd, encoding:'utf8', timeout:120000, input:folder+'\r\n'
    });
}

function verifyCrc(original, updated, before, after) {
    let rows = 0, changed = 0, active = false;
    const expected = fs.readFileSync(original,'latin1').replace(/^[^\r\n]+/gm, line => {
        if (line.startsWith('[')) active = line.toLowerCase() === '[setup.cabs.crc]';
        if (!active || line.startsWith('[') || line.startsWith(';')) return line;
        const [, file, value] = /^([\w.-]+\.cab),(\d+)$/i.exec(line);
        ++rows;
        const key = file.toLowerCase();
        assert(before[key],key);
        if (!Buffer.isBuffer(before[key])) return line;
        assert.equal(crc32(before[key]) & 65535, Number(value));
        const next = crc32(after[key]) & 65535;
        if (next !== Number(value)) ++changed;
        return file + ',' + next;
    });
    assert.equal(rows,23);
    assert.equal(changed,1);
    assert.equal(fs.readFileSync(updated,'latin1'),expected);
}

function cabinets(name, source, moved, work, before, after) {
    const cab = (...args)=>execFileSync(release('CAB.EXE'),args,{stdio:'pipe',maxBuffer:8*1024*1024});
    const scan = cab('scan',moved).toString().toLowerCase();
    const driverBytes = fs.readFileSync(release('MOUSE.DRV'));
    const mouse = driverBytes.length;
    for (const file of ['mini1.cab', {pwin95:'win95_10.cab',pwin98:'base6.cab',pwinme:'base2.cab'}[name]])
        assert(scan.includes('\t'+file+'\tmouse.drv\t'+mouse),file);
    for (const head of ['MINI.CAB',media[name],'PRECOPY1.CAB']) {
        const out = path.join(work,head+'-out');
        const setupCab = head==='PRECOPY1.CAB';
        const members = setupCab ? ['setupc.inf','layout.inf'] : ['mouse.drv'];
        if (setupCab && name!=='pwin95') members.push('layout2.inf');
        if (setupCab && name==='pwinme') members.push('predrv.inf');
        cab('extract',path.join(moved,head),out,...members);
        const file = leaf=>path.join(out,'files',leaf);
        if (!setupCab) assert(fs.readFileSync(file('mouse.drv')).equals(driverBytes));
        else {
            const primary = fs.readFileSync(file('layout.inf'),'latin1');
            const layout = name==='pwin95' ? primary : fs.readFileSync(file('layout2.inf'),'latin1');
            const disk = {pwin95:10,pwin98:6,pwinme:2}[name];
            const row = /^mouse\.drv\s*=\s*([^\r\n]+)/im.exec(layout)[1].split(',');
            assert.equal(Number(row[0]),disk);
            assert.equal(Number(row[2]),mouse);
            assert(!row[3]);
            const setup = fs.readFileSync(file('setupc.inf'),'latin1');
            assert.match(setup,/^VDM.Files=11\r?$/im);
            assert.match(setup,/^CopyFiles\s*=.*VDM\.Files/im);
            const sources = primary.toUpperCase();
            for (const driver of drivers) {
                assert(setup.includes('device='+driver));
                assert(sources.includes(driver+'=0,PATCH,'+after[path.join('patch',driver.toLowerCase())].length));
            }
            if (name==='pwin95') {
                assert.doesNotMatch(setup,/^system\.ini,386enh,,"mouse=/im);
                assert.match(setup,/^CmdDelete=win\r?\nCmdAdd=win\.com,\/D:F\r?$/m);
                assert.doesNotMatch(setup,/^esdi_506\.pdr\r?$/im);
                assert.match(setup,/^\[ios\.files\]\r?$/im);
            } else assert(setup.includes('mouse='+(name==='pwinme'?'VMD.VXD':'*vmd')));
        }
        if (setupCab && name==='pwinme') {
            const old = path.join(work,head+'-old');
            cab('extract',path.join(source,head),old,'predrv.inf');
            verifyCrc(path.join(old,'files/predrv.inf'),file('predrv.inf'),before,after);
        }
    }
}

function verify(name, source, root) {
    const start = performance.now();
    const original = inventory(source,identity);
    const edits = ['mini1.cab', ...{
        pwin95:['precopy2.cab','win95_10.cab'], pwin98:['precopy3.cab','base6.cab'],
        pwinme:['precopy1.cab','base2.cab']
    }[name]];
    const snapshot = patchInventory(edits);
    const work = fs.mkdtempSync(path.join(root,'media-'));
    const copy = path.join(work,'copy');
    const moved = path.join(work,'disk/KIT');
    fs.mkdirSync(path.dirname(moved));
    fs.cpSync(source,copy,{recursive:true});
    const before = snapshot(copy);
    if (name==='pwin95') {
        const backup = path.join(copy,'mini1.cab.bak');
        fs.writeFileSync(backup,'keep');
        assert.throws(()=>run(kit,'APPLY.CMD',copy));
        assert.equal(fs.readFileSync(backup,'ascii'),'keep');
        fs.unlinkSync(backup);
        assert.deepEqual(snapshot(copy),before);
    }
    run(kit,'APPLY.CMD',copy);
    fs.renameSync(copy,moved);
    const after = snapshot(moved);
    const additions = drivers.map(release);
    if (name==='pwinme') additions.push(path.join(kit,'VMD.VXD'));
    verifyReplacements(before,after,edits,additions);
    for (const file of edits) verifyOriginalStreams(before[file],after[file],file);
    assert.throws(()=>run(kit,'APPLY.CMD',moved));
    cabinets(name,source,moved,work,before,after);
    const extra = path.join(moved,'PATCH/USER.TXT');
    if (name==='pwin95') {
        const mini = path.join(moved,'mini1.cab');
        const backup = mini + '.bak';
        fs.renameSync(backup,extra);
        assert.throws(()=>run(kit,'UNAPPLY.CMD',moved));
        fs.renameSync(extra,backup);
        assert.deepEqual(snapshot(moved),after);
        fs.renameSync(mini,path.join(moved,'PATCH/mini1.cab'));
        fs.writeFileSync(extra,'keep');
    }
    run(kit,'UNAPPLY.CMD',moved);
    if (name==='pwin95') {
        assert.equal(fs.readFileSync(extra,'ascii'),'keep');
        fs.unlinkSync(extra);
        fs.rmdirSync(path.dirname(extra));
    }
    assert.deepEqual(snapshot(moved),before);
    run(kit,'APPLY.CMD',moved);
    assert.deepEqual(snapshot(moved),after);
    assert.deepEqual(inventory(source,identity),original);
    fs.rmSync(work,{recursive:true});
    console.log(name,'mouse, SETUP copy rules and restoration passed',Math.round(performance.now()-start),'ms');
}

const {MediaRoot,RunRoot} = fixtureOptions(['MediaRoot','RunRoot']);
const root = freshEvidence('OutputRoot',['--output-root',RunRoot]);
verify(path.basename(MediaRoot),MediaRoot,root);
