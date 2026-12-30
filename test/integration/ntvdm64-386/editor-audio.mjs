import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {repo} from '../../support/fixture-process.mjs';
import {observeEndpoint, readOperations} from '../audio-output/mci.mjs';
import {bindInstall} from '../../../tools/build/stage-dos.mjs';

export const audioDrivers=['SNDBLST2.DRV','VSBD.386','VADLIBD.386','MSADLIB.DRV','MPU401.DRV','MIDIMAP.CFG'];

// Licensed driver files reside with the other local fixtures. Keep the
// original DOS disk and its Program Manager installation untouched.
function configure31(win,source) {
    for(const file of audioDrivers)fs.copyFileSync(path.join(source,file),path.join(win,'SYSTEM',file));
    const ini=path.join(win,'SYSTEM.INI');
    const settings=fs.readFileSync(ini,'latin1')
        .replace(/^\[386Enh\]/im,'$&\r\ndevice=vsbd.386\r\ndevice=vadlibd.386')
        .replace(/^\[drivers\]/im,'$&\r\nWave=sndblst2.drv\r\nMIDI=sndblst2.drv\r\nMIDI1=msadlib.drv\r\nMIDI2=mpu401.drv');
    fs.writeFileSync(ini,settings+'\r\n[sndblst.drv]\r\nport=220\r\nint=5\r\n\r\n[mpu401.drv]\r\nport=330\r\nint=7\r\n','latin1');
}

export function prepareEditorAudio(dest,win,source) {
    if(source)configure31(win,source);
    else fs.writeFileSync(path.join(dest,'MIDIPORT.CMD'),'set probe port 0','ascii');
    const at=name=>path.join(dest,name);
    fs.copyFileSync(path.join(repo,'assets/test/win16/AUDIO.MID'),at('AUDIO.MID'));
    fs.writeFileSync(at('MIDIOK.EXE'),bindInstall(dest,'MIDIOK.EXE'),{flag:'wx'});
    if(source)fs.writeFileSync(at('PLAY31.EXE'),bindInstall(dest,'PLAY31.EXE'),{flag:'wx'});
    fs.copyFileSync(path.join(repo,'test/integration/win95-sound/TADA.WAV'),at('AUDIO.WAV'));
    return (source ? ['midi','wav'] : ['wav','midi']).map(kind=>{
        const prefix=kind==='wav'?'':'M';
        return {kind,port:!source&&kind==='midi'?0:-1,marker:path.join(dest,prefix+'SNDACT.BIN'),
            ready:path.join(dest,prefix+'SNDRDY.BIN'),mci:path.join(dest,prefix+'MCI.BIN')};
    });
}

export async function observeEditorAudio(cases,observer,timeout,stage,image,signal) {
    for(const test of cases) {
        try {await observeEndpoint(observer,timeout,stage,image,test,signal);}
        catch(error){test.failure=error;}
    }
}

export function verifyEditorAudio(cases) {
    const failed=[];
    for(const test of cases)try{
        readOperations(test);
        if(test.failure)throw test.failure;
    }catch(error){failed.push(test.kind+': '+error.message);}
    assert(!failed.length,'Guest MCI failure: '+failed.join('; '));
}
