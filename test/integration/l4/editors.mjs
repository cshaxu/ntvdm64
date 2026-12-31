import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as sleep } from 'node:timers/promises';
import { repo } from '../../support/fixture-process.mjs';
import { prepareEditorGrid } from '../ntvdm64-386/vm-pair.mjs';
import { guardProgramGroups, fileMenuState } from '../ntvdm64-386/windowed-editor-frame.mjs';
import { editorFixture, runEditors } from '../ntvdm64-386/windowed-editors.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { checkDrivers } from './setup.mjs';
import { modes, prepareCheck, readReady, runCheck } from './modes.mjs';
import { observeWin3 } from './observer.mjs';

const suite = editorFixture(['30', '31', '32'], ['PriorMode']);
const { version, observer } = suite;
const auto = version === '30', multimedia = version === '31';
const exclusive = fs.constants.COPYFILE_EXCL;
const create = (file, lines) => fs.writeFileSync(file, [...lines, ''].join('\r\n'), { flag: 'wx' });

function prepare({ c, win, addon, patch, InstallSource }) {
    requirePrivateDesktop(observer);
    guardProgramGroups(win);
    assert(!fs.existsSync(path.join(InstallSource, 'KIT')));
    for (const file of [patch('READY.BIN'), path.join(c, 'BOX.TXT'), path.join(c, 'RETURN.TXT')])
        assert(!fs.existsSync(file), file);
    fs.copyFileSync(path.join(repo, 'assets/test/dos/VX.COM'), path.join(c, 'VX.COM'), exclusive);
    // DOS transfers to another batch file without CALL. Normal exits
    // need not scan the entire error decoder to find a trailing label.
    create(patch('DONE.BAT'), ['@echo CLOSED>%1.END', ...(auto ? ['@exit'] : [])]);
    create(path.join(c, 'EDITORS.BAT'), [
        '@echo off', 'cd \\windows', 'win /3', 'echo RETURNED>C:\\RETURN.TXT', 'C:\\END.COM'
    ]);
    return checkDrivers(win, addon);
}

// Only the second 3.0 prompt starts directly from /K. Dispatch native
// EDIT in the foreground after COMMAND and the window are both ready.
function prompt(patch, id, executable) {
    for (const suffix of ['RDY', 'RUN', 'END', 'ERR']) assert(!fs.existsSync(patch(id + '.' + suffix)));
    const native = id === 'A';
    const startup = native ? [version === '32' ? '@C:\\VX.COM /R' : '@C:\\VX.COM', '@if not errorlevel 1 ver >C:\\BOX.TXT'] : [];
    const editor = native ? 'EDIT.EXE' : 'EDIT.COM';
    const direct = auto && !native;
    const command = executable(editor) + (direct ? ' ' + id + '.TXT' : ' %1.TXT');
    const edit = ['@echo ' + command + '>' + id + '.RUN', '@' + command, '@echo CLOSED>' + id + '.END'];
    const file = 'E' + id + '.BAT';
    // COMMAND 6.22 has no %ERRORLEVEL%. Capture the return before ECHO.
    edit.splice(2, 0, '@if not errorlevel 1 DONE.BAT ' + id,
        ...Array.from({length:255}, (_,i) => {
            const n = i+1;
            return '@if errorlevel '+n+(n===255?'':' if not errorlevel '+(n+1))+' echo '+n+'>>'+id+'.ERR';
        }));
    if (native && version === '32') edit.unshift('@echo ->A.REN');
    if (auto) edit.push('@exit');
    create(patch(file), edit);
    if (direct) return '/K ' + file;
    const ready = 'R' + id + '.BAT';
    create(patch(ready), [...startup, '@echo READY>' + id + '.RDY']);
    return '/K ' + ready;
}

// 3.0 WINOLDAP uses the mouse for selection. Check File and dismiss
// the menu bar separately if Escape returns to its heading.
async function menu({ buttons, dx, dy, next, capture, send, document }) {
    const target = buttons === 0x3005 ? 'item' : 'closed';
    const deadline = performance.now() + 3000;
    let dismissed = false, last, first, changes = 0;
    for (let sample = 0; performance.now() < deadline; sample++) {
        const image = await capture('menu-' + next + '-' + sample);
        const state = fileMenuState({ file: image, x: dx, y: dy }, document);
        if (state === target) return;
        first ??= state;
        if (last && last !== state) changes++;
        last = state;
        if (target === 'closed' && state === 'heading' && !dismissed) {
            await send('--key', 1, 196609, 1, 0, 1, 196609, 0, 0);
            dismissed = true;
        }
        await sleep(80);
    }
    assert.fail('File menu did not reach ' + target + ' at ' + dx + ',' + dy +
        ' first=' + first + ' last=' + last + ' changes=' + changes + ' dismissed=' + dismissed);
}

