import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { runtimeWorkerPid } from '../observation/runtime-package.mjs';
import { matchesSafePowerOff } from '../ntvdm64-386/safe-power-off.mjs';
import { compareStartup, referenceLevels, verifyStartup } from '../audio-output/startup-levels.mjs';
import { prepareLfnPair, pairDone, prepareWin95Files, verifyWin95Files } from './lfn-pair.mjs';
import { editorFixture, runEditors } from '../ntvdm64-386/windowed-editors.mjs';

const fixture=editorFixture(['95','98','me']);
const {version,InstallSource,observer,task,out}=fixture;
const read=file=>fs.readFileSync(file,'latin1');
const controller='C:\\WINDOWS\\VMTEST.EXE';

async function prepare({cwd,c,win,drivers,addon,patch}) {
    const driverDir=version==='95'?path.join(win,'SYSTEM'):c;
    for(const id of ['W9XLFN','W9XTIMER']){
        fs.copyFileSync(addon(id+'.DLL'),path.join(cwd,id+'.DLL'));
        fs.copyFileSync(addon(id+'.386'),path.join(driverDir,id+'.386'));
    }
    if(version==='95'){
        const ini=path.join(win,'SYSTEM.INI');
        const base=read(ini).replace(/^device=W9X(?:TIMER|LFN)\.386\r?\n/gim,'');
        fs.writeFileSync(ini,base.replace(/^device=INSIGNIA\.386\r?$/im,
            'device=W9XTIMER.386\r\ndevice=W9XLFN.386\r\ndevice=INSIGNIA.386\r'),'latin1');
    }
    if(version==='me'){
        // The DBT47 research disk has two obsolete probe commands. Never send output back to it.
        const auto=path.join(c,'AUTOEXEC.BAT');
        fs.writeFileSync(auto,read(auto).replace(/^(VDMBOOT \/mouse|echo DOS44>.*)\r?\n/gim,''),'latin1');
    }
    prepareLfnPair(c,cwd,patch(''),version==='95');
    if(version==='95')prepareWin95Files(path.join(c,'LFN'));
    for(const [file,src] of drivers)fs.copyFileSync(src,path.join(driverDir,file));
    return {io:hashFile(path.join(c,'IO.SYS')),windows:hashFile(path.join(win,'WIN.COM')),
        timer:hashFile(addon('W9XTIMER.386')),lfn:hashFile(addon('W9XLFN.386'))};
}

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

async function captureStartup(disk,endpoint,signal) {
    const {runtime,binary}=disk;
    let pid;
    for(let i=0;i<120&&!pid;i++){
        await delay(150,undefined,{signal});
        pid=runtimeWorkerPid(observer,runtime);
    }
    assert(pid,'No private audio worker');
    const capture={};
    try {
        const result=await runOwned(endpoint,[pid,'--startup'],{
            env:queueEvidence(binary),capture,timeout:180000,signal
        });
        assert.equal(result.exit,0,'Startup waveform capture failed');
        const media=path.join(InstallSource,'WINDOWS/MEDIA/The Microsoft Sound.wav');
        const levels=[...capture.stdout.matchAll(/^rms ([\d.]+)/gm)].map(m=>Number(m[1]));
        const receipt=compareStartup(referenceLevels(fs.readFileSync(media)),levels);
        disk.continuityAt=Date.now();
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

function timings({cwd,patch,powerOffAt,continuityAt,firstInputAt},inputTimings,start) {
    if(!process.env.NTVDM_TRACE_ENTRY || start===undefined)return;
    const report=(name,stamp)=>{
        if(stamp!==undefined)console.log('Win'+version,name,'ms',Math.round(stamp-start));
    };
    report('continuity',continuityAt);
    report('first input',firstInputAt);
    report('power off',powerOffAt);
    for(const file of [...['BOOT','READY','IND','BOUND','PAIR'].map(n=>patch(n+'.BIN')),
        ...['A.RDY','B.RDY','A.END','B.END'].map(n=>path.join(cwd,'C',n))])
        report(path.basename(file),fs.statSync(file,{throwIfNoEntry:false})?.mtimeMs);
    console.log('Win'+version,'input service ms',inputTimings.reduce((total,e)=>total+e.serviceMs,0));
}

async function launch({c,patch},play) {
    const logos=fs.readFileSync(path.join(InstallSource,'WINDOWS','LOGOS.SYS'));
    const shutdown=await play({safePowerOff:image=>matchesSafePowerOff(logos,image)});
    assert(shutdown,'Guest did not reach safe power-off');
    assert(pairDone(c,task),'Missing dual DOS VM receipts');
    const ready=fs.readFileSync(patch('READY.BIN'));
    assert(ready.readUInt32LE(4)&8,'Expected enhanced mode');
    assert(ready.readUInt16LE(8),'Missing desktop window');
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
    if(version==='95')verifyWin95Files(patch(''),path.join(c,'LFN'),task);
    const result={observerExit:null,safePowerOff:true,retirement:'owned observer after LOGOS.SYS match'};
    // The guest writes this only after both prompt windows disappear.
    // A return from ExitWindows may overwrite the pre-call sentinel.
    const exit=fs.readFileSync(patch('EXITRET.BIN'));
    assert.equal(exit.length,2,'Invalid editor exit witness');
    result.exitWindowsReached=true;
    result.exitWindowsReturn=exit.readUInt16LE()===0xffff?null:exit.readUInt16LE();
    assert.equal(result.exitWindowsReturn,null,'ExitWindows returned');
    return {result,audioError:shutdown.audioError};
}

function collect({c}) {
    if(version==='95')fs.cpSync(path.join(c,'LFN'),out('lfn'),{recursive:true});
    for(const f of ['A.RDY','B.RDY','A.END','B.END','BOOTLOG.TXT'])
        if(fs.existsSync(path.join(c,f)))fs.copyFileSync(path.join(c,f),out(f));
}

await runEditors({...fixture,prepare,launch,collect,timings,captureStartup,
    originals:['MEDIA/The Microsoft Sound.wav','SYSTEM.DAT','USER.DAT','WIN.INI','SYSTEM.INI']
        .map(file=>path.join(InstallSource,'WINDOWS',file)),
    startup:version==='95'?{run:controller}:{load:controller+' C:\\WINDOWS\\A.PIF C:\\WINDOWS\\B.PIF'},
    welcome:({95:'bbb6d3ad',98:'bbb6d3adbdf8c8eb2057696e646f7773203938'})[version],
    shell:'C:\\WINDOWS\\COMMAND.COM',prompt:(_,n)=>'/K C:\\'+n+'.COM',
    features:['BOOT9X','CHILD_GEOMETRY',...(version==='95'?['WIN95_FILES','DOS_FIRST']:[])],
    mciAudio:version==='95',startupBarrier:version==='95',mouseCount:7,timeout:480000,paintTimeout:10000});
