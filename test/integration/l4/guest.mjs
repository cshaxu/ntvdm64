import { addonPath } from '../../support/release-path.mjs';
import { runConsole } from '../observation/console-receipt.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, withEvidence } from '../../support/fixture-process.mjs';
import { ownedDesktop } from '../../support/integration-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { observeWin3 } from './observer.mjs';
import { install, checkDrivers } from './setup.mjs';

const args=fixtureOptions(['Observer','PackageRoot','BootRoot','Version','RunRoot'],['Installed','Mode','DosRoot']);
const {Observer:observer,Version:version,Mode:mode,Installed:source}=args;
assert(['30','31','32'].includes(version));
assert(source ? mode && !args.DosRoot : args.DosRoot && !mode);
const addon=leaf=>addonPath(args.BootRoot,leaf);

async function session(logs,stage,bin,frontendPid,trace) {
    const cwd=path.join(stage,'BOOT'), c=path.join(cwd,'C');
    fs.mkdirSync(c,{recursive:true});
    for(const file of ['VDMBOOT.COM','VDMFAT.DLL']) fs.copyFileSync(addon(file),path.join(cwd,file));
    async function boot(action) {
        let desktop,finished=false;
        const stop=new AbortController();
        const capture={};
        const task=runConsole(observer, [path.join(bin,'run16.exe'),cwd,'-','--id='+process.pid,
            'VDMBOOT.COM',c,'--dedicated-console','--observation-timeout-ms','420000'],{
            cwd,timeout:435000,signal:stop.signal,capture,
            env:{...process.env,...ownedDesktop,MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')},
            onSpawn:pid=>desktop='NTVDMConsoleTest-'+pid
        });
        // Observe early launcher rejection while the desktop is still starting.
        const settled=task.then(()=>finished=true,()=>finished=true);
        try {
            await trace();
            await observeWin3({observer,frontendPid,action,trace,setup:source?undefined:version,getDesktop:()=>desktop,done:()=>finished});
            assert.equal((await task).exit,0,capture.stdout+capture.stderr);
            assert.match(capture.stdout,/^exit=0x00000000$/m);
            await trace('Win'+version+'-'+(mode??'setup')+'-finish');
        } finally {
            if(!finished) stop.abort();
            await settled;
        }
    }
    const disk={c,logs,boot,addon,version,mode};
    if(source) {
        assert(!fs.existsSync(path.join(source,'KIT')));
        fs.cpSync(source,c,{recursive:true});
        checkDrivers(path.join(c,'WINDOWS'),addon);
        const {modes}=await import('./modes.mjs');
        await modes(disk);
    } else {
        await install({...disk,dos:args.DosRoot});
        fs.renameSync(c,path.join(logs,'disk'));
    }
}

await withEvidence('win3-session',args.RunRoot,async logs=>{
    requirePrivateDesktop(observer);
    await withPhysicalRuntimeStage(args.PackageRoot,observer,(root,bin,_retire,_empty,frontendPid,trace)=>session(logs,root,bin,frontendPid,trace),
        {retireOwnedUsers:true});
});
