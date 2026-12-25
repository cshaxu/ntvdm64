// Exercise the actual Executive and its own COMMAND under directory boot.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, runtimePackageUsers, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, DosRoot, WindowsRoot, Version, RunRoot, Deny } =
    fixtureOptions(['PackageRoot','Observer','DosRoot','WindowsRoot','Version','RunRoot'], ['Deny']);
assert(['101','203'].includes(Version));
const early = Version === '101', deny = Deny === '1';
const observer = fs.realpathSync(Observer), tools = path.dirname(observer);
const release = path.join(repo, 'assets/release');
const call = (exe, args) => execFileSync(path.join(tools, exe + '.exe'), args, { windowsHide:true, timeout:5000 });

await withEvidence('pe-return', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs,'environment.txt'));
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), observer, async (stage, bin) => {
        const cwd = path.join(stage,'BOOT'), c = path.join(cwd,'C'), win = path.join(c,'WINDOWS');
        fs.mkdirSync(c,{recursive:true});
        for (const file of ['COMMAND.COM','IO.SYS','MSDOS.SYS'])
            fs.copyFileSync(path.join(DosRoot,file), path.join(c,file));
        fs.cpSync(WindowsRoot,win,{recursive:true,filter:p =>
            !/^(PATCH|PEHOOK16\.EXE|PEHOST\.PIF|XPROOF\..*|CHECK\.BAT)$/i.test(path.basename(p))});
        const iniPath = path.join(win,'WIN.INI');
        const ini = fs.readFileSync(iniPath,'latin1').replace(/^([ \t]*)(run|load)=PEHOOK16.EXE/im,'$1$2=');
        const startup = early ? 'run' : 'load';
        const prepared = ini.replace(new RegExp('^([ \\t]*)'+startup+'=(?=\\r?$)','im'),'$1'+startup+'=PEHOOK16.EXE');
        assert.notEqual(prepared,ini);
        fs.writeFileSync(iniPath,prepared,'latin1');
        assert.doesNotMatch(ini,/^\s*exe\s*=/im);
        for (const file of ['VDMBOOT.COM','VDMFAT.DLL','PEHOOK16.EXE']) {
            const output = path.join(file.endsWith('EXE') ? win : cwd,file);
            fs.copyFileSync(path.join(release,file),output);
            console.log(file,hashFile(output));
        }
        fs.copyFileSync(path.join(repo,'build/private-drives/XPROOF.exe'),path.join(win,'XPROOF.EXE'));
        fs.writeFileSync(path.join(c,'CONFIG.SYS'),'FILES=16\r\nBUFFERS=8\r\n');
        fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),'@echo off\r\nprompt $p$g\r\necho on\r\n');
        fs.writeFileSync(path.join(c,'END.COM'),Buffer.from('b40dcd21b80753bb0100b90300cd15cd19','hex'));
        fs.writeFileSync(path.join(win,'CHECK.BAT'),['@echo off','XPROOF.EXE','if errorlevel 43 goto fail',
            'if not errorlevel 42 goto fail','echo PASS42>C:\\STATUS.TXT','goto end',':fail',
            'echo FAILED>C:\\STATUS.TXT',':end',''].join('\r\n'));
        if (deny) {
            const config = path.join(bin,'CONFIG.NT');
            fs.renameSync(config,path.join(cwd,'ORIG.NT'));
            fs.writeFileSync(config,Buffer.concat([fs.readFileSync(path.join(cwd,'ORIG.NT')),Buffer.from('\r\nDOSONLY\r\n')]),{flag:'wx'});
        }
        const report = path.join(logs,'boot.txt'), screen = path.join(logs,'screen');
        const receipt = path.join(cwd,'HOST.OK');
        let desktop, pid, done = false;
        const stop = new AbortController();
        const task = runOwned(observer,[path.join(bin,'run16.exe'),cwd,report,'--id='+process.pid,
            'VDMBOOT.COM',c,'--dedicated-console','--observation-timeout-ms','120000'],{
            cwd, stdout:report+'.out', stderr:report+'.err', timeout:135000, signal:stop.signal,
            onSpawn:id => desktop='NTVDMConsoleTest-'+id,
            env:{...process.env,MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1',
                 MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')}
        }).finally(()=>done=true);
        async function until(label, ready) {
            const deadline = Date.now()+24000;
            while (!done && Date.now()<deadline) {
                await delay(180);
                if (ready()) return;
            }
            throw Error(label);
        }
        async function command(prompt, keys) {
            await until(prompt,()=>{
                pid ??= runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
                if (!pid) return false;
                call('console-live-snapshot',[pid,screen]);
                return fs.readFileSync(screen,'utf8').replace(/^\d+\|/gm,'').trim().endsWith(prompt);
            });
            call('console-live-snapshot',[pid,screen,'setup-keys',keys+'\r']);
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
        function type(text) {
            for (const ch of text) {
                if (ch==='\\') tap(43,220);
                else if (ch==='.') tap(52,190);
                else tap(16+'QWERTYUIOP....ASDFGHJKL.....ZXCVBNM'.indexOf(ch),ch.charCodeAt(0));
            }
            tap(28,13);
        }
        async function run(x,y,name) {
            input(x,y,0); await delay(150);
            input(0,0,1); await delay(150);
            input(10,16,1); await delay(150);
            input(0,0,0); await delay(400);
            type(name);
        }
        async function expect(count) {
            if (!deny) await until('missing PE receipt '+count,()=>fs.existsSync(receipt)&&fs.statSync(receipt).size>=6*count);
            await delay(1100);
            if (deny) assert(!fs.existsSync(receipt));
            else assert.equal(fs.readFileSync(receipt,'ascii'),'PE32\r\n'.repeat(count));
        }
        try {
            await command('C:\\>','cd windows');
            await command('C:\\WINDOWS>','win');
            const bmp = path.join(logs,'executive.bmp');
            await until('Executive not ready',()=>{
                try { call('mouse-tools/surface',[pid,desktop,bmp]); } catch { return false; }
                const b=fs.readFileSync(bmp);
                if (b.length!==54+640*(early?350:480)*4) return false;
                let white=0;
                for(let i=54;i<b.length;i+=64) if ((b.readUInt32LE(i)&0xf0f0f0)===0xf0f0f0) white++;
                return white>4000;
            });
            await delay(750);
            tap(45,88); await delay(220); tap(28,13);
            await expect(1);
            await run(early?-298:-292,early?-151:-203,'XPROOF.EXE');
            await expect(2);
            await run(-10,-16,'\\COMMAND.COM');
            await delay(1200);
            type('CHECK');
            await expect(3);
            await delay(900);
            type('EXIT'); await delay(850);
            tap(57,32,true); await delay(300); tap(46,67);
            if (early) { await delay(250); tap(28,13); }
            await delay(850); tap(31,83,true); await delay(300);
            if (early) tap(80,40);
            tap(28,13); await delay(400); tap(28,13);
            fs.unlinkSync(screen);
            await command('C:\\WINDOWS>','c:\\end.com');
            assert.equal((await task).exit,0);
            assert.match(fs.readFileSync(report,'utf8'),/^exit=0x00000000$/m);
            const status = fs.readFileSync(path.join(c,'STATUS.TXT'),'ascii').trim();
            assert.equal(status,deny?'FAILED':'PASS42');
            if (deny) assert(!fs.existsSync(receipt));
            else fs.copyFileSync(receipt,path.join(logs,'HOST.OK'));
            console.log('PASS',Version,deny?'DOSONLY':status);
        } finally {
            if (!done) stop.abort();
            await task.catch(()=>{});
        }
    });
});
