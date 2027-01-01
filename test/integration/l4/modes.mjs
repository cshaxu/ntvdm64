import { bindFields } from '../../../tools/build/stage-dos.mjs';
import { matchesSurface } from '../observation/surface.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';
import { execFileSync } from '../../support/integration-process.mjs';

const image = name => path.join(repo, 'assets/test', name.endsWith('.COM') ? 'dos' : 'win16', name);
const text = file => fs.readFileSync(file, 'latin1');

export function prepareCheck(c, version, fields, name = 'CHECK.EXE') {
    const file = fs.readFileSync(image(version === '31' ? 'PATINV.EXE' : 'W31CHECK.EXE'));
    // Windows 3.0 requires the NE target version to match its loader.
    if (version === '30') file.writeUInt16LE(0x300, file.readUInt32LE(60) + 62);
    const paths = {};
    for (const [key, value] of Object.entries(fields)) {
        if (value.endsWith('.BIN')) fs.rmSync(path.join(c, value.slice(3)), {force:true});
        paths['W31_' + key] = value;
    }
    fs.writeFileSync(path.join(c, name), bindFields(file, paths));
}

export function readReady(file, mode, patinvert = false) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, patinvert ? 12 : 10, file);
    if (patinvert) assert.equal(bytes.readUInt16LE(10), 1024, file + ' PATINVERT samples');
    assert.equal(bytes.toString('ascii', 0, 4), 'W31C', file);
    const flags = bytes.readUInt32LE(4);
    const hwnd = bytes.readUInt16LE(8);
    assert(hwnd && (flags & 48) === { r: 0, s: 16, 3: 32 }[mode], file);
    return { hwnd, flags };
}

export async function runCheck({ until, input, tap, type, shot }, version, mini = false, program = '\\CHECK.EXE') {
    const wait = (label, matches) => until(label, async () => {
        return matchesSurface(await shot(label), 640, 480, matches);
    }, label === 'desktop' ? 60000 : 30000);
    const click = (x, y) => input('--mouse', -1000, -1000, 0, 0, x, y, 0, 0, 0, 0, 1, 40, 0, 0, 0, 0);
    // VGAMINI aligns the saved Program Manager window to x=68. It stays there on returning to Video 7.
    const left = version === '31' ? 68 : 64;
    await wait('desktop', rgb => rgb(left, 48) === 0 && rgb(150, 57) === (mini ? 0xa8 : 0xa4c8f0));
    const dx = mini ? 0 : left - 64;
    await click(90 + dx, 79);
    await wait('file', rgb => mini ? rgb(88, 100) === 0xa8 : rgb(210 + dx, 109) >= 0xfcfcfc);
    await tap(19, 82);
    await wait('run', rgb => mini ? rgb(300, 160) === 0 : rgb(310 + dx, 112) === 0xa4c8f0);
    await type(program, false);
    // Commit on mouse release so ExitWindows cannot swallow a pending key-up.
    const [x,y] = { 30: [232, 188], 31: [423, 144], 32: [465, 152] }[version];
    await click(x + dx, y);
}

// Each restart must observe empty groups and a private set of receipts.
const sessions = [['DDE', 'DDEST', 's'], ['DDE', 'DDEEN', '3'], ['PROFILE', 'APIS3', '3']];
function restarts(win) {
    fs.rmSync(win('PTEST.INI'), {force:true});
    const startup = fs.readFileSync(win('RUNTEST.INI'));
    const commands = ['copy PROGMAN.INI GROUPS.SAV >nul', 'copy WIN.INI WINDOWS.SAV >nul'];
    for (const [task, folder, mode] of sessions) {
        fs.rmSync(win(folder),{recursive:true,force:true});
        fs.mkdirSync(win(folder));
        // Both fixtures have the same fixed-width path slot.
        for (const [file, source, suffix] of [
            ['.INI', startup, '.EXE'], ['.EXE', fs.readFileSync(image(task + '.EXE')), '\\']
        ]) {
            const bytes = Buffer.from(source);
            const prefix = 'C:\\WINDOWS\\PATCH' + suffix;
            assert(folder.length === 5 && bytes.includes(prefix));
            for (let at = bytes.indexOf(prefix); at >= 0; at = bytes.indexOf(prefix, at + prefix.length))
                bytes.write(folder, at + prefix.indexOf('PATCH'), 'ascii');
            fs.writeFileSync(win(folder + file), bytes);
        }
        commands.push('copy ' + folder + '.INI WIN.INI >nul', 'type nul >PROGMAN.INI',
            'echo START>' + folder + '\\START.TXT', 'win /' + mode,
            'echo RETURNED>C:\\WINDOWS\\' + folder + '\\EXIT.TXT', 'cd \\windows',
            'copy PROGMAN.INI ' + folder + ' >nul');
    }
    return [...commands, 'copy GROUPS.SAV PROGMAN.INI >nul', 'copy WINDOWS.SAV WIN.INI >nul'];
}

