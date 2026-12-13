import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {stageDos,observeDos} from '../private-drives/observe-private-dos.mjs';
import {fixtureOptions,freshEvidence,repo,runOwned,hashFile,writeJson} from '../../support/fixture-process.mjs';
const {PackageRoot, OutputRoot} = fixtureOptions(['PackageRoot','OutputRoot']);
const out=freshEvidence('OutputRoot',['--output-root',OutputRoot]);
const setter=path.join(out,'NLSSET.COM');
fs.copyFileSync(path.join(repo,'assets/release/NLSSET.COM'),setter);
const query=path.join(out,'QUERY.COM');
const assembled=await runOwned('nasm',['-f','bin',path.join(repo,'test/integration/nls/query.asm'),'-o',query],{timeout:10000,stdout:path.join(out,'assemble.log')});
assert.equal(assembled.exit,0);
const cases=[['cn','86 936',86,936,true],['us','1 437',1,437,true],['de','49 850',49,850,true],
 ['unknown-country','999 936',0,0,true],['unknown-codepage','86 9999',0,0,true],
 ['overflow','65536 936',0,0,true],['extra','86 936 C:\\QUERY.COM',0,0,true],['missing-provider','86 936',0,0,false]];
const results=[];
for(const [name,args,country,cp,provider] of cases){
 const log=path.join(out,name);fs.mkdirSync(log);
 await stageDos(PackageRoot,[path.join(PackageRoot,'SYSTEM32/COMMAND.COM')],async(stage,binary)=>{
  const c=path.join(stage,'drivec'),mirror=path.join(stage,'driveroot'),empty=path.join(stage,'empty');
  fs.mkdirSync(c);fs.mkdirSync(empty);const back=path.join(mirror,stage.slice(3));fs.mkdirSync(back,{recursive:true});
  fs.copyFileSync(setter,path.join(c,'NLSSET.COM'));fs.copyFileSync(query,path.join(c,'QUERY.COM'));
  if(provider)fs.appendFileSync(path.join(binary,'AUTOEXEC.NT'),'\r\n%SystemRoot%\\system32\\NLSFUNC.EXE %SystemRoot%\\system32\\COUNTRY.SYS\r\n');
  if(name==='de')fs.appendFileSync(path.join(binary,'CONFIG.NT'),'\r\ndosonly\r\n');
  fs.writeFileSync(c+'/RUN.BAT','@echo off\r\nC:\\NLSSET.COM '+args+'\r\nif errorlevel 1 goto end\r\nC:\\QUERY.COM\r\n:end\r\n');
  for(const n of ['SYSTEM','SYSTEM32','SYSTEM.INI','tests'])if(fs.existsSync(stage+'/'+n))fs.cpSync(stage+'/'+n,back+'/'+n,{recursive:true});
  fs.writeFileSync(stage+'/ntvdm64.ini','[Drives]\r\n'+[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(n=>n+'='+path.win32.normalize(n==='C'?c:n===stage[0].toUpperCase()?mirror:empty)).join('\r\n')+'\r\n');
  await observeDos(stage,binary,log,'COMMAND.COM',{args:['/c','C:\\RUN.BAT']});
  if(country){
   const data=fs.readFileSync(c+'/NLS.BIN');fs.writeFileSync(log+'/NLS.BIN',data);
   assert.equal(data.readUInt16LE(2),country);assert.equal(data.readUInt16LE(8),cp);
   assert.equal(data.readUInt16LE(10),437,'Original system codepage must remain unchanged');
   assert.equal(data.readUInt16LE(18),cp===936?0xfea1:0);
  }else{assert(!fs.existsSync(c+'/NLS.BIN'),'Failure continued into successor');assert.match(fs.readFileSync(log+'/observer.txt','utf8'),/exit=0x000000(?:01|40)/);}
  results.push({name,passed:true,provider,country,cp});
 });
}
writeJson(out+'/result.json',{passed:true,setterSha256:hashFile(setter),cases:results});
console.log('PASS NLS country/codepage, DBCS and failure gating');
