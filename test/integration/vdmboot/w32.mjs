import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {hashFile} from '../../support/fixture-process.mjs';
import {install,finish} from './win31-install.mjs';

export default async function ({c,logs,boot}) {
    const kit = path.join(c,'KIT'), win = path.join(c,'WINDOWS'), system = path.join(win,'SYSTEM');
    assert(!fs.existsSync(win));
    const dos = ['IO.SYS','MSDOS.SYS','COMMAND.COM'];
    const before = dos.map(n=>hashFile(path.join(c,n)));
    await boot('install', ops=>install(ops,true));
    assert.deepEqual(dos.map(n=>hashFile(path.join(c,n))),before);
    for (const n of ['WIN.COM','CMAINGRP.GRP','CACCESOR.GRP','CGAMESGR.GRP','CSTARTUP.GRP'])
        assert(fs.statSync(path.join(win,n)).size>0,n);

    // The original Chinese SETUP personalizes USER.EXE. The other uncompressed
    // payloads must survive copying exactly, including both multi-part fonts.
    const files = {};
    for (const n of ['KRNL286.EXE','KRNL386.EXE','WIN386.EXE','SIMHEI.TTF','SIMSUN.TTF']) {
        files[n]=hashFile(path.join(system,n));
        assert.equal(files[n],hashFile(path.join(kit,n)),n);
    }
    finish({c,logs},files);
}
