import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { execFileSync } from '../../support/integration-process.mjs';
import { verifyPixels } from './pixels.mjs';

const image = name => path.join(repo, 'assets/test', name);
const create = (file, bytes) => fs.writeFileSync(file, bytes, { flag: 'wx' });
const text = file => fs.readFileSync(file, 'latin1');
const iniSet = (addon, from, to, ...args) =>
    execFileSync(addon('INI.EXE'), [from, to, 'set', ...args], { timeout: 30000 });

export function prepareCheck(c, version, fields) {
    const file = fs.readFileSync(image(version === '31' ? 'PATINV.EXE' : 'W31CHECK.EXE'));
    // Windows 3.0 requires the NE target version to match its loader.
    if (version === '30') file.writeUInt16LE(0x300, file.readUInt32LE(60) + 62);
    for (const [key, value] of Object.entries(fields)) {
        const slot = file.indexOf('@W31_' + key + '@');
        assert(slot >= 0 && value.length < 128, key);
        if (value.endsWith('.BIN')) assert(!fs.existsSync(path.join(c, value.slice(3))), value);
        file.fill(0, slot, slot + 128).write(value, slot, 'ascii');
    }
    create(path.join(c, 'CHECK.EXE'), file);
}

export function readReady(file, mode) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, 10, file);
    assert.equal(bytes.toString('ascii', 0, 4), 'W31C', file);
    const flags = bytes.readUInt32LE(4);
    const hwnd = bytes.readUInt16LE(8);
    assert(hwnd && (flags & 48) === { r: 0, s: 16, 3: 32 }[mode], file);
    return { hwnd, flags };
}

export async function runCheck({ until, input, tap, type, shot }, version, mini = false) {
    const wait = (label, matches) => until(label, async () => {
        const frame = await shot(label);
        return frame.length === 640 * 480 * 4 + 54 &&
            matches((x, y) => frame.readUInt32LE((640 * y + x) * 4 + 54) & 0xffffff);
    }, label === 'desktop' ? 60000 : 30000);
    const click = (x, y) => input('--mouse', -1000, -1000, 0, 0, x, y, 0, 0, 0, 0, 1, 40, 0, 0, 0, 0);
    await wait('desktop', rgb => rgb(mini ? 68 : 64, 48) === 0 && rgb(150, 57) === (mini ? 0xa8 : 0xa4c8f0));
    await click(90, 79);
    await wait('file', rgb => mini ? rgb(88, 100) === 0xa8 : rgb(210, 109) >= 0xfcfcfc);
    await tap(19, 82);
    await wait('run', rgb => mini ? rgb(300, 160) === 0 : rgb(310, 112) === 0xa4c8f0);
    await type('\\CHECK.EXE', false);
    // Commit on mouse release so ExitWindows cannot swallow a pending key-up.
    await click(...{ 30: [232, 188], 31: [423, 144], 32: [465, 152] }[version]);
}

// Each restart must observe empty groups and a private set of receipts.
const sessions = [['DDE', 'DDEST', 's'], ['DDE', 'DDEEN', '3'], ['PROFILE', 'APIS3', '3']];
function restarts(win, addon) {
    assert(!fs.existsSync(win('PTEST.INI')));
    const template = win('RUNTEST.INI');
    assert(!fs.existsSync(template));
    iniSet(addon, win('WIN.INI'), template, 'windows', 'run', 'C:\\WINDOWS\\PATCH.EXE');
    const startup = fs.readFileSync(template);
    const commands = ['copy PROGMAN.INI GROUPS.SAV >nul', 'copy WIN.INI WINDOWS.SAV >nul'];
    for (const [task, folder, mode] of sessions) {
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
            create(win(folder + file), bytes);
        }
        commands.push('copy ' + folder + '.INI WIN.INI >nul', 'type nul >PROGMAN.INI',
            'echo START>' + folder + '\\START.TXT', 'win /' + mode,
            'echo RETURNED>C:\\WINDOWS\\' + folder + '\\EXIT.TXT', 'cd \\windows',
            'copy PROGMAN.INI ' + folder + ' >nul');
    }
    return [...commands, 'copy GROUPS.SAV PROGMAN.INI >nul', 'copy WINDOWS.SAV WIN.INI >nul'];
}

