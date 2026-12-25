import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { hashFile, repo } from '../../support/fixture-process.mjs';

function verifyInstallation(c, logs) {
    const windows = path.join(c, 'WINDOWS');
    const system = path.join(windows, 'SYSTEM');
    const kit = path.join(c, 'KIT');
    const installed = fs.readFileSync(path.join(windows, 'SYSTEM.INI'), 'latin1');
    const enhanced = /^\[386Enh\][^\n]*\n([^\[]*)/im.exec(installed)[1];
    assert.match(installed, /^mouse\.drv=mouse\.drv\s*$/im);
    assert.doesNotMatch(enhanced, /^paging\s*=\s*(0|off|false|no)\s*$/im);
    for (const driver of ['INSIGNIA.386', 'MLTITASK.386']) {
        assert.equal(enhanced.split(/\r?\n/).filter(row => row.trim().toUpperCase() === 'DEVICE=' + driver).length, 1);
    }
    for (const file of ['MOUSE.DRV','INSIGNIA.386','MLTITASK.386'])
        assert.equal(hashFile(path.join(system, file)), hashFile(path.join(repo,'assets/release',file)),file);
    for (const file of ['KERNEL.EXE','KRNL286.EXE','KRNL386.EXE','WIN386.EXE','DOSX.EXE']) {
        const original = path.join(logs, file);
        execFileSync('expand.exe',[path.join(kit,file),original],{windowsHide:true});
        assert.equal(hashFile(path.join(system,file)),hashFile(original),file);
        fs.unlinkSync(original);
    }
    for (const file of fs.readdirSync(c,{recursive:true}))
        assert(!/^(SFTCON|KRNLEXEC)\.SYS$/i.test(path.basename(file)),file);
    assert(fs.statSync(path.join(windows,'WIN.COM')).size > 0);
    assert(fs.readdirSync(windows).filter(file => /\.grp$/i.test(file)).length >= 3);
    assert.doesNotMatch(installed, /\0|sftcon|krnlexec|\\kit\\/i);
    const groups = fs.readFileSync(path.join(windows, 'PROGMAN.INI'), 'latin1');
    for (const name of ['ACCESSOR', 'GAMES', 'MAIN'])
        assert(groups.includes('C:\\WINDOWS\\' + name + '.GRP'), name);
    fs.copyFileSync(path.join(windows,'SYSTEM.INI'),path.join(logs,'installed.ini'));
    fs.rmSync(kit, {recursive:true});
}

// Sample the English SETUP text only, avoiding the pointer and focus rectangle.
function ink(b, x, y, w, h) {
    let total = 0;
    for (let row = y; row < y + h; row++)
        for (let col = x; col < x + w; col++)
            if (b[54 + 4 * (640 * row + col)] === 0) total++;
    return total;
}

export default async function({ c, logs, boot }) {
    const startup = ['CONFIG.SYS', 'AUTOEXEC.BAT', 'IO.SYS', 'MSDOS.SYS', 'COMMAND.COM'];
    const bootFiles = () => startup.map(file => hashFile(path.join(c, file)));
    const before = bootFiles();
    await boot('install', async ({ command, until, tap, shot, shutdown, screen }) => {
        const dialog = (name, ready) => until(name, () => {
            let b;
            try { b = shot(name); } catch { return false; }
            return b.length === 1228854 && ready(b);
        }, 90000);
        await command('C:\\>', 'cd kit');
        await command('C:\\KIT>', 'setup');
        await command(/Welcome to Setup\.[\s\S]*ENTER=Continue/i, '');
        await command(/Setup is ready to install Windows[\s\S]*C:\\WINDOWS[\s\S]*ENTER=Continue/i, '');
        await command(/Video Seven VGA with 512K[\s\S]*Microsoft, or IBM PS\/2[\s\S]*No Changes:[\s\S]*ENTER=Continue/, '');
        const options = (b, checked) => ink(b, 200, 205, 271, 20) === 969 &&
            [190, 214, 238].every(y => ink(b, 187, y, 1, 1) === checked);
        await dialog('options', b => options(b, 1));
        tap(57, 32);
        tap(15, 9);
        tap(57, 32);
        tap(15, 9);
        tap(57, 32);
        await dialog('no-printer-scan-docs', b => options(b, 0));
        tap(28, 13);
        await dialog('configure', b => ink(b, 115, 130, 312, 26) === 1791 && ink(b, 138, 210, 1, 1));
        tap(80, 40);
        tap(80, 40);
        await dialog('configure-later', b => ink(b, 138, 250, 1, 1) && !ink(b, 138, 210, 1, 1));
        tap(28, 13);
        await dialog('backup', b => ink(b, 150, 130, 300, 40) === 2228);
        tap(32, 68, true);
        await dialog('installed', b => ink(b, 155, 130, 190, 19) === 576);
        // Space activates the Return to DOS button on release, before the GUI disappears.
        tap(15, 9);
        tap(57, 32);
        await command('C:\\WINDOWS>', 'type progman.ini');
        await until('DOS return', () => /type progman\.ini[\s\S]*C:\\WINDOWS>$/i.test(screen()));
        fs.writeFileSync(path.join(logs, 'groups.txt'), screen());
        await shutdown('C:\\WINDOWS>');
    });
    assert.deepEqual(bootFiles(), before);
    verifyInstallation(c, logs);
    fs.cpSync(c, path.join(logs, 'installed'), {recursive:true});
}
