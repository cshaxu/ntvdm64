import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions } from '../../support/fixture-process.mjs';
import { setupSession } from '../boot-media/setup-session.mjs';
import { withScratchDirectory,workRoot } from '../../support/output-path.mjs';
import { copyTestMedia } from '../../support/test-media.mjs';
import { addonPath } from '../../support/release-path.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { drivers } from '../boot-media/win9x-handoff.mjs';
import { prepareKit } from '../boot-media/verify-win9x-media.mjs';
import { setupUI } from './setup-ui.mjs';
import { setup95 } from './setup95.mjs';
import { install98, verifyDetection } from './setup98.mjs';

const {PackageRoot,Observer,RunRoot,BootRoot,DriveRoot:c,MediaRoot:source} =
    fixtureOptions(['PackageRoot','Observer','RunRoot','BootRoot','DriveRoot','MediaRoot']);
const version=path.basename(source).slice(4);
const tools=path.dirname(Observer);

async function boot(phase,kit) {
    const start = performance.now();
    const visible=process.env.NTVDM_VISIBLE_SETUP===version;
    const next=await setupSession({PackageRoot, Observer, DriveRoot:c, visible}, null, phase===1 ? 35 : undefined,
        async ({frontendPid,getDesktop,done})=>{
            let pid;
            while (!done() && !Number(pid=await frontendPid())) await delay(40);
            assert(!done(),'Windows exited before its desktop appeared');
            return setupUI({pid,desktop:getDesktop(),tools,kit,c,phase,done,version},async ui=>{
                if(version==='95')return setup95(ui);
                return install98(ui);
            });
        });
    console.log('Win'+version+' phase',phase,'ms',Math.round(performance.now()-start));
    return next;
}

requirePrivateDesktop(Observer);
fs.mkdirSync(RunRoot,{recursive:true});
await withScratchDirectory(path.basename(source),async kit=>{
    prepareKit(source,kit,RunRoot);
    fs.mkdirSync(c);
    copyTestMedia('msdos622',c,['IO.SYS','MSDOS.SYS','COMMAND.COM']);
    fs.mkdirSync(path.join(c,'TEMP'));
    fs.writeFileSync(path.join(c,'CONFIG.SYS'),'FILES=40\r\nLASTDRIVE=Z\r\n');
    fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),'@echo off\r\nset TEMP=C:\\TEMP\r\nset TMP=C:\\TEMP\r\nver\r\nprompt $p$g\r\n');
    const w31=path.join(c,'W31');
    // RTM Upgrade accepts a real installation on the guest disk, not compressed media.
    if(version==='95')fs.cpSync(path.join(workRoot,'w31c/WINDOWS'),w31,{recursive:true});
    await boot(1,kit);
    const ini=fs.readFileSync(path.join(c,'WINDOWS/SYSTEM.INI'),'latin1').toUpperCase().split(/\r?\n/);
    for(const file of drivers) assert(ini.includes('DEVICE='+file),file);
    for(const file of [...drivers,'MOUSE.DRV'])
        assert(fs.readFileSync(path.join(c,'WINDOWS/SYSTEM',file)).equals(fs.readFileSync(addonPath(BootRoot,file))),file);
    let phase=2;
    for (;;) {
        const next=await boot(phase,kit);
        if(version==='98' && phase===2)verifyDetection(c);
        if(next!=='restart')break;
        phase++;
    }
    if(version==='95')fs.rmSync(w31,{recursive:true});
},workRoot,true);
console.log('PASS fresh Windows '+version+' installation');