async function launch(session, play) {
    const { c, win, patch, PriorMode } = session;
    const disk = name => path.join(c, name);
    const swap = disk('WINDOWS/WIN386.SWP');
    let checkGrid, last;
    function mark(label) {
        if (!process.env.NTVDM_TRACE_ENTRY) return;
        const now = performance.now();
        if (last) console.log('Win' + version, label, 'ms', Math.round(now - last));
        last = now;
    }
    if (multimedia) {
        checkGrid = await prepareEditorGrid(session);
        prepareCheck(c, version, { BOOT_PATH: 'C:\\BOOT.BIN', READY_PATH: 'C:\\READY.BIN',
            NEXT: 'C:\\WINDOWS\\VMGRID.EXE' });
    } else if (PriorMode) {
        fs.copyFileSync(path.join(win,'PROGMAN.INI'),disk('ORIGGRP.INI'),exclusive);
    } else fs.copyFileSync(path.join(win, 'VMTEST.EXE'), disk('CHECK.EXE'), exclusive);

    async function start(ui) {
        await ui.selectWindow(frame => frame.endsWith('C:\\>'));
        mark('window ready');
        await ui.type('EDITORS.BAT');
        mark('enhanced command');
        if (auto) return ui.until('VGA desktop', async () => (await ui.shot('initial')).length >= 640 * 350 * 4);
        await runCheck(ui, version);
        assert(fs.statSync(swap).size > 0);
    }
    const run = action => {
        mark('start');
        return play({ observe: context => observeWin3({ ...context, async action(ui) {
            mark('DOS ready');
            await action(ui);
            mark('desktop dispatch');
        } }) });
    };
    if (PriorMode) {
        await modes({c,version,mode:PriorMode,chain:true,
            boot:exercise=>run(async ui=>{
                await exercise(ui);
                await ui.until('standard exit',async ()=>{
                    if (!fs.existsSync(disk('STD.TXT'))) return false;
                    const screen=await ui.screen();
                    return screen.includes('STANDARD-EXIT') && screen.endsWith('C:\\>');
                });
                mark('prior modes');
                await start(ui);
            })});
    } else await run(start);

    const trace = session.output.stdout;
    assert.match(trace, /^result=exited\r?$/m);
    assert.equal(fs.readFileSync(disk('RETURN.TXT'), 'ascii').trim(), 'RETURNED');
    assert.match(fs.readFileSync(disk('BOX.TXT'), 'ascii'), /MS-DOS Version 6\.22/i);
    if (version === '32') assert.equal(fs.readFileSync(patch('A.REN'), 'ascii').trim(), '+', 'EXEC reentry');
    assert(!fs.existsSync(swap));
    const groups = fs.readFileSync(disk('WINDOWS/PROGMAN.INI'), 'latin1');
    assert(!groups.includes('\0'));
    assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, auto ? 3 : 4);
    const ready = readReady(patch('READY.BIN'), '3');
    if (multimedia) {
        checkGrid();
        assert.deepEqual(readReady(disk('READY.BIN'), '3', true), ready);
    }
}

await runEditors({
    ...suite, prepare, prompt, launch,
    timings({dest,patch},events,start) {
        if (!process.env.NTVDM_TRACE_ENTRY) return;
        if (version === '32' && fs.existsSync(patch('A.REN'))) console.log('Win32 EXEC reentry', fs.readFileSync(patch('A.REN'),'ascii').trim());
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
    win3: true,
    // The chained standard boot reads the untouched installation profile.
    startup: {run:auto?'C:\\CHECK.EXE':'', saveAs:suite.PriorMode && 'EDITOR.INI'},
    menu: auto && menu,
    mciAudio: multimedia, audioSource: path.join(suite.InstallSource,'AUDIO31'),
    mouseCount: 6, paintTimeout: 3000, timeout: 720000
});
