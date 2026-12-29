import { withWindowInput } from '../observation/window-input.mjs';
import { withObserverController } from '../observation/test-input-event.mjs';
import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { repo } from '../../support/fixture-process.mjs';
import { runtimePackageUsers } from '../observation/runtime-package.mjs';
import { prepareMiniVga, verifyPixels } from '../verify-win31-patinvert.mjs';

export async function observeWin3({phase,logs,observer,stage,getDesktop,action,done,exercise}) {
    const tools = path.dirname(observer), file = path.join(logs,phase+'.screen');
    const call = (exe, args) => execFileSync(path.join(tools,exe+'.exe'),args,{timeout:5000});
    let pid,desktop;
    async function until(label, ready,ms=30000) {
        const deadline = Date.now()+ms;
        let interval = 80;
        // Fast dialog transitions need a single sample. During long SETUP
        // file copies, back off instead of spawning a bitmap reader at 5 Hz.
        while (!done() && Date.now()<deadline) {
            if (await ready()) return;
            await delay(Math.min(interval, Math.max(0,deadline-Date.now())));
            interval = Math.min(interval*2, ms > 60000 ? 720 : 180);
        }
        throw Error(label);
    }
    function screen(...options) {
        call('console-live-snapshot',[pid,file,...options]);
        return fs.readFileSync(file,'utf8').replace(/^\d+\|/gm,'').trim();
    }
    function send(keys) { call('console-live-snapshot',[pid,file,'setup-keys',keys]); }
    function dialogue(...steps) {
        const log=file+'.dialog';
        execFileSync(path.join(tools,'console-live-snapshot.exe'),
            [pid,log,'setup-dialog',...steps.flat()],{timeout:30000*steps.length});
        const receipts=[...fs.readFileSync(log,'latin1').matchAll(/^step=(\d+) ms=(\d+) marker=/gm)];
        assert.equal(receipts.length,steps.length);
        for(const [i,row] of receipts.entries())
            assert(Number(row[2])-(i?Number(receipts[i-1][2]):0)<30000,steps[i][0]);
    }
    async function command(prompt,keys,enter=true) {
        await until(prompt,()=>{
            const text=screen();
            return typeof prompt==='string'?text.endsWith(prompt):prompt.test(text);
        });
        send(keys+(enter?'\r':''));
    }
    const frame=path.join(logs,phase+'-capture.bmp');
    let capture, submit, samples=0;
    async function shot(name) {
        const bmp=path.join(logs,name+'.bmp');
        assert.equal(path.dirname(bmp),logs);
        fs.rmSync(frame,{force:true});
        await capture('S','done');
        samples++;
        if(!fs.existsSync(frame))return Buffer.alloc(0);
        fs.renameSync(frame,bmp);
        return fs.readFileSync(bmp);
    }
    async function input(kind,...args) {
        assert.equal(args.length%4,0);
        // A probe command carries up to 16 edges. Split between complete keystrokes.
        const records=Array.from({length:args.length/4},(_,i)=>args.slice(i*4,i*4+4));
        for(let i=0;i<records.length;i+=16)await submit(kind,...records.slice(i,i+16));
    }
    function stroke(scan,vk,mod=0) { return [scan,vk,1,mod,scan,vk,0,mod]; }
    const taps = (...keys)=>input('--key',...keys.flatMap(([scan,vk])=>stroke(scan,vk)));
    function tap(scan,vk,alt=false) {
        if (alt) return input('--key',56,18,1,2,...stroke(scan,vk,2),56,18,0,0);
        return input('--key',...stroke(scan,vk));
    }
    function type(text,enter=true) {
        const keys=[];
        for (const ch of text) {
            const scan=ch==='\\'?43:ch==='.'?52:16+'QWERTYUIOP....ASDFGHJKL.....ZXCVBNM'.indexOf(ch);
            keys.push(...stroke(scan,ch==='\\'?220:ch==='.'?190:ch.charCodeAt(0)));
        }
        if (enter) keys.push(...stroke(28,13));
        return input('--key',...keys);
    }
    const shutdown = prompt=>command(prompt,'c:\\end.com');
    try {
        let prompt;
        await until('DOS prompt',()=>{
            desktop=getDesktop();
            pid ??= runtimePackageUsers(observer,stage).split(/\r?\n/).find(l=>/\\ntcon.exe$/i.test(l))?.split('\t')[0];
            return pid && (prompt=screen('viewport')).endsWith('C:\\>');
        });
        // The first instruction consumes this verified prompt, with no second snapshot.
        assert.match(prompt,/MS-DOS Version 6\.22/i);
        console.log(phase,pid,desktop,stage);
        const totals=await withWindowInput(tools,pid,desktop,path.join(logs,phase+'-input'),sendInput=>
            withObserverController(path.join(tools,'mouse-tools/surface.exe'),[pid,desktop,frame,'--batch'],async take=>{
                capture=take;
                submit=sendInput;
                await action({command,dialogue,screen,send,shot,tap,taps,input,type,until,shutdown,desktop,pid,call});
                if(exercise)await exercise(pid,input);
            }));
        console.log('Win3 observers',phase,{samples,...totals});
        return pid;
    } catch(error) {
        if (!done() && pid) {
            try { call('console-live-snapshot',[pid,file+'.failure','viewport']); } catch {}
            try { call('mouse-tools/surface',[pid,desktop,path.join(logs,phase+'-failure.bmp')]); } catch {}
        }
        throw error;
    }
}

