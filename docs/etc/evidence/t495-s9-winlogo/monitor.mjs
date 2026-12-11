import fs from 'node:fs';import {spawnSync} from 'node:child_process';
const v=process.argv[2],out=(process.argv[3]||'build/t495-s9/runtime'+v)+'/',r=JSON.parse(fs.readFileSync(out+'runtime.json','utf8'));
const probe='build/private-drives/setup-addon/setup-window-control.exe',observer='build/.ninja/fixtures-x64/console-startup-observer.exe';
const logo=fs.readFileSync('build/t495-s9/win'+v+'-logo.sys'),phases=new Set(),records=[];let desktop=false,requested=false,logoSeen=false,graphics=false,sawUsers=false;
const deadline=Date.now()+180000;
function control(pid,exe,name,action){return spawnSync(probe,[pid,exe,out+name,action,'NTVDMConsoleTest-'+r.observerPid],{windowsHide:true,encoding:'utf8',timeout:5000});}
function inspect(file){
 const b=fs.readFileSync(file),m=/^P6\s+(\d+)\s+(\d+)\s+255\s/.exec(b.subarray(0,80).toString('ascii'));
 if(!m)return;const width=Number(m[1]),height=Number(m[2]);if(width!==640||height!==400)return;
 const pixels=b.subarray(m[0].length);if(pixels.length!==640*400*3)return;
 for(let phase=0;phase<20;phase++){
  let ok=true;
  for(let y=0;y<400&&ok;y++)for(let x=0;x<640&&ok;x++){
   let index=logo[1078+(399-y)*320+(x>>1)];if(index>=236)index=236+(index-236+phase)%20;
   for(let c=0;c<3;c++)if((pixels[(y*640+x)*3+c]>>2)!==(logo[54+index*4+2-c]>>2)){ok=false;break;}
  }
  if(ok)return phase;
 }
}
for(let i=0;Date.now()<deadline;i++){
 const p=spawnSync(observer,['--package-users',r.stage],{windowsHide:true,encoding:'utf8'});
 const rows=(p.stdout||'').trim().split(/\r?\n/).map(x=>x.split('\t'));
 if(sawUsers&&!p.stdout?.trim())break;
 if(p.stdout?.trim())sawUsers=true;
 for(const [pid,exe] of rows){if(!exe)continue;
  if(/\\ntvdm.exe$/i.test(exe)){
   const d=control(pid,exe,'dialog','dialog');if(d.status===0&&/cannot open COM[124] port/.test(d.stdout))control(pid,exe,'ignore','ignore');
  }
  if(/\\ntcon.exe$/i.test(exe)){
   const cap=control(pid,exe,'current','capture'),file=out+'current.before.ppm';
   if(cap.status===0){graphics=true;const phase=inspect(file);if(phase!==undefined){if(!phases.has(phase))fs.copyFileSync(file,out+'logo-phase-'+phase+'.ppm');phases.add(phase);logoSeen=true;}}
   const witness=r.install+'\\PATCH\\OBS95.LOG';
   if(fs.existsSync(witness)&&!requested){
    const data=fs.readFileSync(witness,'utf8');desktop=['class=Shell_TrayWnd','class=Progman','OBSERVE_COMPLETE'].every(s=>data.includes(s));
    if(desktop){fs.copyFileSync(witness,out+'desktop-witness.txt');fs.copyFileSync(file,out+'desktop.ppm');requested=true;
     for(const [name,action] of [['start','ctrlescape'],['shutdown','U'],['restart','R'],['confirm','enter']]){
      const q=control(pid,exe,name,action);records.push({name,status:q.status,stdout:q.stdout});
     }
    }
   }
  }
 }
 await new Promise(resolve=>setTimeout(resolve,25));
}
fs.writeFileSync(out+'visual-result.json',JSON.stringify({version:v,logoExact:logoSeen,palettePhases:[...phases],desktop,requestedRestart:requested,controls:records},null,2));
if(!logoSeen||phases.size<2||!desktop)process.exitCode=1;
