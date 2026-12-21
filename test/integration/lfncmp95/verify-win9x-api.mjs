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
const {InstalledRoot,PackageRoot,LfnAddonRoot,OutputRoot,CpuProfile,CompatDriver,Witness='api'}=fixtureOptions(
 ['InstalledRoot','PackageRoot','LfnAddonRoot','OutputRoot'],['CpuProfile','CompatDriver','Witness']);
assert(['api','timed-api','path','path-long'].includes(Witness));
const out=buildOwnedPath(OutputRoot);fs.mkdirSync(out);
if(!selectWin9xCpu(InstalledRoot,CpuProfile,out))process.exit(0);
const deep=Witness==='path-long',paths=Witness.startsWith('path'),timed=Witness==='timed-api';
const fileStem=paths?'LFNPATH':'LFNAPI',fixture='win95-'+fileStem.toLowerCase();
if(paths){
 assert(!fs.existsSync('Q:\\'),'Require an unused drive for guest-private SUBST');
 for(const name of ['LFNPATH.BIN','LFNPATH.EXE',deep?'LONGNAME':'\u76ee\u5f55'])
  assert(!fs.existsSync(path.join(InstalledRoot,name)),'Require a pristine path witness namespace');
}
const program=timed?'TIMEDAPI.EXE':fileStem+'.EXE';
const addonRoot=fs.realpathSync(LfnAddonRoot),source=fs.realpathSync(InstalledRoot);
assert.equal(fs.readFileSync(path.join(source,'WINDOWS/PATCH/ROOT.DOS'),'ascii').trim().toUpperCase(),'C:\\WINDOWS',
 'Preserved profile must already use guest C:\\WINDOWS; do not launch host-absolute installations');
for(const name of ['LFNAPI.BIN','LFNAPI.EXE','TIMEDAPI.EXE','LFNAPI~1','LFN API 中文'])
 assert(!fs.existsSync(path.join(source,name)),'Require a pristine witness namespace: '+name);
