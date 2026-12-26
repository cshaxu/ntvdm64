import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, runtimePackageUsers, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, BootRoot, DosRoot, Kit, Version, RunRoot, Himem, Installed, Mode } =
    fixtureOptions(['PackageRoot','Observer','Version','RunRoot'],['BootRoot','DosRoot','Kit','Himem','Installed','Mode']);
assert(['30','31','32'].includes(Version));
const { default: exercise } = await import(Installed ? './win3-desktop.mjs' : './w' + Version + '.mjs');
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo, 'assets/release');
const call = (exe, args) => execFileSync(path.join(tools, exe + '.exe'), args, { windowsHide:true, timeout:5000 });

await withEvidence('win3', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs,'environment.txt'));
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), observer, async (stage, bin) => {
        const cwd = path.join(stage,'BOOT'), c = path.join(cwd,'C');
        fs.mkdirSync(c,{recursive:true});
        for (const file of ['VDMBOOT.COM','VDMFAT.DLL']) {
            const output = path.join(cwd,file);
            const root = BootRoot ? path.join(BootRoot,path.parse(file).name) : release;
            fs.copyFileSync(path.join(root,file),output);
            console.log(file,hashFile(output));
        }
        if (Installed) {
            assert(!fs.existsSync(path.join(Installed,'KIT')));
            fs.cpSync(Installed,c,{recursive:true});
            if (BootRoot) for (const driver of ['insignia','mltitask']) {
                const file = driver.toUpperCase()+'.386';
                const target = path.join(c,'WINDOWS','SYSTEM',file);
                assert(fs.existsSync(target));
                fs.copyFileSync(path.join(BootRoot,driver,file),target);
                console.log(file,hashFile(target));
            }
        } else {
            for (const file of ['COMMAND.COM','IO.SYS','MSDOS.SYS'])
                fs.copyFileSync(path.join(DosRoot,file), path.join(c,file));
            fs.mkdirSync(path.join(c,'TEMP'));
            const memoryDriver=path.join(c,'HIMEM.SYS');
            if (/\.sy_$/i.test(Himem)) execFileSync('expand.exe',[Himem,memoryDriver]);
            else fs.copyFileSync(Himem,memoryDriver);
            fs.writeFileSync(path.join(c,'CONFIG.SYS'),'SWITCHES=/W\r\nDEVICE=C:\\HIMEM.SYS /MACHINE:1\r\nFILES=40\r\nBUFFERS=10\r\nLASTDRIVE=C\r\n');
            fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),'@echo off\r\nset TEMP=C:\\TEMP\r\npath C:\\;C:\\WINDOWS\r\nver\r\nprompt $p$g\r\n');
            fs.writeFileSync(path.join(c,'END.COM'),Buffer.from('b40dcd21b80753bb0100b90300cd15cd19','hex'));
            fs.cpSync(Kit,path.join(c,'KIT'),{recursive:true});
        }
        try {
            await exercise({c,logs,boot,version:Version,mode:Mode});
        } catch (error) {
            fs.cpSync(c,path.join(logs,'C'),{recursive:true});
            throw error;
        }

        async function boot(phase, action) {
            const report = path.join(logs,phase+'.txt'), file = path.join(logs,phase+'.screen');
            let desktop, pid, done = false;
            const stop = new AbortController();
            const task = runOwned(observer,[path.join(bin,'run16.exe'),cwd,report,'--id='+process.pid,
                'VDMBOOT.COM',c,'--dedicated-console','--observation-timeout-ms','420000'],{
                cwd, stdout:report+'.out', stderr:report+'.err', timeout:435000, signal:stop.signal,
                onSpawn:id => desktop='NTVDMConsoleTest-'+id,
                env:{...process.env,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1',
                     MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')}
            }).finally(()=>done=true);
            async function until(label, ready,ms=30000) {
                const deadline = Date.now()+ms;
                while (!done && Date.now()<deadline) {
                    await delay(180);
                    if (ready()) return;
                }
                throw Error(label);
            }
            function screen() {
                call('console-live-snapshot',[pid,file]);
                return fs.readFileSync(file,'utf8').replace(/^\d+\|/gm,'').trim();
            }
            function send(keys) { call('console-live-snapshot',[pid,file,'setup-keys',keys]); }
            async function command(prompt,keys,enter=true) {
                await until(prompt,()=>{
                    const text=screen();
                    return typeof prompt==='string'?text.endsWith(prompt):prompt.test(text);
                });
                send(keys+(enter?'\r':''));
            }
            function shot(name) {
                const bmp=path.join(logs,name+'.bmp');
                assert.equal(path.dirname(bmp),logs);
                fs.rmSync(bmp,{force:true});
                call('mouse-tools/surface',[pid,desktop,bmp]);
                return fs.readFileSync(bmp);
            }
            function input(...args) {
                call('mouse-tools/probe',[pid,desktop,path.join(tools,'mouse-tools/mouse-hook.dll'),
                    ...args.map(String),path.join(logs,'input.txt')]);
            }
            const key = (scan,vk,down,mod=0)=>input('--key',scan,vk,down,mod);
            function tap(scan,vk,alt=false) {
                if (alt) key(56,18,1,2);
                key(scan,vk,1,alt?2:0);
                key(scan,vk,0,alt?2:0);
                if (alt) key(56,18,0);
            }
            function type(text,enter=true) {
                for (const ch of text) {
                    if (ch==='\\') tap(43,220);
                    else if (ch==='.') tap(52,190);
                    else tap(16+'QWERTYUIOP....ASDFGHJKL.....ZXCVBNM'.indexOf(ch),ch.charCodeAt(0));
                }
                if (enter) tap(28,13);
            }
            const shutdown = prompt=>command(prompt,'c:\\end.com');
            try {
                await until('DOS prompt',()=>{
                    pid ??= runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
                    return pid && screen().endsWith('C:\\>');
                });
                assert.match(screen(),/MS-DOS Version 6\.22/i);
                console.log(phase,pid,desktop,cwd);
                await action({command,screen,send,shot,tap,key,input,type,until,shutdown,desktop,pid,call});
                assert.equal((await task).exit,0);
                assert.match(fs.readFileSync(report,'utf8'),/^exit=0x00000000$/m);
                console.log('PASS',phase);
            } catch(error) {
                if (!done && pid) try { shot(phase+'-failure'); } catch {}
                throw error;
            } finally {
                if (!done) stop.abort();
                await task.catch(()=>{});
            }
        }
    });
});
