import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {hashFile,repo,writeJson} from '../../support/fixture-process.mjs';

export async function install({command,screen,send,shot,tap,taps,input,type,until,shutdown},chinese=false) {
    send('cd kit\r');
    await command('C:\\KIT>','setup');
    await command(/Welcome to Setup/,'');
    await command(/Express Setup/,'c',false);
    // SETUP can propose an existing Windows installation. Never upgrade it.
    let target;
    await until('Setup destination',()=>{
        const text=screen();
        return /ENTER=Continue/.test(text) && (target=/^[ \t]*([a-z]:\\[^\r\n]+)$/im.exec(text));
    });
    const old=target[1].trim();
    if (old.toUpperCase()==='C:\\WINDOWS') send('\r');
    else {
        send('\b'.repeat(old.length)+'c:\\windows');
        await command(/^[ \t]*C:\\WINDOWS\s*$/im,'');
    }
    await until('Video 7 and PS/2',()=>{
        const text=screen();
        return /Video 7 512K, 640x480 256 colors\s+Mouse:\s+Microsoft, or IBM PS\/2[\s\S]*No Changes:/.test(text)
            && (!chinese || /Language:\s+Simplified Chinese/.test(text));
    });
    send('\r');

    // Identify the 640x480 Setup dialog by its top-left frame, title and body.
    const dialog = (name,x,y,check=()=>true,ms) => until(name,async()=>{
        const b=await shot(name);
        if (b.length!==54+640*480*4) return false;
        const rgb=(a,d)=>b.readUInt32LE(54+4*(640*d+a))&0xffffff;
        return rgb(x,y)===0 && rgb(x+35,y+11)===0xa4c8f0 && rgb(x+35,y+34)===0xffffff && check(rgb);
    },ms);
    const enter=()=>tap(28,13);
    await dialog('name',133,chinese?61:74,undefined,90000);
    await type('TEST');
    await dialog('confirm',79,99);
    await enter();
    // Install all components, no printer and no search for third-party applications.
    const boxes=(color)=>rgb=>[246,292,322].every(y=>rgb(134,y)===color);
    await dialog('options',35,59,boxes(0));
    await taps([57,32],[15,9],[57,32],[15,9],[57,32]);
    await dialog('options-cleared',35,59,boxes(0xffffff));
    await enter();
    // A cold directory mount rebuilds the FAT. Let SETUP configure a normal
    // paging file instead of binding a permanent swap file to physical sectors.
    await dialog('virtual-memory',119,64);
    await taps([15,9],[28,13]);
    await dialog('change',119,64,rgb=>rgb(206,296)===0 && rgb(407,400)===0xa4c8f0);
    if (chinese) { // No Alt+T accelerator in this edition. Back-tab from Size.
        await input('--key',42,16,1,1,15,9,1,1,15,9,0,1,42,16,0,0);
    } else await tap(20,84,true);
    await dialog('type',119,64,rgb=>rgb(211,300)===0xa4c8f0);
    await tap(80,40);
    await dialog('choices',119,64,rgb=>rgb(216,322)===0xa4c8f0);
    await tap(80,40);
    await enter();
    await dialog('temporary',chinese?157:135,172);
    await enter();
    if (chinese) {
        // Accept the new boot configuration inside the disposable DOS tree.
        await dialog('config',55,86,undefined,160000);
        await enter();
        await dialog('configured',115,132);
        await enter();
        // Program Manager has the same top-left pixels. Require the Skip
        // button and Setup backdrop before sending its mnemonic.
        await dialog('tutorial',73,90,rgb=>rgb(414,179)===0 && rgb(50,100)===0x0000cb);
        await tap(31,83,true);
        await dialog('return-to-dos',103,57);
        await tap(15,9);
        await dialog('dos-selected',103,57,rgb=>rgb(365,280)===0);
        await enter();
    } else {
        // Save suggested changes separately. Keep the original boot environment.
        await dialog('config',92,98,undefined,160000);
        await taps([80,40],[80,40]);
        await dialog('save-later',92,98,rgb=>rgb(138,256)===0);
        await enter();
        await dialog('autoexec',140,106,rgb=>rgb(298,192)===0);
        await enter();
        await dialog('configsys',140,106,rgb=>rgb(298,192)===0xffffff);
        await enter();
        await dialog('tutorial',103,101);
        await tap(31,83,true);
        await dialog('return-to-dos',129,86);
        await enter();
    }
    await shutdown('C:\\WINDOWS>');
}

export function finish({c,logs},files) {
    const kit=path.join(c,'KIT'), win=path.join(c,'WINDOWS'), system=path.join(win,'SYSTEM');
    for (const n of ['MOUSE.DRV','INSIGNIA.386','MLTITASK.386']) {
        files[n]=hashFile(path.join(system,n));
        assert.equal(files[n],hashFile(path.join(repo,'assets/release',n)),n);
    }
    const ini=fs.readFileSync(path.join(win,'SYSTEM.INI'),'latin1');
    assert.match(ini,/^mouse\.drv=mouse\.drv\s*$/im);
    const enh=/^\[386Enh\]\s*([^\[]+)/im.exec(ini)[1];
    for (const name of ['INSIGNIA','MLTITASK'])
        assert.equal(enh.match(new RegExp('^device='+name+'\\.386\\s*$','gim'))?.length,1);
    assert.doesNotMatch(ini,/sftcon|krnlexec|^paging=off|\\kit\\/im);
    assert.doesNotMatch(enh,/^PermSwap|^Paging\s*=\s*(?:off|false|0)/im);
    assert(!fs.existsSync(path.join(c,'386SPART.PAR')));
    assert.match(enh,/^PagingFile=C:\\WINDOWS\\WIN386\.SWP\s*$/im);
    assert.match(enh,/^MaxPagingFileSize=[1-9]\d*\s*$/im);
    fs.rmSync(kit,{recursive:true});
    assert(!fs.readdirSync(c,{recursive:true}).some(n=>/sftcon\.sys|krnlexec\.sys/i.test(n)));
    writeJson(path.join(logs,'checks.json'),{files,swap:'temporary'});
}
