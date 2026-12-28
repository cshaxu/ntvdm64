import { shortPattern, shortSlot } from '../../support/output-path.mjs';
// Private installed-copy fixtures need all paired images and the matching launcher.
// JS also records the actual binary identities alongside the guest evidence.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {cmdLine, hashFile, repo} from '../../support/fixture-process.mjs';

export async function stageWin9x(stage, win, addon, core, run) {
    const patch = path.join(win, 'PATCH');
    assert.equal(path.dirname(path.dirname(fs.realpathSync(win))).toLowerCase(),
        path.dirname(path.dirname(win)).toLowerCase());

    assert.match(stage, shortSlot);
    assert.equal(fs.realpathSync(patch).toLowerCase(), patch.toLowerCase());
    const files = ['w9xcore.sys', 'w9xcore.386', 'W9XFAT.SYS', 'W9XFAT.DLL',
        'w9xlfn.386', 'W9XLFN.DLL', 'w9xtimer.386', 'W9XTIMER.DLL', 'INSIGNIA.386', 'MLTITASK.386'];
    const images = files.map(name => {
        const from = core && name === 'w9xcore.sys' ? core : path.join(addon, name);
        const to = path.join(patch, name);
        fs.copyFileSync(from, to);
        const sha256 = hashFile(to);
        assert.equal(sha256, hashFile(from));
        return {name, sha256};
    });
    retireCopiedDrivers(patch);
    const configure = path.join(patch, 'DRVCFG.CMD');
    fs.copyFileSync(path.join(repo, 'tools/common/drvcfg.cmd'), configure);
    const script = fs.readFileSync(path.join(repo, 'tools/win95-setup/WIN.CMD'), 'latin1');
    const entry = /^call run16 (?="%PATCH%WIN\.PIF")/gm;
    assert.equal(script.match(entry)?.length, 1, 'Expected one root launch in WIN.CMD');
    fs.writeFileSync(path.join(patch, 'WIN.CMD'), script.replace(entry, 'call run16 --id=' + process.pid + ' '), 'latin1');
    const ini = path.join(win, 'SYSTEM.INI'), output = path.join(stage, 'configured.ini');
    const settings = 'on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386';
    await run(process.env.ComSpec, ['/d','/s','/c',cmdLine(configure,
        [ini,output,path.join(patch, 'INI.EXE'),'install','C:\\WINDOWS',settings])], 'configure', {windowsVerbatimArguments:true});
    fs.copyFileSync(output, ini);
    return images;
}

// Only the integration staging helpers may retire files in a fresh private copy.
export function retireCopiedDrivers(patch) {
    const actual = fs.realpathSync(patch);
    assert.match(actual, new RegExp(String.raw`^${shortPattern}\\[a-z0-9_.-]+\\(?:(?:drivec\\)?WINDOWS\\)?PATCH$`, 'i'));
    assert.equal(actual.toLowerCase(), path.resolve(patch).toLowerCase());
    for (const file of ['compat95.sys','rmmcmp95.386','ioscmp95.386','pdbcmp95.386',
        'fatcmp95.sys','fatcmp95.dll','lfncmp95.386','lfncmp95.dll','tmrcmp98.386','tmrcmp98.dll']) {
        const old = path.join(patch, file);
        if (fs.existsSync(old)) fs.unlinkSync(old);
    }
}
