// Executive and its native launcher run on the installed NTDOS profile.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo } from '../../support/fixture-process.mjs';
import { withObserverController } from '../observation/test-input-event.mjs';
import { installEarlyWindows, runScript } from './install.mjs';
import { withWindowInput } from '../observation/window-input.mjs';
import { exerciseExecutive } from './executive.mjs';
import { withPhysicalRuntimeStage, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, Version, OutputRoot } = fixtureOptions(['PackageRoot','Observer','Version','OutputRoot']);
assert(['101','203'].includes(Version));
const source = fs.realpathSync(PackageRoot);
const logs = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo,'assets/release');
const probes={surface:0,probe:0,inputCommands:0};
requirePrivateDesktop(observer, path.join(logs,'environment.txt'));

function prepareProfile(win) {
    const patch = path.join(win,'PATCH');
    const at = file => path.join(win,file);
    const receipt = at('HOST.OK'), marker = at('QTIME.BIN');
    const receipt64 = at('YHOST.OK');
    for (const file of [receipt,receipt64,marker]) assert(!fs.existsSync(file));
    assert.match(fs.readFileSync(at('WIN.INI'),'latin1'),/^run=PEHOOK16\.EXE\r?$/im);
    assert.equal(hashFile(at('PEHOOK16.EXE')),hashFile(path.join(release,'PEHOOK16.EXE')));
    for (const [arch,name] of [['x86','XPROOF'],['x64','YPROOF']])
        fs.copyFileSync(path.join(repo,'assets/test/host',arch,'PROOF.EXE'),at(name+'.EXE'));
    fs.copyFileSync(path.join(repo,'assets/test/win16/WTIME.EXE'),at('QTIME.EXE'));
    const config = path.join(patch,'CONFIG.NT'), auto = path.join(patch,'AUTOEXEC.NT');
    assert(fs.readFileSync(config,'latin1').includes(path.join(patch,'SETVER.EXE')));
    assert(!/^dosonly\b/im.test(fs.readFileSync(config,'latin1')));
    for (const program of ['XPROOF.EXE','YPROOF.EXE']) {
        const name = at(path.parse(program).name+'.PIF');
        execFileSync(path.join(release,'PIF.EXE'),['create',name,'--title',program,'--program',at(program),
            '--directory',win,'--arguments','','--config',config,'--autoexec',auto,'--close-on-exit']);
    }
    return {win,receipt,receipt64,marker,config};
}

function verifyExit({receipt,receipt64,marker,config},report,deny,start,readyMs,records) {
    assert.equal(/^dosonly\b/im.test(fs.readFileSync(config,'latin1')),deny);
    const status=fs.readFileSync(report,'utf8');
    assert.match(status,/^result=exited\r?$/m);
    assert.match(status,/^exit=0x00000000\r?$/m);
    assert.equal(fs.readFileSync(marker,'ascii'),'INIT');
    for (const [file,proof] of [[receipt,'PE32\r\n'.repeat(2)],[receipt64,'PE32+\r\n']]) {
        if (deny) assert(!fs.existsSync(file));
        else assert.equal(fs.readFileSync(file,'ascii'),proof);
    }
    const init = fs.statSync(marker).mtimeMs;
    assert(start<=init && init<=Date.now());
    if (process.env.NTVDM_TRACE_ENTRY) {
        const phase=deny?'deny':'allow';
        console.log(Version,phase,'ready ms',readyMs);
        console.log(Version,phase,'session ms',Date.now()-start);
    }
    probes[deny?'deny':'allow']={readyMs,inputs:records,observerToInitAppMs:init-start,initAppToObserverExitMs:Date.now()-init};
}

async function exercise(frontendPid,bin,deny,profile) {
    const report=path.join(logs,deny?'deny':'allow');
    const frame=report+'.frame.bmp';
    const stop=new AbortController();
    const start=Date.now();
    let pid,desktop,readyMs,done=false;
    const task=runScript(bin,observer,report,profile.win,stop.signal,{answer:deny?'1':'0'});
    const settled=task.then(()=>done=true,()=>done=true);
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
    try {
        await until('NTCON missing',async ()=>{
            pid=await frontendPid();
            return pid!=='0';
        },100);
        // WIN.CMD starts the observer indirectly. Use its recorded private desktop.
        const initial=fs.readFileSync(report+'.initial-console.txt','utf8');
        desktop=initial.match(/^launch-desktop=.*?(NTVDMConsoleTest-\d+) dedicated=1 /m)?.[1];
        assert(desktop,'Expected a dedicated private Windows desktop');
        probes.surface++;
        probes.probe++;
        const {commands,records}=await withWindowInput(tools,pid,desktop,report,input=>
            withObserverController(path.join(tools,'mouse-tools/surface.exe'),[pid,desktop,frame,'--batch'],async capture=>{
                readyMs=await exerciseExecutive({...profile,early:Version==='101',report,frame,capture,input,until,start,deny});
            }));
        probes.inputCommands+=commands;
        await until('NE exit probe missing',()=>fs.existsSync(profile.marker));
        assert.equal((await task).exit,0);
        verifyExit(profile,report,deny,start,readyMs,records);
    } catch(error) {
        if(pid && pid!=='0' && desktop && !done) {
            try { execFileSync(path.join(tools,'mouse-tools/surface.exe'),[pid,desktop,report+'.failure.bmp'],{timeout:5000}); } catch {}
        }
        throw error;
    } finally {
        if(!done) stop.abort();
        await settled;
        fs.rmSync(frame,{force:true});
    }
}

await withPhysicalRuntimeStage(source, observer, async (stage,bin,retire,_,frontendPid)=>{
    // ph16hlpr.cmd resolves the PEHOST.PIF shell beside the selected launcher.
    fs.copyFileSync(path.join(bin,'COMMAND.COM'),path.join(stage,'COMMAND.COM'),fs.constants.COPYFILE_EXCL);
    const win=path.join(stage,'W'+Version);
    const start=Date.now();
    probes.console=await installEarlyWindows(Version,stage,bin,observer,logs,win);
    const profile=prepareProfile(win);
    if (process.env.NTVDM_TRACE_ENTRY) console.log(Version,'install ms',Date.now()-start);
    probes.prepareAndInstallMs=Date.now()-start;
    for (const deny of [false,true]) {
        await retire(true);
        if (deny) {
            for (const file of [profile.receipt,profile.receipt64,profile.marker]) fs.unlinkSync(file);
        }
        await exercise(frontendPid,bin,deny,profile);
    }
    console.log(JSON.stringify({Version,...probes}));
},{retireOwnedUsers:true,serialRetirement:true});
