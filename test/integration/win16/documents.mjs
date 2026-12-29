import { sharedIdle } from './idle.mjs';
// A real Calculator owns the desktop until the last document has closed.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import '../../support/integration-desktop.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { checkGuestDirectory } from '../../support/output-path.mjs';
import { hashFile, runOwned } from '../../support/fixture-process.mjs';
import { withMineObserver } from '../observation/wow-mine-session.mjs';

function checkDocuments(file, stage, trace, pid) {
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
        assert.equal(b.length, width);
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
    const key = task.toString(16).padStart(8, '0');
    const complete = new RegExp('^' + pid + ' TaskRetirement .*task=' + key + ' stage=complete status=0\\r?$', 'gim');
    assert.equal(fs.readFileSync(trace, 'utf8').match(complete)?.length, 1);
}

export async function documents({stage, bin, observer, out, tool, windows}) {
    const work = path.join(stage, 'tests', 'office');
    fs.mkdirSync(work, {recursive: true});
    const file = name => path.join(work, name);
    const trace = out('office.trace');
    const env = { ...process.env, MVDM_WOW_WINDOW_TRACE_PATH: trace,
        PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    // Inherit the suite's verified private desktop so sibling launchers share it.
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    const copy = (src, name) => fs.copyFileSync(src, file(name), fs.constants.COPYFILE_EXCL);
    const assembly = ['DIRP', 'GDIPROBE', 'DCPROBE', 'PDCANCEL', 'PDGPROBE', 'DLGPROBE'];
    for (const stem of assembly) {
        const group = ['DIRP', 'GDIPROBE'].includes(stem) ? 'win16-controls' : 'win16';
        copy(tool('guest-probes/' + group + '/' + stem + '.EXE'), stem + '.EXE');
    }
    for (const name of ['CALC.EXE', 'NOTEPAD.EXE', 'PROGMAN.EXE']) copy(path.join(windows, name), name);
    assert.equal(hashFile(file('CALC.EXE')), '09B5E717589598B9DF943A690A78B5F5F0A586468CF08BEB8CED58623C49BCC7');
    checkGuestDirectory(stage);
    assert(/^[a-z0-9_-]+$/i.test(path.basename(stage)));
    assert(fs.existsSync(path.join(stage, '.ntvdm64-test-stage.json')));
    const settings = ['[Settings]', 'Window=64 48 576 384 1', 'Order= 1 2 3 4', '', '[Groups]'];
    for (const [i, group] of ['MAIN', 'ACCESSOR', 'GAMES', 'STARTUP'].entries()) {
        const target = path.join(stage, group + '.GRP');
        fs.copyFileSync(path.join(windows, group + '.GRP'), target, fs.constants.COPYFILE_EXCL);
        settings.push('Group' + (i + 1) + '=' + target);
    }
    fs.writeFileSync(path.join(stage, 'PROGMAN.INI'), settings.join('\r\n') + '\r\n', {flag: 'wx'});

    async function menu(worker, mode, desktop = "-", keep = false) {
        const report = out(mode + '.txt');
        const args = [String(worker), mode, report, '1', desktop, ...(keep ? ['--keep-open'] : [])];
        const result = await runOwned(tool('wow-multi-dialog.exe'), args,
            { cwd: stage, env, stdout: report + '.out', timeout: 65000 });
        const text = fs.readFileSync(report, 'utf8');
        if (result.exit) {
            const thread = text.match(/thread=(\d+)/)?.[1];
            const stack = text.split('stalled-thread=' + thread + ' ')[1]?.split('stalled-thread=')[0];
            const frames = stack?.match(/fault-module=\S+ .*?rva=\w+/g)?.slice(0, 9);
            console.error('Error ' + mode, frames?.join(' ').replace(/base=.*?rva=/g, '+'));
        }
        assert.equal(result.exit, 0, mode + ' ' + text.split(/\r?\n/).filter(v => !v.includes('visible=0')).join(' ').slice(0, 440));
        const hits = [...text.matchAll(/^PASS menu dialog and parent recovery\r?$/gm)];
        assert.equal(hits.length, 1);
        if (mode === 'calc-arithmetic') {
            const half = text.search(/^PASS calculator 1\/2 = 0\.5\r?$/m);
            assert(half >= 0 && half < hits[0].index);
        }
    }

    // The shell owns its desktop. Exit before opening the document VM.
    await withMineObserver(observer, stage, bin, out('progman-launcher.txt'),
        {env: {...env, ...privateDesktop}, ownedJob: true,
            target: file('PROGMAN.EXE'), timeout: 90000},
        ({worker, desktop}) => menu(worker, 'progman', desktop));

    await withMineObserver(observer, stage, bin, out('calc-launcher.txt'),
        { env, inheritedDesktop: true, target: file('CALC.EXE'), timeout: 180000 }, async ({ worker, launcherExited }) => {
        await menu(worker, 'calc', '-', true);
        for (const stem of [...assembly, 'NOTEPAD']) {
            const begin = performance.now();
            const interactive = stem === 'NOTEPAD';
            const launcher = path.join(bin, 'run16.exe');
            const receipt = out(stem + '.launch');
            const args = ['--wait', file(stem + '.EXE')];
            const stop = new AbortController();
            const job = runOwned(interactive ? observer : launcher, interactive ?
                [launcher, work, receipt, ...args, '--observation-timeout-ms', '90000'] : args,
                { cwd: work, env, signal: stop.signal, stdout: out(stem + '.out'), stderr: out(stem + '.err'), timeout: 95000 });
            let launch;
            try {
                [launch] = await Promise.all([job, interactive && menu(worker, 'notepad')]);
            } finally {
                stop.abort();
                await Promise.allSettled([job]);
            }
            assert.equal(launch.exit, 0, stem);
            if (interactive) assert.match(fs.readFileSync(receipt, 'utf8'), /^exit=0x00000000\r?$/m);
            console.log(stem, 'ms', Math.round(performance.now() - begin));
        }
        await sharedIdle({cwd: stage, bin, env, out, tool, session: {worker}});
        await menu(worker, 'calc-arithmetic');
        await launcherExited();
        checkDocuments(file, stage, trace, worker);
    });
}
