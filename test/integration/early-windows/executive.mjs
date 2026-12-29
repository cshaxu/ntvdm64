import assert from 'node:assert/strict';
import fs from 'node:fs';
import { gzipSync } from 'node:zlib';
import { setTimeout as delay } from 'node:timers/promises';

// Executive highlights the selection in reverse video. Match six bits per row
// at the glyph baseline, independent of the column reached after scrolling.
const letters={P:[63,56,56,56,56],X:[12,22,51,51,51],Y:[30,12,12,12,12],Q:[51,51,51,51,30,6,3]};
function matchLetter(early,pixel,x,y,letter) {
    return letters[letter].every((mask,row)=>{
        for(let i=0;i<6;i++)
            if ((pixel(x+i,y+(early?5:4)+row)===0xf0f0f0)!==!!(mask&(32>>i))) return false;
        return true;
    });
}
// XPROOF and YPROOF have matching PIFs. Also require the X of .EXE.
function glyph(early,pixel,x,y,letter) {
    return matchLetter(early,pixel,x,y,letter) &&
        (letter!=='X' && letter!=='Y' || matchLetter(early,pixel,x+64,y,'X'));
}
function selected(early,pixel,letter) {
    for(let x=early?8:16;x<640;x+=112)
        for(let y=early?73:94;y<(early?290:416);y+=early?14:15)
            if (glyph(early,pixel,x,y,letter)) return true;
    return false;
}

function screenReader(early,report,frame,capture,until) {
    return function screen(name,match) {
        const bmp=report+name+'.bmp';
        return until('Executive screen not ready: '+bmp,async ()=>{
            fs.rmSync(frame,{force:true});
            await capture('S','done');
            if (!fs.existsSync(frame)) return false;
            const b=fs.readFileSync(frame);
            if (b.length!==54+640*(early?350:480)*4) return false;
            if (!await match((x,y)=>b.readUInt32LE(54+(640*y+x)*4)&0xf0f0f0,b)) return false;
            fs.writeFileSync(bmp+'.gz',gzipSync(b,{level:1}),{flag:'wx'});
            fs.unlinkSync(frame);
            return true;
        });
    };
}

