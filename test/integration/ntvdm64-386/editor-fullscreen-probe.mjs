import { surfaceHash } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { withConsole } from '../observation/console.mjs';
import { processCommandRowsForImage, stageProcessRows } from '../observation/pinned-test-process.mjs';

const enter=131073, escape=196609, ctrl=196612, alt=196613;
const consoleKeys=new Map([[enter,13],[escape,27],[196611,16],[ctrl,17],[alt,18]]);

export async function verifyEditorFullscreen({ capture, frontend, prefix,
    binary, win3, send, readFrame, singleRound }) {
    const seed=/seedB/;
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
    }
    async function captureFailure(base) {
        const image=await capture('fullscreen',true);
        if(image?.length)console.error('Fullscreen surface',surfaceHash(image));
        await withConsole(async io=>{
            const text=await io.screen(frontend,{optional:true});
            if(text) console.error('Fullscreen Console tail',text.slice(-200));
        });
        const names=stageProcessRows(binary).filter(row=>path.dirname(row.image).toLowerCase()===binary.toLowerCase())
            .map(row=>row.image);
        const rows=[...new Set(names)].flatMap(processCommandRowsForImage);
        console.error(base,'processes',rows.map(row=>({Name:path.basename(row.image),ProcessId:row.pid,
            ParentProcessId:row.parent,CommandLine:row.commandLine})));
    }
    async function frame(kind,suffix,pattern,timeout=10000,stable=false) {
        const base=prefix+'-'+suffix, until=performance.now()+timeout;
        let previous, status, cai=false, pause=16;
        do {
            const next=performance.now()+pause;
            const {status:result,text}=await readFrame();
            status=result;
            if(result===0) {
                if(text.startsWith(kind)&&(!pattern||pattern.test(text)) && (!stable || text===previous)) return text;
                previous=text;
            } else if(stable) previous=undefined;
            if(result===71 && kind==='text' && !cai) {
                // The Window can vanish before the new Console reader is ready.
                // Wait for EDIT's actual text projection before requesting Window.
                if (!win3) await withConsole(async io=>{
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
            await delay(Math.max(1,next-performance.now()));
            pause=Math.min(50,pause*2);
        } while(performance.now()<until);
        // Summarize only the final in-memory response. The Console and
        // surface can already have disappeared while changing readers.
        if(previous) console.error(base, {menu:menu.test(previous),
            help:/Removes currently loaded file from memory/i.test(previous),
            tracking:tracking.test(previous), ready:documentReady.test(previous),
            document:seed.test(previous), title:previous.split(/\r?\n/).slice(0,4)});
        try { await captureFailure(base); }
        catch(error) { console.error('Fullscreen diagnostics unavailable',error); }
        const last=previous?.split(/\r?\n/).filter(row=>row.trim()).slice(-2).join(' ').slice(-200);
        assert.fail('Expected '+kind+' frame at '+suffix+' status '+status+' cai='+cai+' last '+(last??'no frame'));
    }
    const menu=/Save As|New File/i;
    const tracking=/Enter=Display Menu/i, documentReady=/Press ALT to activate menus/i;
    const reader=/Enter=Display Menu|Press ALT to activate menus/i;
    // The seed can remain visible behind the menu. Require the document and
    // its input prompt in the same frame before clicking or switching modes.
    const loaded=/^(?=[\s\S]*seedB)[\s\S]*Press ALT to activate menus/i;
    async function document(round,entering) {
        const stop=performance.now()+10000, stable=entering&&win3;
        let text=await frame('text',(entering?'full':'dismiss')+round,stable?seed:reader,10000,stable);
        if(tracking.test(text))await tap(1,escape);
        if(tracking.test(text)||!documentReady.test(text)||!seed.test(text))
            text=await frame('text',(entering?'document':'resumed')+round,win3?documentReady:loaded,
                win3&&!entering?10000:stop-performance.now(),stable);
        assert.match(text,seed);
    }
    await frame('graphics','initial');
    for(const round of singleRound ? [singleRound] : [1,2]) {
        await chord();
        await document(round,true);
        const deadline=performance.now()+5000;
        if(win3) {
            await send('--mouse',-4096,-4096,0,0,40,4,0,0,0,0,1,0);
            const open=/^(?![\s\S]*Press ALT to activate menus)(?=[\s\S]*\bNew\b)[\s\S]*Save As/i;
            // Keep the button down until the visible menu has stopped repainting.
            try {await frame('text','press'+round,open,deadline-performance.now(),true);}
            finally {await send('--mouse',0,0,0,0);}
        } else await send('--mouse',-4096,-4096,0,100,40,4,0,100,0,0,1,100,0,0,0,0);
        // EDIT paints the labels before it accepts the mouse release. The New
        // item's help replaces "Enter=Display Menu" when selection is ready.
        // The help line and menu body can repaint in separate frames.
        const ready=win3?/^(?=[\s\S]*Removes currently loaded file from memory)[\s\S]*(?:Save As|New File)/i:menu;
        const text=await frame('text','menu'+round,ready,win3?deadline-performance.now():5000);
        assert.match(text,menu,'Mouse click did not open fullscreen editor File menu: '+text);
        await send('--key',1,escape,1,0,1,escape,0,0);
        await document(round,false);
        await chord();
        await frame('graphics','window'+round);
    }
}
