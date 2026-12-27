import { checkedPath } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import {matchesSafePowerOff} from '../ntvdm64-386/safe-power-off.mjs';

// Installed Simplified Chinese Windows 95, C:\KIT on the same private MS-DOS disk.
// Use the guest's WAVE.INF and device installer, never import another registry.
export function prepareSound(c,base,addon) {
    checkedPath(c);
    checkedPath(base);
    const win=path.join(c,'WINDOWS'), system=path.join(win,'SYSTEM');
    assert(fs.existsSync(path.join(c,'KIT/WIN95_10.CAB')));
    assert.match(fs.readFileSync(path.join(win,'INF/WAVE.INF'),'latin1'),/\[PNPB000_Device\]/i);
    assert(!fs.existsSync(path.join(system,'MSSBLST.DRV')),'Expected the original pre-sound disk');
    for(const name of ['INSIGNIA.386','MLTITASK.386','W9XLFN.386','W9XTIMER.386','W9XLFN.DLL','W9XTIMER.DLL'])
        fs.copyFileSync(addon(name),path.join(name.endsWith('.DLL')?base:system,name));
    const edit=(file,pattern,value)=>{
        const name=path.join(win,file);
        const bytes=fs.readFileSync(name,'latin1');
        assert.match(bytes,pattern);
        fs.writeFileSync(name,bytes.replace(pattern,value),'latin1');
    };
    edit('SYSTEM.INI',/^device=INSIGNIA\.386$/im,'device=W9XTIMER.386\r\ndevice=W9XLFN.386\r\ndevice=INSIGNIA.386');
    fs.appendFileSync(path.join(c,'CONFIG.SYS'),'\r\nLASTDRIVE=O\r\n');
    edit('WIN.INI',/^run=$/im,'run=control.exe');
}

export async function installSound({pid,desktop,c,call,logs,tools,ended}) {
    checkedPath(logs);
    const screen=path.join(logs,'sound.bmp'), hook=path.join(tools,'mouse-tools/mouse-hook.dll');
    const win=path.join(c,'WINDOWS'), logos=fs.readFileSync(path.join(win,'LOGOS.SYS'));
    const until=async(label,check)=>{
        const end=Date.now()+180000;
        while(!ended()&&Date.now()<end){
            await delay(500);
            fs.rmSync(screen,{force:true});
            try {call('mouse-tools/surface',[pid,desktop,screen]);} catch {continue;}
            const frame=fs.readFileSync(screen);
            const rgb=(x,y)=>frame.readUIntLE(54+4*(640*y+x),3);
            if(label==='off'?matchesSafePowerOff(logos,frame):
                frame.length===54+640*480*4&&check(rgb)) {
                fs.copyFileSync(screen,path.join(logs,label+'.bmp'));
                console.log('Sound setup',label);
                return;
            }
        }
        assert.fail('Missing Win95 hardware wizard screen: '+label);
    };
    async function click(x,y,twice=false) {
        const tap=[[0,0,1],[0,0,0]];
        for(const action of [[-4096,-4096,0],[x,y,0],...tap,...(twice?tap:[])]){
            call('mouse-tools/probe',[pid,desktop,hook,...action.map(String),path.join(logs,'input.txt')]);
            await delay(110);
        }
        await delay(500);
    }
    const blue=0x0000a8, white=0xfcfcfc, gray=0xc0c4c8;
    const wizard=p=>p(460,100)===blue;
    await until('control',p=>p(410,78)===blue||p(410,78)===0x84888c);
    // Welcome can appear above or underneath the control panel.
    await click(481,329);
    await until('panel',p=>p(410,78)===blue&&p(300,245)===white);
    await click(260,278,true); // Add New Hardware
    await until('wizard',wizard);
    await click(395,378);
    await until('detect',p=>wizard(p)&&p(258,264)===white);
    await click(258,264); // No automatic detection
    await click(395,378);
    await until('classes',p=>wizard(p)&&p(415,182)===white);
    await click(491,291);
    await click(315,231,true); // Sound, video and game controllers
    await until('devices',p=>wizard(p)&&p(185,246)===white);
    await click(142,249); // Creative Labs
    await click(338,223,true); // Creative Labs Sound Blaster
    await until('resources',p=>wizard(p)&&p(186,246)===gray&&p(472,247)===white);
    await click(476,257); // Default 388/220, DMA 1, IRQ 5
    await until('defaults',p=>wizard(p)&&p(319,283)===white);
    await click(395,378);
    await until('finish',p=>wizard(p)&&p(319,283)===gray&&p(472,247)===gray&&
        fs.existsSync(path.join(win,'SYSTEM/MSSBLST.DRV')));
    await click(395,378);
    await until('shutdown',p=>p(410,190)===blue);
    await click(280,293);
    await until('off');
    for(const [file,size] of [['MSSBLST.DRV',40464],['MSSBLST.VXD',17566]])
        assert.equal(fs.statSync(path.join(win,'SYSTEM',file)).size,size);
    assert.match(fs.readFileSync(path.join(win,'SYSTEM.DAT'),'latin1'),/mssblst\.vxd/i);
}
