import { drivers } from '../boot-media/win9x-handoff.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { matchesSafePowerOff } from '../ntvdm64-386/safe-power-off.mjs';
import { compareStartup, referenceLevels, verifyStartup } from '../audio-output/startup-levels.mjs';
import { prepareLfnPair, pairDone, prepareWin95Files, verifyWin95Files } from './lfn-pair.mjs';
import { editorFixture, runEditors } from '../ntvdm64-386/windowed-editors.mjs';

const fixture=editorFixture(['95','98','me']);
const {version,InstallSource}=fixture;
const read=file=>fs.readFileSync(file,'latin1');
const controller='C:\\WINDOWS\\VMTEST.EXE';

function prepare({binary,cwd,c,win,addon,patch}) {
    const ini=read(path.join(win,'SYSTEM.INI')).toUpperCase().split(/\r?\n/);
    const identities=drivers.map(file=>{
        assert(ini.includes('DEVICE='+file),'Missing device registration for '+file);
        const installed=path.join(win,'SYSTEM',file);
        const digest=hashFile(installed);
        assert.equal(digest,hashFile(addon(file)),installed);
        return [file,digest];
    });
    assert.equal(hashFile(path.join(binary,'W9XTIMER.DLL')),hashFile(addon('W9XTIMER.DLL')));
    prepareLfnPair(c,cwd,patch(''),version==='95');
    if(version==='95')prepareWin95Files(path.join(c,'LFN'));
    return {io:hashFile(path.join(c,'IO.SYS')),windows:hashFile(path.join(win,'WIN.COM')),
        drivers:Object.fromEntries(identities)};
}

const reference=referenceLevels(fs.readFileSync(path.join(InstallSource,'WINDOWS/MEDIA/The Microsoft Sound.wav')));

function queueEvidence(binary) {
    if(version!=='95'||process.env.NTVDM_TEST_PCM_TRACE!=='1')return process.env;
    const exe=path.join(repo,'build/.ninja/msvc-x86-release/worker/ntvdm.exe');
    const map=read(exe+'.map');
    const base=parseInt(map.match(/Preferred load address is ([\da-f]+)/i)[1],16);
    const offsets=new Map(Array.from(map.matchAll(/^ \w+:\w+\s+_(\w+)\s+([\da-f]+)\s/gmi),
        ([,name,address])=>[name,parseInt(address,16)-base]));
    const names=['DspTransferSize','StartingDmaAddr','VirtualIca','SbInterrupt','DspTransferBuffer','WaveFormat','bDspPaused'];
    assert.equal(hashFile(exe),hashFile(path.join(binary,'ntvdm.exe')));
    for(const [i,key] of ['DspTransferQueued','DspPcm','DspTransferStatus'].entries())
        assert.equal(offsets.get(key)-offsets.get('DspTransferSize'),[4,8,32][i]);
    const rvas=names.map(name=>offsets.get(name).toString(16)).join(' ');
    return {...process.env,NTVDM_TEST_PCM_RVAS:rvas};
}

async function startupWorker(disk,signal) {
    // The case Job query already waits for a single matching worker.
    const deadline=performance.now()+18000;
    do {
        signal.throwIfAborted();
        const pid=await disk.frontendPid('interactive');
        if(pid!=='0')return pid;
    } while(performance.now()<deadline);
    assert.fail('No private audio worker');
}

async function captureStartup(disk,endpoint,signal) {
    const capture={};
    try {
        disk.startupWorkerPid=startupWorker(disk,signal);
        const pid=await disk.startupWorkerPid;
        const result=await runOwned(endpoint,[pid,'--startup',String(reference.length)],{
            env:queueEvidence(disk.binary),capture,timeout:180000,signal
        });
        assert.equal(result.exit,0,'Startup waveform capture failed');
        const levels=[...capture.stdout.matchAll(/^rms ([\d.]+)/gm)].map(m=>Number(m[1]));
        const receipt=compareStartup(reference,levels);
        disk.continuityAt=Date.now();
        if(process.env.NTVDM_TRACE_ENTRY)console.log('Win'+version,'startup',JSON.stringify(receipt),
            capture.stdout.match(/^capture buffer .*$/m)?.[0]);
        verifyStartup(receipt);
        if(version==='95'&&process.env.NTVDM_TEST_PCM_TRACE==='1')
            assert(/^queue \d+ \d+ /m.test(capture.stdout),'No worker PCM samples captured');
    } catch(error) {
        console.error(capture.stderr,capture.stdout);
        throw error;
    } finally {
        // Only the capture lease ends here. Keep the editor slot through guest shutdown.
        console.log('startup-capture-released');
    }
}

