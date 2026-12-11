import fs from 'node:fs';import path from 'node:path';import {spawnSync} from 'node:child_process';
const v=process.argv[2];if(!['95','98'].includes(v))throw Error('version');
const patch='O:/tmp/s9logo'+v+'/C/WINDOWS/PATCH';
fs.copyFileSync('build/.ninja/fixtures-x86/win95-bootlogo/DSP95.EXE',patch+'/DSP95.EXE');
if(fs.existsSync(patch+'/OBS95.LOG'))fs.unlinkSync(patch+'/OBS95.LOG');
const ini=path.resolve(patch,'../WIN.INI'),temp=ini+'.s9';
const r=spawnSync('assets/release/INI.EXE',[ini,temp,'set','windows','run','C:\\WINDOWS\\PATCH\\DSP95.EXE'],{encoding:'utf8',windowsHide:true});
if(r.status)throw Error(r.stderr);fs.renameSync(temp,ini);
