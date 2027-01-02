import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { withConsole } from '../observation/console.mjs';
import { withSurface, matchesSurface } from '../observation/surface.mjs';
import { windowRecords, withWindowInput } from '../observation/window-input.mjs';

const strokes=new Map(Object.entries({
    enter:[28,131073], down:[80,131076], up:[72,131075],left:[75,131077],right:[77,131078],esc:[1,196609],tab:[15,196610],space:[57,32],back:[14,131074],del:[83,131084],'-':[12,45],
    '.':[52,46], '\\':[43,92], ' ':[57,32], ':':[39,59], ',':[51,44]
}));
for(const [start,row] of [[2,'1234567890'],[16,'QWERTYUIOP'],[30,'ASDFGHJKL'],[44,'ZXCVBNM']])
    Array.from(row,(ch,i)=>strokes.set(ch,[start+i,ch.charCodeAt(0)]));

function actions(submit) {
    const input=windowRecords(submit);
    const keys=async(...sequence)=>{
        for(const name of sequence) {
            const [scan,key]=strokes.get(name) ?? strokes.get(name.toUpperCase());
            const flags=name===':'?4:0;
            const press=[scan,key,1,flags,scan,key,0,flags];
            if(flags)await input('--key',42,196611,1,flags,...press,42,196611,0,0);
            else await input('--key',...press);
        }
    };
    const click=(x,y,twice=false)=>{
        const tap=[0,0,1,50,0,0,0,0];
        return input('--mouse',-4096,-4096,0,0,x,y,0,0,...tap,...(twice?tap:[]));
    };
    return {click,keys,type:text=>keys(...text)};
}

async function begin({screen,send,done,kit,version}) {
    const prompt=async expected=>{
        const stop=performance.now()+30000;
        while(!done() && performance.now()<stop) {
            const text=await screen();
            if(text.toUpperCase().endsWith(expected))return text;
            await delay(100);
        }
        throw Error('Missing DOS prompt '+expected);
    };
    const dos=await prompt('C:\\>');
    if(!/MS-DOS Version 6\.22/i.test(dos))throw Error('Windows Setup expected MS-DOS 6.22');
    await send(kit.slice(0,2)+'\rcd '+kit.slice(2)+'\r');
    await prompt(kit.toUpperCase()+'>');
    await send('setup /is\r');
    console.log('Win'+version+' SETUP /IS',new Date().toISOString());
}

export async function setupUI(context,action) {
    const {pid,desktop,tools,phase,done}=context;
    const camera=path.join(tools,'mouse-tools/surface.exe');
    let result;
    await withWindowInput(tools,pid,desktop,submit=>
        withSurface(camera,pid,desktop,async shot=>{
            async function untilFrame(label,match,timeout=90000) {
                const stop=timeout===null ? Infinity : performance.now()+timeout;
                while(!done() && performance.now()<stop) {
                    const frame=await shot();
                    if(await match(frame)) {
                        console.log('Win'+context.version,label,new Date().toISOString());
                        return;
                    }
                    await delay(timeout===null || timeout>90000 ? 1000 : 200);
                }
                throw Error('Win'+context.version+' did not reach '+label);
            }
            const until=(label,match,timeout)=>untilFrame(label,frame=>matchesSurface(frame,640,480,match),timeout);
            const ui={...context,shot,...actions(submit),untilFrame,until};

            return withConsole(async io=>{
                ui.screen=()=>io.screen(pid,{optional:true,viewport:true});
                ui.send=text=>io.send(pid,text);
                ui.begin=()=>begin(ui);
                result=await action(ui);
            });
        }));
    return result;
}
