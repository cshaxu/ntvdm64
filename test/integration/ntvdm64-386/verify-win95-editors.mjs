import { matchesSafePowerOff } from './safe-power-off.mjs';
import win3Desktop, { observeWin3 } from '../vdmboot/win3-desktop.mjs';
import { prepareLfnPair, pairDone, prepareWin95Files, verifyWin95Files } from '../vdmboot/lfn-pair.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { execFileSync, ownedDesktop } from "../../support/integration-process.mjs";
import { buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { compareStartup, referenceLevels, verifyStartup } from '../audio-output/startup-levels.mjs';
import { reuseDesktopPreflight, requirePrivateDesktop, runtimeWorkerPid, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { guestWindowsPath, mapGuestDrive, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand } from '../run-prepared-windows-desktop.mjs';
import { buildMouseTools } from '../multitask/windows-scheduling.mjs';
import { verifyWindowedText, guardProgramGroups, fileMenuState } from './windowed-editor-frame.mjs';
import { prepareEditorGrid } from './verify-win31-identity.mjs';
import { prepareEditorAudio, observeEditorAudio, verifyEditorAudio } from './editor-audio.mjs';
import { verifyEditorFullscreen } from './editor-fullscreen-probe.mjs';

const switches=['MouseMenu','GuestUserInput','SaveWitness','ReadWriteWitness','FullscreenTransitions','FrontendKeyboard','Windows31','BlockingDosFirst','StartupAudio','MciAudio'];
const argv=process.argv.slice(2), flags=new Set(), options=[];
for(let index=0;index<argv.length;index++){
    const arg=argv[index].toLowerCase();
    const flag=switches.find(name=>arg==='-'+name.toLowerCase() ||
        arg==='--'+name.replace(/([a-z]|\d)([A-Z])/g,'$1-$2').toLowerCase());
    if(!flag) options.push(/^--?drivers$/i.test(arg)?'--multitask':arg,argv[++index]);
    else {
        assert(!flags.has(flag),'Duplicate option: '+flag);
        flags.add(flag);
    }
}
const {DriverImage,InstanceDriver,InterruptObserver,PackageRoot,InstallSource,InstallRoot,Observer,OutputRoot,
    FrontendMouseProbeRoot,ThreadSnapshot,VdmbootRoot,EditorVersion,DosOnly='0',Multitask='1',DismissWelcomeTitleHex=''}=
    fixtureOptions(['DriverImage','InstanceDriver','PackageRoot','InstallSource','Observer','OutputRoot'],
        ['InstallRoot','InterruptObserver','FrontendMouseProbeRoot','ThreadSnapshot','VdmbootRoot','EditorVersion','DosOnly','Multitask','DismissWelcomeTitleHex'],options);
const [mouseMenu,guestInput,save,readWrite,fullscreen,keyboard,legacy31,dosFirst,startupAudio,mciAudio]=switches.map(flag=>flags.has(flag));
assert([DosOnly,Multitask].every(value=>/^[01]$/.test(value)),'DOSONLY and Multitask require 0 or 1');
const guestOnly=DosOnly==='1', multitask=Multitask==='1', blocking=!guestOnly&&!multitask;
const version=EditorVersion??(legacy31?'31':'95'), windows31=['30','31','32'].includes(version);
const matrix=EditorVersion!==undefined;
const boot9x=Boolean(VdmbootRoot&&!windows31);
assert(!mciAudio||matrix&&['31','95'].includes(version),'MCI needs a Win31 or Win95 VDMBOOT disk');
assert(!startupAudio||boot9x,'Startup audio needs a 9x VDMBOOT disk');
const shell=boot9x?'C:\\WINDOWS\\COMMAND.COM':'C:\\COMMAND.COM';
assert(VdmbootRoot ? ['30','31','32','95','98','me'].includes(version) && matrix && !InstallRoot : ['30','31','95','98','me'].includes(version),'Unsupported editor version');
if(matrix)assert(VdmbootRoot&&!legacy31&&!guestOnly&&multitask&&keyboard&&readWrite&&!dosFirst,
    'Expected VDMBOOT windowed mixed editors with DOSONLY=0, MULTITASK=1');
const frontendRoot=FrontendMouseProbeRoot&&path.resolve(FrontendMouseProbeRoot);
assert(!(guestOnly||!multitask)||guestInput,'Profile variations require the production controller');
assert(!blocking||(frontendRoot&&readWrite),'Blocking editor requires frontend input and read/write witnesses');
assert((!keyboard&&!fullscreen)||frontendRoot,'Frontend input and frame tools required');
assert(!frontendRoot||guestInput,'Frontend mouse requires the production controller');
assert(!guestInput||(!mouseMenu&&save),'GuestUserInput requires SaveWitness and excludes MouseMenu');
assert(!readWrite||(guestInput&&save),'ReadWriteWitness requires GuestUserInput and SaveWitness');
assert(guestInput||InterruptObserver,'Diagnostic editor witness requires InterruptObserver');
assert(!DismissWelcomeTitleHex||(/^(?:[0-9a-f]{2}){1,63}$/i.test(DismissWelcomeTitleHex) &&
    !Buffer.from(DismissWelcomeTitleHex,'hex').includes(0)),'Welcome title requires nonzero guest ANSI bytes in hexadecimal');
const pkg=fs.realpathSync(PackageRoot), observer=fs.realpathSync(Observer), family='Win'+version;
if(!guestInput){
    const image=fs.readFileSync(path.join(pkg,'system32/ntvdm.exe'));
    assert(image.includes(Buffer.from('MVDM_SCREEN_TRACE'))&&image.includes(Buffer.from('MVDM_REAL_COMMAND','utf16le')),
        'Expected a diagnostic real-command NTVDM');
}

const copy=VdmbootRoot ? {Task:buildOwnedPath(OutputRoot)} : await prepareGuestProbeCopy({Version:windows31?version:'95',DriverImage,InstanceDriver,InterruptObserver,InstallSource,
    InstallRoot,OutputRoot,MouseDriver:path.join(repo,'assets/release/MOUSE.DRV')});
const {Task:task,Source:source,Original:original}=copy;
let dest=copy.Destination, soundCases;
const endpoint=path.join(repo,'build/.ninja/fixtures-x64/audio-output-observer.exe');
const out=file=>path.join(task,file), patch=file=>path.join(dest,'PATCH',file), log=file=>out('runtime/'+file);
const read=file=>fs.readFileSync(file,'latin1');
const preserve=(file,target)=>fs.copyFileSync(file,target,fs.constants.COPYFILE_EXCL);
const inputKeys=new Map([[13,131073],[8,131074],[27,196609],[9,196610],[16,196611],[17,196612],[18,196613],[186,59],[190,46],[220,92]]);
const modifiers=new Map([[16,4],[17,1],[18,2]]);

async function prepare() {
    if(matrix)await buildMouseTools(task);
    if(VdmbootRoot)return buildController();
    await runGuestCommand('select-guest-launch',[dest,task,windows31?version:'95',DosOnly,Multitask,'install'],task,'select.log');
    assert.equal(/^dosonly\s*$/im.test(read(patch('CONFIG.NT'))),guestOnly,'Selected DOSONLY mismatch');
    const system=path.join(dest,'SYSTEM.INI'), lines=read(system).split(/\r?\n/).map(line=>line.trimEnd().toLowerCase());
    for(const driver of ['INSIGNIA.386','MLTITASK.386']){
        assert.equal(lines.includes('device='+path.join(guestWindowsPath(dest),'PATCH',driver).toLowerCase()),driver==='INSIGNIA.386'||multitask,'Selected driver mismatch: '+driver);
    }
    preserve(system,out('selected-system.ini'));
    await runGuestCommand('prepare-guest-witness',[dest,task,pkg,'prompts',readWrite?'seed':save?'empty':'none'],task,'prepare-prompts.log');
    assert.equal(hashFile(path.join(pkg,'system32/COMMAND.COM')),hashFile(patch('COMMAND.COM')),'COMMAND copy mismatch');
    await buildController();
    await runGuestCommand('prepare-guest-witness',[dest,task,out('controller.exe'),'controller'],task,'prepare-controller.log');
}

async function buildController(){
    const features=[[boot9x&&version==='95','WIN95_FILES'],[mciAudio,'MCI'],[matrix,'CHECK_SCREEN'],[boot9x,'BOOT9X'],[version==='30','WIN30'],[VdmbootRoot&&version==='30','SELECT_MOUSE'],[mouseMenu,'MOUSE_MENU'],[save,'SAVE_WITNESS'],[guestInput,'GUEST_INPUT'],[guestOnly,'GUEST_ONLY'],
        [fullscreen,'FULLSCREEN'],[blocking,'BLOCKING'],[dosFirst,'DOS_FIRST'],[frontendRoot,'FRONTEND'],[keyboard,'FRONTEND_KEYS'],
        [!windows31&&(mouseMenu||guestInput),'CHILD_GEOMETRY']].filter(([enabled])=>enabled).map(([,name])=>name);
    const controller=out('controller.exe'), builder=path.join(repo,'test/integration/setup/build-win95-editor.cmd');
    const args=[controller,dest,features.join(';'),DismissWelcomeTitleHex];
    const receipt=await runOwned(process.env.ComSpec||'cmd.exe',['/d','/v:off','/s','/c',cmdLine(builder,args)],{
        stdout:out('controller-build.stdout.txt'),stderr:out('controller-build.stderr.txt'),windowsVerbatimArguments:true,timeout:300000,
        onSpawn:pid=>writeJson(out('controller-build.process.json'),{pid,start:new Date().toISOString(),arguments:args})
    });
    fs.writeFileSync(out('controller-build.exit.txt'),receipt.exit+'\n');
    assert.equal(receipt.exit,0,'Editor controller build failed');
    const bound=await runOwned(path.join(repo,'build/.ninja/fixtures-x64/win31-probe-paths.exe'),
        ['--fields',controller,'@W31_BOOT_PATH@',patch('BOOT.BIN'),'@W31_READY_PATH@',patch('READY.BIN')],
        {stdout:out('controller-paths.log'),timeout:10000});
    assert.equal(bound.exit,0,'Controller path binding failed');
}

async function bootEditors(stage,binary) {
    const cwd=path.join(stage,'BOOT'), c=path.join(cwd,'C'), win=path.join(c,'WINDOWS');
    dest=path.join(stage,'E');
    fs.mkdirSync(patch(''),{recursive:true});
    fs.cpSync(InstallSource,c,{recursive:true});
    if(windows31){
        assert(!fs.existsSync(path.join(InstallSource,'KIT')));
        requirePrivateDesktop(observer,log('desktop-environment.txt'));
        guardProgramGroups(win);
    }
    const flat=fs.existsSync(path.join(VdmbootRoot,'VDMBOOT.COM'));
    const addon=file=>path.join(VdmbootRoot,flat?'':path.parse(file).name.toLowerCase(),file);
    for(const f of ['VDMBOOT.COM','VDMFAT.DLL'])preserve(addon(f),path.join(cwd,f));
    const driverDir=boot9x&&version!=='95'?c:path.join(win,'SYSTEM');
    if(boot9x){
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
        if(version==='95')await prepareWin95Files(path.join(c,'LFN'),task);
    }
    for(const [file,src] of [['INSIGNIA.386',InstanceDriver],['MLTITASK.386',DriverImage]]){
        if(windows31)assert.equal(hashFile(path.join(driverDir,file)),hashFile(src),file);
        else fs.copyFileSync(src,path.join(driverDir,file));
    }
    await prepare();
    if(mciAudio)soundCases=await prepareEditorAudio(dest,win,log,windows31&&path.join(process.env.NTVDM_TEMP,'fixtures/vdmboot/audio31'));
    preserve(out('controller.exe'),path.join(win,'VMTEST.EXE'));
    for(const n of ['A','B']){
        fs.writeFileSync(patch(n+'.TXT'),'seed'+n);
        if(!boot9x){
            for(const ext of ['RDY','RUN','END'])assert(!fs.existsSync(patch(n+'.'+ext)));
            fs.writeFileSync(patch('R'+n+'.BAT'),'@echo READY>'+n+'.RDY\r\n',{flag:'wx'});
        }
        // These PATCH receipts belong to the editor command. The earlier LFN
        // probe writes its own binary A.END/B.END on the guest C drive.
        fs.writeFileSync(patch('E'+n+'.BAT'),'@echo %1 %2>'+n+'.RUN\r\n@%1 %2\r\n@echo CLOSED>'+n+'.END\r\n',{flag:'wx'});
        execFileSync(addon('PIF.EXE'),['create',path.join(win,n+'.PIF'),'--title','Prompt probe '+n,
            '--program',shell,'--directory',patch(''),'--arguments',boot9x?'/K C:\\'+n+'.COM':'/K R'+n+'.BAT','--config','','--autoexec','',
            '--close-on-exit','--w386-flags','0x21002','--min-memory','128','--max-memory','640']);
    }
    const config=path.join(c,'CONFIG.SYS'), ini=path.join(win,'WIN.INI');
    // The DOS prompts use the staged PATCH directory and the installed O:\WINNT editors.
    const drive=dest[0].toUpperCase(), required=drive>'O'?drive:'O';
    const settings=read(config);
    const updated=settings.replace(/^LASTDRIVE=([A-Z])/gim,(line,letter)=>letter.toUpperCase()<required?'LASTDRIVE='+required:line);
    if(updated!==settings)fs.writeFileSync(config,updated,'latin1');
    if(!/^LASTDRIVE=/im.test(settings))fs.appendFileSync(config,'\r\nLASTDRIVE='+required+'\r\n');
    const grid=version==='31'&&await prepareEditorGrid(pkg,observer,dest,win,task);
    // Start observing before the two minimized DOS VMs. Win95 launches
    // its own prompts after the MIDI/startup rendezvous.
    const controller='C:\\WINDOWS\\VMTEST.EXE';
    const load=boot9x&&version!=='95'?controller+' C:\\WINDOWS\\A.PIF C:\\WINDOWS\\B.PIF':'';
    fs.writeFileSync(ini,read(ini).replace(/^load=.*/im,'load='+load)
        .replace(/^run=.*/im,'run='+(boot9x&&!load?controller:'')),'latin1');
    writeJson(out('boot.json'),{version,InstallSource,boot:hashFile(addon('VDMBOOT.COM')),fat:hashFile(addon('VDMFAT.DLL')),
        ...(boot9x?{io:hashFile(path.join(c,'IO.SYS')),windows:hashFile(path.join(win,'WIN.COM')),
            timer:hashFile(addon('W9XTIMER.386')),lfn:hashFile(addon('W9XLFN.386'))}:{}),
        command:hashFile(path.join(c,shell.slice(3))),instance:hashFile(InstanceDriver),multitask:hashFile(DriverImage)});
    try {
        if(boot9x){
            const logos=fs.readFileSync(path.join(InstallSource,'WINDOWS','LOGOS.SYS'));
            const shutdown=await play(stage,binary,cwd,logos);
            assert(shutdown,'Guest did not reach safe power-off');
            assert(pairDone(c,task),'Missing dual DOS VM receipts');
            const ready=fs.readFileSync(patch('READY.BIN'));
            assert(ready.readUInt32LE(4)&8,'Expected enhanced mode');
            assert(ready.readUInt16LE(8),'Missing desktop window');
            if(version==='95'&&process.env.NTVDM_TEST_PCM_TRACE==='1'){
                const phases=fs.readFileSync(patch('VMEXIT.BIN'));
                assert.equal(phases.length,120);
                for(let i=0;i<10;i++){
                    assert.equal(phases.readUInt16LE(12*i),i+1);
                    assert.notEqual(phases.readUInt16LE(12*i+8),0xffff);
                }
            }
            verify(true);
            if(version==='95')verifyWin95Files(patch(''),path.join(c,'LFN'),task);
            if(mciAudio)verifyEditorAudio(soundCases);
            if(shutdown.audioError)throw shutdown.audioError;
            return;
        }
        await win3Desktop({c,logs:out('runtime'),version,mode:'3',
            editor:{image:path.join(win,grid?'VMGRID.EXE':'VMTEST.EXE'),ready:patch('READY.BIN')},
            boot:(phase,action)=>play(stage,binary,cwd,null,{phase,action})});
        assert.match(read(log('observer.txt')), /^result=exited\r?$/m,'Guest did not exit');
        preserve(path.join(c,'RETURN.TXT'),out('RETURN.TXT'));
        assert.match(read(out('RETURN.TXT')),/RETURNED/);
        if(grid)grid();
        verify();
        if(mciAudio)verifyEditorAudio(soundCases);
    } finally {
        if(mciAudio)for(const file of ['MCI.BIN','MMCI.BIN','MIDIDEV.BIN','MIDIACK.BIN']){
            const receipt=path.join(dest,file);
            if(fs.existsSync(receipt))preserve(receipt,out(file));
        }
        if(version==='95')fs.cpSync(path.join(c,'LFN'),out('lfn'),{recursive:true});
        fs.cpSync(patch(''),out('witness'),{recursive:true});
        if(boot9x)for(const f of ['A.RDY','B.RDY','A.END','B.END','BOOTLOG.TXT'])
            if(fs.existsSync(path.join(c,f)))fs.copyFileSync(path.join(c,f),out(f));
    }
}

function queueEvidence(stage) {
    if(version!=='95'||process.env.NTVDM_TEST_PCM_TRACE!=='1')return process.env;
    const exe=path.join(repo,'build/.ninja/msvc-x86-release/worker/ntvdm.exe');
    const map=read(exe+'.map');
    const base=parseInt(map.match(/Preferred load address is ([\da-f]+)/i)[1],16);
    const offsets=new Map(Array.from(map.matchAll(/^ \w+:\w+\s+_(\w+)\s+([\da-f]+)\s/gmi),
        ([,name,address])=>[name,parseInt(address,16)-base]));
    const names=['DspTransferSize','StartingDmaAddr','VirtualIca','SbInterrupt','DspTransferBuffer','WaveFormat','bDspPaused'];
    assert.equal(hashFile(exe),hashFile(path.join(stage,'system32/ntvdm.exe')));
    for(const [i,key] of ['DspTransferQueued','DspPcm','DspTransferStatus'].entries())
        assert.equal(offsets.get(key)-offsets.get('DspTransferSize'),[4,8,32][i]);
    const rvas=names.map(name=>offsets.get(name).toString(16)).join(' ');
    return {...process.env,NTVDM_TEST_PCM_RVAS:rvas};
}

async function captureStartup(stage, signal) {
    let pid;
    for(let i=0;i<120&&!pid;i++){
        await delay(150,undefined,{signal});
        pid=runtimeWorkerPid(observer,stage);
    }
    assert(pid,'No private audio worker');
    const result=await runOwned(endpoint,[log('audio-ready.txt'),pid,'--startup'],{
        env:queueEvidence(stage),stdout:log('levels.log'),stderr:log('levels.err'),timeout:180000,signal
    });
    assert.equal(result.exit,0,'Startup waveform capture failed');
    const media=path.join(InstallSource,'WINDOWS/MEDIA/The Microsoft Sound.wav');
    const captured=read(log('levels.log'));
    const levels=[...captured.matchAll(/^rms ([\d.]+)/gm)].map(m=>Number(m[1]));
    const receipt=compareStartup(referenceLevels(fs.readFileSync(media)),levels);
    writeJson(log('continuity.json'),receipt);
    verifyStartup(receipt);
    if(version==='95'&&process.env.NTVDM_TEST_PCM_TRACE==='1')
        assert(/^queue \d+ \d+ /m.test(captured),'No worker PCM samples captured');
}

async function play(stage,binary,cwd,logos,win3) {
    if(!cwd)mapGuestDrive(stage, dest);
    saveRuntimeManifest(stage,log('manifest.json'));
    const keep=new Set(['SYSTEMROOT','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE','PROCESSOR_IDENTIFIER','OS','PSEXECUTIONPOLICYPREFERENCE']);
    const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>keep.has(key.toUpperCase())));
    const system=process.env.SystemRoot;
    Object.assign(env,{PATH:binary+';'+path.join(system,'System32')+';'+system,TEMP:process.env.NTVDM_TEMP,TMP:process.env.NTVDM_TEMP,
        MVDM_COMPLETION_COUNT:patch('DONE.BIN'),MVDM_PROMPT_READERS:patch('READERS.BIN'),
        MVDM_SCREEN_TRACE:out('screens.txt'),MVDM_EDITORS_READY:patch('EDITORS.BIN'),
        MVDM_REAL_COMMAND:'1',MVDM_CONTINUATION_TRACE:out('trace.txt'),
        MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe'),...ownedDesktop});
    if(guestInput) env.MVDM_OBSERVER_CAPTURE_WINDOW='1';
    const timeout=boot9x?480000:win3?720000:matrix?300000:fullscreen||keyboard?180000:90000, report=log('observer.txt');
    const controller=new AbortController();
    let done=false, observerPid;
    const launch=cwd?['--id='+process.pid,'VDMBOOT.COM',path.join(cwd,'C'),'--dedicated-console']:[patch('WIN.PIF')];
    const pending=runOwned(observer,[path.join(binary,'run16.exe'),cwd??dest,report,...launch,'--observation-timeout-ms',String(timeout)],{
        cwd,env,stdout:report+'.stdout',stderr:report+'.stderr',timeout:timeout+15000,signal:controller.signal,
        onSpawn:pid=>{observerPid=pid;writeJson(log('process.json'),{pid,start:new Date().toISOString(),stage});}
    }).then(result=>({result}),error=>({error})).finally(()=>{done=true;});
    const audio=startupAudio&&captureStartup(stage,controller.signal).then(()=>null,error=>error);
    const mci=mciAudio&&observeEditorAudio(soundCases,observer,timeout,stage,endpoint,controller.signal);
    const input=async(args,label)=>{
        const result=await runOwned(path.join(frontendRoot,'probe.exe'),args.map(String),{stdout:log(label+'.stdout'),timeout:10000});
        assert.equal(result.exit,0,'Frontend editor input failed: '+label);
    };
    let sequence=0, keyModifiers=0;
    const frames=[], roundtrips=[];
    async function capture(label, switching=false) {
        const image=log(label+'.bmp');
        const shot=await runOwned(path.join(frontendRoot,'surface.exe'),[frontend,desktop(),image],
            {stdout:log(label+'.log'),timeout:10000});
        if(switching&&shot.exit===1)return; // NTCON can have no window during the mode change.
        assert.equal(shot.exit,0,'Cannot capture windowed editor: '+label);
        return image;
    }
    let frontend, last=performance.now(), stalled=false;
    const inputTimings=[];
    const desktop=()=>'NTVDMConsoleTest-'+observerPid;
    function findFrontend() {
        const target=path.join(binary,'ntcon.exe').toLowerCase();
        const rows=runtimePackageUsers(observer,stage).split(/\r?\n/).map(line=>line.split('\t'))
            .filter(([,image])=>image?.toLowerCase()===target);
        assert(rows.length<=1,'Ambiguous editor NTCON');
        const pid=rows[0]?.[0];
        if(boot9x&&frontend)assert.equal(pid,frontend,'Editor frontend changed');
        return pid;
    }
    const deadline=performance.now()+timeout+15000;
    try {
        if(win3){
            frontend=await observeWin3({...win3,logs:out('runtime'),observer,stage,getDesktop:desktop,done:()=>done});
            last=performance.now();
        }
        while(frontendRoot&&!done&&performance.now()<deadline) {
            let request;
            try {request=fs.readFileSync(patch('MREQ.BIN'));}
            catch(error) {if(!['ENOENT','EBUSY','EPERM','EACCES'].includes(error.code)) throw error;}
            if(observerPid&&request?.length>=8&&request.readUInt16LE()===sequence+1){
                const next=sequence+1, dx=request.readInt16LE(2), dy=request.readInt16LE(4), buttons=request.readUInt16LE(6);
                const batch=buttons===0x5000;
                if(batch)assert((win3||boot9x) && dx>0 && dx<=16 && dx%2===0);
                if(request.length!==(batch?8+dx:8)){await delay(20);continue;}
                const received=performance.now();
                const hook=path.join(frontendRoot,'mouse-hook.dll');
                const startup=boot9x&&version==='95'&&buttons===0x3004;
                if(startup)await audio;
                // Each input still resolves the window by PID on the private desktop.
                // Check stage ownership at binding, display and mode boundaries.
                if(!win3&&(!boot9x||!frontend||(buttons>=0x3000&&buttons<0x4000)||buttons===0x8000))
                    frontend=findFrontend();
                assert(frontend,'Expected one owned NTCON for editor input');
                if(startup){
                    assert.equal(next,1,'Startup rendezvous must precede editor input');
                }else if(version==='30' && (buttons===0x3005 || buttons===0x3006)){
                    // An accepted Escape does not prove that EDIT has repainted.
                    const opening=buttons===0x3005, until=performance.now()+3000;
                    let heading=false;
                    for(let i=0;;i++){
                        const frame={x:dx,y:dy,file:await capture('file-'+next+'-'+i)};
                        const state=fileMenuState(frame);
                        if(opening ? state==='item' : state==='closed')break;
                        // Escape can leave File selected in menu-bar navigation.
                        if(!opening && state==='heading' && !heading){
                            heading=true;
                            await input([frontend,desktop(),hook,'--key',1,196609,1,0,1,196609,0,0,
                                log('menu-bar.txt')],'menu-bar');
                        }
                        assert(performance.now()<until,'Missing File menu transition in '+frame.file);
                        await delay(80);
                    }
                }else if(matrix&&buttons>=0x3000&&buttons<=0x3003){
                    assert.equal(buttons,0x3000+frames.length,'Out-of-order display checkpoint');
                    const label=['native-before','native-after','dos-before','dos-after'][frames.length];
                    const frame={x:dx,y:dy}, until=performance.now()+(boot9x?10000:3000);
                    const kind=frames.length<2?'native':'dos';
                    for(let sample=0;;sample++){
                        frame.file=await capture(label+'-'+sample);
                        if(buttons&1){
                            try {verifyWindowedText(frames.at(-1),frame,kind);break;}
                            catch(error){if(error.code!=='ERR_ASSERTION')throw error;}
                        } else if(verifyWindowedText(frame,null,kind))break;
                        // No further input until the requested client has actually painted.
                        if(performance.now()>=until){
                            assert.fail('Missing editor paint at '+label+' in '+frame.file);
                        }
                        await delay(80);
                    }
                    frames.push(frame);
                    writeJson(log('frames.json'),frames);
                } else if(buttons&0x4000){
                    const keys=[];
                    function edge(scan,vk,down) {
                        assert(inputKeys.has(vk)||(vk>=48&&vk<=57)||(vk>=65&&vk<=90)||vk===32,'Unsupported fixture key '+vk);
                        const bit=modifiers.get(vk)??0;
                        keyModifiers=down?keyModifiers|bit:keyModifiers&~bit;
                        keys.push(scan,inputKeys.get(vk)??vk,down,keyModifiers);
                    }
                    if(batch){
                        for(let i=8;i<request.length;i+=2){
                            const word=request.readUInt16LE(i);
                            if(word&0x4000)edge(29,17,1);
                            if(word&0x8000)edge(42,16,1);
                            edge((word>>8)&63,word&255,1);
                            edge((word>>8)&63,word&255,0);
                            if(word&0x8000)edge(42,16,0);
                            if(word&0x4000)edge(29,17,0);
                        }
                    }else edge(dx,dy,buttons&1);
                    await input([frontend,desktop(),hook,'--key',...keys,log('key-'+next+'.txt')],'key-'+next);
                } else if([0x2000,0x2001,0x8000].includes(buttons)){
                    const editor=buttons===0x8000?undefined:buttons===0x2000?'Native':'Dos';
                    await verifyEditorFullscreen({probeRoot:frontendRoot,frontend,desktop:desktop(),prefix:log((editor?'block-':'full-')+next),
                        blockingEditor:editor,threadSnapshot:ThreadSnapshot,windowedDos:true,binary,win3:Boolean(win3),
                        seed:matrix?/seedB/:null});
                    if(boot9x)findFrontend();
                    if(matrix&&!editor){
                        const hwnd=request.readUInt16LE(2);
                        assert(hwnd&&frames.length===2,'Expected an active DOS prompt before text entry');
                        roundtrips.push(hwnd);
                        writeJson(log('fullscreen.json'),roundtrips);
                    }
                } else {
                    await input([frontend,desktop(),hook,dx,dy,buttons,log('mouse-'+next+'.txt')],'mouse-'+next);
                }
                const ack=Buffer.alloc(2);
                ack.writeUInt16LE(next);
                fs.writeFileSync(patch('MACK.NEW'),ack);
                // The reader briefly owns MACK.BIN. Never deliver the input twice.
                const until=Math.min(deadline,performance.now()+1000);
                for(;;){
                    try {fs.renameSync(patch('MACK.NEW'),patch('MACK.BIN'));break;}
                    catch(error){
                        if(!['EPERM','EBUSY'].includes(error.code)||performance.now()>=until)throw error;
                        await delay(15);
                    }
                }
                sequence=next;
                const acknowledged=performance.now();
                if(boot9x||win3)inputTimings.push({sequence,buttons,batchKeys:batch?dx/2:0,
                    requestGapMs:Math.round(received-last),serviceMs:Math.round(acknowledged-received)});
                last=acknowledged;
                stalled=false;
            } else if(logos&&frontend&&fs.existsSync(patch('EXITRET.BIN'))){
                // ExitWindows switches modes before displaying the installed safe-to-switch-off image.
                for(const ext of ['log','bmp'])fs.rmSync(log('power-off.'+ext),{force:true});
                const image=await capture('power-off',true);
                if(image&&matchesSafePowerOff(logos,image)){
                    if(boot9x)findFrontend();
                    if(mciAudio)await mci;
                    return {audioError:await audio};
                }
                await delay(1000);
            } else if(matrix&&!stalled&&performance.now()-last>30000){
                stalled=true;
                if(!win3)frontend=findFrontend();
                if(frontend)await capture('stall-'+sequence).catch(error=>fs.writeFileSync(log('stall-'+sequence+'.txt'),error.message));
            }
            if(!done) await delay(20);
        }
        assert(!frontendRoot||done,'Owned editor observer deadline');
        const completion=await pending;
        if(completion.error) throw completion.error;
        fs.writeFileSync(log('observer.exit'),completion.result.exit+'\n');
        if(win3){
            assert.equal(completion.result.exit,0);
            assert.match(read(report),/^exit=0x00000000$/m);
        }
    } finally {
        controller.abort();
        await Promise.all([pending,audio,mci]);
        if(boot9x||win3)writeJson(log('input-timings.json'),inputTimings);
        if(boot9x){
            const start=fs.statSync(log('process.json')).mtimeMs;
            const checkpoints=[log('continuity.json'),...['BOOT','READY','IND','BOUND','PAIR'].map(n=>patch(n+'.BIN')),
                ...['A.RDY','B.RDY','A.END','B.END'].map(n=>path.join(cwd,'C',n)),
                log(version==='95'?'key-2.txt':'key-1.txt'),log('power-off.bmp')];
            writeJson(log('boot-timings.json'),Object.fromEntries(checkpoints.map(file=>{
                const stamp=fs.statSync(file,{throwIfNoEntry:false})?.mtimeMs;
                return [path.basename(file),stamp===undefined?null:Math.round(stamp-start)];
            })));
        }
    }
}

function artifacts() {
    return fs.readdirSync(patch(''),{withFileTypes:true}).filter(entry=>entry.isFile()&&/^MOUSE.*\.BIN$/i.test(entry.name))
        .map(entry=>entry.name);
}
function verify(safeOff=false) {
    const observation=safeOff?'':read(log('observer.txt'));
    if(!safeOff)assert.match(observation,/^result=exited\r?$/m,'Editor observer did not see an exit');
    const result={family,dosonly:Number(DosOnly),instanceDriver:true,multitask:Number(Multitask),
        editors:[guestOnly?'EDIT.COM':'EDIT.EXE','EDIT.COM'],guestUserInput:guestInput,frontendMouse:Boolean(frontendRoot),
        fullscreenTransitions:fullscreen,frontendKeyboard:keyboard,mouseMenu:mouseMenu||guestInput,saveVerified:save,readWriteVerified:readWrite,
        observerExit:safeOff?null:/^exit=(\S+)/m.exec(observation)?.[1]??'',
        normalShutdownProved:safeOff||Boolean(VdmbootRoot&&windows31)};
    if(safeOff)Object.assign(result,{safePowerOff:true,retirement:'owned observer after LOGOS.SYS match'});
    if(!guestInput){
        assert.equal(fs.readFileSync(patch('DONE.BIN')).readUInt32LE(),2,'Expected two real editor completions');
        const frames=read(out('screens.txt')).split(/(?=^VM=)/m).filter(frame=>/^\s*VM=/i.test(frame));
        const native=frames.find(frame=>/New File/i.test(frame)&&/Exit/i.test(frame));
        const dos=frames.find(frame=>/Save As/i.test(frame)&&/Exit/i.test(frame)&&!/New File/i.test(frame));
        assert(native&&dos,'Both editor File menus must be observed');
        result.nativeVm=/^VM=(\w+)/.exec(native)?.[1];
        result.dosVm=/^VM=(\w+)/.exec(dos)?.[1];
        assert(result.nativeVm&&result.dosVm&&result.nativeVm!==result.dosVm,'Expected distinct guest VMs');
        const trace=read(out('trace.txt'));
        assert([...trace.matchAll(/^7 /gm)].length>=2&&[...trace.matchAll(/^8 /gm)].length>=2,
            'Expected both real command admissions and completions');
        Object.assign(result,{completed:2,menus:true});
    }
    if(guestInput && !windows31){
        // The guest writes this only after both prompt windows disappear.
        // A return from ExitWindows may overwrite the pre-call sentinel.
        const exit=fs.readFileSync(patch('EXITRET.BIN'));
        assert.equal(exit.length,2,'Invalid editor exit witness');
        result.exitWindowsReached=true;
        result.exitWindowsReturn=exit.readUInt16LE()===0xffff?null:exit.readUInt16LE();
        if(safeOff)assert.equal(result.exitWindowsReturn,null,'ExitWindows returned');
        else assert.equal(result.observerExit,'0x00000000','Abnormal editor host exit');
    }
    if(VdmbootRoot){
        for(const n of ['A','B']){
            const command = read(patch(n+'.RUN')).trim().toLowerCase();
            assert.equal(command,'o:\\winnt\\edit.'+(n==='A'?'exe a.txt':'com b.txt'));
            assert.equal(read(patch(n+'.END')).trim(),'CLOSED');
        }
    }
    if(save)for(const [name,value] of [['A.TXT',readWrite?'aaaseedA':'aaa'],['B.TXT',readWrite?'bbbseedB':'bbb']]){
        const actual=read(patch(name));
        assert(actual===value||actual===value+'\r\n','Wrong saved contents: '+name);
        preserve(patch(name),out(name));
    }
    if((mouseMenu||guestInput)&&!blocking){
        const receipts=artifacts();
        assert.equal(receipts.length,guestInput?6+Number(boot9x)+2*Number(DosOnly):save?5:4,'Mouse receipt count mismatch');
        result.mouseReceipts=receipts.length;
        for(const name of receipts){
            const bytes=fs.readFileSync(patch(name));
            assert.equal(bytes.length,78,'Invalid mouse receipt');
            assert(Math.abs(bytes.readInt16LE(8)-bytes.readInt16LE(12))<=3 &&
                Math.abs(bytes.readInt16LE(10)-bytes.readInt16LE(14))<=4,'Mouse missed editor target: '+name);
        }
    }
    if(matrix){
        if(!safeOff)assert.equal(result.observerExit,'0x00000000');
        const frames=JSON.parse(read(log('frames.json')));
        assert.equal(frames.length,4,'Missing windowed editor snapshots');
        if(fullscreen)assert.equal(JSON.parse(read(log('fullscreen.json'))).length,1,'Missing DOS editor fullscreen round trips');
        result.display=['native','dos'].map((kind,i)=>verifyWindowedText(frames[2*i],frames[2*i+1],kind));
    }
    writeJson(out('editor-result.json'),result);
}

if(VdmbootRoot){
    fs.mkdirSync(task,{recursive:true});
    fs.mkdirSync(out('runtime'));
    const originals=startupAudio?['MEDIA/The Microsoft Sound.wav','SYSTEM.DAT','USER.DAT','WIN.INI','SYSTEM.INI']
        .map(file=>path.join(InstallSource,'WINDOWS',file)):[];
    const before=originals.map(file=>hashFile(file));
    if((startupAudio||mciAudio)&&!reuseDesktopPreflight(mciAudio?25:9)){
        const preflight=await runOwned(observer,['--environment-check',mciAudio?'25':'9',log('environment.txt')],{
            stdout:log('environment.stdout'),timeout:15000
        });
        assert.equal(preflight.exit,0,'Windows audio environment unavailable');
    }
    if(startupAudio||mciAudio)writeJson(log('audio-inputs.json'),{originals,before});
    try {await withPhysicalRuntimeStage(pkg,observer,bootEditors,{retireOwnedUsers:true});}
    finally {assert.deepEqual(originals.map(file=>hashFile(file)),before,'Source installation changed');}
    console.log('PASS VDMBOOT '+family+' windowed mixed editors');
} else try {
    await prepare();
    if(guestInput && !windows31)assert(!fs.existsSync(patch('EXITRET.BIN')), 'Stale editor exit witness');
    fs.mkdirSync(out('runtime'));
    await withPhysicalRuntimeStage(pkg,observer,play,{retireOwnedUsers:true});
    verify();
    console.log('PASS '+family+' two prompt editor witnesses');
} catch(error) {
    fs.writeFileSync(out('failure.txt'),error.stack+'\n');
    throw error;
} finally {
    try {
        const files=fs.readdirSync(source,{recursive:true,withFileTypes:true}).filter(entry=>entry.isFile());
        assert.equal(files.length,original.length,'Original installation file inventory changed');
        for(const row of original) assert.equal(hashFile(source+row.path),row.sha256,'Original changed: '+row.path);
        fs.writeFileSync(out('original-unchanged.txt'),'Original installation file hashes verified\n');
    } finally {
        try {
            if(guestInput && !windows31)for(const name of ['A.TXT','B.TXT']){
                const file=path.join(dest,name);
                if(fs.existsSync(file))preserve(file,out('root-'+name));
            }
            if(guestInput)for(const name of ['A.TXT','B.TXT','EXITRET.BIN',...artifacts()]){
                if(fs.existsSync(patch(name))) preserve(patch(name),out('observed-'+name));
            }
        } finally {
            removeGuestProbeCopy(dest,task,source);
        }
    }
}
