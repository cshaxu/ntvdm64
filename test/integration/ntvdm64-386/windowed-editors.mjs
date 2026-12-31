import { bindInstall } from '../../../tools/build/stage-dos.mjs';
import { runConsole } from '../observation/console-receipt.mjs';
import { withSurface, surfaceHash } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { copyTestMedia, testMedia } from '../../support/test-media.mjs';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { execFileSync, ownedDesktop } from "../../support/integration-process.mjs";
import { buildOwnedPath, fixtureOptions, hashBytes, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { runtimeWorkerPid, reuseDesktopPreflight, verifiedPackageManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { withWindowInput, windowRecords } from '../observation/window-input.mjs';
import { verifyWindowedText } from './windowed-editor-frame.mjs';
import { prepareEditorAudio, observeEditorAudio, verifyEditorAudio } from './editor-audio.mjs';
import { verifyEditorFullscreen } from './editor-fullscreen-probe.mjs';

export function editorFixture(versions, optional=[]) {
    const {PackageRoot,InstallSource,Observer,OutputRoot,
        FrontendMouseProbeRoot,VdmbootRoot,EditorVersion:version,...extra}=fixtureOptions([
        'PackageRoot','InstallSource','Observer','OutputRoot',
        'FrontendMouseProbeRoot','VdmbootRoot','EditorVersion'],optional);
    assert(versions.includes(version),'Unsupported editor version');
    const task=buildOwnedPath(OutputRoot), out=file=>path.join(task,file);
    const flat=fs.existsSync(path.join(VdmbootRoot,'VDMBOOT.COM'));
    return {...extra, InstallSource, version, task, out,
        addon:file=>path.join(VdmbootRoot,flat?'':path.parse(file).name.toLowerCase(),file),
        observer:fs.realpathSync(Observer),pkg:fs.realpathSync(PackageRoot),
        frontendRoot:path.resolve(FrontendMouseProbeRoot)};
}

const endpoint=path.join(repo, 'assets/test/host/audio-output-observer.exe');
const read=file=>fs.readFileSync(file,'latin1');
const preserve=(file,target)=>fs.copyFileSync(file,target,fs.constants.COPYFILE_EXCL);
const inputKeys=new Map([[13,131073],[8,131074],[27,196609],[9,196610],[16,196611],[17,196612],[18,196613],[186,59],[190,46],[220,92]]);
const modifiers=new Map([[16,4],[17,1],[18,2]]);

async function stageController({dest,patch,win,version}) {
    const controller=path.join(win,'VMTEST.EXE');
    fs.writeFileSync(controller,bindInstall(dest,'VM'+version.toUpperCase()+'.EXE'),{flag:'wx'});
    const capture={};
    const bound=await runOwned(path.join(repo,'build/.ninja/fixtures-x64/win31-probe-paths.exe'),
        ['--fields',controller,'@W31_BOOT_PATH@',patch('BOOT.BIN'),'@W31_READY_PATH@',patch('READY.BIN')],
        {capture,timeout:10000});
    assert.equal(bound.exit,0,'Controller path binding failed '+capture.stdout+capture.stderr);
}

const dosEditor=['EDIT.COM','EDIT.HLP','QBASIC.EXE','QBASIC.HLP'];
function stageEditors(patch) {
    copyTestMedia('DOS',patch(''),dosEditor);
    preserve(path.join(process.env.SystemRoot,'System32','edit.exe'),patch('EDIT.EXE'));
}

async function bootEditors(profile,stage,binary) {
    const {InstallSource,version,out,addon,shell,mciAudio,audioSource}=profile;
    const cwd=path.join(stage,'BOOT'), c=path.join(cwd,'C'), win=path.join(c,'WINDOWS');
    const dest=path.join(stage,'E'), patch=file=>path.join(dest,'PATCH',file);
    const disk={...profile,stage,binary,runtime:path.dirname(binary),cwd,c,win,dest,patch};
    fs.mkdirSync(patch(''),{recursive:true});
    if (!disk.win3) stageEditors(patch);
    const executable = disk.win3 ? name => path.join(testMedia('DOS'), name) : patch;
    disk.executable = executable;
    fs.cpSync(InstallSource,c,{recursive:true});
    for(const f of ['VDMBOOT.COM','VDMFAT.DLL'])preserve(addon(f),path.join(cwd,f));
    const identity=await profile.prepare(disk);
    await stageController(disk);
    if(mciAudio)disk.soundCases=prepareEditorAudio(dest,win,audioSource);
    for(const n of ['A','B']){
        fs.writeFileSync(patch(n+'.TXT'),'seed'+n);
        const args=profile.prompt(patch,n,executable);
        // These PATCH receipts belong to the editor command. The earlier LFN
        // probe writes its own binary A.END/B.END on the guest C drive.
        if(!profile.win3) {
            const command=executable(n==='A'?'EDIT.EXE':'EDIT.COM')+' %1.TXT';
            fs.writeFileSync(patch('E'+n+'.BAT'),'@echo '+command+'>'+n+'.RUN\r\n@'+command+'\r\n@echo CLOSED>'+n+'.END\r\n',{flag:'wx'});
        }
        execFileSync(addon('PIF.EXE'),['create',path.join(win,n+'.PIF'),'--title','Prompt probe '+n,
            '--program',shell,'--directory',patch(''),'--arguments',args,'--config','','--autoexec','',
            '--close-on-exit','--w386-flags','0x21002','--min-memory','128','--max-memory','640']);
    }
    const config=path.join(c,'CONFIG.SYS'), ini=path.join(win,'WIN.INI');
    // Both prompts run their editors in the private PATCH directory.
    const required=dest[0].toUpperCase();
    const settings=read(config);
    const updated=settings.replace(/^LASTDRIVE=([A-Z])/gim,(line,letter)=>letter.toUpperCase()<required?'LASTDRIVE='+required:line);
    if(updated!==settings)fs.writeFileSync(config,updated,'latin1');
    if(!/^LASTDRIVE=/im.test(settings))fs.appendFileSync(config,'\r\nLASTDRIVE='+required+'\r\n');
    const {load='',run='',saveAs}=profile.startup;
    const startup=read(ini).replace(/^load=.*/im,'load='+load).replace(/^run=.*/im,'run='+run);
    fs.writeFileSync(saveAs?path.join(c,saveAs):ini,startup,{encoding:'latin1',flag:saveAs?'wx':'w'});
    const inputs={version,InstallSource,boot:hashFile(addon('VDMBOOT.COM')),fat:hashFile(addon('VDMFAT.DLL')),
        ...identity,command:hashFile(path.join(c,shell.slice(3)))};
    try {
        const shutdown=await profile.launch(disk,callbacks=>play(disk,callbacks));
        verify(disk);
        if(mciAudio)verifyEditorAudio(disk.soundCases);
        if(shutdown?.audioError)throw shutdown.audioError;
        if(!disk.win3)console.log('editor-result',version,disk.mouseCount,'mouse receipts',
            disk.frames.length,'frames',disk.roundtrips.length,'fullscreen round trips');
    } catch(error) {
        try { collect(); }
        catch(detail) { console.error('Editor failure evidence unavailable',detail); }
        throw error;
    }
    function collect() {
        const evidence=disk.win3?out:name=>out(path.join('failure',name));
        if(!disk.win3)fs.mkdirSync(evidence(''));
        writeJson(evidence('boot.json'),inputs);
        if(disk.inputTimings)writeJson(evidence('input-timings.json'),disk.inputTimings);
        if(disk.output)console.error(disk.output.stderr,disk.output.stdout);
        if(mciAudio)for(const file of ['MCI.BIN','MMCI.BIN','MIDIDEV.BIN','MIDIACK.BIN']){
            const receipt=path.join(dest,file);
            if(fs.existsSync(receipt))preserve(receipt,evidence(file));
        }
        profile.collect?.(disk,evidence);
        fs.cpSync(patch(''),evidence('witness'),{recursive:true,
            filter:file=>!dosEditor.includes(path.basename(file)) && path.basename(file)!=='EDIT.EXE'});
    }
}

async function checkFrame(frames,buttons,dx,dy,paintTimeout,capture,win3) {
    if(win3 && buttons===0x3002)
        assert(dy-frames[0].y>=32,'Editor documents must occupy distinct scan lines');
    assert.equal(buttons,0x3000+frames.length,'Out-of-order display checkpoint');
    const label=['native-before','native-after','dos-before','dos-after'][frames.length];
    const kind=frames.length<2?'native':'dos';
    frames.push(await paintedFrame(kind,label,dx,dy,paintTimeout,capture,win3,buttons&1 ? frames.at(-1) : null));
    // Once verified, retain only the pair's coordinates and match.
    if (buttons & 1) { delete frames.at(-1).file; delete frames.at(-2).file; }
}

async function paintedFrame(kind,label,dx,dy,paintTimeout,capture,win3,before) {
    const frame={x:dx,y:dy}, until=performance.now()+paintTimeout;
    let reason='no reference glyphs';
    for(let sample=0;;sample++){
        const next=performance.now()+(win3 && sample<2 ? 24 : 80);
        frame.file=await capture(label+'-'+sample);
        if(before){
            try {frame.match=verifyWindowedText(before,frame,kind);break;}
            catch(error){if(error.code!=='ERR_ASSERTION')throw error;reason=error.message;}
        } else if(verifyWindowedText(frame,null,kind))break;
        // No further input until the requested client has actually painted.
        if(performance.now()>=until){
            console.error('Editor paint samples',sample+1,'before',before&&surfaceHash(before.file),
                'last',surfaceHash(frame.file));
            assert.fail('Missing editor paint at '+label+' at '+dx+','+dy+' '+reason);
        }
        await delay(win3 ? Math.max(1,next-performance.now()) : 80);
    }
    return frame;
}

function keyboard() {
    let keyModifiers=0;
    return function keyEdges(request,batch,dx,dy,buttons) {
        const keys=[];
        function edge(scan,vk,down) {
            assert(inputKeys.has(vk)||(vk>=48&&vk<=57)||(vk>=65&&vk<=90)||vk===32,'Unsupported fixture key '+vk);
            const bit=modifiers.get(vk)??0;
            keyModifiers=down?keyModifiers|bit:keyModifiers&~bit;
            keys.push(scan,inputKeys.get(vk)??vk,down,keyModifiers);
        }
        if(batch){
            if(buttons===0x5002)edge(56,18,1);
            for(let i=8;i<request.length;i+=2){
                const word=request.readUInt16LE(i);
                if(word&0x4000)edge(29,17,1);
                if(word&0x8000)edge(42,16,1);
                edge((word>>8)&63,word&255,1);
                edge((word>>8)&63,word&255,0);
                if(word&0x8000)edge(42,16,0);
                if(word&0x4000)edge(29,17,0);
            }
            if(buttons===0x5002)edge(56,18,0);
        }else edge(dx,dy,buttons&1);
        return keys;
    };
}

async function acknowledge(patch,next,deadline) {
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
}

// A request remains current until its exact sequence is acknowledged.
function readRequest(patch,next,win3) {
    let request;
    try { request=fs.readFileSync(patch('MREQ.BIN')); }
    catch(error) {
        if(['ENOENT','EBUSY','EPERM','EACCES'].includes(error.code))return;
        throw error;
    }
    if(request.length<8 || request.readUInt16LE()!==next)return;
    const dx=request.readInt16LE(2), dy=request.readInt16LE(4), buttons=request.readUInt16LE(6);
    const batch=buttons===0x5000 || (win3 && buttons===0x5002);
    if(batch)assert(dx>0 && dx<=16 && dx%2===0);
    if(request.length===(batch?8+dx:8))return {request,next,dx,dy,buttons,batch};
}

function checkStartup({win3,frames,patch,version}) {
    if(!win3 || frames.length)return;
    for(const id of ['A','B']) if(fs.existsSync(patch(id+'.END'))) {
        const status=fs.existsSync(patch(id+'.ERR')) ? read(patch(id+'.ERR')).trim().split(/\s+/)[0] : '0';
        assert.fail('Win'+version+' '+id+' returned before the first paired frame, ERRORLEVEL '+status+
            ', command '+read(patch(id+'.RUN')).trim());
    }
}

async function dispatch(disk,io,packet) {
    const {win3,version,frames,roundtrips,paintTimeout,menu}=disk;
    const {capture,send,readFrame,frontend,keyEdges}=io;
    const {request,next,dx,dy,buttons,batch}=packet;
    const paint=label=>{checkStartup(disk);return capture(label);};
    switch(buttons) {
    case 0x3000: case 0x3001: case 0x3002: case 0x3003:
        return checkFrame(frames,buttons,dx,dy,paintTimeout,paint,win3);
    case 0x3004:
        assert(disk.startupBarrier && next===1,'Startup rendezvous must precede editor input');
        return io.audio;
    case 0x3005: case 0x3006:
        return menu({buttons,dx,dy,next,capture,send,document:frames[1]});
    case 0x3007:
        assert(win3 && dx===0 && dy===0);
        return send('--mouse',0,0,1,55,0,0,0,0);
    case 0x3008:
        assert(win3 && !roundtrips.length);
        return paintedFrame('native','first-a',dx,dy,paintTimeout,paint,true);
    case 0x3009:
        assert(version==='30' && roundtrips.length===1);
        return paintedFrame('dos','return-b',dx,dy,paintTimeout,paint,true);
    case 0x8000: {
        const hwnd=request.readUInt16LE(2);
        assert(hwnd && frames.length===2,'Expected an active DOS prompt before text entry');
        if(roundtrips.length)assert.equal(hwnd,roundtrips[0]);
        await verifyEditorFullscreen({capture,frontend,prefix:'full-'+next,binary:disk.binary,win3,send,readFrame,
            singleRound:version==='30'?roundtrips.length+1:undefined});
        roundtrips.push(hwnd);
        return;
    }
    case 0: case 1:
        return send('--mouse',dx,dy,buttons,0);
    default:
        assert(buttons===0x4000 || buttons===0x4001 || batch,'Unknown editor operation '+buttons);
        return send('--key',...keyEdges(request,batch,dx,dy,buttons));
    }
}

async function play(disk,{observe,safePowerOff}) {
    const {binary,runtime,cwd,patch,observer,frontendRoot,timeout,mciAudio,soundCases,
        captureStartup,win3}=disk;
    // The batch checks the shared product at admission and after its final reader.
    if(!observe && runtime!==process.env.NTVDM_TEST_BATCH_ROOT)verifiedPackageManifest(runtime);
    const keep=new Set(['SYSTEMROOT','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE','PROCESSOR_IDENTIFIER','OS','PSEXECUTIONPOLICYPREFERENCE']);
    const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>keep.has(key.toUpperCase())));
    const system=process.env.SystemRoot;
    Object.assign(env,{PATH:binary+';'+path.join(system,'System32')+';'+system,TEMP:process.env.NTVDM_TEMP,TMP:process.env.NTVDM_TEMP,
        MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe'),...ownedDesktop});
    const controller=new AbortController();
    let done=false, observerPid, started;
    const launch=['--id='+process.pid,'VDMBOOT.COM',path.join(cwd,'C'),'--dedicated-console'];
    const output={};
    const pending=runConsole(observer, [path.join(binary,'run16.exe'),cwd,'-',...launch,'--observation-timeout-ms',String(timeout)],{
        cwd,env,capture:output,timeout:timeout+15000,signal:controller.signal,
        onSpawn:pid=>{observerPid=pid;started=Date.now();}
    }).then(result=>({result}),error=>({error})).finally(()=>{done=true;});
    const audio=captureStartup?.(disk,endpoint,controller.signal).then(()=>null,error=>error);
    const mci=mciAudio&&observeEditorAudio(soundCases,
        () => disk.startupWorkerPid ?? runtimeWorkerPid(observer,runtime),timeout,endpoint,controller.signal);
    const deadline=performance.now()+timeout+15000;
    const inputTimings=[];
    Object.assign(disk,{frames:[],roundtrips:[],inputTimings,output});
    const desktop=()=>'NTVDMConsoleTest-'+observerPid;
    let last=performance.now(),wake,sequence=0,active;
    // Notifications can coalesce while the guest is still writing the packet.
    function waitRequest() {
        return new Promise(resolve=>{
            const timer=setTimeout(ready,100);
            function ready(){clearTimeout(timer);wake=undefined;resolve();}
            wake=ready;
        });
    }
    async function checkOwner(pid) {
        assert.equal(await disk.frontendPid(),pid,'Editor frontend changed');
    }
    async function nextRequest(io) {
        while(!done && performance.now()<deadline) {
            checkStartup(disk);
            for(const test of soundCases??[])if(test.failure)throw test.failure;
            const packet=observerPid && readRequest(patch,sequence+1,win3);
            if(packet)return packet;
            if(safePowerOff && io && fs.existsSync(patch('EXITRET.BIN'))) {
                disk.exitAt??=Date.now();
                const image=await io.capture('power-off',true);
                if(image?.length && safePowerOff(image)){
                    disk.powerOffAt=Date.now();
                    await checkOwner(io.frontend);
                    await mci;
                    return;
                }
                await delay(1000);
                continue;
            }
            if(!done)await waitRequest();
        }
        assert(done,'Owned editor observer deadline');
        const completion=await pending;
        if(completion.error)throw completion.error;
        assert(win3,'Editor observer exited before safe power-off: '+completion.result.exit);
        assert.equal(completion.result.exit,0,output.stdout+output.stderr);
        assert.deepEqual(output.stdout.match(/^exit=.*$/gm),['exit=0x00000000']);
    }
    async function exercise(frontend,send,shot,readFrame,first) {
        async function capture(label,switching=false) {
            const image=await shot();
            assert(switching || image.length,'Cannot capture windowed editor: '+label);
            return image;
        }
        const io={frontend,send,capture,readFrame,keyEdges:keyboard(),audio};
        for(let packet=first??await nextRequest(io);packet;packet=await nextRequest(io)){
            active=packet;
            const received=performance.now(), {buttons,next,batch,dx}=packet;
            if(!win3 && ((buttons>=0x3000 && buttons<0x4000)||buttons===0x8000))await checkOwner(frontend);
            await dispatch(disk,io,packet);
            if(!win3 && buttons===0x8000)await checkOwner(frontend);
            await acknowledge(patch,next,deadline);
            disk.lastAckAt=Date.now();
            sequence=next;
            active=undefined;
            const now=performance.now();
            inputTimings.push({sequence,buttons,batchKeys:batch?dx/2:0,
                requestGapMs:Math.round(received-last),serviceMs:Math.round(now-received)});
            last=now;
        }
    }
    try {
        fs.watch(patch(''),{signal:controller.signal},(_,name)=>{
            if(!name||/^(?:MREQ\.BIN|EXITRET\.BIN|[AB]\.END)$/i.test(name))wake?.();
        });
        if(win3){
            return await observe({observer,frontendPid:disk.frontendPid,getDesktop:desktop,done:()=>done,exercise});
        }
        // 9x binds once the first guest request proves the desktop is up.
        const first=await nextRequest();
        disk.firstRequestAt=Date.now();
        await disk.startupWorkerPid;
        const pid=await disk.frontendPid();
        assert(pid && pid!=='0','Missing editor frontend');
        await withWindowInput(path.dirname(frontendRoot),pid,desktop(),(submit,readFrame)=>
            withSurface(path.join(frontendRoot,'surface.exe'),pid,desktop(),shot=>{
                const deliver=windowRecords(submit);
                const send=async (...args)=>{await deliver(...args);disk.firstInputAt??=Date.now();};
                return exercise(pid,send,shot,readFrame,first);
            }));
        return {audioError:await audio};
    } catch(error) {
        // A controller can exit before its current request has an ACK.
        // Completed timings alone would incorrectly implicate the prior key.
        console.error('Win'+disk.version+' editor progress',{observerPid,done,
            acknowledged:sequence,operation:active?.buttons.toString(16),
            packet:active?.request.toString('hex'),frames:disk.frames.length,
            fullscreen:disk.roundtrips.length,msSinceAck:Math.round(performance.now()-last)});
        throw error;
    } finally {
        controller.abort();
        await Promise.all([pending,audio,mci]);
        disk.timings(disk,inputTimings,started);
    }
}

function verify({patch,executable,version,mouseCount,frames,roundtrips}) {
    for(const n of ['A','B']){
        const command = read(patch(n+'.RUN')).trim().toLowerCase();
        const editor=n==='A'?'EDIT.EXE':'EDIT.COM';
        assert.equal(command,(executable(editor)+' '+n+'.TXT').toLowerCase());
        assert.equal(read(patch(n+'.END')).trim(),'CLOSED');
    }
    for(const [name,value] of [['A.TXT','aaaseedA'],['B.TXT','bbbseedB']]){
        const actual=read(patch(name));
        assert(actual===value||actual===value+'\r\n','Wrong saved contents: '+name);
    }
    const receipts=fs.readdirSync(patch(''),{withFileTypes:true}).filter(entry=>entry.isFile()&&/^MOUSE.*\.BIN$/i.test(entry.name))
        .map(entry=>entry.name);
    assert.equal(receipts.length,mouseCount,'Mouse receipt count mismatch');
    for(const name of receipts){
        const bytes=fs.readFileSync(patch(name));
        assert.equal(bytes.length,78,'Invalid mouse receipt');
        assert(Math.abs(bytes.readInt16LE(8)-bytes.readInt16LE(12))<=3 &&
            Math.abs(bytes.readInt16LE(10)-bytes.readInt16LE(14))<=4,'Mouse missed editor target: '+name);
    }
    assert.equal(frames.length,4,'Missing windowed editor snapshots');
    assert.equal(roundtrips.length,version==='30'?2:1,'Missing DOS editor fullscreen round trips');
    for(const [index,kind] of ['native','dos'].entries()) assert.equal(frames[2*index+1].match.kind,kind);
}

export async function runEditors(profile) {
    const {pkg,observer,task,out,version,mciAudio,captureStartup,originals=[]}=profile;
    fs.mkdirSync(task,{recursive:true});
    const before=originals.map(file=>{
        const bytes=fs.readFileSync(file);
        profile.onOriginal?.(file,bytes);
        return hashBytes(bytes);
    });
    if((captureStartup||mciAudio)&&!reuseDesktopPreflight(mciAudio?25:9)){
        const preflight=await runOwned(observer,['--environment-check',mciAudio?'25':'9','-'],{
            timeout:15000
        });
        assert.equal(preflight.exit,0,'Windows audio environment unavailable '+preflight.stdout+preflight.stderr);
    }
    try {await withPhysicalRuntimeStage(pkg,observer,(stage,binary,_retire,_empty,frontendPid)=>bootEditors({...profile,frontendPid},stage,binary),{retireOwnedUsers:true});}
    finally {assert.deepEqual(originals.map(file=>hashFile(file)),before,'Source installation changed');}
    console.log('PASS VDMBOOT Win'+version+' windowed mixed editors');
}
