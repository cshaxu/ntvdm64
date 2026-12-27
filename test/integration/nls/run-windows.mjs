import {retireCopiedDrivers} from '../setup/stage-win9x.mjs';
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import { scratchDirectory, shortScratch,fixtureOptions,freshEvidence,repo,runOwned,writeJson,hashFile,cmdLine} from '../../support/fixture-process.mjs';
import {withPhysicalRuntimeStage,saveRuntimeManifest} from '../observation/runtime-package.mjs';
import {defaultGuestInstallRoots} from '../prepare-guest-probe-copy.mjs';
const {Version,Source=defaultGuestInstallRoots[Version],PackageRoot,OutputRoot,Launcher}=fixtureOptions(['Version','PackageRoot','OutputRoot'],['Source','Launcher']);
assert(['95','98'].includes(Version));
const out=freshEvidence('OutputRoot',['--output-root',OutputRoot]);
const root = scratchDirectory('nls', shortScratch);
try {
const drive=root+'/drivec',win=drive+'/WINDOWS',patch=win+'/PATCH';
const input=['SYSTEM.DAT','USER.DAT','SYSTEM.CB','SYSTEM.INI','WIN.INI','SYSTEM/MOUSE.DRV'].map(n=>({name:n,sha256:hashFile(path.join(Source,n))}));
const native=(file,args)=>{const r=spawnSync(file,args,{encoding:'utf8',windowsHide:true,windowsVerbatimArguments:file===process.env.ComSpec,timeout:120000});assert.equal(r.status,0,r.stderr||r.stdout);return r.stdout;};
const copier=path.join(repo,'build/.ninja/build-tools/guest-tree-copy.exe');
fs.mkdirSync(drive);native(copier,[Source,win]);fs.mkdirSync(patch,{recursive:true});fs.mkdirSync(root+'/empty');fs.mkdirSync(root+'/driveroot/tmp',{recursive:true});
retireCopiedDrivers(patch);
const files='LOCALE.EXE NLSSET.COM INI.EXE PIF.EXE w9xcore.sys KRNLEXEC.SYS W9XLFN.DLL w9xlfn.386 W9XFAT.SYS W9XFAT.DLL w9xtimer.386 W9XTIMER.DLL INSIGNIA.386 MLTITASK.386 w9xcore.386'.split(' ');
for(const f of files)fs.copyFileSync(path.join(repo,'assets/release',f),patch+'/'+f);
fs.copyFileSync(Launcher || path.join(repo,'tools/win95-setup/WIN.CMD'),patch+'/WIN.CMD');fs.copyFileSync(path.join(repo,'tools/common/drvcfg.cmd'),patch+'/DRVCFG.CMD');
fs.writeFileSync(patch+'/ROOT.DOS','C:\\WINDOWS\r\n');
native(process.env.ComSpec,['/d','/s','/c',cmdLine(path.win32.normalize(patch+'/DRVCFG.CMD'),[win+'/SYSTEM.INI',out+'/SYSTEM.INI',patch+'/INI.EXE','install','C:\\WINDOWS','on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386'])]);
fs.copyFileSync(out+'/SYSTEM.INI',win+'/SYSTEM.INI');
if(Version==='95'){
 const witness=fs.readFileSync(path.join(process.env.NTVDM_TEMP, 'private-drives/setup-addon/DESKTOP.EXE'));
 for(const [mark,target] of [['@W31_BOOT_PATH@','C:\\DESKBOOT.BIN'],['@W31_READY_PATH@','C:\\DESKRDY.BIN']]){const at=witness.indexOf(mark);assert(at>=0);witness.fill(0,at,at+128);witness.write(target,at,'ascii');}
 fs.writeFileSync(drive+'/DESKTOP.EXE',witness);
 native(patch+'/INI.EXE',[win+'/WIN.INI',out+'/WIN.INI','set','windows','run','C:\\DESKTOP.EXE']);fs.copyFileSync(out+'/WIN.INI',win+'/WIN.INI');
}
const observer=path.join(repo,'build/.ninja/fixtures-x64/console-startup-observer.exe');
await withPhysicalRuntimeStage(PackageRoot,observer,async(stage,binary)=>{
 const back=path.join(root,'driveroot',stage.slice(3));fs.mkdirSync(back,{recursive:true});
 for(const n of ['SYSTEM','SYSTEM32','SYSTEM.INI'])if(fs.existsSync(stage+'/'+n))fs.cpSync(stage+'/'+n,back+'/'+n,{recursive:true});
 fs.writeFileSync(stage+'/ntvdm64.ini','[Drives]\r\n'+[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(n=>n+'='+path.win32.normalize(n==='C'?drive:n===stage[0].toUpperCase()?root+'/driveroot':root+'/empty')).join('\r\n')+'\r\n');
 saveRuntimeManifest(stage,out+'/runtime.json');
 const wrapper=out+'/run.cmd';fs.writeFileSync(wrapper,'@echo off\r\ncall "'+path.win32.normalize(patch+'/WIN.CMD')+'"\r\nexit /b %errorlevel%\r\n');
 const env={SystemRoot:process.env.SystemRoot,ComSpec:process.env.ComSpec,WINDIR:process.env.SystemRoot,PATH:binary+';'+path.join(process.env.SystemRoot,'System32'),TEMP:out,TMP:out,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1'};
 let pid,ended=false;
 const run=runOwned(observer,[process.env.ComSpec,win,out+'/observer.txt','/d','/s','/c',wrapper,'--observation-timeout-ms','150000','--observe-console-input-marker','DOSONLY [0=host commands, 1=guest DOS] (default 0):','--observe-console-input-escaped','\\r'],{env,timeout:170000,stdout:out+'/observer.log',stderr:out+'/observer.err',onSpawn:n=>{pid=n;}}).finally(()=>{ended=true;});
 let frame=0, acknowledged=false;
 while(!ended){
  const r=spawnSync(observer,['--package-users',stage],{encoding:'utf8',windowsHide:true,timeout:5000});
  const rows=(r.stdout||'').trim().split(/\r?\n/).map(s=>s.split('\t'));
  const worker=rows.find(r=>/\\ntvdm\.exe$/i.test(r[1]||'')),front=rows.find(r=>/\\ntcon\.exe$/i.test(r[1]||''));
  const desk='NTVDMConsoleTest-'+pid;
  writeJson(out+'/live.json',{root,stage,desktop:desk,worker,front,observerPid:pid});
  if(worker){
   const state=spawnSync(path.join(process.env.NTVDM_TEMP, 't495-s5-window.exe'),[worker[0],worker[1],out+'/host','windows',desk],{encoding:'utf8',windowsHide:true,timeout:5000});
   for(const m of (state.stdout||'').matchAll(/window=([0-9A-F]+) visible=1 class=#32770/g)){
    const a=[worker[0],worker[1],desk,m[1]],d=spawnSync(path.join(process.env.NTVDM_TEMP, 't495-r126/dialog.exe'),a,{encoding:'utf8',windowsHide:true,timeout:5000});
    const c=(d.stdout||'').match(/cannot open COM([124]) port requested/);
    if(c)spawnSync(path.join(process.env.NTVDM_TEMP, 't495-r126/dialog.exe'),[...a,c[1]],{windowsHide:true,timeout:5000});
   }
  }
  if(Version==='98' && !acknowledged && fs.existsSync(out+'/observer.txt')){
   const cmdPid=/^pid=(\d+)/m.exec(fs.readFileSync(out+'/observer.txt','utf8'))?.[1];
   if(cmdPid){
    const prefix=out+'/console';
    spawnSync(path.join(process.env.NTVDM_TEMP, 't495-s5-window.exe'),[cmdPid,path.join(process.env.SystemRoot,'System32/cmd.exe'),prefix,'console',desk],{windowsHide:true,timeout:5000});
    const snapshot=prefix+'.console.txt';
    if(fs.existsSync(snapshot) && /successfully[\s\S]*fixed the problem[\s\S]*OK/.test(fs.readFileSync(snapshot,'utf8'))){
     fs.writeFileSync(prefix+'.input.txt','\r');
     const ack=spawnSync(path.join(process.env.NTVDM_TEMP, 't495-s5-window.exe'),[cmdPid,path.join(process.env.SystemRoot,'System32/cmd.exe'),prefix,'console-typefile',desk],{windowsHide:true,timeout:5000});
     acknowledged=ack.status===0;writeJson(out+'/registry-ack.json',{acknowledged,status:ack.status});
    }
   }
  }
  if(front && frame++%2===0)spawnSync(path.join(process.env.NTVDM_TEMP, 't495-s5-window.exe'),[front[0],front[1],out+'/latest','capture',desk],{windowsHide:true,timeout:5000});
  await new Promise(r=>setTimeout(r,2000));
 }
 writeJson(out+'/run.json',await run);
},{retireOwnedUsers:true});
for(const f of ['DESKBOOT.BIN','DESKRDY.BIN'])if(fs.existsSync(drive+'/'+f))fs.copyFileSync(drive+'/'+f,out+'/'+f);
for(const row of input)assert.equal(hashFile(path.join(Source,row.name)),row.sha256);
const desktop=fs.existsSync(out+'/DESKRDY.BIN');
if(desktop){const b=fs.readFileSync(out+'/DESKRDY.BIN');assert.equal(b.length,10);assert.equal(b.toString('ascii',0,4),'W31C');assert(b.readUInt16LE(8));}
writeJson(out+'/result.json',{version:Version,root,source:Source,input,desktop,scope:'Installed WIN.CMD NLS launch; no complete Win98 Setup claim',addons:files.map(name=>({name,sha256:hashFile(patch+'/'+name)}))});
if(Version==='95')assert(desktop,'Win95 desktop witness absent');
console.log('Windows '+Version+' NLS launch observed; desktop='+desktop);
} finally {
    assert.equal(fs.realpathSync(root).toLowerCase(), root.toLowerCase());
    fs.rmSync(root, { recursive: true, maxRetries: 4, retryDelay: 150 });
}