function checkSessions(win, addon) {
    const parsed = new Map();
    for (const [task, folder, mode] of sessions) {
        const at = name => win(folder + '/' + name);
        assert.equal(text(at('EXIT.TXT')).trim(), 'RETURNED');
        assert.equal(fs.statSync(at('BOOT.BIN')).size, 0);
        readReady(at('READY.BIN'), mode);
        const groups = text(at('PROGMAN.INI'));
        if (task === 'PROFILE') {
            const result = fs.readFileSync(at('APITEST.BIN'));
            assert.equal(result.length, 18);
            assert.equal(result.readUInt16LE(0), 1);
            assert.equal(result.readUInt16LE(4), 1);
            assert.notEqual(result.readUInt16LE(8), 65535);
            assert.deepEqual([10, 12, 14, 16].map(offset => result.readUInt16LE(offset)), [0, 4, 0, 4]);
            assert.equal(text(at('DIRECT.BIN')), 'PASS');
            for (const contents of [groups, text(win('PTEST.INI'))])
                assert.match(contents, /^Group1=C:\\WINDOWS\\MAIN\.GRP[ \t]*\r?$/im);
        } else {
            const status = fs.readFileSync(at('DDE.BIN'));
            assert.equal(status.length, 8);
            assert.equal(status.readUInt16LE(0), 6);
            assert.equal(status.readUInt16LE(2), 7);
            const entries = [...groups.matchAll(/^Group\d+=(.+)$/gim)].map(match => match[1].trim().toUpperCase());
            for (const [name, item] of Object.entries({ MAIN: 'WINFILE', ACC: 'NOTEPAD', GAME: 'WINMINE', START: '' })) {
                const file = 'DDE' + name + '.GRP';
                assert(entries.includes('C:\\WINDOWS\\' + folder + '\\' + file), file);
                const bytes = fs.readFileSync(at(file));
                if (!parsed.get(file)?.bytes.equals(bytes)) {
                    const listing = execFileSync(addon('GRP.EXE'), ['show', at(file)], { timeout: 15000 });
                    parsed.set(file, { bytes, listing });
                }
                const { listing } = parsed.get(file);
                if (item) assert(listing.toString().toUpperCase().split(/\r?\n/).some(line => line.trimEnd().endsWith(item + '.EXE')), item);
            }
        }
    }
    assert.deepEqual(fs.readFileSync(win('GROUPS.SAV')), fs.readFileSync(win('PROGMAN.INI')));
}

// One boot per installed disk. Standard mode and the editor controller
// have distinct results, even where both execute the PATINVERT probe.
export function prepareModes({ c, version, addon }) {
    const disk = name => path.join(c, name);
    const win = name => disk('WINDOWS/' + name);
    const profiles = version === '31';
    const prelude = version === '30' ? 'REAL' : profiles ? 'MINI' : null;
    const batch = ['@echo off'];
    const slots = { BOOT_PATH: 'C:\\BOOT.BIN', READY_PATH: 'C:\\READY.BIN' };
    if (profiles) {
        slots.NEXT = '';
        fs.copyFileSync(image('M31CTX.COM'), disk('M31CTX.COM'));
        batch.push('M31CTX.COM >M31CTX.TXT', 'if not errorlevel 1 echo PASS>>M31CTX.TXT',
            'cd \\windows', 'copy SYSTEM.INI SYSTEM.ORG >nul', 'copy MINI.INI SYSTEM.INI >nul');
    }
    prepareCheck(c, version, slots);
    if (prelude) {
        for (const ext of ['.BIN','.INI']) fs.rmSync(disk(prelude+ext),{force:true});
        batch.push('cd \\windows', profiles ? 'win /s' : 'win /r', 'cd \\windows',
            'ren C:\\READY.BIN ' + prelude + '.BIN', 'del C:\\BOOT.BIN',
            'copy PROGMAN.INI C:\\' + prelude + '.INI >nul');
        if (profiles) batch.push('copy SYSTEM.ORG SYSTEM.INI >nul');
        batch.push('echo ' + prelude + '-EXIT', 'pause >nul');
    }
    fs.rmSync(disk('STD.TXT'), {force:true});
    batch.push('cd \\windows', 'win /s', 'cd \\windows', 'echo RETURNED>C:\\STD.TXT');
    if (profiles) batch.push(...restarts(win));
    batch.push('if exist WIN386.SWP goto failed', 'cd \\', 'echo STANDARD-EXIT', ':failed');
    fs.writeFileSync(disk('RUN.BAT'), [...batch, ''].join('\r\n'));

    return async ui => {
        await ui.send('run.bat\r');
        if (prelude) {
            await runCheck(ui,version,profiles);
            const marker = prelude + '-EXIT';
            await ui.until(marker, async () => fs.existsSync(disk(prelude+'.INI')) && (await ui.screen()).includes(marker));
            await ui.selectWindow(frame => frame.includes(marker));
            await ui.tap(28,131073);
        }
        await runCheck(ui,version);
        await ui.until('standard exit', async () => {
            const screen = await ui.screen();
            return screen.includes('STANDARD-EXIT') && screen.endsWith('C:\\>');
        });
        assert.equal(text(disk('STD.TXT')).trim(), 'RETURNED');
        assert(!fs.existsSync(win('WIN386.SWP')));
        for (const file of [win('PROGMAN.INI'), ...(prelude ? [disk(prelude+'.INI')] : [])]) {
            const groups = text(file);
            assert(!groups.includes('\0'));
            assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, version==='30' ? 3 : 4);
        }
        if (version==='30') readReady(disk('REAL.BIN'), 'r');
        readReady(disk('READY.BIN'), 's', profiles);
        if (profiles) {
            assert.deepEqual(text(disk('M31CTX.TXT')).trim().split(/\r?\n/), ['M31CTX:PRESERVED-ALL-32BIT-GPRS', 'PASS']);
            readReady(disk('MINI.BIN'), 's', true);
            for (const [name,saved] of [['SYSTEM','SYSTEM.ORG'],['WIN','WINDOWS.SAV']])
                assert.deepEqual(fs.readFileSync(win(name+'.INI')), fs.readFileSync(win(saved)));
            checkSessions(win,addon);
        }
        console.log('PASS Win'+version, prelude ?? '', 'standard mode and DOS return');
    };
}