const protectedInputs=['WINDOWS/SYSTEM.DAT','WINDOWS/USER.DAT','WINDOWS/SYSTEM.INI','WINDOWS/WIN.INI'].map(name=>({name,sha256:hashFile(path.join(source,name))}));
writeJson(path.join(out,'source-inputs.json'),protectedInputs);
const observer=path.join(repo,'build/.ninja/fixtures-x64/console-startup-observer.exe');
const copy=path.resolve('build/.ninja/build-tools/guest-tree-copy.exe');
async function run(file,args,label,options={}){
 const r=await runOwned(file,args,{stdout:path.join(out,label+'.log'),stderr:path.join(out,label+'.err'),timeout:180000,...options});
 assert.equal(r.exit,0,label);return r;
}
const built=await buildFixture(['x86',fixture],{stdout:path.join(out,'fixture-build.log'),stderr:path.join(out,'fixture-build.err')});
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
 if(paths)fs.mkdirSync(path.join(drive,deep?'LONGNAME/'.repeat(8):'','\u76ee\u5f55'),{recursive:true});
 fs.copyFileSync(path.join('build/.ninja/fixtures-x86',fixture,deep?'LFNDEEP.EXE':fileStem+'.EXE'),path.join(drive,program));
 await run(path.resolve('assets/release/INI.EXE'),[path.join(win,'WIN.INI'),path.join(out,'win.ini'),'set','windows','run','C:\\'+program],'witness');
 fs.copyFileSync(path.join(out,'win.ini'),path.join(win,'WIN.INI'));
 assert.notEqual(stage[0].toUpperCase(),'C');
 const runtime=path.join(stage,'driveroot'),guestRoot=path.join(runtime,stage.slice(3)),empty=path.join(stage,'empty');
 fs.mkdirSync(guestRoot,{recursive:true});fs.mkdirSync(empty);
 for(const name of ['SYSTEM','SYSTEM32','SYSTEM.INI','tests']){
  const file=path.join(stage,name);if(fs.existsSync(file))fs.cpSync(file,path.join(guestRoot,name),{recursive:true});
 }
 // Keep the original startup path. D: exercises a Unicode host root and
 // a nested Unicode guest path with an independently seeded byte witness.
 const unicodeRoot=path.join(stage,'\u6d4b\u8bd5');
 fs.mkdirSync(path.join(unicodeRoot,'\u76ee\u5f55'),{recursive:true});
 fs.writeFileSync(path.join(unicodeRoot,'\u76ee\u5f55','\u4e2d\u6587\u957f\u6587\u4ef6.bin'),'ROOT-LFN');
 assert.notEqual(stage[0].toUpperCase(),'D');
 // The XP provider refuses SUBST on configured drives. Keep C: mapped at all times.
 if(paths)assert.notEqual(stage[0].toUpperCase(),'Q');
 const mappings=[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].filter(letter=>!paths||letter!=='Q').map(letter=>letter+'='+(letter==='C'?drive:letter==='D'?unicodeRoot:letter===stage[0].toUpperCase()?runtime:empty));
 fs.writeFileSync(path.join(stage,'ntvdm64.ini'),['\ufeff[Drives]',...mappings].join('\r\n')+'\r\n','utf16le');
 fs.copyFileSync(path.join(stage,'ntvdm64.ini'),path.join(out,'ntvdm64.ini'));
 const wrapper=path.join(out,'run.cmd');
 const returned=path.join(out,'returned.txt');
 const finish=timed?'set "result=%errorlevel%"\r\n>"%~dp0returned.txt" echo %result%\r\nexit /b %result%':'exit /b %errorlevel%';
 fs.writeFileSync(wrapper,'@echo off\r\nchcp 936 >nul\r\ncall "'+path.join(patch,'WIN.CMD')+'"\r\n'+finish+'\r\n','ascii');
 writeJson(path.join(out,'inputs.json'),{source,dependencies,images,compatSha256,lfn:['w9xlfn.386','W9XLFN.DLL'].map(n=>({name:n,sha256:hashFile(path.join(patch,n))})),witness:hashFile(path.join(drive,program)),stage,win});
 saveRuntimeManifest(stage,path.join(out,'runtime-manifest.json'));
 const env={SystemRoot:process.env.SystemRoot,ComSpec:process.env.ComSpec,WINDIR:process.env.SystemRoot,PATH:[binary,patch,path.join(process.env.SystemRoot,'System32')].join(';'),TEMP:out,TMP:out,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1',MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe')};
 const args=[process.env.ComSpec,win,path.join(out,'observer.txt'),'/d','/s','/c',wrapper,'--observation-timeout-ms','180000','--observe-console-input-marker','DOSONLY [0=host commands, 1=guest DOS] (default 0):','--observe-console-input-escaped','\\r','--observe-console-input-next-marker','Registry Repair Results','--observe-console-input-next-escaped','\\r'];
 const controller=new AbortController();let finished=false,observed=false;
 const started=Date.now();
 const running=runOwned(observer,args,{env,timeout:200000,signal:controller.signal,onSpawn:pid=>writeJson(path.join(out,'run.json'),{pid,args}),stdout:path.join(out,'observer.log'),stderr:path.join(out,'observer.err')}).then(result=>({result}),error=>({error})).finally(()=>{finished=true;});
 try{
  while(!timed&&!finished){
   const file=path.join(drive,fileStem+'.BIN');
   if(fs.existsSync(file)){
    const data=fs.readFileSync(file);
    if(data.length===128 && (paths||data.readUInt32LE(4)===0||data.readUInt32LE(8)!==0)){observed=true;await delay(2000);controller.abort();break;}
   }
   await delay(250);
  }
  const result=await running;
  if(result.error && !controller.signal.aborted)throw result.error;
  if(timed){
   const ended=Date.now(),file=path.join(drive,'LFNAPI.BIN');
   const {birthtimeMs,mtimeMs}=fs.statSync(file);
   const returnedMs=fs.statSync(returned).birthtimeMs;
   assert.equal(fs.readFileSync(returned,'ascii').trim(),'0','Guest launcher status');
   assert(started<=birthtimeMs && birthtimeMs<=mtimeMs && mtimeMs<=returnedMs && returnedMs<=ended+1);
   writeJson(path.join(out,'timing.json'),{started,birthtimeMs,mtimeMs,returnedMs,ended});
   const status=fs.readFileSync(path.join(out,'observer.txt'),'utf8').split(/\r?\n/);
   assert(result.result.exit===0 && status.includes('result=exited') && status.includes('exit=0x00000000'),'Missing normal guest return');
   assert.equal(fs.readFileSync(file).readUInt32LE(36),1,'Missing desktop witness');
   observed=true;
  }
  writeJson(path.join(out,'observation.json'),{observed,interruptedAfterReceipt:controller.signal.aborted,result:result.result});
 }finally{
  controller.abort();await running;
  retirePhysicalRuntimeUsers(inspectPhysicalRuntimeStage(stage),observer);
  const retained=path.join(out,'retained-drivec');
  if(timed){
   // Retain the receipt and the entire test directory, including any unexpected files.
   fs.mkdirSync(retained);
   for(const name of fs.readdirSync(drive).filter(name=>/^LFN/i.test(name)))
    fs.cpSync(path.join(drive,name),path.join(retained,name),{recursive:true});
  }else await run(copy,[drive,retained],'retained-copy');
 }
},{freshPackageIdentity:true,retireOwnedUsers:true});
writeJson(path.join(out,'cleanup.json'),{stageRemoved:!fs.existsSync(stageUsed),scopeStopped:true,completionNotInferred:true});
for(const row of protectedInputs)assert.equal(hashFile(path.join(source,row.name)),row.sha256,'Source installation changed: '+row.name);
writeJson(path.join(out,'source-unchanged.json'),protectedInputs);
const drive=path.join(out,'retained-drivec');
const receipt=fs.readFileSync(path.join(drive,fileStem+'.BIN'));
assert.equal(receipt.length,128);
if(paths){
 const rows=Array.from({length:8},(_,i)=>{
  const offset=i*16;
  return {stage:receipt.readUInt16LE(offset),carry:receipt.readUInt16LE(offset+2),
   ax:receipt.readUInt16LE(offset+4),mismatch:receipt.readUInt16LE(offset+6),
   bytes:receipt.subarray(offset+8,offset+16).toString('hex')};
 });
 writeJson(path.join(out,'path-results.json'),rows);
 assert(!fs.existsSync('Q:\\'));
 assert(rows.every((r,i)=>r.stage===i+1&&!r.carry&&!r.mismatch),JSON.stringify(rows));
}else{
 const values=Array.from({length:32},(_,i)=>receipt.readUInt32LE(i*4));
 assert.deepEqual(values.slice(1,3),[0,0],'Guest API stage/error');
 assert(values[3]>0 && values[4]>0);
 assert.equal(values[8],1,'Unicode mapping root witness');
 const version={major:values[0]&255,minor:(values[0]>>>8)&255};
 assert.equal(version.major,4);assert([0,10,90].includes(version.minor));
 if(version.minor || values[7]){
  assert.equal(values[7],1,'Extended disk space query did not complete');
  const volume=fs.statfsSync(drive,{bigint:true});
  const bytes=(BigInt(values[6])<<32n)+BigInt(values[5]);
  const expected=volume.blocks*volume.bsize;
  let step=volume.bsize;
  while(expected/step>0xffffffffn)step*=2n;
  assert.equal(bytes,expected/step*step,'Wrong mapped drive capacity');
 }
 const directory='LFN API 中文';
 assert(fs.readdirSync(drive).includes(directory));
 assert.deepEqual(fs.readFileSync(path.join(drive,directory,'witness.bin')),Buffer.from('LFN-data'));
 assert(!fs.existsSync(path.join(drive,directory,'relative long file.tmp')));
 writeJson(path.join(out,'api-result.json'),{passed:true,version,requests:values[3],successes:values[4],
  receiptSha256:hashFile(path.join(drive,fileStem+'.BIN')),unicodeDirectory:directory,unicodeMappingRoot:true,
  exactBytes:true,deletedFileAbsent:true,scope:'Public API witness on preserved installed profile; not Setup acceptance'});
}
