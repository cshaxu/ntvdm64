import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';

export const drivers = ['W9XTIMER.386', 'W9XLFN.386', 'INSIGNIA.386', 'MLTITASK.386'];
export const dlls = ['W9XTIMER.DLL', 'W9XLFN.DLL'];
export const kit = path.join(repo, 'tools/win9x-setup');

export function runSetupScript(cwd, script, ...answers) {
    // CMD SET /P can consume both piped lines on its first read.
    const input = answers.join('\r\n')+'\r\n';
    const file = path.join(cwd,'answers.txt');
    if (answers.length > 1) fs.writeFileSync(file,input,{flag:'wx'});
    const fd = answers.length > 1 ? fs.openSync(file,'r') : undefined;
    try {
        execFileSync(process.env.ComSpec, ['/d','/c',script], {
            cwd, encoding:'utf8', timeout:120000,
            ...(fd===undefined ? {input} : {stdio:[fd,'pipe','pipe']})
        });
    } finally {
        if (fd!==undefined) { fs.closeSync(fd); fs.unlinkSync(file); }
    }
}

export function configureWindows(runtime, media, disk, guest) {
    // The guest can write KIT. Only run the host script and tool supplied by this build.
    const script = path.join(media,'PATCH/SETUP.CMD');
    assert.equal(hashFile(script),hashFile(path.join(kit,'SETUP.CMD')));
    assert.equal(hashFile(path.join(media,'PATCH/INI.EXE')),hashFile(path.join(repo,'assets/release/INI.EXE')));
    runSetupScript(runtime,script,disk,guest);
}
