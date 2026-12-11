import fs from 'node:fs';import {spawn} from 'node:child_process';import path from 'node:path';import {createHash} from 'node:crypto';
import {runOwned,writeJson} from '../../test/support/fixture-process.mjs';
import {withPhysicalRuntimeStage} from '../../test/integration/observation/runtime-package.mjs';
const out=path.resolve('build/t495-s9/runtime95b');fs.mkdirSync(out);
const root='O:/tmp/s9logo95';if(!fs.existsSync(root))throw Error('Missing owned copy');
const drive=path.join(root,'C');const install=path.join(drive,'WINDOWS');
const hash=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex');
writeJson(path.join(out,'payloads.json'),fs.readdirSync(path.join(install,'PATCH')).filter(n=>fs.statSync(path.join(install,'PATCH',n)).isFile()).map(n=>({name:n,sha256:hash(path.join(install,'PATCH',n)),release:fs.existsSync('assets/release/'+n)?hash('assets/release/'+n):null})));
let monitorDone;
const observer=path.resolve('build/.ninja/fixtures-x64/console-startup-observer.exe');
await withPhysicalRuntimeStage(path.resolve('build/t495-s8/runtime'),observer,async(stage,binary)=>{
 const empty=path.join(stage,'empty'),o=path.join(stage,'driveo');fs.mkdirSync(empty);fs.mkdirSync(o);
 fs.writeFileSync(path.join(stage,'ntvdm64.ini'),'[Drives]\r\n'+[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(n=>n+'='+path.normalize(n==='C'?drive:n==='O'?o:empty)).join('\r\n')+'\r\n');
 fs.cpSync(binary,path.join(o,stage.slice(3),'system32'),{recursive:true});
 const env={SystemRoot:process.env.SystemRoot,ComSpec:process.env.ComSpec,WINDIR:process.env.SystemRoot,PATH:[binary,path.join(install,'PATCH'),path.join(process.env.SystemRoot,'System32')].join(';'),TEMP:out,TMP:out,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1'};
 const args=[process.env.ComSpec,install,path.join(out,'observer.txt'),'/d','/c','call',path.join(install,'PATCH/WIN.CMD'),'--observation-timeout-ms','600000','--observe-console-input-marker','DOSONLY [0=host commands, 1=guest DOS] (default 0):','--observe-console-input-escaped','\\r'];
 const result=await runOwned(observer,args,{env,timeout:620000,stdout:path.join(out,'observer.log'),stderr:path.join(out,'observer.err'),onSpawn:pid=>{writeJson(path.join(out,'runtime.json'),{stage,binary,install,observerPid:pid});const child=spawn(process.execPath,['build/t495-s9/monitor.mjs','95',out],{windowsHide:true,stdio:'inherit'});monitorDone=new Promise(resolve=>child.once('exit',resolve));}});writeJson(path.join(out,'result.json'),result);
},{freshPackageIdentity:true,retireOwnedUsers:true});



if(await monitorDone!==0)process.exitCode=1;
