// Exercise the actual Executive and its own COMMAND under directory boot.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, runtimePackageUsers, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, DosRoot, WindowsRoot, Kit, Version, RunRoot, Deny, Separate, Adapter } =
    fixtureOptions(['PackageRoot','Observer','DosRoot','Version','RunRoot','Adapter'], ['Deny','Kit','WindowsRoot','Separate']);
assert(Boolean(WindowsRoot) !== Boolean(Kit));
assert(['101','203'].includes(Version));
const early = Version === '101', deny = Deny === '1';
const separate = Separate === '1';
if (separate) assert(early && Kit);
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
        for (const file of ['VDMBOOT.COM','VDMFAT.DLL']) {
            const output = path.join(cwd,file);
            fs.copyFileSync(path.join(release,file),output);
            console.log(file,hashFile(output));
        }
        fs.writeFileSync(path.join(c,'CONFIG.SYS'),'FILES=16\r\nBUFFERS=8\r\n');
        fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),'@echo off\r\nprompt $p$g\r\necho on\r\n');
        fs.writeFileSync(path.join(c,'END.COM'),Buffer.from('b40dcd21b80753bb0100b90300cd15cd19','hex'));
        const hook = path.join(win,'PEHOOK16.EXE');
        if (Kit) {
            const source = early && !separate ? win : path.join(c,'KIT');
            assert.equal(hashFile(path.join(Kit,'MOUSE.DRV')),hashFile(path.join(release,'MOUSE.DRV')));
            fs.cpSync(Kit,source,{recursive:true});
            assert(!fs.existsSync(path.join(source,'WIN.COM')));
            await boot('install');
            if (separate) {
                for (const name of fs.readdirSync(Kit).filter(n => /\.(exe|drv|fon|txt|doc|dat|mod)$/i.test(n)))
                    assert.equal(hashFile(path.join(win,name)),hashFile(path.join(Kit,name)),name);
                fs.rmSync(source,{recursive:true});
                assert(!fs.existsSync(source));
            } else if (!early) fs.renameSync(source,path.join(cwd,'MEDIA'));
            else assert(!fs.existsSync(path.join(win,'PATCH')));
            for (const file of ['WIN.COM','WINOLDAP.MOD','NOTEPAD.EXE','CALC.EXE','MSDOS.EXE',
                    ...['BIN','OVL'].map(ext=>(early?'WIN100.':'WIN200.')+ext)])
                assert(fs.statSync(path.join(win,file)).size>0,file);
            const settings = fs.readFileSync(path.join(win,'WIN.INI'),'latin1');
            assert.match(settings,early?/^\s*run=PEHOOK16\.EXE\s*$/im:/^\s*load=PEHOOK16\.EXE\s*$/im);
            assert.doesNotMatch(settings,/^\s*exe\s*=/im);
            assert(!fs.existsSync(path.join(win,'PEHOST.PIF')));
        } else {
            fs.cpSync(WindowsRoot,win,{recursive:true,filter:p =>
                !/^(PATCH|PEHOOK16\.EXE|PEHOST\.PIF|XPROOF\..*|CHECK\.BAT)$/i.test(path.basename(p))});
            const iniPath = path.join(win,'WIN.INI');
            const ini = fs.readFileSync(iniPath,'latin1').replace(/^([ \t]*)(run|load)=PEHOOK16.EXE/im,'$1$2=');
            const startup = early ? 'run' : 'load';
            const prepared = ini.replace(new RegExp('^([ \\t]*)'+startup+'=(?=\\r?$)','im'),'$1'+startup+'=PEHOOK16.EXE');
            assert.notEqual(prepared,ini);
            fs.writeFileSync(iniPath,prepared,'latin1');
            assert.doesNotMatch(ini,/^\s*exe\s*=/im);
            fs.copyFileSync(Adapter,hook);
        }
        assert.equal(hashFile(hook),hashFile(Adapter));
        console.log('PEHOOK16.EXE',hashFile(hook));
        fs.copyFileSync(path.join(repo,'build/private-drives/XPROOF.exe'),path.join(win,'XPROOF.EXE'));
        fs.writeFileSync(path.join(win,'CHECK.BAT'),['@echo off','XPROOF.EXE','if errorlevel 43 goto fail',
            'if not errorlevel 42 goto fail','echo PASS42>C:\\STATUS.TXT','goto end',':fail',
            'echo FAILED>C:\\STATUS.TXT',':end',''].join('\r\n'));
        if (deny) {
            const config = path.join(bin,'CONFIG.NT');
            fs.renameSync(config,path.join(cwd,'ORIG.NT'));
            fs.writeFileSync(config,Buffer.concat([fs.readFileSync(path.join(cwd,'ORIG.NT')),Buffer.from('\r\nDOSONLY\r\n')]),{flag:'wx'});
        }
        await boot('boot');
        if (Kit) await boot('cold');

        async function boot(phase) {
            const report = path.join(logs,phase+'.txt'), screen = path.join(logs,phase+'.screen');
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
            async function command(prompt, keys, enter=true) {
                await until(prompt,()=>{
                    pid ??= runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
                    if (!pid) return false;
                    call('console-live-snapshot',[pid,screen]);
                    const text=fs.readFileSync(screen,'utf8').replace(/^\d+\|/gm,'').trim();
                    return typeof prompt==='string'?text.endsWith(prompt):prompt.test(text);
                });
                call('console-live-snapshot',[pid,screen,'setup-keys',keys+(enter?'\r':'')]);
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
            async function shutdown(prompt) {
                await command(prompt,'c:\\end.com');
                assert.equal((await task).exit,0);
                assert.match(fs.readFileSync(report,'utf8'),/^exit=0x00000000$/m);
            }
            try {
                if (phase==='install') {
                    if (early) {
                        await command('C:\\>',separate?'cd kit':'cd windows');
                        let ready = 'C:\\WINDOWS>';
                        if (separate) {
                            await command('C:\\KIT>','md c:\\windows');
                            await command(/md c:\\windows\s+C:\\KIT>$/i,
                                'for %f in (exe drv fon txt doc dat mod) do copy *.%f c:\\windows');
                            ready = /WINOLDAP\.MOD\s+1 File\(s\) copied\s+C:\\KIT>$/i;
                        }
                        await command(ready,'setup /q c:\\windows system.drv keybus.drv mouse.drv egahires.drv sound.drv comm.drv hifonts.fon');
                        await shutdown(/writing the Windows startup files[\s\S]*C:\\(?:KIT|WINDOWS)>$/i);
                    } else {
                        await command('C:\\>','cd kit');
                        await command('C:\\KIT>','setup');
                        await command(/Continue Setup\s+ENTER/,'');
                        await command(/Install on a hard disk/,'h',false);
                        await command(/use a different directory/i,'');
                        await command(/WANG Professional Computer/,'\x1f');
                        await command(/Please select your display adapter/,'\x1f'.repeat(9));
                        await command(/Please select your keyboard/,'');
                        await command(/Please select your pointing device/,'');
                        await command(/No Change[\s\S]*VGA \(Video Graphics Array\)[\s\S]*US keyboard[\s\S]*Microsoft Mouse/,'');
                        await command(/Install a printer or plotter/,'c',false);
                        await command(/please select a country/i,'');
                        await command(/Finish Setup/,'f',false);
                        await shutdown(/Windows is now installed[\s\S]*C:\\WINDOWS>$/);
                    }
                    return;
                }
                await command('C:\\>','cd windows');
                if (phase==='cold') {
                    await command('C:\\WINDOWS>','type note.txt');
                    await command(/type note.txt\s+native\s+C:\\WINDOWS>$/i,'win');
                } else await command('C:\\WINDOWS>','win');
                const bmp = path.join(logs,phase+'.bmp');
                await until('Executive not ready',()=>{
                    try { call('mouse-tools/surface',[pid,desktop,bmp]); } catch { return false; }
                    const b=fs.readFileSync(bmp);
                    if (b.length!==54+640*(early?350:480)*4) return false;
                    let white=0;
                    for(let i=54;i<b.length;i+=64) if ((b.readUInt32LE(i)&0xf0f0f0)===0xf0f0f0) white++;
                    return white>4000;
                });
                await delay(750);
                if (phase==='cold') {
                    tap(45,88); await delay(220); tap(28,13);
                    await expect(4);
                    await endSession();
                    console.log('PASS cold restart',Version);
                    return;
                }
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
                await delay(850);
                if (Kit) {
                    await run(-10,-16,'NOTEPAD.EXE');
                    await delay(950);
                    type('NATIVE',false);
                    tap(33,70,true); await delay(220); tap(31,83);
                    if (early) { await delay(220); tap(28,13); }
                    await delay(600);
                    type('NOTE.TXT'); await delay(900);
                    if (early) {
                        // 1.01 closes from a double click on the system box.
                        input(-26,-32,0); await delay(180);
                        input(0,0,1); input(0,0,0); input(0,0,1); input(0,0,0);
                    } else tap(62,115,true);
                    await delay(900);
                }
                await endSession();
                if (Kit) assert.equal(fs.readFileSync(path.join(win,'NOTE.TXT'),'ascii').trim(),'native');
                const status = fs.readFileSync(path.join(c,'STATUS.TXT'),'ascii').trim();
                assert.equal(status,deny?'FAILED':'PASS42');
                if (deny) assert(!fs.existsSync(receipt));
                else fs.copyFileSync(receipt,path.join(logs,'HOST.OK'));
                console.log('PASS',Version,deny?'DOSONLY':status);
            } catch (error) {
                if (pid && !done) {
                    try { call('mouse-tools/surface',[pid,desktop,report+'.failure.bmp']); }
                    catch { /* A text-mode failure already has a console snapshot. */ }
                }
                throw error;
            } finally {
                if (!done) stop.abort();
                await task.catch(()=>{});
            }
            async function endSession() {
                tap(31,83,true); await delay(300);
                if (early) tap(80,40);
                tap(28,13); await delay(400); tap(28,13);
                // The old prompt remains behind graphics until End Session.
                await shutdown(/^(?![\s\S]*cd windows)[\s\S]*C:\\WINDOWS>$/i);
            }
        }
    });
});
