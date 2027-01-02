import assert from 'node:assert/strict';
import path from 'node:path';
import { ownedDesktop } from '../../support/integration-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { runConsole } from '../observation/console-receipt.mjs';

// One owned DOS boot. Setup may return to DOS, reboot, or finish at the
// safe power-off screen. Only the last case needs observer retirement.
export function setupSession({PackageRoot, Observer, DriveRoot}, timeout, exit, interact) {
    return withPhysicalRuntimeStage(PackageRoot, Observer, async (cwd,bin,_retire,_empty,frontendPid,trace) => {
        const stop = new AbortController();
        let desktop, finished = false;
        const task = runConsole(Observer, [path.join(bin,'run16.exe'),cwd,'-','--id='+process.pid,
            'VDMBOOT.COM',DriveRoot,'--dedicated-console','--observation-timeout-ms',String(timeout)], {
            cwd, timeout:timeout+15000, signal:stop.signal,
            env:{...process.env,...ownedDesktop,MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')},
            onSpawn:pid=>desktop='NTVDMConsoleTest-'+pid
        });
        const done = () => finished;
        const ended = () => { finished = true; };
        const settled = task.then(ended,ended);
        try {
            await interact({observer:Observer,frontendPid,trace,getDesktop:()=>desktop,done});
            if (exit !== undefined) {
                const result = await task;
                assert.equal(result.exit,0,result.stderr);
                assert.match(result.stdout,/^result=exited\r?$/m);
                assert.equal(parseInt(/^exit=0x([a-f0-9]+)\r?$/im.exec(result.stdout)?.[1],16),exit,result.stdout);
            }
        } finally {
            if (!finished) stop.abort();
            await settled;
        }
    }, {retireOwnedUsers:true});
}
