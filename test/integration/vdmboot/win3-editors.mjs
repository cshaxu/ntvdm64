import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { hashFile } from '../../support/fixture-process.mjs';
import { bindInstall } from '../../../tools/build/stage-dos.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { fileMenuState, guardProgramGroups } from '../ntvdm64-386/windowed-editor-frame.mjs';
import { prepareEditorGrid } from '../ntvdm64-386/verify-win31-identity.mjs';
import win3Desktop from './win3-desktop.mjs';
import { observeWin3 } from './win3-observer.mjs';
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
    // The first editor session also checks the installed VxDs.
    const probe=n==='A'?'@C:\\VX.COM\r\n@if not errorlevel 1 ver >C:\\BOX.TXT\r\n':'';
    // 3.1 and 3.2 require a ready foreground prompt before starting EDIT.
    const batch=version==='30';
    const command='O:\\WINNT\\EDIT.'+(n==='A'?'EXE ':'COM ')+(batch?n+'.TXT':'%1');
    fs.writeFileSync(patch('E'+n+'.BAT'),(batch?probe:'')+'@echo '+command+'>'+n+'.RUN\r\n@'+command+
        '\r\n@echo CLOSED>'+n+'.END\r\n'+(batch?'@exit\r\n':''),{flag:'wx'});
    if(!batch)fs.writeFileSync(patch('R'+n+'.BAT'),probe+'@echo READY>'+n+'.RDY\r\n',{flag:'wx'});
    return '/K '+(batch?'E':'R')+n+'.BAT';
}

async function menu({buttons,dx,dy,next,capture,send}) {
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
            await send('--key',1,196609,1,0,1,196609,0,0);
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

await runEditors({...fixture,prepare,launch,prompt,startup:version==='30'?{run:'C:\\CHECK.EXE'}:{},shell:'C:\\COMMAND.COM',
    controller:dest=>bindInstall(dest,'VM'+version+'.EXE'),menu:version==='30'&&menu,
    mciAudio:version==='31',audioSource:path.join(process.env.NTVDM_TEMP,'fixtures/vdmboot/audio31'),
    mouseCount:6,timeout:720000,paintTimeout:3000});
