import { captureSurface, surfaceHash } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { processCommandRowsForImage, stageProcessRows } from '../observation/pinned-test-process.mjs';

const enter=131073, escape=196609, ctrl=196612, alt=196613;
const consoleKeys=new Map([[enter,13],[escape,27],[196611,16],[ctrl,17],[alt,18]]);

export async function verifyEditorFullscreen({ probeRoot, frontend, desktop, prefix, blockingEditor,
    threadSnapshot, windowedDos, binary, seed, win3, send, readFrame, singleRound }) {
    const probe=path.join(probeRoot,'probe.exe'), hook=path.join(probeRoot,'mouse-hook.dll');
    let step=0;
    const invoke=async(file,args,log,overwrite=false)=>
        (await runOwned(file,args.map(String),{stdout:log,timeout:10000,overwrite})).exit;
    async function key(scan,value,down,mods,console=false) {
        // Alt+Enter can replace the window between any two records. Reuse
        // the controller but resolve the destination afresh for each one.
        if(send && !console) {
            try { return await send('--key',scan,value,down,mods); }
            catch(error) {
                if(error.code!=='NO_WINDOW')throw error;
                console=true;
                value=consoleKeys.get(value)??value;
            }
        }
        const output=prefix+'-key-'+(++step)+'.txt';
        const args=[frontend,desktop,hook,console?'--console-key':'--key',scan,value,down,mods,output];
        let exit=await invoke(probe,args,output+'.stdout');
        if (exit===71 && !console) {
            args[3]='--console-key';
            args[5]=consoleKeys.get(value)??value;
            exit=await invoke(probe,args,output+'.console.stdout');
        }
        assert.equal(exit,0,'Private editor key delivery failed: '+output);
    }
    async function chord() {
        await key(56,alt,1,2);
        await key(28,enter,1,2);
        await key(28,enter,0,2);
        await key(56,alt,0,0);
    }
    async function tap(scan,value) {
        await key(scan,value,1,0);
        await key(scan,value,0,0);
        if(!win3 || !seed)await delay(100);
    }
    async function control(scan,value) {
        await key(29,ctrl,1,1);
        await key(scan,value,1,1);
        await key(scan,value,0,1);
        await key(29,ctrl,0,0);
    }
    async function click(x,y) {
        // The frontend acknowledges injection before the DOS mouse polls the button.
        if(send)return send('--mouse',-4096,-4096,0,40,x,y,0,40,0,0,1,55,0,0,0,0);
        const output=prefix+'-mouse-'+(++step)+'.txt', pause=100;
        assert.equal(await invoke(probe,[frontend,desktop,hook,'--mouse',
            -4096,-4096,0,pause,x,y,0,pause,0,0,1,pause,0,0,0,win3?0:pause,output],
            output+'.stdout'),0,output);
    }
    async function captureFailure(base) {
        const camera=path.join(probeRoot,'surface.exe');
        if(fs.existsSync(camera)) {
            const frame=await captureSurface(camera,frontend,desktop);
            if(frame.length)console.error('Fullscreen surface',surfaceHash(frame));
        }
        const snapshot=path.join(repo,'assets/test/host/console-live-snapshot.exe');
        if(fs.existsSync(snapshot))await invoke(snapshot,[frontend,base+'-console.txt'],base+'-console-live-snapshot.exe.stdout');
        const names=stageProcessRows(binary).filter(row=>path.dirname(row.image).toLowerCase()===binary.toLowerCase())
            .map(row=>row.image);
        const rows=[...new Set(names)].flatMap(processCommandRowsForImage);
        writeJson(base+'-processes.json',rows.map(row=>({Name:path.basename(row.image),ProcessId:row.pid,
            ParentProcessId:row.parent,CommandLine:row.commandLine})));
        if(threadSnapshot) for(const row of rows.filter(row=>path.basename(row.image).toLowerCase()==='ntvdm.exe'))
            await invoke(threadSnapshot,[row.pid],base+'-worker-'+row.pid+'.txt');
    }
    async function frame(kind,suffix,pattern,timeout=10000) {
        const base=prefix+'-'+suffix, until=performance.now()+timeout;
        let cai=false, last='no frame', pause=16;
        do {
            const {status:result,text}=await readFrame();
            if(result===0) {
                last=text.split(/\r?\n/).filter(row=>row.trim()).slice(-2).join(' ').slice(-200);
                if(text.startsWith(kind)&&(!pattern||pattern.test(text))) return text;
            }
            if(result===71 && kind==='text' && !cai) {
                await key(23,73,1,3,true);
                await key(23,73,0,0,true);
                cai=true;
            }
            await delay(pause);
            pause=Math.min(50,pause*2);
        } while(performance.now()<until);
        await captureFailure(base);
        assert.fail('Expected '+kind+' frame at '+suffix+' last '+last);
    }
    await frame('graphics','initial');
    const menu=/Save As|New File/i;
    if(blockingEditor) {
        const dos=blockingEditor==='Dos';
        if(!dos) await tap(28,enter);
        if(dos && windowedDos) await chord();
        await frame('text','blocking-editor',dos?/seedB/i:/seedA/i);
        await tap(1,escape);
        for(let index=0;index<3;index++) await tap(...(dos?[48,66]:[30,65]));
        await click(40,4);
        assert.match(await frame('text','blocking-menu'),menu,'Blocking editor File menu did not open');
        if(dos) {
            await tap(31,83);
            await click(40,4);
            await tap(45,88);
            if(windowedDos) {
                await frame('text','dos-prompt-return',/PATCH>/i);
                await chord();
            }
        } else {
            await tap(1,escape);
            await control(31,83);
            await control(16,81);
        }
        await frame('graphics','blocking-return');
        return;
    }
    for(const round of singleRound ? [singleRound] : [1,2]) {
        await chord();
        const initial=await frame('text','full'+round,seed);
        if(win3 && seed) {
            // Alt+Enter can leave EDIT tracking the menu bar. Start the click in the document.
            if(/Enter=Display Menu/i.test(initial)) await tap(1,escape);
            if(!/Press ALT to activate menus/i.test(initial))
                await frame('text','document'+round,/Press ALT to activate menus/i);
        }
        const deadline=performance.now()+5000;
        if(win3 && send && seed) {
            await send('--mouse',-4096,-4096,0,0,40,4,0,0,0,0,1,0);
            const open=/^(?![\s\S]*Press ALT to activate menus)(?=[\s\S]*\bNew\b)[\s\S]*Save As/i;
            try {await frame('text','press'+round,open,deadline-performance.now());}
            finally {await send('--mouse',0,0,0,0);}
        } else await click(40,4);
        // EDIT paints the labels before it accepts the mouse release. The New
        // item's help replaces "Enter=Display Menu" when selection is ready.
        // The help line and menu body can repaint in separate frames.
        const ready=win3?/^(?=[\s\S]*Removes currently loaded file from memory)[\s\S]*(?:Save As|New File)/i:menu;
        const text=await frame('text','menu'+round,ready,win3 && send && seed?deadline-performance.now():5000);
        assert.match(text,menu,'Mouse click did not open fullscreen editor File menu: '+text);
        if(send)await send('--key',1,escape,1,0,1,escape,0,0);
        else{
            await key(1,escape,1,0);
            await key(1,escape,0,0);
        }
        if(win3 && seed) {
            // The seed remains visible behind the open menu. Do not switch
            // modes until Escape has returned control to the document.
            const resumed=await frame('text','dismiss'+round,/Enter=Display Menu|Press ALT to activate menus/i);
            if(/Enter=Display Menu/i.test(resumed)) await tap(1,escape);
            const document=/Press ALT to activate menus/i.test(resumed) ? resumed :
                await frame('text','resumed'+round,/Press ALT to activate menus/i);
            assert.match(document,seed);
        } else if(seed)await frame('text','resumed'+round,seed);
        await chord();
        await frame('graphics','window'+round);
    }
}
