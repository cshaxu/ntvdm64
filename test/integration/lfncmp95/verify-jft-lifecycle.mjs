import {selectWin9xCpu} from '../setup/win9x-cpu.mjs';
import {stageWin9x} from '../setup/stage-win9x.mjs';
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {setTimeout as delay} from 'node:timers/promises';
import {runOwned,hashFile,writeJson,fixtureOptions,buildOwnedPath,buildFixture,repo} from '../../support/fixture-process.mjs';
import {withPhysicalRuntimeStage,inspectPhysicalRuntimeStage,retirePhysicalRuntimeUsers,saveRuntimeManifest} from '../observation/runtime-package.mjs';
// Keep the installed profile (including NLS and experimental DOS version setup).
// Only copied inputs are changed. This is API qualification, not Setup acceptance.
const {InstalledRoot,PackageRoot,LfnAddonRoot,OutputRoot,CpuProfile,CompatDriver}=fixtureOptions(
 ['InstalledRoot','PackageRoot','LfnAddonRoot','OutputRoot'],['CpuProfile','CompatDriver']);
const out=buildOwnedPath(OutputRoot);fs.mkdirSync(out);
if(!selectWin9xCpu(InstalledRoot,CpuProfile,out))process.exit(0);
const addonRoot=fs.realpathSync(LfnAddonRoot),source=fs.realpathSync(InstalledRoot);
assert.equal(fs.readFileSync(path.join(source,'WINDOWS/PATCH/ROOT.DOS'),'ascii').trim().toUpperCase(),'C:\\WINDOWS',
 'Preserved profile must already use guest C:\\WINDOWS; do not launch host-absolute installations');
for(const name of ['WINDOWS/TEMP/JFTDONE.BIN','WINDOWS/TEMP/JFTSTEP.BIN','JFTLIFE.EXE'])
 assert(!fs.existsSync(path.join(source,name)),'Require a pristine witness namespace: '+name);
