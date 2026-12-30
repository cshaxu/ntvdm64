import { captureSurface, surfaceHash } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { withConsole } from '../observation/console.mjs';
import { runOwned } from '../../support/fixture-process.mjs';
import { processCommandRowsForImage, stageProcessRows } from '../observation/pinned-test-process.mjs';

const enter=131073, escape=196609, ctrl=196612, alt=196613;
const consoleKeys=new Map([[enter,13],[escape,27],[196611,16],[ctrl,17],[alt,18]]);

export async function verifyEditorFullscreen({ probeRoot, frontend, desktop, prefix, blockingEditor,
    threadSnapshot, windowedDos, binary, seed, win3, send, readFrame, singleRound }) {
    const invoke=async(file,args,log,overwrite=false)=>
        (await runOwned(file,args.map(String),{stdout:log,timeout:10000,overwrite})).exit;
    async function key(scan,value,down,mods,console=false) {
        // Alt+Enter can replace the window between any two records. Reuse
        // the controller but resolve the destination afresh for each one.
        if(!console) {
            try { return await send('--key',scan,value,down,mods); }
            catch(error) {
                if(error.code!=='NO_WINDOW')throw error;
                value=consoleKeys.get(value)??value;
            }
        }
        return send('--console-key',scan,value,down,mods);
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
        const pause=win3?40:100;
        return send('--mouse',-4096,-4096,0,pause,x,y,0,pause,0,0,1,win3?55:100,0,0,0,win3?0:100);
    }
    async function captureFailure(base) {
        const camera=path.join(probeRoot,'surface.exe');
        if(fs.existsSync(camera)) {
            const frame=await captureSurface(camera,frontend,desktop);
            if(frame.length)console.error('Fullscreen surface',surfaceHash(frame));
        }
        await withConsole(async io=>{
            const text=await io.screen(frontend,{optional:true});
            if(text) console.error('Fullscreen Console tail',text.slice(-200));
        });
        const names=stageProcessRows(binary).filter(row=>path.dirname(row.image).toLowerCase()===binary.toLowerCase())
            .map(row=>row.image);
        const rows=[...new Set(names)].flatMap(processCommandRowsForImage);
        console.error(base,'processes',rows.map(row=>({Name:path.basename(row.image),ProcessId:row.pid,
            ParentProcessId:row.parent,CommandLine:row.commandLine})));
        if(threadSnapshot) for(const row of rows.filter(row=>path.basename(row.image).toLowerCase()==='ntvdm.exe'))
            await invoke(threadSnapshot,[row.pid],base+'-worker-'+row.pid+'.txt');
    }
    async function frame(kind,suffix,pattern,timeout=10000,stable=false) {
        const base=prefix+'-'+suffix, until=performance.now()+timeout;
        let previous, cai=false, last='no frame', pause=16;
        do {
            const {status:result,text}=await readFrame();
            if(result===0) {
                last=text.split(/\r?\n/).filter(row=>row.trim()).slice(-2).join(' ').slice(-200);
                if(text.startsWith(kind)&&(!pattern||pattern.test(text)) && (!stable || text===previous)) return text;
                previous=text;
            }
            if(result===71 && kind==='text' && !cai) {
                // The Window can vanish before the new Console reader is ready.
                // Wait for EDIT's actual text projection before requesting Window.
                if (!win3 && seed && !blockingEditor) await withConsole(async io=>{
                    while (performance.now()<until) {
                        const screen=await io.screen(frontend,{optional:true});
                        if(seed.test(screen) || /Enter=Display Menu|Save As|Press ALT to activate menus/i.test(screen))return;
                        await delay(pause);
                    }
                    assert.fail('No EDIT Console projection before CAI at '+suffix);
                });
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
        // Alt+Enter can leave EDIT tracking its menu bar. Dismiss that state
        // before checking the document, even when the menu obscures the seed.
        const stop=performance.now()+10000;
        const initial=await frame('text','full'+round,win3 ? seed : seed && new RegExp('Enter=Display Menu|'+seed.source,seed.flags));
        const tracking=/Enter=Display Menu/i.test(initial);
        if (tracking) await tap(1,escape);
        if (seed && (tracking || (win3 && !/Press ALT to activate menus/i.test(initial)))) {
            const text=await frame('text','document'+round,win3?/Press ALT to activate menus/i:seed,stop-performance.now());
            assert.match(text,seed);
        } else if(seed) assert.match(initial,seed);
        const deadline=performance.now()+5000;
        if(win3 && seed) {
            await send('--mouse',-4096,-4096,0,0,40,4,0,0,0,0,1,0);
            const open=/^(?![\s\S]*Press ALT to activate menus)(?=[\s\S]*\bNew\b)[\s\S]*Save As/i;
            // Keep the button down until the visible menu has stopped repainting.
            try {await frame('text','press'+round,open,deadline-performance.now(),true);}
            finally {await send('--mouse',0,0,0,0);}
        } else await click(40,4);
        // EDIT paints the labels before it accepts the mouse release. The New
        // item's help replaces "Enter=Display Menu" when selection is ready.
        // The help line and menu body can repaint in separate frames.
        const ready=win3?/^(?=[\s\S]*Removes currently loaded file from memory)[\s\S]*(?:Save As|New File)/i:menu;
        const text=await frame('text','menu'+round,ready,win3 && seed?deadline-performance.now():5000);
        assert.match(text,menu,'Mouse click did not open fullscreen editor File menu: '+text);
        await send('--key',1,escape,1,0,1,escape,0,0);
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
