import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { bindInstall } from '../../../tools/build/stage-dos.mjs';
import { repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { prepareEditorGrid } from '../ntvdm64-386/verify-win31-identity.mjs';
import { guardProgramGroups, fileMenuState } from '../ntvdm64-386/windowed-editor-frame.mjs';
import { editorFixture, runEditors } from '../ntvdm64-386/windowed-editors.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { checkDrivers } from './setup.mjs';
import { modes, prepareCheck, readReady, runCheck } from './modes.mjs';
import { observeWin3 } from './observer.mjs';
import { verifyPixels } from './pixels.mjs';

const suite = editorFixture(['30', '31', '32'], ['PriorMode']);
const { version, log, out, observer } = suite;
const auto = version === '30', multimedia = version === '31';
const exclusive = fs.constants.COPYFILE_EXCL;
const create = (file, lines) => fs.writeFileSync(file, [...lines, ''].join('\r\n'), { flag: 'wx' });

function prepare({ c, win, addon, patch, InstallSource }) {
    requirePrivateDesktop(observer, log('desktop-environment.txt'));
    guardProgramGroups(win);
    assert(!fs.existsSync(path.join(InstallSource, 'KIT')));
    checkDrivers(win, addon);
    for (const file of [patch('READY.BIN'), path.join(c, 'BOX.TXT'), path.join(c, 'RETURN.TXT')])
        assert(!fs.existsSync(file), file);
    fs.copyFileSync(path.join(repo, 'assets/test/VX.COM'), path.join(c, 'VX.COM'), exclusive);
    create(path.join(c, 'EDITORS.BAT'), [
        '@echo off', 'cd \\windows', 'win /3', 'echo RETURNED>C:\\RETURN.TXT', 'C:\\END.COM'
    ]);
}

// On 3.0 COMMAND opens the document. On 3.1/3.2 the controller types
// EA A or EB B at the foreground prompt after the VM is ready.
function prompt(patch, id) {
    for (const suffix of ['RDY', 'RUN', 'END']) assert(!fs.existsSync(patch(id + '.' + suffix)));
    const native = id === 'A';
    const startup = native ? ['@C:\\VX.COM', '@if not errorlevel 1 ver >C:\\BOX.TXT'] : [];
    const command = 'O:\\WINNT\\EDIT.' + (native ? 'EXE ' : 'COM ') + (auto ? id + '.TXT' : '%1.TXT');
    const edit = ['@echo ' + command + '>' + id + '.RUN', '@' + command, '@echo CLOSED>' + id + '.END'];
    const file = 'E' + id + '.BAT';
    if (auto) {
        create(patch(file), [...startup, ...edit, '@exit']);
        return '/K ' + file;
    }
    create(patch(file), edit);
    const ready = 'R' + id + '.BAT';
    create(patch(ready), [...startup, '@echo READY>' + id + '.RDY']);
    return '/K ' + ready;
}

// 3.0 WINOLDAP uses the mouse for selection. Check File and dismiss
// the menu bar separately if Escape returns to its heading.
async function menu({ buttons, dx, dy, next, capture, send }) {
    const target = buttons === 0x3005 ? 'item' : 'closed';
    const deadline = performance.now() + 3000;
    let dismissed = false;
    for (let sample = 0; performance.now() < deadline; sample++) {
        const file = await capture('menu-' + next + '-' + sample);
        const state = fileMenuState({ file, x: dx, y: dy });
        if (state === target) return;
        if (target === 'closed' && state === 'heading' && !dismissed) {
            await send('--key', 1, 196609, 1, 0, 1, 196609, 0, 0);
            dismissed = true;
        }
        await sleep(80);
    }
    assert.fail('File menu did not reach ' + target);
}

async function launch({ c, win, dest, patch, InstallSource, PriorMode }, play) {
    const disk = name => path.join(c, name);
    const swap = disk('WINDOWS/WIN386.SWP');
    let checkGrid, swapBytes = 0;
    if (multimedia) {
        checkGrid = await prepareEditorGrid(suite.pkg, observer, dest, win, suite.task);
        prepareCheck(c, version, { BOOT_PATH: 'C:\\BOOT.BIN', READY_PATH: 'C:\\READY.BIN',
            PIXEL_PATH: 'C:\\PIXELS.BIN', NEXT: 'C:\\WINDOWS\\VMGRID.EXE' });
    } else if (PriorMode) {
        fs.copyFileSync(path.join(win,'WIN.INI'),disk('EDITOR.INI'),exclusive);
        fs.copyFileSync(path.join(InstallSource,'WINDOWS/WIN.INI'),path.join(win,'WIN.INI'));
        fs.copyFileSync(path.join(win,'PROGMAN.INI'),disk('ORIGGRP.INI'),exclusive);
    } else fs.copyFileSync(path.join(win, 'VMTEST.EXE'), disk('CHECK.EXE'), exclusive);

    async function start(ui) {
        const {pid,desktop,readFrame}=ui;
        // Select Window during text boot, before graphics takes over the display.
        for(const down of [1,0]){
            const probe=path.join(suite.frontendRoot,'probe.exe');
            const record=log('select-'+down+'.txt');
            const key=await runOwned(probe,[pid,desktop,path.join(suite.frontendRoot,'mouse-hook.dll'),'--console-key',23,73,down,3,record].map(String),
                {stdout:record+'.out',timeout:10000});
            assert.equal(key.exit,0);
        }
        const frame=log('console.txt');
        await ui.until('windowed command prompt',async()=> await readFrame(frame)===0 &&
            fs.readFileSync(frame,'latin1').trimEnd().endsWith('C:\\>'));
        await ui.type('EDITORS.BAT');
        if (auto) return ui.until('VGA desktop', async () => (await ui.shot('initial')).length >= 640 * 350 * 4);
        await runCheck(ui, version);
        swapBytes = fs.statSync(swap).size;
        assert(swapBytes > 0);
    }
    const run=action=>play({ observe: context => observeWin3({ ...context, phase: 'desktop', action }) });
    if (PriorMode) {
        const logs=out('standard');
        fs.mkdirSync(logs);
        await modes({c,logs,version,mode:PriorMode,chain:true,
            boot:(_,exercise)=>run(async ui=>{
                await exercise({...ui,shot:name=>ui.shot('std-'+name)});
                await ui.until('standard exit',()=>{
                    if (!fs.existsSync(disk('STD.TXT'))) return false;
                    const screen=ui.screen();
                    return screen.includes('STANDARD-EXIT') && screen.endsWith('C:\\>');
                });
                await start(ui);
            })});
    } else await run(start);

    const trace = fs.readFileSync(log('observer.txt'), 'latin1');
    assert.match(trace, /^result=exited\r?$/m);
    const observerExit = /^exit=(\S+)/m.exec(trace)?.[1];
    assert.equal(observerExit, '0x00000000');
    assert.equal(fs.readFileSync(disk('RETURN.TXT'), 'ascii').trim(), 'RETURNED');
    fs.copyFileSync(disk('RETURN.TXT'), out('RETURN.TXT'), exclusive);
    assert.match(fs.readFileSync(disk('BOX.TXT'), 'ascii'), /MS-DOS Version 6\.22/i);
    assert(!fs.existsSync(swap));
    const groups = fs.readFileSync(disk('WINDOWS/PROGMAN.INI'), 'latin1');
    assert(!groups.includes('\0'));
    assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, auto ? 3 : 4);
    const ready = readReady(patch('READY.BIN'), '3');
    if (multimedia) {
        checkGrid();
        assert.deepEqual(readReady(disk('READY.BIN'), '3'), ready);
        verifyPixels(disk('PIXELS.BIN'), out('runtime'), 'enhanced-installed', ready.flags);
    }
    writeJson(log('result.json'), { version, mode: '3', swapBytes, ...ready });
    return { result: { observerExit } };
}

