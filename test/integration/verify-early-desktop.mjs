// Executive and its native launcher run on the installed NTDOS profile.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { gzipSync } from 'node:zlib';
import { execFileSync, ownedDesktop } from '../support/integration-process.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withObserverController } from './observation/test-input-event.mjs';
import { installEarlyWindows } from './tools/setup/early-install.mjs';
import { withPhysicalRuntimeStage, saveRuntimeManifest, runtimePackageUsers, requirePrivateDesktop } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, Version, OutputRoot } = fixtureOptions(['PackageRoot','Observer','Version','OutputRoot']);
assert(['101','203'].includes(Version));
const early = Version === '101';
const source = fs.realpathSync(PackageRoot);
const logs = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo,'assets/release');
const probes={};
function call(exe,args) {
    const name=path.basename(exe);
    probes[name]=(probes[name]??0)+1;
    return execFileSync(path.join(tools,exe+'.exe'),args,{timeout:5000});
}
requirePrivateDesktop(observer, path.join(logs,'environment.txt'));

// Executive highlights the selection in reverse video. Match six bits per row
// at the glyph baseline, independent of the column reached after scrolling.
const letters={P:[63,56,56,56,56],X:[12,22,51,51,51],Y:[30,12,12,12,12],Q:[51,51,51,51,30,6,3]};
function matchLetter(pixel,x,y,letter) {
    return letters[letter].every((mask,row)=>{
        for(let i=0;i<6;i++)
            if ((pixel(x+i,y+(early?5:4)+row)===0xf0f0f0)!==!!(mask&(32>>i))) return false;
        return true;
    });
}
// XPROOF and YPROOF have matching PIFs. Also require the X of .EXE.
function glyph(pixel,x,y,letter) {
    return matchLetter(pixel,x,y,letter) &&
        (letter!=='X' && letter!=='Y' || matchLetter(pixel,x+64,y,'X'));
}
function selected(pixel,letter) {
    for(let x=early?8:16;x<640;x+=112)
        for(let y=early?73:94;y<(early?290:416);y+=early?14:15)
            if (glyph(pixel,x,y,letter)) return true;
    return false;
}

function prepareProfile(win,bin) {
    const patch = path.join(win,'PATCH');
    const at = file => path.join(win,file);
    const receipt = at('HOST.OK'), marker = at('QTIME.BIN');
    const receipt64 = at('YHOST.OK');
    for (const file of [receipt,receipt64,marker]) assert(!fs.existsSync(file));
    assert.match(fs.readFileSync(at('WIN.INI'),'latin1'),/^run=PEHOOK16\.EXE\r?$/im);
    assert.equal(hashFile(at('PEHOOK16.EXE')),hashFile(path.join(release,'PEHOOK16.EXE')));
    for (const name of ['XPROOF','YPROOF'])
        fs.copyFileSync(path.join(process.env.NTVDM_TEMP,'private-drives',name+'.exe'),at(name+'.EXE'));
    fs.copyFileSync(path.join(repo,'build/.ninja/fixtures-x86/guest-probes/early/WTIME.EXE'),at('QTIME.EXE'));
    const config = path.join(patch,'CONFIG.NT'), auto = path.join(patch,'AUTOEXEC.NT');
    assert(fs.readFileSync(config,'latin1').includes(path.join(patch,'SETVER.EXE')));
    assert(!/^dosonly\b/im.test(fs.readFileSync(config,'latin1')));
    const launcher = path.join(bin,'run16.exe');
    const pif = path.join(patch,'WIN.PIF');
    for (const program of ['XPROOF.EXE','YPROOF.EXE']) {
        const name = at(path.parse(program).name+'.PIF');
        execFileSync(path.join(release,'PIF.EXE'),['create',name,'--title',program,'--program',at(program),
            '--directory',win,'--arguments','','--config',config,'--autoexec',auto,'--close-on-exit']);
    }
    return {win,launcher,pif,receipt,receipt64,marker,config};
}

