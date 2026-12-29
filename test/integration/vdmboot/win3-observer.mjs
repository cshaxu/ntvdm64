import { withWindowInput, windowRecords } from '../observation/window-input.mjs';
import { withObserverController } from '../observation/test-input-event.mjs';
import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runtimePackageUsers } from '../observation/runtime-package.mjs';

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
    let capture, input, samples=0;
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
        if (typeof action === 'string') {
            assert(!exercise);
            send(action);
            return pid;
        }
        const totals=await withWindowInput(tools,pid,desktop,path.join(logs,phase+'-input'),(sendInput,readFrame)=>
            withObserverController(path.join(tools,'mouse-tools/surface.exe'),[pid,desktop,frame,'--batch'],async take=>{
                capture=take;
                input=windowRecords(sendInput);
                await action({command,dialogue,screen,send,shot,tap,taps,input,type,until,shutdown,desktop,pid,call});
                if(exercise)await exercise(pid,input,async name=>{
                    assert((await shot(name)).length,'Missing editor frame '+name);
                    return path.join(logs,name+'.bmp');
                },readFrame);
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