function checkSessions(win, logs, addon) {
    const parsed = new Map();
    for (const [task, folder, mode] of sessions) {
        const at = name => win(folder + '/' + name);
        assert.equal(text(at('EXIT.TXT')).trim(), 'RETURNED');
        assert.equal(fs.statSync(at('BOOT.BIN')).size, 0);
        const ready = readReady(at('READY.BIN'), mode);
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
        writeJson(path.join(logs, folder + '.json'), { task, mode, ...ready });
    }
    assert.equal(hashFile(win('GROUPS.SAV')), hashFile(win('PROGMAN.INI')));
}

export async function modes({ c, logs, boot, version, mode, addon, chain=false }) {
    const disk = file => path.join(c, file);
    const win = file => disk('WINDOWS/' + file);
    const profiles = version === '31' && mode === 's';
    const paired = version === '30';
    const selector = paired ? 's' : mode;
    if (profiles) {
        for (const name of ['SYSTEM', 'PROGMAN', 'WIN'])
            fs.copyFileSync(win(name + '.INI'), win(name + '.ORG'), fs.constants.COPYFILE_EXCL);
        const vga = path.join(process.env.NTVDM_TEMP, 'fixtures/media/pwin32/VGA.DRV');
        assert.equal(hashFile(vga), '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A');
        fs.copyFileSync(vga, win('SYSTEM/VGAMINI.DRV'), fs.constants.COPYFILE_EXCL);
        const config = path.join(logs, 'mini.ini');
        iniSet(addon, win('SYSTEM.INI'), config, 'boot', 'display.drv', 'VGAMINI.DRV');
        fs.copyFileSync(config, win('SYSTEM.INI'));
    }
    const slots = { BOOT_PATH: 'C:\\BOOT.BIN', READY_PATH: 'C:\\READY.BIN' };
    if (version === '31') Object.assign(slots, { PIXEL_PATH: 'C:\\PIXELS.BIN', NEXT: '' });
    prepareCheck(c, version, slots);
    const batch = ['@echo off'];
    if (profiles) {
        fs.copyFileSync(image('M31CTX.COM'), disk('M31CTX.COM'), fs.constants.COPYFILE_EXCL);
        assert(!fs.existsSync(disk('M31CTX.TXT')));
        batch.push('M31CTX.COM >M31CTX.TXT', 'if not errorlevel 1 echo PASS>>M31CTX.TXT');
    }
    assert(!fs.existsSync(disk('RETURN.TXT')) && !fs.existsSync(disk('BOX.TXT')));
    if (paired) {
        assert.equal(mode, 'r-s');
        assert(!fs.existsSync(disk('REAL.BIN')));
        batch.push('cd \\windows', 'win /r', 'cd \\windows', 'ren C:\\READY.BIN REAL.BIN',
            'del C:\\BOOT.BIN', 'copy PROGMAN.INI C:\\REAL.INI >nul',
            'echo REAL-EXIT', 'pause >nul');
    }
    if (profiles) {
        for (const name of ['MINI.BIN', 'MINIPIX.BIN', 'MINI.INI']) assert(!fs.existsSync(disk(name)));
        batch.push('cd \\windows', 'win /s', 'cd \\windows', 'ren C:\\READY.BIN MINI.BIN',
            'ren C:\\PIXELS.BIN MINIPIX.BIN', 'del C:\\BOOT.BIN', 'copy PROGMAN.INI C:\\MINI.INI >nul',
            ...['SYSTEM', 'PROGMAN', 'WIN'].map(name => 'copy ' + name + '.ORG ' + name + '.INI >nul'),
            'echo MINI-EXIT', 'pause >nul');
    }
    batch.push('cd \\windows', 'win /' + selector, 'echo RETURNED>C:\\RETURN.TXT');
    if (profiles) batch.push('cd \\windows', ...restarts(win, addon));
    if (chain) {
        assert(!profiles);
        for (const name of ['STD.INI','STD.TXT']) assert(!fs.existsSync(disk(name)));
        batch.push('cd \\windows', 'if exist WIN386.SWP goto failed',
            'copy PROGMAN.INI C:\\STD.INI >nul', 'ren C:\\RETURN.TXT STD.TXT',
            'copy C:\\ORIGGRP.INI PROGMAN.INI >nul', 'copy C:\\EDITOR.INI WIN.INI >nul',
            'copy VMTEST.EXE C:\\CHECK.EXE >nul', 'cd \\', 'echo STANDARD-EXIT', ':failed');
    } else batch.push('C:\\END.COM');
    create(disk('RUN.BAT'), [...batch, ''].join('\r\n'));
    const start = Date.now();
    const trace = profiles && process.env.NTVDM_TRACE_ENTRY;
    let last = start;
    function checkpoint(label) {
        if (!trace) return;
        const now = Date.now();
        console.log('Win31 desktop ' + label + ' ms ' + (now - last));
        last = now;
    }
    await boot('desktop', async ui => {
        checkpoint('DOS prompt');
        ui.send('run.bat\r');
        if (paired || profiles) {
            await runCheck(ui, version, profiles);
            checkpoint('mini File Run');
            const modeName = paired ? 'REAL' : 'MINI';
            const marker = modeName + '-EXIT';
            const groups = disk(modeName + '.INI');
            await ui.until(marker, () => fs.existsSync(groups) && ui.screen().includes(marker));
            checkpoint('mini return');
            if (profiles) {
                // Keep the same Window across the four subsequent boots.
                await ui.selectWindow(frame => frame.includes(marker));
                await ui.tap(28, 131073);
            } else ui.send('\r');
        }
        await runCheck(ui, version);
        checkpoint('installed File Run');
    });
    assert.equal(text(disk(chain?'STD.TXT':'RETURN.TXT')).trim(), 'RETURNED');
    assert(!fs.existsSync(win('WIN386.SWP')));
    for (const file of [chain?disk('STD.INI'):win('PROGMAN.INI'), ...(paired ? [disk('REAL.INI')] : profiles ? [disk('MINI.INI')] : [])]) {
        const groups = text(file);
        assert(!groups.includes('\0'));
        assert.equal(groups.match(/^Group\d+=.*\.GRP\s*$/gim)?.length, paired ? 3 : 4);
    }
    if (paired) writeJson(path.join(logs, 'real.json'), readReady(disk('REAL.BIN'), 'r'));
    const ready = readReady(disk('READY.BIN'), selector);
    if (profiles) {
        assert.deepEqual(text(disk('M31CTX.TXT')).trim().split(/\r?\n/), ['M31CTX:PRESERVED-ALL-32BIT-GPRS', 'PASS']);
        const mini = readReady(disk('MINI.BIN'), 's');
        const miniLogs = path.join(logs, 'mini');
        fs.mkdirSync(miniLogs);
        verifyPixels(disk('MINIPIX.BIN'), miniLogs, 'standard-mini-vga', mini.flags);
        writeJson(path.join(miniLogs, 'result.json'), mini);
        for (const name of ['SYSTEM', 'WIN']) assert.equal(hashFile(win(name + '.INI')), hashFile(win(name + '.ORG')));
        const returned = Date.now();
        checkSessions(win, logs, addon);
        if (trace) {
            let previous = start;
            const mark = (label, end) => {
                console.log('Win31 modes ' + label + ' ms ' + Math.round(end - previous));
                previous = end;
            };
            mark('mini', fs.statSync(disk('MINI.INI')).birthtimeMs);
            mark('installed', fs.statSync(disk('RETURN.TXT')).birthtimeMs);
            for (const [task, folder] of sessions) {
                const created = file => fs.statSync(win(folder + '/' + file)).birthtimeMs;
                mark(folder + ' prepare', created('START.TXT'));
                mark(folder + ' boot', created('BOOT.BIN'));
                mark(folder + ' probe', created(task === 'PROFILE' ? 'APITEST.BIN' : 'DDE.BIN'));
                mark(folder + ' exit', created('EXIT.TXT'));
            }
            mark('teardown', returned);
            mark('validation', Date.now());
        }
    }
    if (version === '31') verifyPixels(disk('PIXELS.BIN'), logs, 'standard-installed', ready.flags);
    writeJson(path.join(logs, 'result.json'), { version, mode: paired ? selector : mode, ...ready });
}