export default async function ({ c, logs, boot, mode, version, editor, addon }) {
    const mini=mode==='s-vga';
    if(mini){
        assert.equal(version,'31');
        prepareMiniVga(path.join(c,'WINDOWS'),logs,addon('INI.EXE'));
        mode='s';
    }
    assert(['s','3'].includes(mode) || (version === '30' && mode === 'r'));
    const at = name => path.join(c,name);
    const swap = at('WINDOWS/WIN386.SWP');
    let swapBytes = 0;
    if (editor) assert(!fs.existsSync(editor.ready));
    if (editor && version!=='31') {
        // The editor controller embeds the same W31C startup/ExitWindows contract.
        fs.copyFileSync(editor.image,at('CHECK.EXE'),fs.constants.COPYFILE_EXCL);
    } else {
        const desktop = fs.readFileSync(path.join(repo,'build/.ninja/fixtures-x86/guest-probes/win31-matrix',
            version==='31'?'PATINV.EXE':'W31CHECK.EXE'));
        if (version === '30') desktop.writeUInt16LE(0x0300, desktop.readUInt32LE(0x3c)+0x3e);
        const fields = {BOOT_PATH:'C:\\BOOT.BIN',READY_PATH:'C:\\READY.BIN'};
        if(version==='31'){
            fields.PIXEL_PATH='C:\\PIXELS.BIN';
            fields.NEXT=editor?'C:\\WINDOWS\\VMGRID.EXE':'';
        }
        for (const [field,value] of Object.entries(fields)) {
            const offset = desktop.indexOf('@W31_'+field+'@');
            assert(offset>0);
            desktop.fill(0,offset,offset+128);
            desktop.write(value,offset,'ascii');
            if(value.endsWith('.BIN'))assert(!fs.existsSync(at(value.slice(3))));
        }
        fs.writeFileSync(at('CHECK.EXE'),desktop,{flag:'wx'});
    }
    if (mode==='3') {
        fs.copyFileSync(path.join(repo,'assets/test/VX.COM'),at('VX.COM'));
        fs.writeFileSync(at('TASK.BAT'),'@echo off\r\nC:\\VX.COM\r\nif errorlevel 1 goto fail\r\nver >C:\\BOX.TXT\r\n:fail\r\n',{flag:'wx'});
    }
    assert(!fs.existsSync(at('BOX.TXT')));
    // The visible console may still contain the prompt preceding WIN.
    // Let the original COMMAND.COM attest the return before ending the VM.
    assert(!fs.existsSync(at('RETURN.TXT')));
    const context = version==='31' && mode==='s' && !mini;
    let prelude = '';
    if (context) {
        // The callback owns its mock interrupt vectors and restores them in DOS.
        const image = path.join(repo,'assets/test/M31CTX.COM');
        fs.copyFileSync(image,at('M31CTX.COM'),fs.constants.COPYFILE_EXCL);
        assert(!fs.existsSync(at('M31CTX.TXT')));
        prelude = 'M31CTX.COM >M31CTX.TXT\r\nif not errorlevel 1 echo PASS>>M31CTX.TXT\r\n';
    }
    fs.writeFileSync(at('RUN.BAT'),'@echo off\r\n'+prelude+'cd \\windows\r\nwin /'+mode+
        '\r\necho RETURNED>C:\\RETURN.TXT\r\nC:\\END.COM\r\n',{flag:'wx'});
    await boot('desktop',async ({send,screen,shot,tap,input,type,until})=>{
        send('run.bat\r');
        await until('Windows graphics',async()=>{
            return (await shot('initial')).length>=640*350*4;
        });
        async function frame(name) {
            const b=await shot(name);
            if (b.length===54+640*480*4)
                return (x,y)=>b.readUInt32LE(54+4*(640*y+x)) & 0xffffff;
            return ()=>null;
        }
        await until('Program Manager',async()=>{
            const rgb=await frame('desktop');
            return mini ? rgb(68,48)===0 && rgb(150,57)===0x0000a8
                        : rgb(64,48)===0 && rgb(150,57)===0xa4c8f0;
        },60000);
        if (mode==='3' && version!=='30') {
            swapBytes=fs.statSync(swap).size;
            assert(swapBytes>0);
        }
        // The probe waits for sink acceptance on every edge. Wait for
        // guest paint at focus boundaries before sending the next batch.
        const click=(x,y)=>input('--mouse',-1000,-1000,0,40,x,y,0,40,0,0,1,40,0,0,0,0);
        const run=async(name)=>{
            await click(90,79);
            await until('File menu',async()=>{
                const rgb=await frame(name+'menu');
                return mini ? rgb(88,100)===0xa8 : rgb(210,109)>=0xfcfcfc;
            });
            await tap(19,82);
            await until('Run dialog',async()=>{
                const rgb=await frame(name+'dialog');
                return mini ? rgb(300,160)===0 : rgb(310,112)===0xa4c8f0;
            });
            if (name==='TASK.BAT' && version!=='31') return type('\\'+name);
            await type('\\'+name,false);
            // ExitWindows or a 3.1 DOS box can remove the window before Enter-up.
            // The OK button acts on release, so the complete click is delivered.
            if (version==='30') await click(232,188);
            else if (version==='31') await click(423,144);
            else await click(465,152);
        };
        if (mode==='3') {
            await run('TASK.BAT');
            await until('DOS box returned',async()=>{
                const rgb=await frame('task');
                return fs.existsSync(at('BOX.TXT')) && rgb(64,48)===0 && rgb(150,57)===0xa4c8f0;
            },60000);
        }
        await run('CHECK.EXE');
    });
    assert.equal(fs.readFileSync(at('RETURN.TXT'),'ascii').trim(),'RETURNED');
    if (context) {
        const receipt=fs.readFileSync(at('M31CTX.TXT'));
        fs.writeFileSync(path.join(logs,'M31CTX.TXT'),receipt,{flag:'wx'});
        assert.deepEqual(receipt.toString('ascii').trim().split(/\r?\n/), ['M31CTX:PRESERVED-ALL-32BIT-GPRS','PASS']);
    }
    assert(!fs.existsSync(swap));
    const groups=fs.readFileSync(at('WINDOWS/PROGMAN.INI'),'latin1');
    assert(!groups.includes('\0'));
    assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, version==='30'?3:4);
    function ready(name){
        const report=fs.readFileSync(name);
        assert.equal(report.length,10);
        assert.equal(report.toString('ascii',0,4),'W31C');
        const flags=report.readUInt32LE(4),hwnd=report.readUInt16LE(8);
        assert(hwnd);
        assert.equal(flags & 0x30, mode==='3'?0x20:mode==='s'?0x10:0);
        return {flags,hwnd};
    }
    const result=ready(editor?.ready ?? at('READY.BIN'));
    if(version==='31'){
        if(editor)assert.deepEqual(ready(at('READY.BIN')),result);
        verifyPixels(at('PIXELS.BIN'),logs,mini?'standard-mini-vga':mode==='3'?'enhanced-installed':'standard-installed',result.flags);
    }
    if(mode==='3') assert.match(fs.readFileSync(at('BOX.TXT'),'ascii'),/MS-DOS Version 6\.22/i);
    fs.writeFileSync(path.join(logs,'result.json'),JSON.stringify({version,mode:mini?'s-vga':mode,swapBytes,...result}));
}
