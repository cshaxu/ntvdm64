import assert from 'node:assert/strict';
import path from 'node:path';
import { ownedDesktop } from '../../support/integration-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { runConsole } from '../observation/console-receipt.mjs';

// One owned DOS boot. Setup may return to DOS, reboot, or finish at the
// safe power-off screen. Only the last case needs observer retirement.
export function setupSession({PackageRoot, Observer, DriveRoot, visible}, timeout, exit, interact) {
    return withPhysicalRuntimeStage(PackageRoot, Observer, async (cwd,bin,_retire,_empty,frontendPid,trace) => {
        const stop = new AbortController();
        let desktop, finished = false;
        const env={...process.env,...ownedDesktop,MVDM_OBSERVER_SERIAL_NTVDM:path.join(bin,'ntvdm.exe')};
        if (visible) env.MVDM_OBSERVER_SHOW_SETUP=process.env.NTVDM_SUITE_DESKTOP;
        if (timeout === null) env.MVDM_OBSERVER_WAIT_FOR_EXIT='1';
        const task = runConsole(Observer, [path.join(bin,'run16.exe'),cwd,'-','--id='+process.pid,
            path.join(bin,'VDMBOOT.COM'),DriveRoot,'--dedicated-console',...(timeout === null ? [] : ['--observation-timeout-ms',String(timeout)])], {
            cwd, timeout:timeout === null ? null : timeout+15000, signal:stop.signal, env,
            onSpawn:pid=>desktop=visible?'Default':'NTVDMConsoleTest-'+pid
        });
        const done = () => finished;
        const ended = () => { finished = true; };
        const settled = task.then(ended,ended);
        try {
            const next = await interact({observer:Observer,frontendPid,trace,getDesktop:()=>desktop,done}).catch(async error=>{
                if (finished) {
                    const result = await task;
                    throw Error(`Setup exited before ${error.message} (observer ${result.exit})\n${result.stdout}\n${result.stderr}`, {cause:error});
                }
                throw error;
            });
            if (next === 'restart') exit = 35;
            if (exit !== undefined) {
                const result = await task;
                assert.equal(result.exit,0,result.stderr);
                assert.match(result.stdout,/^result=exited\r?$/m);
                const code = parseInt(/^exit=0x([a-f0-9]+)\r?$/im.exec(result.stdout)?.[1],16);
                assert.equal(code,exit,'Setup returned '+code+', expected '+exit+'\n'+result.stdout);
            }
            return next;
        } finally {
            if (!finished) stop.abort();
            await settled;
        }
    }, {retireOwnedUsers:true});
}