async function exercise(stage,bin,deny,{win,launcher,pif,receipt,receipt64,marker}) {
    const report = path.join(logs,deny?'deny':'allow');
    const frame=report+'.frame.bmp';
    let desktop,pid,capture,readyMs,done=false;
    const stop = new AbortController();
    const start = Date.now();
    const task = runOwned(observer,[launcher,win,report,'--id='+process.pid,pif,
        '--dedicated-console','--observation-timeout-ms','120000'],{
        cwd:win,stdout:report+'.out',stderr:report+'.err',timeout:135000,signal:stop.signal,
        onSpawn:id=>desktop='NTVDMConsoleTest-'+id,
        env:{...process.env,PATH:bin+';'+path.join(process.env.SystemRoot,'System32'),
            ...ownedDesktop,MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')}
    });
    const settled = task.then(()=>done=true,()=>done=true);
    async function until(label, ready, interval=40) {
        const deadline=Date.now()+24000;
        while (!done && Date.now()<deadline) {
            if (await ready()) return;
            await delay(interval);
        }
        if (done) {
            await task;
            if (await ready()) return;
        }
        throw Error(label);
    }
    let sequence=0;
    function input(kind,...records) {
        const proof=report+'.input-'+(sequence+1)+'.txt';
        call('mouse-tools/probe',[pid,desktop,path.join(tools,'mouse-tools/mouse-hook.dll'),
            kind,...records.flat().map(String),proof]);
        const rows=fs.readFileSync(proof,'utf8').trimEnd().split(/\r?\n/);
        assert.equal(rows.length,records.length);
        const accepted=new RegExp('^frontend='+pid+' thread=\\d+ sink-accepted=1 ');
        const fields=kind==='--key'?['scan','key','down','modifiers']:['dx','dy','buttons'];
        for (const [index,row] of rows.entries()) {
            assert.match(row,accepted);
            assert.equal(row.replace(accepted,''),fields.map((field,i)=>field+'='+records[index][i]).join(' '));
        }
        sequence+=records.length;
    }
    function tap(scan,vk) {
        input('--key',[scan,vk,1,0],[scan,vk,0,0]);
    }
    async function enter() {
        if (early) return tap(28,13);
        // Executive 2.03 needs a real key stroke. Sink acceptance alone
        // does not acknowledge guest processing of the make event.
        input('--key',[28,13,1,0]);
        await delay(80);
        input('--key',[28,13,0,0]);
    }
    function screen(name,match) {
        const bmp=report+name+'.bmp';
        return until('Executive screen not ready: '+bmp,async ()=>{
            fs.rmSync(frame,{force:true});
            await capture('S','done');
            if (!fs.existsSync(frame)) return false;
            const b=fs.readFileSync(frame);
            if (b.length!==54+640*(early?350:480)*4) return false;
            if (!await match((x,y)=>b.readUInt32LE(54+(640*y+x)*4)&0xf0f0f0,b)) return false;
            fs.writeFileSync(bmp+'.gz',gzipSync(b,{level:1}),{flag:'wx'});
            fs.unlinkSync(frame);
            return true;
        });
    }
    async function select(scan,letter,name) {
        tap(scan,letter.charCodeAt(0));
        await screen(name,pixel=>selected(pixel,letter));
    }
    async function runSelected() {
        input('--mouse',[early?-298:6,early?-151:-409,0,150],[0,0,1,150],[10,16,1,150],[0,0,0,0]);
        await screen('.run',pixel=>glyph(pixel,early?103:115,early?81:112,'X'));
        // Confirm File/Run with the mouse, as opposed to the first keyboard launch.
        input('--mouse',[early?138:145,early?74:129,0,0],[0,0,1,120],[0,0,0,0]);
    }
    async function expect(count,name,letter='X') {
        const [file,proof]=letter==='X' ? [receipt,'PE32\r\n'] : [receipt64,'PE32+\r\n'];
        // Observe the return during the refusal interval, without shortening it.
        const refusalMs=1100;
        const deadline=performance.now()+refusalMs;
        if (!deny) {
            await until('missing PE receipt '+file,()=>fs.existsSync(file)&&fs.statSync(file).size>=proof.length*count,40);
            assert.equal(fs.readFileSync(file,'ascii'),proof.repeat(count));
        }
        // The PE writes before COMMAND returns. Wait for Executive to finish refreshing its list.
        // File/Run may clear the selection on 1.01. Only the right caption strip is invariant.
        let active=false, selectedTarget=false;
        if (deny) await delay(refusalMs/2);
        await screen(name,(pixel,b)=>{
            const current=header(b).equals(executive);
            const stable=active && current;
            active=current;
            selectedTarget=selected(pixel,letter);
            return stable;
        });
        if (deny) {
            const remaining=deadline-performance.now();
            if (remaining>0) await delay(Math.ceil(remaining));
            assert(!fs.existsSync(file));
        }
        return selectedTarget;
    }
    // Row 12 distinguishes active Executive from Run in both modes. The left side can change on 2.03.
    const header = b => b.subarray(54+(640*12+320)*4,54+(640*12+560)*4);
    let executive;
    async function interact(send) {
        capture=send;
        let restored=false;
        await screen('',async (pixel,b)=>{
            let white=0;
            for(let i=54;i<b.length;i+=64) if ((b.readUInt32LE(i)&0xf0f0f0)===0xf0f0f0) white++;
            // 2.03 starts with Executive minimized. Wait for its disk icon, not the cyan backdrop.
            if (!early && !restored && pixel(10,426)===0xf0f0f0 &&
                pixel(10,428)===0 && pixel(20,440)===0x50f0f0) {
                restored=true;
                // The disk icon can appear before the initial pointer has settled.
                input('--mouse',[-640,480,0,180],[22,-33,0,180],[0,0,1,0],[0,0,0,0],[0,0,1,0],[0,0,0,0]);
            }
            if (white<=4000 || !selected(pixel,'P')) return false;
            executive=Buffer.from(header(b));
            return true;
        });
        readyMs=Date.now()-start;
        await select(45,'X','.keyboard');
        await enter();
        // 1.01 can return to PATCH after DOSONLY refusal. Never confirm an empty Run field.
        if (!await expect(1,'.returned')) await select(45,'X','.reselect');
        await runSelected();
        await expect(2,'.after-run');
        await select(21,'Y','.native64');
        await enter();
        await expect(1,'.after-native64','Y');
        await select(16,'Q','.selected');
        await enter();
    }
    try {
        await until('NTCON missing',()=>{
            pid=runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
            return pid;
        },100);
        probes.surface=(probes.surface??0)+1;
        await withObserverController(path.join(tools,'mouse-tools/surface.exe'),
            [pid,desktop,frame,'--batch'],interact);
        await until('NE exit probe missing',()=>fs.existsSync(marker));
        assert.equal((await task).exit,0);
        const status=fs.readFileSync(report,'utf8');
        assert.match(status,/^result=exited\r?$/m);
        assert.match(status,/^exit=0x00000000\r?$/m);
        assert.equal(fs.readFileSync(marker,'ascii'),'INIT');
        for (const [file,proof,suffix] of [[receipt,'PE32\r\n'.repeat(2),'.proof'],[receipt64,'PE32+\r\n','.proof64']]) {
            if (deny) assert(!fs.existsSync(file));
            else {
                assert.equal(fs.readFileSync(file,'ascii'),proof);
                fs.copyFileSync(file,report+suffix);
            }
        }
        const init = fs.statSync(marker).mtimeMs;
        assert(start<=init && init<=Date.now());
        writeJson(report+'.json',{Version,deny,readyMs,inputs:sequence,exited:true,
            observerToInitAppMs:init-start,initAppToObserverExitMs:Date.now()-init});
    } catch(error) {
        if(pid && !done) {
            try { call('mouse-tools/surface',[pid,desktop,report+'.failure.bmp']); } catch {}
        }
        throw error;
    } finally {
        if(!done) stop.abort();
        await settled;
        fs.rmSync(frame,{force:true});
    }
}

await withPhysicalRuntimeStage(source, observer, async (stage,bin,retire)=>{
    saveRuntimeManifest(stage,path.join(logs,'runtime-manifest.json'));
    const win=path.join(stage,'W'+Version);
    const start=Date.now();
    probes.console=await installEarlyWindows(Version,stage,bin,observer,logs,win);
    const profile=prepareProfile(win,bin);
    writeJson(path.join(logs,'install.json'),{Version,prepareAndInstallMs:Date.now()-start});
    for (const deny of [false,true]) {
        await retire(true);
        if (deny) {
            for (const file of [profile.receipt,profile.receipt64,profile.marker]) fs.unlinkSync(file);
            fs.appendFileSync(profile.config,'\r\ndosonly\r\n');
        }
        await exercise(stage,bin,deny,profile);
    }
    writeJson(path.join(logs,'probes.json'),probes);
},{retireOwnedUsers:true,serialRetirement:true});
