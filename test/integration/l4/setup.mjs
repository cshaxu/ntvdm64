import { matchesSurface } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { audioDrivers, configure31 } from '../ntvdm64-386/editor-audio.mjs';
import { prepareWin3Media } from '../boot-media/verify-media.mjs';

const enter=[28,13], tab=[15,9], space=[57,32], down=[80,40];
const omit=[space,tab,space,tab,space];

// Describe each transition by the guest state that accepts its input.
function panels({until,shot,taps,tap,type,input}) {
    return async (name,match,keys,timeout)=>{
        await until(name,async()=>{
            return matchesSurface(await shot(name), 640, 480, match);
        },timeout);
        if(typeof keys==='string') return type(keys);
        if(typeof keys==='function') return keys(input);
        if(keys.length===1) return tap(...keys[0]);
        await taps(...keys);
    };
}

async function classic(ui) {
    const panel=panels(ui);
    const signature=(x,y,w,h,count)=>pixel=>{
        let sum=0;
        for(let i=x;i<x+w;i++) for(let j=y;j<y+h;j++) if(!(pixel(i,j)&255)) sum++;
        return sum===count;
    };
    const boxes=checked=>pixel=>signature(200,205,271,20,969)(pixel) &&
        [190,214,238].every(y=>((pixel(187,y)&255)===0)===checked);
    await panel('options',boxes(true),omit,90000);
    await panel('custom',boxes(false),[enter]);
    await panel('configuration',p=>signature(115,130,312,26,1791)(p)&&!(p(138,210)&255),[down,down]);
    await panel('later',p=>!(p(138,250)&255)&&(p(138,210)&255),[enter]);
    await panel('backup',signature(150,130,300,40,2228),[[32,68,true]]);
    await panel('finish',signature(155,130,190,19,576),[tab]);
    await ui.tap(...space);
    await ui.command('C:\\WINDOWS>','type progman.ini');
    await ui.until('groups',async ()=>/type progman\.ini[\s\S]*C:\\WINDOWS>$/i.test(await ui.screen()));
}

async function enhanced(ui,zh) {
    const panel=panels(ui);
    const dialog=(label,x,y,keys=[enter],extra=()=>true,limit)=>panel(label,
        p=>p(x,y)===0&&p(x+35,y+11)===0xa4c8f0&&p(x+35,y+34)===0xffffff&&extra(p), keys,limit);
    await dialog('identity',133,zh?61:74,'TEST',undefined,90000);
    await dialog('confirm',79,99);
    const boxes=color=>p=>[246,292,322].every(y=>p(134,y)===color);
    await dialog('options',35,59,omit,boxes(0));
    await dialog('custom',35,59,[enter],boxes(0xffffff));
    await dialog('memory',119,64,[tab,enter]);
    const change=zh ? input=>input('--key',42,16,1,1,15,9,1,1,15,9,0,1,42,16,0,0) : [[20,84,true]];
    await dialog('change',119,64,change,p=>!p(206,296)&&p(407,400)===0xa4c8f0);
    await dialog('paging',119,64,[down],p=>p(211,300)===0xa4c8f0);
    await dialog('choices',119,64,[down,enter],p=>p(216,322)===0xa4c8f0);
    await dialog('temporary',zh?157:135,172);
    const skip=[[31,83,true]];
    if(zh) {
        await dialog('configure',55,86,[enter],undefined,160000);
        await dialog('configured',115,132);
        await dialog('tutorial',73,90,skip,p=>!p(414,179)&&p(50,100)===0xcb);
        await dialog('exit',103,57,[tab]);
        await dialog('dos',103,57,[enter],p=>!p(365,280));
    } else {
        await dialog('configure',92,98,[down,down],undefined,160000);
        await dialog('save',92,98,[enter],p=>!p(138,256));
        await dialog('autoexec',140,106,[enter],p=>!p(298,192));
        await dialog('config',140,106,[enter],p=>p(298,192)===0xffffff);
        await dialog('tutorial',103,101,skip);
        await dialog('dos',129,86);
    }
}

async function setup(ui,version,kit) {
    const zh=version==='32';
    await ui.send('cd '+kit+'\r');
    await ui.command('C:\\>',kit.slice(0,2));
    await ui.command(kit.toUpperCase()+'>','setup');
    await ui.command(/Welcome to Setup[\s\S]*ENTER=Continue/i,'');
    if(version==='30'){
        await ui.command(/Setup is ready to install Windows[\s\S]*C:\\WINDOWS[\s\S]*ENTER=Continue/i,'');
        await ui.command(/Video Seven VGA with 512K[\s\S]*Microsoft, or IBM PS\/2[\s\S]*No Changes:[\s\S]*ENTER=Continue/,'');
        await classic(ui);
    } else {
        await ui.until('custom setup',async ()=>/Express Setup/i.test(await ui.screen()));
        await ui.send('c');
        let target;
        await ui.until('folder',async ()=>{
            const text=await ui.screen();
            target=/^[ \t]*([A-Z]:\\[^\r\n]+)$/im.exec(text)?.[1]?.trim();
            return target && text.includes('ENTER=Continue');
        });
        if(target.toUpperCase()!=='C:\\WINDOWS'){
            await ui.send('\b'.repeat(target.length)+'c:\\windows');
            await ui.until('corrected destination',async ()=>/^[ \t]*C:\\WINDOWS\s*$/im.test(await ui.screen()));
        }
        await ui.send('\r');
        await ui.until('devices',async ()=>{
            const page=await ui.screen();
            return /Video 7 512K, 640x480 256 colors\s+Mouse:\s+Microsoft, or IBM PS\/2[\s\S]*No Changes:/.test(page)
                && (!zh||/Language:\s+Simplified Chinese/.test(page));
        });
        await ui.send('\r');
        await enhanced(ui,zh);
    }
    await ui.command('C:\\WINDOWS>','c:\\end.com');
}

