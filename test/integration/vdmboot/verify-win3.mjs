import { ownedDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { prepareWin3Media } from './verify-media.mjs';
import { verifyWin31Profiles } from '../multitask/verify-win31-profile-witness.mjs';
import { observeWin3 } from './win3-desktop.mjs';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, BootRoot, DosRoot, Version, RunRoot, Installed, Mode } =
    fixtureOptions(['PackageRoot','Observer','Version','RunRoot'],['BootRoot','DosRoot','Installed','Mode']);
assert(['30','31','32'].includes(Version));
const { default: exercise } = await import(Installed ? './win3-desktop.mjs' : './w' + Version + '.mjs');
const observer = fs.realpathSync(Observer);
const release = BootRoot ?? path.join(repo,'assets/release');
function addon(file) {
    const flat=path.join(release,file);
    return fs.existsSync(flat)?flat:path.join(release,path.parse(file).name,file);
}

await withEvidence('win3', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs,'environment.txt'));
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), observer, async (stage, bin) => {
        const cwd = path.join(stage,'BOOT'), c = path.join(cwd,'C');
        fs.mkdirSync(c,{recursive:true});
        for (const file of ['VDMBOOT.COM','VDMFAT.DLL']) {
            const output = path.join(cwd,file);
            fs.copyFileSync(addon(file),output);
            console.log(file,hashFile(output));
        }
        if (Installed) {
            assert(!fs.existsSync(path.join(Installed,'KIT')));
            fs.cpSync(Installed,c,{recursive:true});
            for (const file of ['MOUSE.DRV','INSIGNIA.386','MLTITASK.386'])
                assert.equal(hashFile(path.join(c,'WINDOWS','SYSTEM',file)), hashFile(addon(file)), file);
        } else {
            for (const file of ['COMMAND.COM','IO.SYS','MSDOS.SYS'])
                fs.copyFileSync(path.join(DosRoot,file), path.join(c,file));
            fs.mkdirSync(path.join(c,'TEMP'));
            prepareWin3Media(Version, cwd, c);
            fs.writeFileSync(path.join(c,'CONFIG.SYS'),'SWITCHES=/W /F\r\nDEVICE=C:\\HIMEM.SYS /MACHINE:1\r\nFILES=40\r\nBUFFERS=10\r\nLASTDRIVE=C\r\n');
            fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),'@echo off\r\nset TEMP=C:\\TEMP\r\npath C:\\;C:\\WINDOWS\r\nver\r\nprompt $p$g\r\n');
            fs.writeFileSync(path.join(c,'END.COM'),Buffer.from('b40dcd21b80753bb0100b90300cd15cd19','hex'));
        }
        try {
            await exercise({c,logs,boot,version:Version,mode:Mode,addon});
            // The observer has exited and SETUP has been verified. Hand
            // ownership of the original installation to this run's consumers.
            if (!Installed) fs.renameSync(c,path.join(logs,'installed'));
            else if (Version === '31' && Mode === 's')
                await verifyWin31Profiles({c, logs, boot, addon, installed: Installed});
        } catch (error) {
            fs.cpSync(c,path.join(logs,'C'),{recursive:true});
            throw error;
        }

        async function boot(phase, action) {
            const report = path.join(logs,phase+'.txt');
            let desktop, done = false;
            const stop = new AbortController();
            const task = runOwned(observer,[path.join(bin,'run16.exe'),cwd,report,'--id='+process.pid,
                'VDMBOOT.COM',c,'--dedicated-console','--observation-timeout-ms','420000'],{
                cwd, stdout:report+'.out', stderr:report+'.err', timeout:435000, signal:stop.signal,
                onSpawn:id => desktop='NTVDMConsoleTest-'+id,
                env:{...process.env,...ownedDesktop,
                     MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')}
            }).finally(()=>done=true);
            try {
                await observeWin3({phase,logs,observer,stage,getDesktop:()=>desktop,action,done:()=>done});
                assert.equal((await task).exit,0);
                assert.match(fs.readFileSync(report,'utf8'),/^exit=0x00000000$/m);
                console.log('PASS',phase);
            } finally {
                if (!done) stop.abort();
                await task.catch(()=>{});
            }
        }
    });
});
