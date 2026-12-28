import { ownedDesktop } from '../../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import {runOwned} from '../../../support/fixture-process.mjs';
import {prepareEarlyMedia} from './early-media.mjs';

function dialogue(version,win) {
    const directory=['C:\\WINDOWS','\b'.repeat(10)+win.toLowerCase()+'\r'];
    const down='\x1f';
    return version==='101' ? [
        ['Setup prepares Microsoft Windows','c'],directory,
        ['To setup Microsoft Windows on a hard disk you need','c'],
        ['2: Microsoft Mouse (Bus/Serial)','2\r'],
        ['6: EGA (more than 64K) with Enhanced Color Display','6\r'],
        ['Put the Build disk','c'],['Put the Utilities disk','c'],
        ['Would you like to set up a printer','n'],
        ['Put the Desktop Applications disk','c'],['Put the Microsoft Write Program disk','c']
    ] : [
        ['Continue Setup','\r'],['Install on a hard disk','h'],directory,
        ['WANG Professional Computer',down+'\r'],
        ['Please select your display adapter',down.repeat(9)+'\r'],
        ['Please select your keyboard','\r'],['Please select your pointing device','\r'],
        ['No Change','\r'],['Install a printer or plotter','c'],
        ['please select a country','\r'],['Finish Setup','f']
    ];
}

export async function installEarlyWindows(version,stage,bin,observer,logs,win) {
    const media=prepareEarlyMedia(version,path.join(stage,'EWIN'+version));
    const snapshot=path.join(path.dirname(observer),'mouse-tools/console-snapshot.exe');
    const wrapper=path.join(bin,'L3RUN.CMD');
    const report=path.join(logs,'setup');
    const answer=report+'.input';
    fs.writeFileSync(answer,win+'\r\n\r\n');
    // SETUP.CMD calls RUN16 for Setup and SETVER. Keep the launcher beside COMMAND.COM.
    fs.writeFileSync(wrapper,[
        '@echo off','setlocal',...Object.entries(ownedDesktop).map(([key, value]) => 'set '+key+'='+value),
        'set MVDM_OBSERVER_INITIAL_GEOMETRY=80,25','set MVDM_OBSERVER_INITIAL_EXACT_BUFFER=1',
        'set TAG=install','if /i "%~nx1"=="SETVER.EXE" set TAG=setver',
        '"'+observer+'" "%~dp0run16.exe" "%CD%" "'+report+'.%TAG%" --id='+process.pid+' %* --observation-timeout-ms 90000',
        'if errorlevel 1 exit /b 70',
        'set RESULT=70',
        'for /f "usebackq tokens=1,2 delims==" %%A in ("'+report+'.%TAG%") do if "%%A"=="exit" set /a RESULT=%%B >nul',
        'exit /b %RESULT%',''
    ].join('\r\n'));
    const stop=new AbortController();
    let done=false;
    const task=runOwned(process.env.ComSpec,['/d','/c','PATCH\\SETUP.CMD'],{
        cwd:media,stdin:answer,stdout:report+'.out',stderr:report+'.err',signal:stop.signal,
        timeout:120000,env:{...process.env,RUN16:wrapper}
    });
    const settled=task.then(()=>done=true,()=>done=true);
    try {
        let pid;
        while(!done && !pid) {
            await delay(50);
            // The observer creates the receipt exclusively before publishing its PID.
            try {
                pid=fs.readFileSync(report+'.install','utf8').match(/^pid=(\d+)/m)?.[1];
            } catch (error) {
                if (error.code!=='ENOENT' && error.code!=='EBUSY') throw error;
            }
        }
        assert(pid,'Setup launcher did not start');
        const actions=report+'.actions';
        let launches=0;
        const driver=await runOwned(snapshot,[pid,actions,'setup-dialog',...dialogue(version,win).flat()],{
            stdout:report+'.driver',timeout:90000,onSpawn:()=>launches++
        });
        assert.equal(driver.exit,0);
        if(version==='203') assert.match(fs.readFileSync(actions,'latin1'),
            /No Change\s+IBM \(or 100% compatible\) VGA \(Video Graphics Array\)\s+US keyboard\s+Microsoft Mouse \(Bus or Serial\)/);
        verifyInstall(report,version,win,(await task).exit);
        fs.rmSync(media,{recursive:true});
        return launches;
    } finally {
        if(!done) stop.abort();
        await settled;
        fs.unlinkSync(wrapper);
    }
}

function verifyInstall(report,version,win,exit) {
    // Interactive 1.01 returns 1 on its final Type WIN screen. Require that exact screen.
    const early=version==='101', expected=early?1:0;
    const read=suffix=>fs.readFileSync(report+suffix,'latin1');
    assert.match(read('.install.console.txt'),early ? /Microsoft Windows is set up to operate on your computer[\s\S]*You are now in the Windows directory[\s\S]*Type WIN/i
        : /Windows is now installed and can be started by typing WIN/i);
    assert.match(read('.install'),new RegExp('^exit=0x0000000'+expected+'\\r?$','m'));
    assert.equal(exit,expected);
    assert(read('.out').includes('Installed PATCH profile is ready: '+path.join(win,'PATCH','WIN.CMD')));
    assert.match(read('.setver'),/^exit=0x00000000\r?$/m);
    assert.match(read('.setver.console.txt'),/Version table successfully updated/i);
    const kernel=early?'WIN100':'WIN200';
    for(const name of ['WIN.COM',kernel+'.BIN',kernel+'.OVL','WIN.INI','PEHOST.PIF','PATCH/WIN.CMD','PATCH/WIN.PIF','PATCH/CONFIG.NT','PATCH/AUTOEXEC.NT'])
        assert(fs.statSync(path.join(win,name)).size>0);
    const table=fs.readFileSync(path.join(win,'PATCH/SETVER.EXE'));
    assert(table.includes(Buffer.from(kernel+'.BIN\x03'+(early?'\x1e':'\x14'),'latin1')));
}
