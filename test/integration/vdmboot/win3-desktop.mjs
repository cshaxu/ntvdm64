import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { repo } from '../../support/fixture-process.mjs';

export default async function ({ c, logs, boot, mode, version }) {
    assert(['s','3'].includes(mode) || (version === '30' && mode === 'r'));
    const at = name => path.join(c,name);
    const swap = at('WINDOWS/WIN386.SWP');
    let swapBytes = 0;
    const desktop = fs.readFileSync(path.join(repo,'build/.ninja/fixtures-x86/guest-probes/win31-matrix/W31CHECK.EXE'));
    if (version === '30') desktop.writeUInt16LE(0x0300, desktop.readUInt32LE(0x3c)+0x3e);
    for (const field of ['BOOT','READY']) {
        const offset = desktop.indexOf('@W31_'+field+'_PATH@');
        assert(offset>0);
        desktop.fill(0,offset,offset+128);
        desktop.write('C:\\'+field+'.BIN',offset,'ascii');
        assert(!fs.existsSync(at(field+'.BIN')));
    }
    fs.writeFileSync(at('CHECK.EXE'),desktop,{flag:'wx'});
    if (mode==='3') {
        execFileSync('nasm',['-f','bin','-o',at('VX.COM'),path.join(repo,'test/integration/vdmboot/win3-box.asm')]);
        fs.writeFileSync(at('TASK.BAT'),'@echo off\r\nC:\\VX.COM\r\nif errorlevel 1 goto fail\r\nver >C:\\BOX.TXT\r\n:fail\r\n',{flag:'wx'});
    }
    assert(!fs.existsSync(at('BOX.TXT')));
    // The visible console may still contain the prompt preceding WIN.
    // Let the original COMMAND.COM attest the return before ending the VM.
    assert(!fs.existsSync(at('RETURN.TXT')));
    fs.writeFileSync(at('RUN.BAT'),'@echo off\r\ncd \\windows\r\nwin /'+mode+
        '\r\necho RETURNED>C:\\RETURN.TXT\r\nC:\\END.COM\r\n',{flag:'wx'});
    await boot('desktop',async ({command,screen,shot,tap,input,type,until})=>{
        await command('C:\\>','run.bat');
        await until('Windows graphics',()=>{
            try { return shot('initial').length>=640*350*4; } catch {return false;}
        });
        function frame(name) {
            try {
                const b=shot(name);
                if (b.length===54+640*480*4)
                    return (x,y)=>b.readUInt32LE(54+4*(640*y+x)) & 0xffffff;
            } catch { screen(); }
            return ()=>null;
        }
        await until('Program Manager',()=>{
            const rgb=frame('desktop');
            return rgb(64,48)===0 && rgb(150,57)===0xa4c8f0;
        },60000);
        if (mode==='3' && version!=='30') {
            swapBytes=fs.statSync(swap).size;
            assert(swapBytes>0);
        }
        const click=async(x,y)=>{
            input(-1000,-1000,0);
            await delay(180);
            input(x,y,0);
            await delay(180);
            input(0,0,1);
            await delay(180);
            input(0,0,0);
        };
        const run=async(name)=>{
            await click(90,79);
            await delay(350);shot(name+'menu');
            tap(19,82); await delay(380);shot(name+'dialog');
            if (name==='TASK.BAT' && version!=='31') return type('\\'+name);
            type('\\'+name,false);
            // ExitWindows or a 3.1 DOS box can remove the window before Enter-up.
            // The OK button acts on release, so the complete click is delivered.
            if (version==='30') await click(232,188);
            else if (version==='31') await click(423,144);
            else await click(465,152);
        };
        if (mode==='3') {
            await run('TASK.BAT');
            await until('DOS box returned',()=>{
                const rgb=frame('task');
                return fs.existsSync(at('BOX.TXT')) && rgb(64,48)===0 && rgb(150,57)===0xa4c8f0;
            },60000);
        }
        await run('CHECK.EXE');
    });
    assert.equal(fs.readFileSync(at('RETURN.TXT'),'ascii').trim(),'RETURNED');
    assert(!fs.existsSync(swap));
    const groups=fs.readFileSync(at('WINDOWS/PROGMAN.INI'),'latin1');
    assert(!groups.includes('\0'));
    assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, version==='30'?3:4);
    const report=fs.readFileSync(at('READY.BIN'));
    assert.equal(report.toString('ascii',0,4),'W31C');
    assert(report.readUInt16LE(8));
    const flags=report.readUInt32LE(4);
    assert.equal(flags & 0x30, mode==='3'?0x20:mode==='s'?0x10:0);
    if(mode==='3') assert.match(fs.readFileSync(at('BOX.TXT'),'ascii'),/MS-DOS Version 6\.22/i);
    fs.writeFileSync(path.join(logs,'result.json'),JSON.stringify({version,mode,flags,swapBytes,hwnd:report.readUInt16LE(8)}));
}