export async function exerciseExecutive({early,report,frame,capture,input,until,start,deny,receipt,receipt64}) {
    const screen=screenReader(early,report,frame,capture,until);
    function tap(scan,vk) {
        return input('--key',[scan,vk,1,0],[scan,vk,0,0]);
    }
    // Keep each refused launch under observation until the next commit
    // (Enter or File/Run OK). Selecting an entry cannot launch it.
    let refusal;
    async function finishRefusal() {
        if (!refusal) return;
        const remaining=refusal.deadline-performance.now();
        if (remaining>0) await delay(Math.ceil(remaining));
        assert(!fs.existsSync(refusal.file));
        refusal=undefined;
    }
    async function enter() {
        await finishRefusal();
        if (early) return tap(28,13);
        // Executive 2.03 needs a real key stroke. Sink acceptance alone
        // does not acknowledge guest processing of the make event.
        await input('--key',[28,13,1,0]);
        await delay(80);
        await input('--key',[28,13,0,0]);
    }
    async function select(scan,letter,name) {
        const vk=letter.charCodeAt(0);
        // The sink can acknowledge make and break within one guest poll.
        // Release the key only after Executive shows the requested entry.
        await input('--key',[scan,vk,1,0]);
        try { await screen(name,pixel=>selected(early,pixel,letter)); }
        finally { await input('--key',[scan,vk,0,0]); }
    }
    const mouseGuard=350;
    let mouseReady;
    async function runSelected() {
        // NTVDM discards mouse records for 110 * (2 + 1) ms on a
        // graphics transition. The first repainted frame can precede that
        // deadline. DOSONLY already observes the transition before reading.
        // The stable-list check already covers part of this interval.
        const remaining=mouseReady-performance.now();
        if (!deny && remaining>0) await delay(Math.ceil(remaining));
        await input('--mouse',[early?-298:6,early?-151:-409,0,150],[0,0,1,150],[10,16,1,150],[0,0,0,0]);
        await screen('.run',pixel=>glyph(early,pixel,early?103:115,early?81:112,'X'));
        // Confirm File/Run with the mouse, as opposed to the first keyboard launch.
        await finishRefusal();
        await input('--mouse',[early?138:145,early?74:129,0,0],[0,0,1,120],[0,0,0,0]);
    }
    async function expect(count,name,letter='X') {
        const [file,proof]=letter==='X' ? [receipt,'PE32\r\n'] : [receipt64,'PE32+\r\n'];
        // Observe the return during the refusal interval, without shortening it.
        const refusalMs=1100;
        const deadline=performance.now()+refusalMs;
        if (!deny) {
            await until('missing PE receipt '+file,()=>fs.existsSync(file)&&fs.statSync(file).size>=proof.length*count,40);
            assert.equal(fs.readFileSync(file,'ascii'),proof.repeat(count));
        }
        // The PE writes before COMMAND returns. Wait for Executive to finish refreshing its list.
        // File/Run may clear the selection on 1.01. Only the right caption strip is invariant.
        let previous, unchangedSince, selectedTarget=false;
        // Start preparing the File/Run gesture once mouse input is live.
        // Keep the full refusal deadline before committing the next launch.
        if (deny) await delay(count===1 && letter==='X' ? mouseGuard : refusalMs/2);
        await screen(name,(pixel,b)=>{
            const current=header(b).equals(executive);
            // The title can reappear before the directory finishes repainting.
            const list=b.subarray(54+640*96*4,54+640*280*4);
            // A host receipt may precede the return to the foreground DOS task.
            // Require a complete repaint across multiple input polls on 2.03.
            const stable=current && previous?.equals(list);
            if (!stable) unchangedSince=performance.now();
            mouseReady=unchangedSince+mouseGuard;
            previous=current ? list : undefined;
            selectedTarget=selected(early,pixel,letter);
            return stable && (early || deny || performance.now()-unchangedSince>=180);
        });
        if (deny) {
            assert(!fs.existsSync(file));
            refusal={deadline,file};
        }
        return selectedTarget;
    }
    // Row 12 distinguishes active Executive from Run in both modes. The left side can change on 2.03.
    const header = b => b.subarray(54+(640*12+320)*4,54+(640*12+560)*4);
    let executive;
    async function openExecutive() {
        let restored=false, initial;
        await screen('',async (pixel,b)=>{
            let white=0;
            for(let i=54;i<b.length;i+=64) if ((b.readUInt32LE(i)&0xf0f0f0)===0xf0f0f0) white++;
            // 2.03 starts with Executive minimized. Wait for its disk icon, not the cyan backdrop.
            if (!early && !restored && pixel(10,426)===0xf0f0f0 &&
                pixel(10,428)===0 && pixel(20,440)===0x50f0f0) {
                restored=true;
                // The disk icon can appear before the initial pointer has settled.
                await input('--mouse',[-640,480,0,180],[22,-33,0,180],[0,0,1,0],[0,0,0,0],[0,0,1,0],[0,0,0,0]);
            }
            if (white<=4000 || !selected(early,pixel,'P')) return false;
            // The minimized icon can expand across several repaints.
            // Establish the reference only after the title and list agree.
            if (!early) {
                const visible=b.subarray(54,54+640*280*4);
                const stable=initial?.equals(visible);
                initial=visible;
                if (!stable) return false;
            }
            executive=Buffer.from(header(b));
            return true;
        });
    }
    await openExecutive();
    const readyMs=Date.now()-start;
    await select(45,'X','.keyboard');
    await enter();
    // 1.01 can return to PATCH after DOSONLY refusal. Never confirm an empty Run field.
    if (!await expect(1,'.returned')) await select(45,'X','.reselect');
    await runSelected();
    await expect(2,'.after-run');
    await select(21,'Y','.native64');
    await enter();
    await expect(1,'.after-native64','Y');
    await select(16,'Q','.selected');
    await enter();
    return readyMs;
}
