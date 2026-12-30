import { shortPattern } from '../../support/output-path.mjs';
import { prepareSound, installSound } from './win95-sound.mjs';
import { prepareLfnPair, pairDone } from './lfn-pair.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { execFileSync, ownedDesktop } from '../../support/integration-process.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { familyMedia, dos622 } from '../boot-media/kernels.mjs';

const { PackageRoot, Observer, RunRoot, Version, DosRoot, Kit, QualifyingMedia, BootRoot, Himem, SetupArgs, AnswerFile, Installed, LfnPair, SoundInstall } =
    fixtureOptions(['PackageRoot','Observer','RunRoot','Version'],
        ['DosRoot','Kit','QualifyingMedia','BootRoot','Himem','SetupArgs','AnswerFile','Installed','LfnPair','SoundInstall']);
if(SoundInstall)assert(SoundInstall==='1'&&Installed&&Version==='95'&&!LfnPair);
assert(['95','98','me'].includes(Version));
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo,'assets/release');

function preparePair(c, base, logs) {
    assert(Installed && Version==='95' && new RegExp(String.raw`^${shortPattern}\\[0-9a-f]\\BOOT$`, 'i').test(base));
    const system=path.join(c,'WINDOWS','SYSTEM');
    for(const [dir,file] of [['insignia','INSIGNIA.386'],['w9xlfn','W9XLFN.386']])
        fs.copyFileSync(path.join(BootRoot||release,...(BootRoot?[dir]:[]),file),path.join(system,file));
    writeJson(path.join(logs,'drivers.json'),Object.fromEntries(
        ['INSIGNIA.386','W9XLFN.386','MLTITASK.386'].map(name=>[name,hashFile(path.join(system,name))])));
    function update(file, pattern, replacement) {
        const dest=path.join(c,file);
        const text=fs.readFileSync(dest,'latin1');
        assert.match(text,pattern);
        fs.writeFileSync(dest,text.replace(pattern,replacement),'latin1');
    }
    if(!/^device=W9XLFN\.386\r?$/im.test(fs.readFileSync(path.join(c,'WINDOWS/SYSTEM.INI'),'latin1')))
        update('WINDOWS/SYSTEM.INI',/^device=MLTITASK\.386\r?$/im,'device=MLTITASK.386\r\ndevice=W9XLFN.386\r');
    update('WINDOWS/WIN.INI',/^run=\r?$/im,'run=C:\\A.COM C:\\B.COM\r');
    prepareLfnPair(c,base);
}

function prepare(c) {
    if (Installed) {
        fs.cpSync(Installed,c,{recursive:true,preserveTimestamps:true});
    } else {
        const files = hashFile(path.join(DosRoot,'IO.SYS'))===dos622['IO.SYS'] ?
            dos622 : familyMedia.find(([,id])=>id==='C500')[2];
        for (const [name,hash] of Object.entries(files)) {
            const dest=path.join(c,name);
            fs.copyFileSync(path.join(DosRoot,name),dest);
            assert.equal(hashFile(dest),hash,name);
        }
        fs.mkdirSync(path.join(c,'TEMP'));
        if (Himem) fs.copyFileSync(Himem,path.join(c,'HIMEM.SYS'));
        const config = Himem ? 'DEVICE=C:\\HIMEM.SYS /MACHINE:1\r\nDOS=HIGH\r\n' : '';
        fs.writeFileSync(path.join(c,'CONFIG.SYS'),config+'FILES=40\r\nLASTDRIVE=C\r\n');
        if (SetupArgs) assert(/^(?:\/[a-z0-9:]+\s*)+$/i.test(SetupArgs) ||
            (Version==='98' && SetupArgs==='/p s=DetectDPTISA'));
        if (AnswerFile) fs.copyFileSync(AnswerFile,path.join(c,'ANSWER.INF'));
        fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),[
            '@echo off','set TEMP=C:\\TEMP','set TMP=C:\\TEMP','ver','prompt $p$g',''
        ].join('\r\n'));
        if (QualifyingMedia)
            fs.cpSync(QualifyingMedia,path.join(c,'W31'),{recursive:true,preserveTimestamps:true});
        fs.cpSync(Kit,path.join(c,'KIT'),{recursive:true,preserveTimestamps:true});
        assert(fs.statSync(path.join(c,'KIT','SETUP.EXE')).size);
    }
}

