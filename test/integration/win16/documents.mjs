import { checkRetirement } from './receipts.mjs';
import { win16Image } from './images.mjs';
import { sharedIdle } from './idle.mjs';
// A real Calculator owns the desktop until the last document has closed.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import '../../support/integration-desktop.mjs';
import { copyTestMedia, guestMedia, testMedia } from '../../support/test-media.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { hashFile, runOwned } from '../../support/fixture-process.mjs';
import { runConsole } from '../observation/console-receipt.mjs';
import { withMineObserver } from '../observation/wow-mine-session.mjs';

function checkDocuments(file, stage, dialogTrace, pid) {
    const read = name => fs.readFileSync(file(name));
    const dirs = read('DIRP.BIN');
    assert.equal(dirs.length, 768);
    assert(fs.existsSync(file('DIRP.DON')));
    for (const [i, leaf] of ['', 'system', 'system32/KRNL386.EXE'].entries()) {
        const name = dirs.toString('ascii', i * 256, i * 256 + 256).split('\0')[0];
        assert.match(name, /^[a-z]:[\\/]/i);
        assert.equal(path.normalize(name).replace(/\\+$/, '').toLowerCase(), path.join(stage, leaf).toLowerCase());
    }
    assert.equal(fs.statSync(file('GDIOK.DAT')).size, 0);
    function packet(name, tag, width) {
        const b = read(name + '.BIN');
        assert.equal(b.length, width, name + ' bytes=' + b.length + '/' + width +
            ' last record=' + b.subarray(-42).toString('hex'));
        assert.equal(b.toString('ascii', 0, 4), tag);
        return b;
    }
    const dc = packet('DCPROBE', 'DCP1', 8);
    assert.equal(dc.readUInt32LE(4), 63); // all six paths, no errors
    const cancel = packet('PDCANCEL', 'PDC1', 14);
    assert(!cancel.readUInt16LE(4) && !cancel.readUInt32LE(6));
    assert(cancel.readUInt16LE(10) && cancel.readUInt16LE(12));
    const printer = packet('PDGPROBE', 'PDG1', 18);
    assert(printer.readUInt16LE(4) && !printer.readUInt32LE(6));
    assert(printer.readUInt16LE(10) && printer.readUInt16LE(12) && !printer.readUInt32LE(14));

    const dlg = packet('DLGPROBE', 'DLG1', 8 * 42);
    const task = dlg.readUInt16LE(26);
    assert(task);
    for (let i = 0; i < 8; i++) {
        const p = i * 42;
        assert.equal(dlg.toString('ascii', p, p + 4), 'DLG1');
        assert.equal(dlg.readUInt32LE(p + 4), i); // phase, errors
        assert.equal(dlg.readUInt16LE(p + 26), task);
    }
    const final = Array.from({length: 19}, (_, i) => dlg.readUInt16LE(7 * 42 + 4 + 2 * i));
    assert.equal(final[2], 6);
    assert.deepEqual(final.slice(4, 11), [6, 4, 2, 2, 1, 1, 1]);
    assert(final[12] && final[12] === final[13]);
    assert.deepEqual(final.slice(14), [2, 2, 2, 2, 2]);
    checkRetirement(dialogTrace, task, pid);
}

