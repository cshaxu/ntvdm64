import { ownedDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import { setupDialog } from '../observation/console.mjs';
import { hashFile, runOwned } from '../../support/fixture-process.mjs';
import {prepareEarlyMedia} from './media.mjs';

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

// Both installed and setup scripts resolve COMMAND.COM beside the launcher.
// Observe the actual arguments they choose on our private instance.
export async function runScript(bin,observer,report,cwd,signal,{setup,answer}) {
    const wrapper=path.join(path.dirname(cwd),'L3RUN.CMD');
    const stdin=Buffer.from(answer+'\r\n');
    const options=setup?'--observation-timeout-ms 90000':'--dedicated-console --observation-timeout-ms 120000';
    // 2.03 clears the inherited environment before calling RUN16.
    // Apply the shared observer settings at that final boundary.
    const mode=setup?{MVDM_OBSERVER_INITIAL_GEOMETRY:'80,25',MVDM_OBSERVER_INITIAL_EXACT_BUFFER:'1'}:
        {MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')};
    fs.writeFileSync(wrapper,[
        '@echo off','setlocal',
        ...Object.entries({...ownedDesktop,...mode}).map(([key,value])=>'set "' + key + '=' + value + '"'),
        'set "TAG='+(setup?'.install':'')+'"',
        'if /i "%~nx1"=="SETVER.EXE" set TAG=.setver',
        '"'+observer+'" "'+path.join(bin,'run16.exe')+'" "%CD%" "'+report+'%TAG%" --id='+process.pid+' %* '+options,
        'if errorlevel 1 exit /b 70',
        'set RESULT=70',
        'for /f "usebackq tokens=1,2 delims==" %%A in ("'+report+'%TAG%") do if "%%A"=="exit" set /a RESULT=%%B >nul',
        'exit /b %RESULT%',''
    ].join('\r\n'),{flag:'wx'});
    try {
        return await runOwned(process.env.ComSpec,['/d','/c',setup?'PATCH\\SETUP.CMD':'PATCH\\WIN.CMD'],{
            cwd,stdin,signal,timeout:setup?120000:135000,
            env:{...process.env,RUN16:wrapper}
        });
    } finally {
        fs.unlinkSync(wrapper);
    }
}

export async function installEarlyWindows(version,stage,bin,observer,logs,win,workRoot,trace) {
    const media=path.join(stage,'EWIN'+version);
    let last=performance.now();
    function mark(stage) {
        const now=performance.now();
        if (process.env.NTVDM_TRACE_ENTRY) console.log(version,stage,'ms',Math.round(now-last));
        last=now;
    }
    const {restore,hook}=prepareEarlyMedia(version,media,workRoot);
    mark('media');
    await trace(version+'-media');
    const report=path.join(logs,'setup');
    const stop=new AbortController();
    let done=false;
    const task=runScript(bin,observer,report,media,stop.signal,{setup:true,answer:win+'\r\n'});
    const settled=task.then(()=>done=true,()=>done=true);
    try {
        let pid;
        while(!done && !pid) {
            // The observer creates the receipt exclusively before publishing its PID.
            try {
                pid=fs.readFileSync(report+'.install','utf8').match(/^pid=(\d+)/m)?.[1];
            } catch (error) {
                if (error.code!=='ENOENT' && error.code!=='EBUSY') throw error;
            }
            if (!pid) await delay(25);
        }
        assert(pid,'Setup launcher did not start');
        mark('setup launch');
        const actions=await setupDialog(pid,dialogue(version,win));
        if(version==='203') assert.match(actions,
            /No Change\s+IBM \(or 100% compatible\) VGA \(Video Graphics Array\)\s+US keyboard\s+Microsoft Mouse \(Bus or Serial\)/);
        mark('dialogue');
        await trace(version+'-setup-dialogue');
        if (process.env.NTVDM_TRACE_ENTRY) {
            let previous=0;
            for (const [,step,ms] of actions.matchAll(/^step=(\d+) ms=(\d+)/gm)) {
                console.log(version,'prompt',step,'ms',ms-previous);
                previous=Number(ms);
            }
        }
        verifyInstall(report,version,win,hook,await task);
        if (process.env.NTVDM_TRACE_ENTRY) {
            const installed=fs.statSync(report+'.install');
            const versioned=fs.statSync(report+'.setver');
            console.log(version,'observer ms',Math.round(installed.mtimeMs-installed.birthtimeMs),
                'SETVER ms',Math.round(versioned.mtimeMs-versioned.birthtimeMs),
                'post ms',Math.round(Date.now()-versioned.mtimeMs));
        }
        mark('finish and setver');
        await trace(version+'-finish-setver');
        restore();
        fs.rmSync(media,{recursive:true});
        mark('restore');
    } finally {
        if(!done) stop.abort();
        await settled;
    }
}

function verifyInstall(report,version,win,hook,{exit,stdout,stderr}) {
    // Interactive 1.01 returns 1 on its final Type WIN screen. Require that exact screen.
    const early=version==='101', expected=early?1:0;
    const read=suffix=>fs.readFileSync(report+suffix,'latin1');
    assert.match(read('.install.console.txt'),early ? /Microsoft Windows is set up to operate on your computer[\s\S]*You are now in the Windows directory[\s\S]*Type WIN/i
        : /Windows is now installed and can be started by typing WIN/i);
    assert.match(read('.install'),new RegExp('^exit=0x0000000'+expected+'\\r?$','m'));
    assert.equal(exit,expected,stdout+stderr);
    assert(stdout.includes('Installed PATCH profile is ready: '+path.join(win,'PATCH','WIN.CMD')));
    assert.match(read('.setver'),/^exit=0x00000000\r?$/m);
    assert.match(read('.setver.console.txt'),/Version table successfully updated/i);
    const kernel=early?'WIN100':'WIN200';
    for(const name of ['WIN.COM',kernel+'.BIN',kernel+'.OVL','PEHOST.PIF','PATCH/WIN.CMD','PATCH/WIN.PIF','PATCH/AUTOEXEC.NT'])
        assert(fs.statSync(path.join(win,name)).size>0);
    // Verify the installation once, before WIN.CMD regenerates either profile.
    assert.match(fs.readFileSync(path.join(win,'WIN.INI'),'latin1'),/^run=PEHOOK16\.EXE\r?$/im);
    assert.equal(hashFile(path.join(win,'PEHOOK16.EXE')),hook);
    const initial=fs.readFileSync(path.join(win,'PATCH/CONFIG.NT'),'latin1');
    assert(initial.includes(path.join(win,'PATCH/SETVER.EXE')));
    assert(!/^dosonly\b/im.test(initial));
    const table=fs.readFileSync(path.join(win,'PATCH/SETVER.EXE'));
    assert(table.includes(Buffer.from(kernel+'.BIN\x03'+(early?'\x1e':'\x14'),'latin1')));
}
