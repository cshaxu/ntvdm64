import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { repo, runOwned } from '../../support/fixture-process.mjs';
import { execFileSync } from '../../support/integration-process.mjs';
import { withObserverController } from '../observation/test-input-event.mjs';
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

export async function observeWin3({observer,frontendPid,getDesktop,done,phase,logs,action,exercise}) {
    const bin = path.dirname(observer);
    const name = leaf => path.join(logs,leaf);
    const consoleTool = path.join(repo, 'assets/test/host/console-live-snapshot.exe');
    const text = name(phase+'.txt.screen');
    const surface = name(phase+'.frame.bmp');
    let pid;
    async function until(label,condition,limit=30000) {
        const stop = performance.now()+limit;
        for(let wait=40;!done() && performance.now()<stop;wait=Math.min(wait*2,limit>60000?560:150)) {
            if(await condition()) return;
            await sleep(wait);
        }
        throw Error('Guest did not reach '+label);
    }
    function consoleOp(...args) {
        execFileSync(consoleTool,[pid,text,...args],{timeout:5000});
        return fs.readFileSync(text,'utf8').replace(/^\d+\|/gm,'').trim();
    }
    const send = value=>consoleOp('setup-keys',value);
    const command = async (condition,command)=>{
        await until(String(condition),()=>typeof condition==='string'
            ? consoleOp().endsWith(condition) : condition.test(consoleOp()));
        send(command+'\r');
    };
    await until('DOS 6.22 prompt',async ()=>{
        if(!pid || pid==='0') pid=await frontendPid();
        if(pid==='0') return false;
        const screen=consoleOp('viewport');
        if(!screen.endsWith('C:\\>')) return false;
        assert.match(screen,/MS-DOS Version 6\.22/i);
        return true;
    });
    const desktop=getDesktop();
    const camera=path.join(bin,'mouse-tools','surface.exe');
    await withWindowInput(bin,pid,desktop,name(phase+'-events'),(submit,readFrame)=>
        withObserverController(camera,[pid,desktop,surface,'--batch'],async capture=>{
            const input=windowRecords(submit);
            async function selectWindow(matches) {
                const tools = path.join(bin, 'mouse-tools');
                for (const down of [1, 0]) {
                    const record = name('select-' + down + '.txt');
                    const capture = {};
                    const key = await runOwned(path.join(tools, 'probe.exe'), [pid, desktop,
                        path.join(tools, 'mouse-hook.dll'), '--console-key', 23, 73, down, 3, record].map(String),
                        { capture, timeout: 10000 });
                    assert.equal(key.exit, 0, capture.stdout + capture.stderr);
                }
                const frame = name('windowed-prompt.txt');
                await until('windowed DOS screen', async () => await readFrame(frame) === 0 &&
                    matches(fs.readFileSync(frame, 'latin1')));
            }
            async function shot() {
                await capture('S','done');
                if(!fs.existsSync(surface)) return Buffer.alloc(0);
                const pixels=fs.readFileSync(surface);
                fs.unlinkSync(surface);
                return pixels;
            }
            try {
                await action({until,send,command,screen:consoleOp,shot,input,selectWindow,...keyboard(input)});
                if(exercise) await exercise(pid,input,async label=>{
                    const pixels=await shot();
                    assert(pixels.length,label);
                    return pixels;
                },readFrame);
            } catch(error) {
                if(!done()) {
                    try { fs.writeFileSync(name('failure.bmp'),await shot()); consoleOp('viewport'); } catch {}
                }
                throw error;
            }
        }));
    return pid;
}
