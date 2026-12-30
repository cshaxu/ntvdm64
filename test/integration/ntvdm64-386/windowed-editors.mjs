import { captureSurface, withSurface } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { copyTestMedia, testMedia } from '../../support/test-media.mjs';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { execFileSync, ownedDesktop } from "../../support/integration-process.mjs";
import { buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { reuseDesktopPreflight, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { buildMouseTools } from '../multitask/windows-scheduling.mjs';
import { withWindowInput, windowRecords } from '../observation/window-input.mjs';
import { verifyWindowedText } from './windowed-editor-frame.mjs';
import { prepareEditorAudio, observeEditorAudio, verifyEditorAudio } from './editor-audio.mjs';
import { verifyEditorFullscreen } from './editor-fullscreen-probe.mjs';

export function editorFixture(versions, optional=[]) {
    const {DriverImage,InstanceDriver,PackageRoot,InstallSource,Observer,OutputRoot,
        FrontendMouseProbeRoot,VdmbootRoot,EditorVersion:version,...extra}=fixtureOptions([
        'DriverImage','InstanceDriver','PackageRoot','InstallSource','Observer','OutputRoot',
        'FrontendMouseProbeRoot','VdmbootRoot','EditorVersion'],optional);
    assert(versions.includes(version),'Unsupported editor version');
    const task=buildOwnedPath(OutputRoot), out=file=>path.join(task,file);
    const flat=fs.existsSync(path.join(VdmbootRoot,'VDMBOOT.COM'));
    return {...extra, InstallSource, version, task, out, log:file=>out('runtime/'+file),
        addon:file=>path.join(VdmbootRoot,flat?'':path.parse(file).name.toLowerCase(),file),
        drivers:[['INSIGNIA.386',InstanceDriver],['MLTITASK.386',DriverImage]],
        observer:fs.realpathSync(Observer),pkg:fs.realpathSync(PackageRoot),
        frontendRoot:path.resolve(FrontendMouseProbeRoot)};
}

const endpoint=path.join(repo, 'assets/test/host/audio-output-observer.exe');
const read=file=>fs.readFileSync(file,'latin1');
const preserve=(file,target)=>fs.copyFileSync(file,target,fs.constants.COPYFILE_EXCL);
const inputKeys=new Map([[13,131073],[8,131074],[27,196609],[9,196610],[16,196611],[17,196612],[18,196613],[186,59],[190,46],[220,92]]);
const modifiers=new Map([[16,4],[17,1],[18,2]]);

async function buildController({out,dest,features,welcome='',task,mciAudio}){
    await buildMouseTools(task);
    features=['CHECK_SCREEN','SAVE_WITNESS','GUEST_INPUT','FULLSCREEN','FRONTEND','FRONTEND_KEYS',...features];
    if(mciAudio)features.push('MCI');
    const controller=out('controller.exe'), builder=path.join(repo,'test/integration/setup/build-win95-editor.cmd');
    const args=[controller,dest,features.join(';'),welcome];
    const receipt=await runOwned(process.env.ComSpec||'cmd.exe',['/d','/v:off','/s','/c',cmdLine(builder,args)],{
        stdout:out('controller-build.stdout.txt'),stderr:out('controller-build.stderr.txt'),windowsVerbatimArguments:true,timeout:300000,
        onSpawn:pid=>writeJson(out('controller-build.process.json'),{pid,start:new Date().toISOString(),arguments:args})
    });
    fs.writeFileSync(out('controller-build.exit.txt'),receipt.exit+'\n');
    assert.equal(receipt.exit,0,'Editor controller build failed');
}

async function stageController(disk) {
    const {out,dest,patch,win}=disk, controller=path.join(win,'VMTEST.EXE');
    if(disk.controller)fs.writeFileSync(controller,disk.controller(dest),{flag:'wx'});
    else {
        await buildController(disk);
        preserve(out('controller.exe'),controller);
    }
    const capture={};
    const bound=await runOwned(path.join(repo,'build/.ninja/fixtures-x64/win31-probe-paths.exe'),
        ['--fields',controller,'@W31_BOOT_PATH@',patch('BOOT.BIN'),'@W31_READY_PATH@',patch('READY.BIN')],
        {capture,timeout:10000});
    assert.equal(bound.exit,0,'Controller path binding failed '+capture.stdout+capture.stderr);
}

const dosEditor=['EDIT.COM','EDIT.HLP','QBASIC.EXE','QBASIC.HLP'];
export function stageEditors(patch) {
    copyTestMedia('DOS',patch(''),dosEditor);
    preserve(path.join(process.env.SystemRoot,'System32','edit.exe'),patch('EDIT.EXE'));
}

async function bootEditors(profile,stage,binary) {
    const {InstallSource,version,out,log,addon,shell,drivers,mciAudio,audioSource}=profile;
    const cwd=path.join(stage,'BOOT'), c=path.join(cwd,'C'), win=path.join(c,'WINDOWS');
    const dest=path.join(stage,'E'), patch=file=>path.join(dest,'PATCH',file);
    const disk={...profile,stage,binary,runtime:path.dirname(binary),cwd,c,win,dest,patch};
    fs.mkdirSync(patch(''),{recursive:true});
    if (!disk.controller) stageEditors(patch);
    const executable = disk.controller ? name => path.join(testMedia('DOS'), name) : patch;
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
        if(!profile.controller)
            fs.writeFileSync(patch('E'+n+'.BAT'),'@echo '+patch('%1')+' %2>'+n+'.RUN\r\n@'+patch('%1')+' %2\r\n@echo CLOSED>'+n+'.END\r\n',{flag:'wx'});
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
    const {load='',run=''}=profile.startup;
    fs.writeFileSync(ini,read(ini).replace(/^load=.*/im,'load='+load).replace(/^run=.*/im,'run='+run),'latin1');
    const inputs={version,InstallSource,boot:hashFile(addon('VDMBOOT.COM')),fat:hashFile(addon('VDMFAT.DLL')),
        ...identity,command:hashFile(path.join(c,shell.slice(3))),instance:hashFile(drivers[0][1]),multitask:hashFile(drivers[1][1])};
    let passed=false;
    try {
        const {result,audioError}=await profile.launch(disk,callbacks=>play(disk,callbacks));
        verify(disk,result);
        if(mciAudio)verifyEditorAudio(disk.soundCases);
        if(audioError)throw audioError;
        passed=true;
    } finally {
        if(!passed || !disk.controller) collect();
    }
    function collect() {
        writeJson(out('boot.json'),inputs);
        if(disk.controller && disk.frames) {
            writeJson(out('input-timings.json'),disk.inputTimings);
        }
        if(mciAudio)for(const file of ['MCI.BIN','MMCI.BIN','MIDIDEV.BIN','MIDIACK.BIN']){
            const receipt=path.join(dest,file);
            if(fs.existsSync(receipt))preserve(receipt,out(file));
        }
        profile.collect?.(disk);
        fs.cpSync(patch(''),out('witness'),{recursive:true,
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
        frame.file=await capture(label+'-'+sample);
        if(before){
            try {frame.match=verifyWindowedText(before,frame,kind);break;}
            catch(error){if(error.code!=='ERR_ASSERTION')throw error;reason=error.message;}
        } else if(verifyWindowedText(frame,null,kind))break;
        // No further input until the requested client has actually painted.
        if(performance.now()>=until){
            assert.fail('Missing editor paint at '+label+' at '+dx+','+dy+' '+reason);
        }
        await delay(win3 && sample<2 ? 24 : 80);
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

async function play(disk,{observe,safePowerOff}) {
    const {stage,binary,runtime,cwd,log,out,patch,observer,frontendRoot,timeout,mciAudio,soundCases,
        captureStartup,menu}=disk;
    if(!observe)saveRuntimeManifest(runtime,log('manifest.json'));
    const keep=new Set(['SYSTEMROOT','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE','PROCESSOR_IDENTIFIER','OS','PSEXECUTIONPOLICYPREFERENCE']);
    const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>keep.has(key.toUpperCase())));
    const system=process.env.SystemRoot;
    Object.assign(env,{PATH:binary+';'+path.join(system,'System32')+';'+system,TEMP:process.env.NTVDM_TEMP,TMP:process.env.NTVDM_TEMP,
        MVDM_COMPLETION_COUNT:patch('DONE.BIN'),MVDM_PROMPT_READERS:patch('READERS.BIN'),
        MVDM_EDITORS_READY:patch('EDITORS.BIN'),MVDM_REAL_COMMAND:'1',
        ...(!observe && {MVDM_SCREEN_TRACE:out('screens.txt'),MVDM_CONTINUATION_TRACE:out('trace.txt')}),
        MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe'),...ownedDesktop});
    env.MVDM_OBSERVER_CAPTURE_WINDOW='1';
    const report=log('observer.txt');
    const controller=new AbortController();
    let done=false, observerPid;
    const launch=['--id='+process.pid,'VDMBOOT.COM',path.join(cwd,'C'),'--dedicated-console'];
    const output={};
    const pending=runOwned(observer,[path.join(binary,'run16.exe'),cwd,report,...launch,'--observation-timeout-ms',String(timeout)],{
        cwd,env,...(observe?{capture:output}:{stdout:report+'.stdout',stderr:report+'.stderr'}),timeout:timeout+15000,signal:controller.signal,
        onSpawn:pid=>{observerPid=pid;if(!observe)writeJson(log('process.json'),{pid,start:new Date().toISOString(),stage});}
    }).then(result=>({result}),error=>({error})).finally(()=>{done=true;});
    const audio=captureStartup?.(disk,endpoint,controller.signal).then(()=>null,error=>error);
    const mci=mciAudio&&observeEditorAudio(soundCases,observer,timeout,runtime,endpoint,controller.signal);
    const keyEdges=keyboard();
    const started=Date.now();
    let sequence=0;
    const frames=[], roundtrips=[];
    async function snapshot(label, switching=false) {
        const frame=await captureSurface(path.join(frontendRoot,'surface.exe'),frontend,desktop());
        if(switching && !frame.length)return;
        assert(frame.length,'Cannot capture windowed editor: '+label);
        return frame;
    }
    let frontend, last=performance.now(), stalled=false;
    const inputTimings=[];
    disk.frames=frames;
    if(observe)Object.assign(disk,{roundtrips,inputTimings});
    const desktop=()=>'NTVDMConsoleTest-'+observerPid;
    function findFrontend() {
        const target=path.join(binary,'ntcon.exe').toLowerCase();
        const rows=runtimePackageUsers(observer,runtime).split(/\r?\n/).map(line=>line.split('\t'))
            .filter(([,image])=>image?.toLowerCase()===target);
        assert(rows.length<=1,'Ambiguous editor NTCON');
        const pid=rows[0]?.[0];
        if(!observe&&frontend)assert.equal(pid,frontend,'Editor frontend changed');
        return pid;
    }
    const deadline=performance.now()+timeout+15000;
    // Read the guest's sequenced request on publication, with a timer for
    // partial writes and filesystems that coalesce directory notifications.
    let wake;
    function waitRequest(){
        return new Promise(resolve=>{
            const timer=setTimeout(ready,100);
            function ready(){clearTimeout(timer);wake=undefined;resolve();}
            wake=ready;
        });
    }
    function checkStartup() {
        // Both editors must still be running at the first paired frame.
        if (!frames.length && disk.controller) {
            for (const id of ['A','B']) if (fs.existsSync(patch(id+'.END'))) {
                const status = fs.existsSync(patch(id+'.ERR')) ? read(patch(id+'.ERR')).trim().split(/\s+/)[0] : '0';
                assert.fail('Win'+disk.version+' '+id+' returned before the first paired frame, ERRORLEVEL '+status+
                    ', command '+read(patch(id+'.RUN')).trim());
            }
        }
    }
    async function dispatch(send,capture=snapshot,readFrame) {
        const captureFrame=label=>{checkStartup();return capture(label);};
        last??=performance.now();
        while(!done&&performance.now()<deadline) {
            checkStartup();
            let request;
            try {request=fs.readFileSync(patch('MREQ.BIN'));}
            catch(error) {if(!['ENOENT','EBUSY','EPERM','EACCES'].includes(error.code)) throw error;}
            if(observerPid&&request?.length>=8&&request.readUInt16LE()===sequence+1){
                const next=sequence+1, dx=request.readInt16LE(2), dy=request.readInt16LE(4), buttons=request.readUInt16LE(6);
                const batch=buttons===0x5000 || (observe && buttons===0x5002);
                if(batch)assert(dx>0 && dx<=16 && dx%2===0);
                if(request.length!==(batch?8+dx:8)){await delay(20);continue;}
                if(!send){
                    // The first complete request pins the 9x frontend. The
                    // guest cannot replace this request before MACK.
                    frontend=findFrontend();
                    assert(frontend,'Missing editor frontend');
                    let outcome;
                    const bound = frontend;
                    await withWindowInput(path.dirname(frontendRoot),bound,desktop(),(submit,readText) =>
                        withSurface(path.join(frontendRoot,'surface.exe'),bound,desktop(),async shot => {
                            const deliver=windowRecords(submit);
                            outcome=await dispatch(async (...args)=>{
                                await deliver(...args);
                                disk.firstInputAt??=Date.now();
                            },async (label,switching)=>{
                                assert.equal(frontend,bound,'Editor frontend changed');
                                const image=await shot();
                                if(!image.length && switching)return;
                                assert(image.length,'Cannot capture windowed editor: '+label);
                                return image;
                            },readText);
                        }));

                    return outcome;
                }
                const received=performance.now();
                const startup=disk.startupBarrier&&buttons===0x3004;
                if(startup)await audio;
                // Each input still resolves the window by PID on the private desktop.
                // Check job ownership at binding, display and mode boundaries.
                if(!observe&&(!frontend||(buttons>=0x3000&&buttons<0x4000)||buttons===0x8000))
                    frontend=findFrontend();
                assert(frontend,'Expected one owned NTCON for editor input');
                if(startup){
                    assert.equal(next,1,'Startup rendezvous must precede editor input');
                }else if(observe && buttons===0x3007){
                    assert.equal(dx,0);
                    assert.equal(dy,0);
                    await send('--mouse',0,0,1,55,0,0,0,0);
                }else if(menu && (buttons===0x3005 || buttons===0x3006)){
                    await menu({buttons,dx,dy,next,capture,send});
                }else if(disk.controller && (buttons===0x3008 || (disk.version==='30' && buttons===0x3009))){
                    const native=buttons===0x3008;
                    assert.equal(roundtrips.length,native?0:1);
                    await paintedFrame(native?'native':'dos',native?'first-a':'return-b',dx,dy,disk.paintTimeout,captureFrame,true);
                }else if(buttons>=0x3000&&buttons<=0x3003){
                    await checkFrame(frames,buttons,dx,dy,disk.paintTimeout,captureFrame,!!observe);
                } else if(buttons&0x4000){
                    const keys=keyEdges(request,batch,dx,dy,buttons);
                    await send('--key',...keys);
                } else if([0x2000,0x2001,0x8000].includes(buttons)){
                    const editor=buttons===0x8000?undefined:buttons===0x2000?'Native':'Dos';
                    await verifyEditorFullscreen({probeRoot:frontendRoot,frontend,desktop:desktop(),prefix:log((editor?'block-':'full-')+next),
                        blockingEditor:editor,windowedDos:true,binary,win3:Boolean(observe),send,readFrame,
                        seed:/seedB/,singleRound:disk.version==='30'?roundtrips.length+1:undefined});
                    if(!observe)findFrontend();
                    if(!editor){
                        const hwnd=request.readUInt16LE(2);
                        assert(hwnd&&frames.length===2,'Expected an active DOS prompt before text entry');
                        if(roundtrips.length)assert.equal(hwnd,roundtrips[0]);
                        roundtrips.push(hwnd);
                        if(!observe)writeJson(log('fullscreen.json'),roundtrips);
                    }
                } else {
                    await send('--mouse',dx,dy,buttons,0);
                }
                await acknowledge(patch,next,deadline);
                sequence=next;
                const acknowledged=performance.now();
                inputTimings.push({sequence,buttons,batchKeys:batch?dx/2:0,
                    requestGapMs:Math.round(received-last),serviceMs:Math.round(acknowledged-received)});
                last=acknowledged;
                stalled=false;
            } else if(safePowerOff&&frontend&&fs.existsSync(patch('EXITRET.BIN'))){
                // ExitWindows switches modes before displaying the installed safe-to-switch-off image.
                const image=await capture('power-off',true);
                if(image&&safePowerOff(image)){
                    disk.powerOffAt=Date.now();
                    findFrontend();
                    if(mciAudio)await mci;
                    return {audioError:await audio};
                }
                await delay(1000);
            } else if(!stalled&&performance.now()-last>30000){
                stalled=true;
                if(!observe)frontend=findFrontend();
                if(frontend)await capture('stall-'+sequence).catch(error=>fs.writeFileSync(log('stall-'+sequence+'.txt'),error.message));
            }
            if(!done) await (observe?waitRequest():delay(20));
        }
        assert(done,'Owned editor observer deadline');
        const completion=await pending;
        if(completion.error) throw completion.error;
        if(!observe)fs.writeFileSync(log('observer.exit'),completion.result.exit+'\n');
        if(observe){
            assert.equal(completion.result.exit,0,output.stdout+output.stderr);
            assert.match(read(report),/^exit=0x00000000$/m);
        }
    }
    try {
        if(!observe)return await dispatch();
        fs.watch(patch(''),{signal:controller.signal},(_,name)=>{
            if(!name||/^(?:MREQ\.BIN|[AB]\.END)$/i.test(name))wake?.();
        });
        await observe({logs:out('runtime'),observer,frontendPid:disk.frontendPid,getDesktop:desktop,done:()=>done,
            exercise(pid,...args){frontend=pid;return dispatch(...args);}});
    } finally {
        controller.abort();
        await Promise.all([pending,audio,mci]);
        if(!observe)writeJson(log('input-timings.json'),inputTimings);
        if(observe && process.env.NTVDM_TRACE_ENTRY) {
            const service = inputTimings.reduce((sum,event)=>sum+event.serviceMs,0);
            const gap = inputTimings.reduce((sum,event)=>sum+event.requestGapMs,0);
            console.log('editor-ms',disk.version,inputTimings.length,inputTimings[0]?.requestGapMs,gap,service,
                inputTimings.find(event=>event.buttons===0x8000)?.serviceMs);
        }
        disk.timings?.(disk,inputTimings,started);
    }
}

function verify({patch,executable=patch,log,out,version,mouseCount,controller,frames,roundtrips},result) {
    Object.assign(result,{family:'Win'+version,dosonly:0,instanceDriver:true,multitask:1,
        editors:['EDIT.EXE','EDIT.COM'],guestUserInput:true,frontendMouse:true,
        fullscreenTransitions:true,frontendKeyboard:true,mouseMenu:true,saveVerified:true,readWriteVerified:true,
        normalShutdownProved:true});
    for(const n of ['A','B']){
        const command = read(patch(n+'.RUN')).trim().toLowerCase();
        const editor=n==='A'?'EDIT.EXE':'EDIT.COM';
        assert.equal(command,(executable(editor)+' '+n+'.TXT').toLowerCase());
        assert.equal(read(patch(n+'.END')).trim(),'CLOSED');
    }
    for(const [name,value] of [['A.TXT','aaaseedA'],['B.TXT','bbbseedB']]){
        const actual=read(patch(name));
        assert(actual===value||actual===value+'\r\n','Wrong saved contents: '+name);
        if(!controller)preserve(patch(name),out(name));
    }
    const receipts=fs.readdirSync(patch(''),{withFileTypes:true}).filter(entry=>entry.isFile()&&/^MOUSE.*\.BIN$/i.test(entry.name))
        .map(entry=>entry.name);
    assert.equal(receipts.length,mouseCount,'Mouse receipt count mismatch');
    result.mouseReceipts=receipts.length;
    for(const name of receipts){
        const bytes=fs.readFileSync(patch(name));
        assert.equal(bytes.length,78,'Invalid mouse receipt');
        assert(Math.abs(bytes.readInt16LE(8)-bytes.readInt16LE(12))<=3 &&
            Math.abs(bytes.readInt16LE(10)-bytes.readInt16LE(14))<=4,'Mouse missed editor target: '+name);
    }
    roundtrips??=JSON.parse(read(log('fullscreen.json')));
    assert.equal(frames.length,4,'Missing windowed editor snapshots');
    assert.equal(roundtrips.length,version==='30'?2:1,'Missing DOS editor fullscreen round trips');
    result.display=['native','dos'].map((kind,i)=>{
        const {match}=frames[2*i+1];
        assert.equal(match.kind,kind);
        return match;
    });
    if(!controller)writeJson(out('editor-result.json'),result);
}

export async function runEditors(profile) {
    const {pkg,observer,task,out,log,version,mciAudio,captureStartup,originals=[]}=profile;
    fs.mkdirSync(task,{recursive:true});
    fs.mkdirSync(out('runtime'));
    const before=originals.map(file=>hashFile(file));
    if((captureStartup||mciAudio)&&!reuseDesktopPreflight(mciAudio?25:9)){
        const preflight=await runOwned(observer,['--environment-check',mciAudio?'25':'9',log('environment.txt')],{
            stdout:log('environment.stdout'),timeout:15000
        });
        assert.equal(preflight.exit,0,'Windows audio environment unavailable');
    }
    if(!profile.controller&&(captureStartup||mciAudio))writeJson(log('audio-inputs.json'),{originals,before});
    try {await withPhysicalRuntimeStage(pkg,observer,(stage,binary,_retire,_empty,frontendPid)=>bootEditors({...profile,frontendPid},stage,binary),{retireOwnedUsers:true});}
    finally {assert.deepEqual(originals.map(file=>hashFile(file)),before,'Source installation changed');}
    console.log('PASS VDMBOOT Win'+version+' windowed mixed editors');
}