const protectedInputs=['WINDOWS/SYSTEM.DAT','WINDOWS/USER.DAT','WINDOWS/SYSTEM.INI','WINDOWS/WIN.INI'].map(name=>({name,sha256:hashFile(path.join(source,name))}));
writeJson(path.join(out,'source-inputs.json'),protectedInputs);
const observer=path.join(repo,'build/.ninja/fixtures-x64/console-startup-observer.exe');
const copy=path.resolve('build/.ninja/build-tools/guest-tree-copy.exe');
async function run(file,args,label,options={}){
 const r=await runOwned(file,args,{stdout:path.join(out,label+'.log'),stderr:path.join(out,label+'.err'),timeout:180000,...options});
 assert.equal(r.exit,0,label);return r;
}
const built=await buildFixture(['x86','win95-jft'],{stdout:path.join(out,'fixture-build.log'),stderr:path.join(out,'fixture-build.err')});
assert.equal(built.exit,0,'API witness build');
const copied=await buildFixture(['x64','guest-tree-copy'],{stdout:path.join(out,'copy-build.log'),stderr:path.join(out,'copy-build.err')});
assert.equal(copied.exit,0,'Metadata copy fixture build');
let stageUsed;
await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot),observer,async(stage,binary)=>{
 stageUsed=stage;
 const drive=path.join(stage,'drivec'),win=path.join(drive,'WINDOWS'),patch=path.join(win,'PATCH');
 await run(copy,[source,drive],'copy');
 const dependencies=fs.readdirSync(patch).filter(n=>/\.(sys|dll|386|com|exe|cmd)$/i.test(n)).map(n=>({name:n,sha256:hashFile(path.join(patch,n))}));
 const images=await stageWin9x(win,addonRoot,CompatDriver,run);
 const compatSha256=hashFile(path.join(patch,'w9xcore.sys'));
 fs.copyFileSync('build/.ninja/fixtures-x86/win95-jft/JFTLIFE.EXE',path.join(drive,'JFTLIFE.EXE'));
 await run(path.resolve('assets/release/INI.EXE'),[path.join(win,'WIN.INI'),path.join(out,'win.ini'),'set','windows','run','C:\\JFTLIFE.EXE'],'witness');
 fs.copyFileSync(path.join(out,'win.ini'),path.join(win,'WIN.INI'));
 assert.notEqual(stage[0].toUpperCase(),'C');
 const runtime=path.join(stage,'driveroot'),guestRoot=path.join(runtime,stage.slice(3)),empty=path.join(stage,'empty');
 fs.mkdirSync(guestRoot,{recursive:true});fs.mkdirSync(empty);
 for(const name of ['SYSTEM','SYSTEM32','SYSTEM.INI','tests']){
  const file=path.join(stage,name);if(fs.existsSync(file))fs.cpSync(file,path.join(guestRoot,name),{recursive:true});
 }
 const mappings=[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(letter=>letter+'='+(letter==='C'?drive:letter===stage[0].toUpperCase()?runtime:empty));
 fs.writeFileSync(path.join(stage,'ntvdm64.ini'),['[Drives]',...mappings].join('\r\n')+'\r\n','ascii');
 fs.copyFileSync(path.join(stage,'ntvdm64.ini'),path.join(out,'ntvdm64.ini'));
 const wrapper=path.join(out,'run.cmd');
 fs.writeFileSync(wrapper,'@echo off\r\nchcp 936 >nul\r\ncall "'+path.join(patch,'WIN.CMD')+'"\r\nexit /b %errorlevel%\r\n','ascii');
 writeJson(path.join(out,'inputs.json'),{source,dependencies,images,compatSha256,lfn:['w9xlfn.386','W9XLFN.DLL'].map(n=>({name:n,sha256:hashFile(path.join(patch,n))})),witness:hashFile(path.join(drive,'JFTLIFE.EXE')),stage,win});
 saveRuntimeManifest(stage,path.join(out,'runtime-manifest.json'));
 const env={SystemRoot:process.env.SystemRoot,ComSpec:process.env.ComSpec,WINDIR:process.env.SystemRoot,PATH:[binary,patch,path.join(process.env.SystemRoot,'System32')].join(';'),TEMP:out,TMP:out,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1',MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe')};
 const args=[process.env.ComSpec,win,path.join(out,'observer.txt'),'/d','/s','/c',wrapper,'--observation-timeout-ms','180000','--observe-console-input-marker','DOSONLY [0=host commands, 1=guest DOS] (default 0):','--observe-console-input-escaped','\\r','--observe-console-input-next-marker','Registry Repair Results','--observe-console-input-next-escaped','\\r'];
 const controller=new AbortController();let finished=false,observed=false;
 const running=runOwned(observer,args,{env,timeout:200000,signal:controller.signal,onSpawn:pid=>writeJson(path.join(out,'run.json'),{pid,args}),stdout:path.join(out,'observer.log'),stderr:path.join(out,'observer.err')}).then(result=>({result}),error=>({error})).finally(()=>{finished=true;});
 try{
  while(!finished){
   const file=path.join(drive,'WINDOWS/TEMP/JFTDONE.BIN');
   if(fs.existsSync(file)){
    const data=fs.readFileSync(file);
    if(data.length===64 && data.readUInt32LE(0)===0x4a46544c){observed=true;await delay(2000);controller.abort();break;}
   }
   await delay(250);
  }
  const result=await running;
  if(result.error && !controller.signal.aborted)throw result.error;
  writeJson(path.join(out,'observation.json'),{observed,interruptedAfterReceipt:controller.signal.aborted,result:result.result});
 }finally{
  controller.abort();await running;
  retirePhysicalRuntimeUsers(inspectPhysicalRuntimeStage(stage),observer);
  await run(copy,[drive,path.join(out,'retained-drivec')],'retained-copy');
 }
},{freshPackageIdentity:true,retireOwnedUsers:true});
writeJson(path.join(out,'cleanup.json'),{stageRemoved:!fs.existsSync(stageUsed),scopeStopped:true,completionNotInferred:true});
for(const row of protectedInputs)assert.equal(hashFile(path.join(source,row.name)),row.sha256,'Source installation changed: '+row.name);
writeJson(path.join(out,'source-unchanged.json'),protectedInputs);
const drive=path.join(out,'retained-drivec');
const receipt=fs.readFileSync(path.join(drive,'WINDOWS/TEMP/JFTDONE.BIN'));
assert.equal(receipt.length,64);
const values=Array.from({length:16},(_,i)=>receipt.readUInt32LE(i*4));
assert.equal(values[0],0x4a46544c);assert.equal(values[2],0);
assert.equal(values[3],80);assert.equal(values[4],0);
assert.equal(values[6],37);assert.equal(values[7],42);assert.equal(values[8],1);
assert(values[9]<200);assert.equal(values[11],2240);assert.equal(values[12],0);assert.equal(values[13],0);
const child=fs.readFileSync(path.join(drive,'WINDOWS/TEMP/JFTSTEP.BIN'));
assert.equal(child.length,64);assert.equal(child.readUInt32LE(12),28);
assert.equal(child.readUInt32LE(16),0);assert.equal(child.readUInt32LE(20),14);assert.equal(child.readUInt32LE(40),28);
for(let i=0;i<28;i++){
 const data=fs.readFileSync(path.join(drive,'WINDOWS/TEMP/JFTM'+String(i).padStart(2,'0')+'.TMP'));
 assert.equal(data.length,4);assert.equal(data.readUInt32LE(0),i);
}
writeJson(path.join(out,'jft-result.json'),{passed:true,children:80,opens:2240,
 normalExit:37,forcedExit:42,childFailures:0,exitFailures:0,exactFileData:true,
 receiptSha256:hashFile(path.join(drive,'WINDOWS/TEMP/JFTDONE.BIN')),
 scope:'Public file/process API lifecycle on isolated installed profile; not Setup or Windows shutdown acceptance'});
console.log('PASS JFT lifecycle: 80 child completions, 2240 opens, exact file data, normal and forced exits');
