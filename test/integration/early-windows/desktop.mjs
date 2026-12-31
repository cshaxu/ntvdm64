// Executive and its native launcher run on the installed NTDOS profile.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo } from '../../support/fixture-process.mjs';
import { withSurface } from '../observation/surface.mjs';
import { installEarlyWindows, runScript } from './install.mjs';
import { withWindowInput } from '../observation/window-input.mjs';
import { exerciseExecutive } from './executive.mjs';
import { withPhysicalRuntimeStage, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, Version, OutputRoot, Mode, WorkRoot } = fixtureOptions(['PackageRoot','Observer','Version','OutputRoot','Mode','WorkRoot']);
assert(['install','deny'].includes(Mode));
assert(['101','203'].includes(Version));
const source = fs.realpathSync(PackageRoot);
const logs = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo,'assets/release');
requirePrivateDesktop(observer);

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
    const initial=fs.readFileSync(config,'latin1');
    if (Mode==='install') assert(initial.includes(path.join(patch,'SETVER.EXE')));
    assert(!/^dosonly\b/im.test(initial));
    for (const program of ['XPROOF.EXE','YPROOF.EXE']) {
        const name = at(path.parse(program).name+'.PIF');
        execFileSync(path.join(release,'PIF.EXE'),['create',name,'--title',program,'--program',at(program),
            '--directory',win,'--arguments','','--config',config,'--autoexec',auto,'--close-on-exit']);
    }
    const dos=at('DOS.OK');
    fs.writeFileSync(dos,'',{flag:'wx'});
    return {win,receipt,receipt64,marker,config,dos};
}

function verifyExit({receipt,receipt64,marker,config,dos},report,deny,start,readyMs,records) {
    const final=fs.readFileSync(config,'latin1');
    assert(final.includes(path.join(path.dirname(config),'SETVER.EXE')));
    assert.equal(/^dosonly\b/im.test(final),deny);
    const status=fs.readFileSync(report,'utf8');
    assert.match(status,/^result=exited\r?$/m);
    assert.match(status,/^exit=0x00000000\r?$/m);
    assert.equal(fs.readFileSync(marker,'ascii'),'INIT');
    for (const [file,proof] of [[receipt,'PE32\r\n'.repeat(2)],[receipt64,'PE32+\r\n']]) {
        if (deny) assert(!fs.existsSync(file));
        else assert.equal(fs.readFileSync(file,'ascii'),proof);
    }
    assert.equal(fs.readFileSync(dos,'ascii'),deny?'XXY':'');
    const init = fs.statSync(marker).mtimeMs;
    assert(start<=init && init<=Date.now());
    if (process.env.NTVDM_TRACE_ENTRY) {
        const phase=deny?'deny':'allow';
        console.log(Version,phase,'ready ms',readyMs);
        console.log(Version,phase,'inputs',records,'init ms',init-start,'session ms',Date.now()-start);
    }
}

async function exercise(frontendPid,bin,deny,profile) {
    const report=path.join(logs,deny?'deny':'allow');
    const stop=new AbortController();
    const start=Date.now();
    let pid,desktop,readyMs,done=false;
    const task=runScript(bin,observer,report,profile.win,stop.signal,{answer:deny?'1':'0'});
    const settled=task.then(()=>done=true,()=>done=true);
    async function until(label, ready, interval=40) {
        const deadline=Date.now()+24000;
        while (!done && Date.now()<deadline) {
            const next = performance.now()+interval;
            if (await ready()) return;
            await delay(Math.max(1,next-performance.now()));
        }
        if (done) {
            await task;
            if (await ready()) return;
        }
        throw Error(label);
    }
    try {
        // WIN.CMD creates its private desktop before the frontend. Do not
        // inspect the process tree while the script is still configuring it.
        const initial=report+'.initial-console.txt';
        await until('Missing dedicated Windows desktop',()=>{
            if (!fs.existsSync(initial)) return false;
            desktop=fs.readFileSync(initial,'utf8').match(/^launch-desktop=.*?(NTVDMConsoleTest-\d+) dedicated=1 /m)?.[1];
            return desktop;
        });
        await until('NTCON missing',async ()=>{
            pid=await frontendPid();
            return pid!=='0';
        });
        const {records}=await withWindowInput(tools,pid,desktop,input=>
            withSurface(path.join(tools,'mouse-tools/surface.exe'),pid,desktop,async capture=>{
                readyMs=await exerciseExecutive({...profile,early:Version==='101',report,capture,input,until,start,deny});
            }));
        // INIT is written by the NE application before exit. A failed exit
        // must still abort promptly if the application was never started.
        await until('NE exit probe missing',()=>fs.existsSync(profile.marker));
        const result=await task;
        assert.equal(result.exit,0);
        if (process.env.NTVDM_TRACE_ENTRY)
            console.log(Version,Mode,'serial ignored',result.stderr.match(/test-serial-ignore/g)?.length ?? 0,'session ms',Date.now()-start);
        verifyExit(profile,report,deny,start,readyMs,records);
    } finally {
        if(!done) stop.abort();
        await settled;
    }
}

await withPhysicalRuntimeStage(source, observer, async (stage,bin,retire,_,frontendPid,trace)=>{
    // ph16hlpr.cmd resolves the PEHOST.PIF shell beside the selected launcher.
    fs.copyFileSync(path.join(bin,'COMMAND.COM'),path.join(stage,'COMMAND.COM'),fs.constants.COPYFILE_EXCL);
    const win=path.join(stage,'W'+Version);
    const deny=Mode==='deny';
    const copy=path.join(WorkRoot,'W'+Version);
    await trace();
    if (deny) fs.renameSync(copy,win);
    else {
        const start=Date.now();
        await installEarlyWindows(Version,stage,bin,observer,logs,win,WorkRoot,trace);
        const finish=Date.now();
        await retire(true);
        if (process.env.NTVDM_TRACE_ENTRY) console.log(Version,'retire ms',Date.now()-finish);
        // Split only this installation. WIN.CMD regenerates its own absolute paths.
        fs.cpSync(win,copy,{recursive:true,force:false,errorOnExist:true});
        if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',Version,'installed sent ms',Date.now());
        console.log('installed');
        if (process.env.NTVDM_TRACE_ENTRY) console.log(Version,'install ms',Date.now()-start);
    }
    await trace(Version+'-'+Mode+'-prepare');
    await exercise(frontendPid,bin,deny,prepareProfile(win));
    await trace(Version+(deny?'-deny':'-allow'));
},{retireOwnedUsers:true,serialRetirement:true});
