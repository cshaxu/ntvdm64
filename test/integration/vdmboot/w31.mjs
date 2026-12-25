import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {hashFile} from '../../support/fixture-process.mjs';

import {install,finish} from './win31-install.mjs';

export default async function ({c,logs,boot}) {
    const kit = path.join(c,'KIT'), win = path.join(c,'WINDOWS'), system = path.join(win,'SYSTEM');
    assert(!fs.existsSync(win));
    const startup = ['CONFIG.SYS','AUTOEXEC.BAT','IO.SYS','MSDOS.SYS','COMMAND.COM'];
    const before = startup.map(n=>hashFile(path.join(c,n)));
    await boot('install',install);
    assert.deepEqual(startup.map(n=>hashFile(path.join(c,n))),before);
    const files = {};
    for (const n of ['KRNL286.EXE','KRNL386.EXE','WIN386.EXE']) {
        const expanded=path.join(logs,n);
        execFileSync('expand.exe',[path.join(kit,n.slice(0,-1)+'_'),expanded],{windowsHide:true});
        files[n]=hashFile(path.join(system,n));
        assert.equal(files[n],hashFile(expanded),n);
        fs.unlinkSync(expanded);
    }
    for (const n of ['WIN.COM','MAIN.GRP','ACCESSOR.GRP','GAMES.GRP','STARTUP.GRP'])
        assert(fs.statSync(path.join(win,n)).size>0,n);
    finish({c,logs},files);
}