export async function documents({stage, bin, observer, out, tool, profile}) {
    const work = path.join(stage, 'tests', 'office');
    fs.mkdirSync(work, {recursive: true});
    const file = name => path.join(work, name);
    const trace = out('office.trace');
    const env = { ...process.env, MVDM_WOW_WINDOW_TRACE_PATH: trace,
        PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    const assembly = ['DIRP', 'GDIPROBE', 'DCPROBE', 'PDCANCEL', 'PDGPROBE'];
    const app = name => path.join(testMedia('WIN31'), name + '.EXE');
    assert.equal(hashFile(app('CALC')), guestMedia.test_files.find(row => row.path === 'WIN31/CALC.EXE').sha256.toUpperCase());
    // The profile is resolved under GetWindowsDirectory. Its groups and
    // document files stay in this instance's private working directory.
    const settings = ['[Settings]', 'Window=64 48 576 384 1', 'Order= 1 2 3 4', '', '[Groups]'];
    const groups = ['MAIN.GRP', 'ACCESSOR.GRP', 'GAMES.GRP', 'STARTUP.GRP'];
    copyTestMedia('WIN31', stage, groups);
    for (const [i, name] of groups.entries()) settings.push('Group' + (i + 1) + '=' + path.join(stage, name));
    fs.writeFileSync(profile, settings.join('\r\n') + '\r\n', {flag: 'wx'});

    async function menu(worker, mode, desktop, keep = false) {
        const args = [String(worker), mode, '1', desktop, ...(keep ? ['--keep-open'] : [])];
        const result = await runOwned(tool('wow-multi-dialog.exe'), args,
            { cwd: stage, env, timeout: 65000 });
        const text = result.stdout;
        if (result.exit) {
            const thread = text.match(/thread=(\d+)/)?.[1];
            const stacks = text.split('stalled-thread=').slice(1).map(part => {
                const frames = Array.from(part.matchAll(/fault-module=(\S+) .*?rva=([a-f0-9]+)/gi), m => m[1].split('.')[0]+':'+m[2]);
                return part.split(' ')[0] + '=' + frames.filter(x => /ntvdm|wow32/i.test(x)).join(',');
            });
            console.error('FAIL ' + mode, thread, stacks.filter(x=>!x.endsWith('=')).join(' '),text.split(/\r?\n/).filter(x=>/^(initial|child|responsive|dialog|command-state)/.test(x)).join(' '));
        }
        assert.equal(result.exit, 0, mode + ' ' + result.stderr + text.split(/\r?\n/).filter(v => !v.includes('visible=0')).join(' ').slice(0, 440));
        const hits = [...text.matchAll(/^PASS menu dialog and parent recovery\r?$/gm)];
        assert.equal(hits.length, 1);
        if (mode === 'progman') {
            assert.match(text, /^main-title=Program Manager /m);
            assert.match(text, /^dialog hwnd=\S+ title=(?:Program Group Properties|New Program Object)\r?$/m);
        }
        if (mode === 'calc-arithmetic') {
            const half = text.search(/^PASS calculator 1\/2 = 0\.5\r?$/m);
            assert(half >= 0 && half < hits[0].index);
        }
    }

    await withMineObserver(observer, stage, bin,
        { env, inheritedDesktop: true, target: app('CALC'), timeout: 180000 }, async ({ worker, desktop, launcherExited }) => {
        await menu(worker, 'calc', desktop, true);
        let dialogTrace;
        async function exercise(stem) {
            const begin = performance.now();
            const offset = stem === 'DLGPROBE' ? fs.statSync(trace).size : undefined;
            const interactive = stem === 'NOTEPAD' || stem === 'PROGMAN';
            const launcher = path.join(bin, 'run16.exe');
            const args = ['--wait', interactive ? app(stem) : guestPayload(work, win16Image(stem + '.EXE'))];
            const options = { cwd: work, env, timeout: 95000 };
            if (interactive) {
                // Target the same private CALC desktop throughout this session. The Node
                // launcher hides child windows and File/New then has no target.
                const stop = new AbortController();
                const job = runConsole(observer, [launcher, work, '-', ...args,
                    '--observation-timeout-ms', '90000'], {...options, signal: stop.signal});
                try {
                    const [launch] = await Promise.all([job, menu(worker, stem.toLowerCase(), desktop)]);
                    assert.equal(launch.exit, 0, stem + ' ' + launch.stderr);
                    const record = launch.stdout;
                    assert.match(record, /^result=exited\r?$/m);
                    assert.match(record, /^exit=0x00000000\r?$/m);
                } finally {
                    stop.abort();
                    await Promise.allSettled([job]);
                }
            } else {
                const launch = await runOwned(launcher, args, options);
                assert.equal(launch.exit, 0, stem + ' ' + launch.stderr);
            }
            if (offset !== undefined) dialogTrace = fs.readFileSync(trace).subarray(offset).toString();
            console.log(stem, 'ms', Math.round(performance.now() - begin));
        }
        await exercise('PROGMAN');
        // The directory, DC and printer probes share the registrar's
        // observation interval. Run one at a time on the same worker.
        await sharedIdle({cwd: stage, bin, env, session: {worker}}, async () => {
            for (const stem of assembly) await exercise(stem);
        });
        await exercise('DLGPROBE');
        await exercise('NOTEPAD');
        await menu(worker, 'calc-arithmetic', desktop);
        await launcherExited();
        checkDocuments(file, path.dirname(bin), dialogTrace, worker);
    });
}
