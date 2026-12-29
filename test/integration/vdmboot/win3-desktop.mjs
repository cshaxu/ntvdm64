import { profileBatch } from '../multitask/verify-win31-profile-witness.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';
import { prepareMiniVga, verifyPixels } from '../verify-win31-patinvert.mjs';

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
        const desktop = fs.readFileSync(path.join(repo,'assets/test',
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
        '\r\necho RETURNED>C:\\RETURN.TXT\r\n'+(context ? profileBatch(at('WINDOWS'),addon) : '')+'C:\\END.COM\r\n',{flag:'wx'});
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
        if (editor && version==='30') return;
        await until('Program Manager',async()=>{
            const rgb=await frame('desktop');
            return mini ? rgb(68,48)===0 && rgb(150,57)===0x0000a8
                        : rgb(64,48)===0 && rgb(150,57)===0xa4c8f0;
        },60000);
        if (editor) {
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
            await type('\\'+name,false);
            // ExitWindows can remove the window before Enter-up.
            // The OK button acts on release, so the complete click is delivered.
            if (version==='30') await click(232,188);
            else if (version==='31') await click(423,144);
            else await click(465,152);
        };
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