await withEvidence('win9x',RunRoot,async logs=>{
    requirePrivateDesktop(observer,path.join(logs,'environment.txt'));
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot),observer,async (stage,bin)=>{
        const cwd=path.join(stage,'BOOT'), c=path.join(cwd,'C');
        fs.mkdirSync(c,{recursive:true});
        const addon=name=>{
            const root=BootRoot||release;
            const dir=path.join(root,name.split('.')[0].toLowerCase());
            return path.join(fs.existsSync(dir)?dir:root,name);
        };
        for (const name of ['VDMBOOT.COM','VDMFAT.DLL']) {
            const source=addon(name);
            console.log(name,hashFile(source));
            fs.copyFileSync(source,path.join(cwd,name));
        }
        prepare(c);
        if(SoundInstall||LfnPair)fs.appendFileSync(path.join(c,'CONFIG.SYS'),'\r\nLASTDRIVE='+cwd[0].toUpperCase()+'\r\n');
        if(SoundInstall)prepareSound(c,cwd,addon);
        if(LfnPair)preparePair(c,cwd,logs);
        if(LfnPair)writeJson(path.join(logs,'inputs.json'),Object.fromEntries(
            ['A.COM','B.COM','CONFIG.SYS','AUTOEXEC.BAT','MSDOS.SYS','WINDOWS/SYSTEM.INI','WINDOWS/WIN.INI'].map(file=>[file,hashFile(path.join(c,file))])));
        if(LfnPair)writeJson(path.join(logs,'boot.json'),{
            started:new Date(),hostUptimeSeconds:os.uptime(),
            boot:hashFile(path.join(cwd,'VDMBOOT.COM')),fat:hashFile(path.join(cwd,'VDMFAT.DLL')),
            worker:hashFile(path.join(bin,'ntvdm.exe'))});
        const stop=new AbortController();
        const pairDeadline=performance.now()+180000;
        const report=path.join(logs,'setup.txt');
        let desktop,pid,done=false,step=Installed?2:0;
        const task=runOwned(observer,[path.join(bin,'run16.exe'),cwd,report,'--id='+process.pid,
            'VDMBOOT.COM',c,'--dedicated-console','--observation-timeout-ms','7200000'],{
            cwd,signal:stop.signal,stdout:report+'.out',stderr:report+'.err',timeout:7215000,
            onSpawn:id=>desktop='NTVDMConsoleTest-'+id,
            env:{...process.env,...ownedDesktop,
                MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')}
        }).finally(()=>done=true);
        const call=(exe,args)=>execFileSync(exe==='console-live-snapshot' ?
            path.join(repo,'assets/test/host/console-live-snapshot.exe') : path.join(tools,exe+'.exe'),args,
            {stdio:'pipe',timeout:5000});
        try {
            while (!done) {
                await delay(1000);
                if (done) break;
                if(LfnPair && pairDone(c,logs)) {
                    console.log('PASS dual DOS VM LFN reads. Ending isolated observation, no shutdown assertion.');
                    return;
                }
                if(LfnPair)assert(performance.now()<pairDeadline,'Missing VM pair receipts');
                if (!pid) {
                    pid=runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
                    if (!pid) continue;
                    writeJson(path.join(logs,'active.json'),{pid,desktop,cwd});
                    console.log(pid,desktop,cwd);
                }
                if(SoundInstall) {
                    await installSound({pid,desktop,c,call,logs,tools,ended:()=>done});
                    stop.abort();
                    await task.catch(()=>{});
                    const installed=path.join(logs,'installed');
                    fs.cpSync(c,installed,{recursive:true,preserveTimestamps:true});
                    const ini=path.join(installed,'WINDOWS/WIN.INI');
                    fs.writeFileSync(ini,fs.readFileSync(ini,'latin1').replace(/^run=control\.exe$/im,'run='),'latin1');
                    console.log('Prepared Windows 95 Sound Blaster disk. Cold playback still required.');
                    return;
                }
                // The original installer alternates between text and graphics.
                const screen=path.join(logs,'setup.screen');
                let text='';
                try {
                    call('console-live-snapshot',[pid,screen]);
                    text=fs.readFileSync(screen,'utf8').replace(/^\d+\|/gm,'').trim();
                } catch {}
                if (step===0 && /MS-DOS Version (5\.00|6\.22)/i.test(text) && text.endsWith('C:\\>')) {
                    call('console-live-snapshot',[pid,screen,'setup-keys','cd \\kit\r']);
                    step++;
                } else if (step===1 && text.toUpperCase().endsWith('C:\\KIT>')) {
                    const command=['setup',SetupArgs,AnswerFile?'C:\\ANSWER.INF':''].filter(Boolean).join(' ');
                    call('console-live-snapshot',[pid,screen,'setup-keys',command+'\r']);
                    step++;
                }
                if (step===2 && !Installed && text.endsWith('To continue, press ENTER. To quit Setup, press ESC.')) {
                    call('console-live-snapshot',[pid,screen,'setup-keys','\r']);
                    step++;
                }
                const next=path.join(logs,'next.bmp');
                try {
                    fs.rmSync(next,{force:true});
                    call('mouse-tools/surface',[pid,desktop,next]);
                    fs.renameSync(next,path.join(logs,'setup.bmp'));
                } catch {}
            }
            assert(!LfnPair,'Guest exited before both receipts');
            assert.equal((await task).exit,0);
            const exit=/^exit=0x([0-9a-f]+)$/im.exec(fs.readFileSync(report,'utf8'));
            assert(exit);
            const status=parseInt(exit[1],16);
            console.log('Setup phase return',status);
            // Preserve a failed post-copy restart for diagnosis, never as a pass.
            const setupLog=path.join(c,'SETUPLOG.TXT');
            if (status!==35 && fs.existsSync(setupLog) && (Installed ||
                /^(?:Restart=Passed|重新启动=成功)\s*$/im.test(new TextDecoder('gbk').decode(fs.readFileSync(setupLog))))) {
                const diagnostic=path.join(logs,'unsynchronized');
                writeJson(path.join(logs,'unsynchronized.json'),{status,diagnostic});
                fs.cpSync(c,diagnostic,{recursive:true,preserveTimestamps:true});
            }
            assert.equal(status,35,'Expected a synchronized warm restart');
            assert(step>=2);
            fs.cpSync(c,path.join(logs,'installed'),{recursive:true,preserveTimestamps:true});
            console.log('PASS Setup restart');
        } finally {
            if(!done)stop.abort();
            await task.catch(()=>{});
            fs.rmSync(path.join(logs,'active.json'),{force:true});
            if(LfnPair)for(const file of ['A.RDY','B.RDY','A.END','B.END'])
                if(fs.existsSync(path.join(c,file)))fs.copyFileSync(path.join(c,file),path.join(logs,file));
            for (const file of ['VER.TXT','SETUPLOG.TXT','DETLOG.TXT','BOOTLOG.TXT','SETUPOLD.TXT','DETCRASH.LOG','SETUPAPI.LOG','SUHDLOG.DAT'])
                if (fs.existsSync(path.join(c,file))) fs.copyFileSync(path.join(c,file),path.join(logs,file));
        }
    },{retireOwnedUsers:true});
});
