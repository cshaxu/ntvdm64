import { withSurface } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import { withConsole } from '../observation/console.mjs';
import path from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { windowRecords, withWindowInput } from '../observation/window-input.mjs';

const stroke = (scan,key,flags=0) => [scan,key,1,flags,scan,key,0,flags];
const scans = new Map();
for (const [start,row] of [[16,'QWERTYUIOP'],[30,'ASDFGHJKL'],[44,'ZXCVBNM'],[43,'\\'],[52,'.']])
    Array.from(row,(letter,index)=>scans.set(letter,start+index));

function keyboard(input) {
    const keys = (...edges) => input('--key',...edges.flat());
    const tap = (scan,key,alt=false) => alt
        ? keys([56,18,1,2],stroke(scan,key,2),[56,18,0,0]) : keys(stroke(scan,key));
    function type(text,enter=true) {
        const letters = Array.from(text, ch=>{
            assert(scans.has(ch),ch);
            return stroke(scans.get(ch),ch==='.'?190:ch==='\\'?220:ch.charCodeAt(0));
        });
        if(enter) letters.push(stroke(28,13));
        return keys(...letters);
    }
    return {tap,type,taps:(...pairs)=>keys(...pairs.map(pair=>stroke(...pair)))};
}

export function observeWin3(context) {
    return withConsole(io => observeConsole(io, context));
}

async function observeConsole(io, {observer,frontendPid,getDesktop,done,action,exercise,trace,setup}) {
    const bin = path.dirname(observer);
    let pid;
    async function until(label,condition,limit=30000) {
        const measure = setup && process.env.NTVDM_TRACE_ENTRY;
        const name = measure && 'Win'+setup+' '+String(label).replace(/[^a-z0-9]+/ig,' ').slice(0,36);
        const sample = measure && limit>60000;
        if (sample) await trace(name+' preceding');
        const begin = performance.now(), stop = begin+limit;
        let checks=0, checking=0;
        // SETUP may spend tens of seconds copying. Interactive menus can
        // become ready on the next repaint, even after a slow app launch.
        const ceiling = setup ? (limit>60000 ? 560 : 150) : 32;
        for(let wait=setup?40:16;!done() && performance.now()<stop;wait=Math.min(wait*2,ceiling)) {
            const start = performance.now();
            const matched = await condition();
            const now = performance.now();
            checking += now-start;
            checks++;
            if(matched) {
                if(measure) console.log(name,'checks',checks,'checking ms',Math.round(checking),'wait ms',Math.round(now-begin));
                if(sample) await trace(name);
                return;
            }
            // Count the screen read inside the poll period. Always yield on a slow read.
            if (now<stop && !done()) await sleep(Math.max(1,Math.min(stop,start+wait)-now));
        }
        throw Error('Guest did not reach '+label);
    }
    const send = value=>io.send(pid,value);
    const command = async (condition, command)=>{
        await until(String(condition),async ()=>{
            const text=await io.screen(pid,{optional:true});
            if (!text) return false;
            return typeof condition==='string' ? text.endsWith(condition) : condition.test(text);
        });
        await send(command+'\r');
    };
    await until('DOS 6.22 prompt',async ()=>{
        if(!pid || pid==='0') pid=await frontendPid();
        if(pid==='0') return false;
        const screen=await io.screen(pid,{viewport:true,optional:true});
        if(!screen.endsWith('C:\\>')) return false;
        assert.match(screen,/MS-DOS Version 6\.22/i);
        return true;
    });
    const desktop=getDesktop();
    const camera=path.join(bin,'mouse-tools','surface.exe');
    await withWindowInput(bin,pid,desktop,(submit,readFrame)=>
        withSurface(camera,pid,desktop,async shot=>{
            const input=windowRecords(submit);
            let windowed = false;
            async function screen() {
                // Polls require a matching frame. A missed snapshot is not a
                // match, and no input is replayed while the window changes.
                if (!windowed) return io.screen(pid,{optional:true});
                const {status,text}=await readFrame();
                return status===0 ? text.trimEnd() : '';
            }
            async function selectWindow(matches) {
                if (!windowed) {
                    await submit('--console-key',[23,73,1,3],[23,73,0,3]);
                    windowed = true;
                }
                await until('windowed DOS screen', async () => {
                    const text=await screen();
                    return text && matches(text);
                });
            }
            await action({until,send,command,screen,shot,input,selectWindow,...keyboard(input)});
            if(exercise) await exercise(pid,input,shot,readFrame);
        }));
    return pid;
}
