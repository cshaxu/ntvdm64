import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {buildFixture, hashFile, repo, writeJson} from '../../support/fixture-process.mjs';
import {observeEndpoint, readOperations} from '../audio-output/mci.mjs';
import {bindInstall} from '../../../tools/build/stage-dos.mjs';

export const audioDrivers=['SNDBLST2.DRV','VSBD.386','VADLIBD.386','MSADLIB.DRV','MPU401.DRV','MIDIMAP.CFG'];

// Licensed driver files reside with the other local fixtures. Keep the
// original DOS disk and its Program Manager installation untouched.
function configure31(win,source,log) {
    for(const file of audioDrivers)fs.copyFileSync(path.join(source,file),path.join(win,'SYSTEM',file));
    writeJson(log('sound-driver-inputs.json'),Object.fromEntries(
        audioDrivers.map(file=>[file,hashFile(path.join(source,file))])));
    const ini=path.join(win,'SYSTEM.INI');
    const settings=fs.readFileSync(ini,'latin1')
        .replace(/^\[386Enh\]/im,'$&\r\ndevice=vsbd.386\r\ndevice=vadlibd.386')
        .replace(/^\[drivers\]/im,'$&\r\nWave=sndblst2.drv\r\nMIDI=sndblst2.drv\r\nMIDI1=msadlib.drv\r\nMIDI2=mpu401.drv');
    fs.writeFileSync(ini,settings+'\r\n[sndblst.drv]\r\nport=220\r\nint=5\r\n\r\n[mpu401.drv]\r\nport=330\r\nint=7\r\n','latin1');
}

export async function prepareEditorAudio(dest,win,log,source) {
    if(source)configure31(win,source,log);
    else fs.writeFileSync(path.join(dest,'MIDIPORT.CMD'),'set probe port 0','ascii');
    const at=name=>path.join(dest,name);
    if(source){
        fs.copyFileSync(path.join(repo,'assets/test/AUDIO.MID'),at('AUDIO.MID'));
        for(const image of ['PLAY31.EXE','MIDIOK.EXE'])
            fs.writeFileSync(at(image),bindInstall(dest,image),{flag:'wx'});
    }else{
        const stdout=log('audio-build.txt');
        const result=await buildFixture(['x86','win31-audio',dest],{stdout});
        assert.equal(result.exit,0,'MCI fixtures did not build');
        const cache=/^NTVDM_PROFILE_BIN=(.+)\r?$/m.exec(fs.readFileSync(stdout,'utf8'))?.[1].trim();
        assert(cache,'Missing guest audio fixture output');
        for(const name of ['AUDIO.MID','MIDIOK.EXE'])fs.copyFileSync(path.join(cache,name),at(name));
    }
    fs.copyFileSync(path.join(repo,'test/integration/win95-sound/TADA.WAV'),at('AUDIO.WAV'));
    writeJson(log('mci-inputs.json'),Object.fromEntries(
        ['AUDIO.WAV','AUDIO.MID','MIDIOK.EXE'].map(name=>[name,hashFile(at(name))])));
    return (source ? ['midi','wav'] : ['wav','midi']).map(kind=>{
        const prefix=kind==='wav'?'':'M', evidence=log(kind);
        fs.mkdirSync(evidence);
        return {kind,evidence,port:!source&&kind==='midi'?0:-1,marker:path.join(dest,prefix+'SNDACT.BIN'),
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
        const operations=readOperations(test);
        writeJson(path.join(test.evidence,'operations.json'),operations);
        if(test.failure)throw test.failure;
    }catch(error){failed.push(test.kind+': '+error.message);}
    assert(!failed.length,'Guest MCI failure: '+failed.join('; '));
}