function timings({c,patch,powerOffAt,continuityAt,firstRequestAt,firstInputAt,lastAckAt,exitAt},inputTimings,start) {
    if(!process.env.NTVDM_TRACE_ENTRY || start===undefined)return;
    const report=(name,stamp)=>{
        if(stamp!==undefined)console.log('Win'+version,name,'ms',Math.round(stamp-start));
    };
    report('continuity',continuityAt);
    report('first request',firstRequestAt);
    report('first input',firstInputAt);
    report('last ack',lastAckAt);
    report('exit requested',exitAt);
    report('power off',powerOffAt);
    for(const file of [...['BOOT','READY','IND','BOUND','PAIR'].map(n=>patch(n+'.BIN')),
        ...['A.RDY','B.RDY','A.END','B.END'].map(n=>path.join(c,n))])
        report(path.basename(file),fs.statSync(file,{throwIfNoEntry:false})?.mtimeMs);
    console.log('Win'+version,'input service ms',inputTimings.reduce((total,e)=>total+e.serviceMs,0));
    // Each gap belongs to the preceding ACK. Exclude startup and the first binding.
    for (const [buttons,requests] of Map.groupBy(inputTimings, e=>e.buttons)) {
        let gap=0,service=0,max=0,sequence;
        for(const request of requests){
            service+=request.serviceMs;
            if(request.sequence===1)continue;
            gap+=request.requestGapMs;
            if(request.requestGapMs>max){max=request.requestGapMs;sequence=request.sequence;}
        }
        console.log('Win'+version,'request',buttons.toString(16),requests.length,'service ms',service,
            'prior gap ms',gap,'at',sequence??0,'max ms',max);
    }
}

async function launch({c,cwd,win,patch},play) {
    const logos=fs.readFileSync(path.join(win,'LOGOS.SYS'));
    const ini=path.join(win,'WIN.INI'), before=read(ini);
    const key=version==='me'?/^load=.*/im:/^run=.*/im;
    const entry=version==='me'?'load='+controller+' C:\\WINDOWS\\A.PIF C:\\WINDOWS\\B.PIF':'run='+controller;
    const [previous]=before.match(key);
    fs.writeFileSync(ini,before.replace(key,entry),'latin1');
    let shutdown;
    try {
        shutdown=await play({safePowerOff:image=>matchesSafePowerOff(logos,image)});
    } finally {
        // VMTEST addresses this run's private PATCH directory. Keep other Windows settings.
        fs.writeFileSync(ini,read(ini).replace(key,()=>previous),'latin1');
    }
    if(process.env.NTVDM_TRACE_ENTRY){
        // Guest GetTickCount is a wrapping counter, independent of the host clock.
        const ticks=fs.readFileSync(patch('IND.BIN'));
        assert.equal(ticks.length,12);
        const found=ticks.readUInt32LE(4);
        console.log('Win'+version,'indicator guest ms',(found-ticks.readUInt32LE())>>>0,
            'WM_NULL guest ms',(ticks.readUInt32LE(8)-found)>>>0);
    }
    assert(pairDone(c,cwd),'Missing dual DOS VM receipts');
    const ready=fs.readFileSync(patch('READY.BIN'));
    assert(ready.readUInt32LE(4)&8,'Expected enhanced mode');
    assert(ready.readUInt16LE(8),'Missing desktop window');
    if(version!=='me'){
        const bits=ready.readUInt16LE(10)*ready.readUInt16LE(12);
        assert.equal(bits,8,'Expected 256 colors on the live Windows desktop');
        console.log('Win'+version,'desktop',bits,'bpp, 256 colors');
    }
    if(version==='95'){
        const phases=fs.readFileSync(patch('VMEXIT.BIN'));
        assert.equal(phases.length,120);
        for(let i=0;i<10;i++){
            assert.equal(phases.readUInt16LE(12*i),i+1);
            assert.notEqual(phases.readUInt16LE(12*i+8),0xffff);
        }
        for(const start of [0,48]){
            assert.equal(phases.readUInt16LE(start+26), phases.readUInt16LE(start+14)+1);
            assert.equal(phases.readUInt16LE(start+46),0,'Prompt HWND still present after retirement');
        }
    }
    if(version==='95')verifyWin95Files(patch(''),path.join(c,'LFN'));
    // The guest writes this only after both prompt windows disappear.
    // A return from ExitWindows may overwrite the pre-call sentinel.
    const exit=fs.readFileSync(patch('EXITRET.BIN'));
    assert.equal(exit.length,2,'Invalid editor exit witness');
    assert.equal(exit.readUInt16LE(),0xffff,'ExitWindows returned');
    return shutdown;
}

function collect({c},out) {
    if(version==='95')fs.cpSync(path.join(c,'LFN'),out('lfn'),{recursive:true});
    for(const f of ['A.RDY','B.RDY','A.END','B.END','BOOTLOG.TXT'])
        if(fs.existsSync(path.join(c,f)))fs.copyFileSync(path.join(c,f),out(f));
}

await runEditors({...fixture,prepare,launch,collect,timings,captureStartup,
    shell:'C:\\WINDOWS\\COMMAND.COM',prompt:(_,n)=>'/K C:\\'+n+'.COM',
    mciAudio:version!=='me',startupBarrier:version!=='me',mouseCount:7,timeout:480000,paintTimeout:10000});