await runEditors({
    ...suite, prepare, prompt, launch,
    timings({dest,patch},events,start) {
        if (!process.env.NTVDM_TRACE_ENTRY) return;
        const report = (name,value) => console.log('Win'+version+' '+name+' ms '+Math.round(value));
        for (const file of ['IGBOOT.BIN','IGREADY.BIN','A.BIN','B.BIN','A.RDY','B.RDY','A.RUN','B.RUN',
            'SNDACT.BIN','MSNDACT.BIN','MIDIACK.BIN','MIDIACK.END','SEQ.RDY','PLAY.END','A.END','B.END']) {
            const stat=fs.statSync(file.includes('SND')||file.startsWith('MIDI')||file==='PLAY.END'||file==='SEQ.RDY'?path.join(dest,file):patch(file),
                {throwIfNoEntry:false});
            if (stat) report(file,stat.mtimeMs-start);
        }
        const totals=new Map();
        let elapsed=0;
        for (const {buttons,requestGapMs,serviceMs} of events) {
            const name=buttons===0x8000?'fullscreen':buttons===0x3007||buttons<0x2000?'mouse':
                buttons>=0x4000?'keyboard':'frame';
            const total=totals.get(name)??{count:0,service:0,gap:0};
            total.count++;
            total.service+=serviceMs;
            if(elapsed)total.gap+=requestGapMs;
            totals.set(name,total);
            elapsed+=requestGapMs;
            if (buttons>=0x3000 && buttons<=0x3003 || buttons===0x8000)
                report('request '+buttons.toString(16),elapsed);
            elapsed+=serviceMs;
        }
        for(const [name,{count,service,gap}] of totals) {
            report(name+' '+count+' service',service);
            report(name+' '+count+' prior gap',gap);
        }
        report('first request',events[0]?.requestGapMs??0);
        report('last reply',elapsed);
        report('end',Date.now()-start);
    }, shell: 'C:\\COMMAND.COM',
    controller: directory => bindInstall(directory, 'VM' + version + '.EXE'),
    startup: auto ? { run: 'C:\\CHECK.EXE' } : {}, menu: auto && menu,
    mciAudio: multimedia, audioSource: path.join(process.env.NTVDM_TEMP, 'fixtures/vdmboot/audio31'),
    mouseCount: 6, paintTimeout: 3000, timeout: 720000
});
