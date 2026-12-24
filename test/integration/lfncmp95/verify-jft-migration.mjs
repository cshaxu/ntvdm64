import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {stageDos,observeDos} from '../private-drives/observe-private-dos.mjs';
import {fixtureOptions,freshEvidence,hashFile,writeJson,repo} from '../../support/fixture-process.mjs';
import {saveRuntimeManifest} from '../observation/runtime-package.mjs';

const {PackageRoot,Driver,OutputRoot}=fixtureOptions(['PackageRoot','Driver','OutputRoot']);
const out=freshEvidence('OutputRoot',['--output-root',OutputRoot]);
const probe=path.join(repo,'build/.ninja/addon/w9xcore-sys-jft-tests/JFTMIG.COM');
let stageUsed;
await stageDos(PackageRoot,[probe],async(stage,binary)=>{
 stageUsed=stage;
 const drive=path.join(stage,'drivec');fs.mkdirSync(drive);
 fs.writeFileSync(path.join(stage,'ntvdm64.ini'),'[Drives]\r\nC='+drive+'\r\n');
 const driver=path.join(binary,'w9xcore.sys');fs.copyFileSync(Driver,driver);
 fs.appendFileSync(path.join(binary,'CONFIG.NT'),'\r\ndevice='+driver+' /ROOT='+stage+'\r\ndosonly\r\n');
 saveRuntimeManifest(stage,path.join(out,'components.json'));
 await observeDos(stage,binary,out,'JFTMIG.COM');
 const receipt=path.join(drive,'JFTMIG.BIN'),b=fs.readFileSync(receipt);
 fs.copyFileSync(receipt,path.join(out,'JFTMIG.BIN'));
 assert.equal(b.length,106);assert.equal(b.toString('ascii',0,4),'JFM1');
 const [phase,failures,error,psp,oldSegment,newSegment,newOffset,oldOwnerAfter,opened,closed,restored]=
  Array.from({length:11},(_,i)=>b.readUInt16LE(4+i*2));
 writeJson(path.join(out,'observed.json'),{phase,failures,error,psp,oldSegment,newSegment,newOffset,oldOwnerAfter,opened,closed,restored});
 assert.equal(phase,4);assert.equal(failures,0);assert.equal(opened,25);assert.equal(closed,25);
 assert.equal(restored,1);assert.equal(oldOwnerAfter,0);
 assert.deepEqual(b.subarray(26,58),b.subarray(58,90));assert(b.subarray(90).every(v=>v===255));
 assert.match(fs.readFileSync(path.join(out,'observer.txt'),'utf8'),/^exit=0x00000000\r?$/m);
}, true);
assert(!fs.existsSync(stageUsed));
writeJson(path.join(out,'result.json'),{passed:true,driver:hashFile(Driver),probe:hashFile(probe),stageRemoved:true});
console.log('PASS real DOS JFT allocation, migration, old MCB release and embedded-table restoration');
