import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { withConsole } from '../observation/console.mjs';
import { withSurface, matchesSurface } from '../observation/surface.mjs';
import { windowRecords, withWindowInput } from '../observation/window-input.mjs';
import { configure95 } from './win95-sound.mjs';

const blue=0xa8, white=0xfcfcfc, gray=0xc0c4c8;

const strokes=new Map(Object.entries({
    enter:[28,131073], down:[80,131076],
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

async function begin({pid,kit,done,untilFrame}) {
    await withConsole(async io=>{
        let continued=false;
        const prompt=async expected=>{
            const stop=performance.now()+30000;
            while(!done() && performance.now()<stop) {
                const text=await io.screen(pid,{optional:true,viewport:true});
                if(text.toUpperCase().endsWith(expected))return text;
                await delay(100);
            }
            throw Error('Missing DOS prompt '+expected);
        };
        const dos=await prompt('C:\\>');
        if(!/MS-DOS Version 6\.22/i.test(dos))throw Error('Win95 Setup expected MS-DOS 6.22');
        await io.send(pid,kit.slice(0,2)+'\rcd '+kit.slice(2)+'\r');
        await prompt(kit.toUpperCase()+'>');
        await io.send(pid,'setup /is\r');
        console.log('Win95 SETUP /IS',new Date().toISOString());
        await untilFrame('Welcome',async frame=>{
            if(!continued) {
                const text=await io.screen(pid,{optional:true,viewport:true});
                if(text.toUpperCase().endsWith('TO CONTINUE, PRESS ENTER. TO QUIT SETUP, PRESS ESC.')) {
                    await io.send(pid,'\r');
                    continued=true;
                }
            }
            return matchesSurface(frame,640,480,p=>p(85,102)===blue && p(150,340)===white &&
                p(337,339)===0 && p(414,350)===gray);
        });
    });
}

async function setup({until,keys,click,type,kit}) {
    await keys('enter');
    await until('License',p=>p(25,63)===blue && p(51,180)===white && p(402,397)===white && p(494,407)===gray);
    await click(452,402);
    // The RTM upgrade wizard detects the installed W31 qualification.
    // Explicitly choose another directory and confirm a clean installation.
    const next=async(label,match)=>{
        await until(label,p=>p(28,51)===blue && p(416,427)===0 && match(p));
        await keys('enter');
    };
    await next('Setup wizard',p=>p(35,376)===0x54a8a8 && p(226,225)===0 && p(228,223)===0);
    await until('Select directory',p=>p(246,178)===0 && p(246,211)===white);
    await click(246,211);
    await next('Other directory',p=>p(244,211)===0 && p(246,178)===white);
    await until('Change directory',p=>p(246,253)===blue && p(486,246)===white);
    await type('C:\\WINDOWS');
    await next('New path',p=>p(246,253)===white && p(313,248)===0 && p(308,246)===0);
    await until('Confirm new installation',p=>p(160,136)===blue && p(149,219)===0xa80054 && p(220,323)===0);
    await keys('enter');
    await next('Typical installation',p=>p(278,178)===0 && p(278,226)===white && p(278,344)===white);
    await next('User information',p=>p(547,211)===white && p(551,266)===white && p(309,273)===0x84888c);
    await until('Product identification',p=>p(340,209)===0 && p(425,210)===white && p(444,271)===gray);
    const serial=fs.readFileSync(path.join(kit,'SERIAL.NO'),'ascii').match(/\d{3}-\d{7}/)[0];
    await type(serial.replace('-',''));
    await keys('enter');
    const hardware=p=>p(276,201)===blue && p(227,252)===white && p(555,262)===white;
    let accepted;
    await until('Product response',p=>(accepted=hardware(p)) ||
        (p(181,160)===blue && p(285,301)===0 && p(125,324)===white));
    if(!accepted) {
        await click(339,304); // The original RTM dialog offers Ignore for this media's serial.
        await until('Hardware detection',hardware);
    }
    await keys('enter');
    await next('Online components',p=>p(86,215)===white && p(86,285)===white && p(86,356)===white && p(32,194)===0);
    await next('Recommended components',p=>p(246,307)===0 && p(246,339)===white);
    await next('Copy files',p=>p(36,89)===0x54a8a8 && p(225,269)===0 && p(226,271)===0 && p(226,268)===0);
    await until('Finish Setup',p=>p(31,58)===blue && p(37,93)===0x54a8a8 && p(227,301)===0 && p(416,412)===0,600000);
    await keys('enter');
    await until('Restart',p=>p(150,188)===blue && p(149,226)===0xfcfc00 && p(271,275)===0);
    await keys('enter');
}

// After the synchronized reboot, let Setup finish the desktop
// using its default time zone and no printer before installing devices.
async function desktopSetup({until,keys,click}) {
    await until('Time zone',p=>p(312,120)===blue && p(552,171)===blue &&
        p(342,345)===blue && p(207,325)===gray && p(395,421)===0,360000);
    await keys('enter');
    await until('Add Printer',p=>p(250,93)===blue && p(118,122)===0x54a8a8 &&
        p(368,382)===0 && p(504,365)===white);
    await click(486,377);
    await until('First desktop',p=>p(117,73)===blue && p(504,74)===blue &&
        p(432,238)===0 && p(530,351)===gray && p(54,463)===0);
    await click(482,243);
    await until('Welcome closed',p=>p(117,73)===0x54a8a8 && p(432,238)===0x54a8a8 &&
        p(530,351)===0x54a8a8 && p(54,463)===0);
}

export async function setup95(context) {
    const {pid,desktop,tools,phase,done}=context;
    const camera=path.join(tools,'mouse-tools/surface.exe');
    await withWindowInput(tools,pid,desktop,submit=>
        withSurface(camera,pid,desktop,async shot=>{
            async function untilFrame(label,match,timeout=90000) {
                const stop=performance.now()+timeout;
                while(!done() && performance.now()<stop) {
                    const frame=await shot();
                    if(await match(frame)) {
                        console.log('Win95',label,new Date().toISOString());
                        return;
                    }
                    await delay(timeout>90000?1000:200);
                }
                throw Error('Win95 did not reach '+label);
            }
            const until=(label,match,timeout)=>untilFrame(label,frame=>matchesSurface(frame,640,480,match),timeout);
            const ui={...context,shot,...actions(submit),untilFrame,until};
            if(phase===1) {
                await begin(ui);
                await setup(ui);
            } else {
                await desktopSetup(ui);
                await configure95(ui);
            }
        }));
}
