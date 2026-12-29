import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { hashFile } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { fileMenuState, guardProgramGroups } from '../ntvdm64-386/windowed-editor-frame.mjs';
import { prepareEditorGrid } from '../ntvdm64-386/verify-win31-identity.mjs';
import win3Desktop, { observeWin3 } from './win3-desktop.mjs';
import { editorFixture, runEditors } from '../ntvdm64-386/windowed-editors.mjs';

const fixture=editorFixture(['30','31','32']);
const {version,InstallSource,pkg,observer,task,log,out}=fixture;

function prepare({win,drivers}) {
    assert(!fs.existsSync(path.join(InstallSource,'KIT')));
    requirePrivateDesktop(observer,log('desktop-environment.txt'));
    guardProgramGroups(win);
    for(const [file,src] of drivers)assert.equal(hashFile(path.join(win,'SYSTEM',file)),hashFile(src),file);
}

function prompt(patch,n) {
    for(const ext of ['RDY','RUN','END'])assert(!fs.existsSync(patch(n+'.'+ext)));
    fs.writeFileSync(patch('R'+n+'.BAT'),'@echo READY>'+n+'.RDY\r\n',{flag:'wx'});
    return '/K R'+n+'.BAT';
}

async function menu({buttons,dx,dy,next,capture,input,frontend,desktop,hook,log}) {
    // An accepted Escape does not prove that EDIT has repainted.
    const opening=buttons===0x3005, until=performance.now()+3000;
    let heading=false;
    for(let i=0;;i++){
        const frame={x:dx,y:dy,file:await capture('file-'+next+'-'+i)};
        const state=fileMenuState(frame);
        if(opening ? state==='item' : state==='closed')break;
        // Escape can leave File selected in menu-bar navigation.
        if(!opening && state==='heading' && !heading){
            heading=true;
            await input([frontend,desktop(),hook,'--key',1,196609,1,0,1,196609,0,0,
                log('menu-bar.txt')],'menu-bar');
        }
        assert(performance.now()<until,'Missing File menu transition in '+frame.file);
        await delay(80);
    }
}

async function launch({c,dest,win,patch},play) {
    const grid=version==='31'&&await prepareEditorGrid(pkg,observer,dest,win,task);
    await win3Desktop({c,logs:out('runtime'),version,mode:'3',
        editor:{image:path.join(win,grid?'VMGRID.EXE':'VMTEST.EXE'),ready:patch('READY.BIN')},
        boot:(phase,action)=>play({observe:args=>observeWin3({...args,phase,action})})});
    const report=fs.readFileSync(log('observer.txt'),'latin1');
    assert.match(report,/^result=exited\r?$/m,'Guest did not exit');
    fs.copyFileSync(path.join(c,'RETURN.TXT'),out('RETURN.TXT'),fs.constants.COPYFILE_EXCL);
    assert.match(fs.readFileSync(out('RETURN.TXT'),'latin1'),/RETURNED/);
    if(grid)grid();
    const observerExit=/^exit=(\S+)/m.exec(report)?.[1];
    assert.equal(observerExit,'0x00000000');
    return {result:{observerExit}};
}

await runEditors({...fixture,prepare,launch,prompt,startup:{},shell:'C:\\COMMAND.COM',
    features:version==='30'?['WIN30','SELECT_MOUSE']:[],menu:version==='30'&&menu,
    mciAudio:version==='31',audioSource:path.join(process.env.NTVDM_TEMP,'fixtures/vdmboot/audio31'),
    mouseCount:6,timeout:720000,paintTimeout:3000});