export const drivers=['MOUSE.DRV','INSIGNIA.386','MLTITASK.386'];
export function checkDrivers(win,addon) {
    const [,instance,multitask]=drivers.map(file=>{
        const digest=hashFile(addon(file));
        assert.equal(hashFile(path.join(win,'SYSTEM',file)),digest,file);
        return digest;
    });
    return {instance,multitask};
}

export async function install({c,logs,boot,version,addon,dos}) {
    const kernel=['IO.SYS','MSDOS.SYS','COMMAND.COM'];
    for(const leaf of kernel) fs.copyFileSync(path.join(dos,leaf),path.join(c,leaf));
    fs.mkdirSync(path.join(c,'TEMP'));
    const kit=prepareWin3Media(version,c);
    fs.writeFileSync(path.join(c,'CONFIG.SYS'),['SWITCHES=/W /F','DEVICE=C:\\HIMEM.SYS /MACHINE:1',
        'FILES=40','BUFFERS=10','LASTDRIVE=Z',''].join('\r\n'));
    fs.writeFileSync(path.join(c,'AUTOEXEC.BAT'),['@echo off','set TEMP=C:\\TEMP','path C:\\;C:\\WINDOWS',
        'ver','prompt $p$g',''].join('\r\n'));
    fs.copyFileSync(path.join(repo,'assets/test/dos/END.COM'),path.join(c,'END.COM'));
    const win=path.join(c,'WINDOWS');
    assert(!fs.existsSync(win));
    if(version!=='32') kernel.push('CONFIG.SYS','AUTOEXEC.BAT');
    const baseline=kernel.map(file=>hashFile(path.join(c,file)));
    const begin=performance.now();
    await boot(ui=>setup(ui,version,kit));
    const returned=performance.now();
    if(process.env.NTVDM_TRACE_ENTRY) console.log('Win'+version,'setup session ms',Math.round(returned-begin));
    assert.deepEqual(kernel.map(file=>hashFile(path.join(c,file))),baseline);
    checkDrivers(win,addon);
    const ini=fs.readFileSync(path.join(win,'SYSTEM.INI'),'latin1');
    const section=/^\[386Enh\][^\n]*\n([^\[]*)/im.exec(ini)[1];
    assert.match(ini,/^mouse\.drv=mouse\.drv\s*$/im);
    assert.doesNotMatch(ini,/\0|^paging=off/im);
    assert(!ini.toUpperCase().includes(kit.toUpperCase()));
    assert.doesNotMatch(section,/^paging\s*=\s*(?:off|no|0|false)\s*$/im);
    for(const driver of drivers.slice(1))
        assert.equal(section.split(/\r?\n/).filter(x=>x.trim().toUpperCase()==='DEVICE='+driver).length,1);
    const groups=version==='32'?['CMAINGRP','CACCESOR','CGAMESGR','CSTARTUP']:['MAIN','ACCESSOR','GAMES'];
    if(version==='31') groups.push('STARTUP');
    for(const leaf of ['WIN.COM',...groups.map(g=>g+'.GRP')]) assert(fs.statSync(path.join(win,leaf)).size);
    if(version==='30'){
        const config=fs.readFileSync(path.join(win,'PROGMAN.INI'),'latin1');
        for(const group of groups) assert(config.includes('C:\\WINDOWS\\'+group+'.GRP'));
    } else {
        assert.doesNotMatch(section,/^PermSwap/im);
        assert.match(section,/^PagingFile=C:\\WINDOWS\\WIN386\.SWP\s*$/im);
        assert.match(section,/^MaxPagingFileSize=[1-9]\d*\s*$/im);
        assert(!fs.existsSync(path.join(c,'386SPART.PAR')));
    }
    const images=['KRNL286.EXE','KRNL386.EXE','WIN386.EXE'];
    if(version==='30') images.push('KERNEL.EXE','DOSX.EXE');
    if(version==='32') images.push('SIMHEI.TTF','SIMSUN.TTF');
    // The 3.1 SZDD headers carry the missing extension byte. Restore the
    // independent reference images and optional drivers in one invocation.
    if(version==='31') {
        const drivers=audioDrivers.filter(name=>name!=='MIDIMAP.CFG');
        const packed=[...images,...drivers].map(name=>path.join(kit,name.slice(0,-1)+'_'));
        execFileSync('expand.exe',['-r',...packed,logs]);
        const audio=path.join(win,'SYSTEM');
        for(const name of drivers) fs.renameSync(path.join(logs,name),path.join(audio,name));
        fs.copyFileSync(path.join(repo,'assets/setups/MIDIMAP.CFG'),path.join(audio,'MIDIMAP.CFG'));
        configure31(win);
        const vga = path.join(c,'VGAMINI.DRV');
        assert.equal(hashFile(vga), '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A');
        fs.renameSync(vga,path.join(audio,'VGAMINI.DRV'));
        const variant = (input, output, ...fields) =>
            execFileSync(addon('INI.EXE'), [path.join(win,input),path.join(win,output),'set',...fields]);
        variant('SYSTEM.INI','MINI.INI','boot','display.drv','VGAMINI.DRV');
        variant('WIN.INI','RUNTEST.INI','windows','run','C:\\WINDOWS\\PATCH.EXE');
    }
    for(const image of images) {
        const original=path.join(version==='32'?kit:logs,image);
        if(version==='30') execFileSync('expand.exe',[path.join(kit,image),original]);
        assert.equal(hashFile(path.join(win,'SYSTEM',image)),hashFile(original),image);
    }
    if(process.env.NTVDM_TRACE_ENTRY) console.log('Win'+version,'post setup ms',Math.round(performance.now()-returned));
}
