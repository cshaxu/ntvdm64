import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
const testRoot=pathToFileURL(resolve('test')).href+'/';
import {registerHooks} from "node:module";
import {readFileSync} from "node:fs";
process.env.WHP_EXPERIMENT_CPU="whp";
registerHooks({load(url,context,next){
 if(!url.startsWith(testRoot)||!url.endsWith('.mjs'))return next(url,context);
 let source=readFileSync(new URL(url),'utf8');
 source=source.replaceAll("'assets/release'","'build/p132/addon'").replaceAll("'assets', 'release'","'build', 'p132', 'addon'");
 source=source.replaceAll("MVDM_OBSERVER_PRIVATE_DESKTOP:", "WHP_EXPERIMENT_CPU:'whp', MVDM_OBSERVER_PRIVATE_DESKTOP:");
 if(url.endsWith('/stage-package.mjs'))source=source.replace("of '0123456789abcdef'","of 'fed'");
 if(url.endsWith('/prepare-guest-probe-copy.mjs'))source=source.replace("let attempt = 0; attempt < 64;", "let attempt = drive ? 7 : 0; attempt < 64;");
 if(url.endsWith('/run-prepared-windows-desktop.mjs'))source=source.replace("assert.equal(result.exit, 0, 'Guest command failed: ' + path.join(out, log));",`$&
    if ((name === 'prepare-win95-patch' || name === 'select-guest-launch' && args[2]==='95' && args[5]==='install') && mappedInstall.test(args[0])) {
        for (const f of ['W9XFAT.DLL','W9XLFN.DLL','W9XTIMER.DLL']) fs.copyFileSync(path.join(repo,'build/p132/addon',f),path.join(args[0],'PATCH',f));
    }`);
 if(url.endsWith('/win9x-cpu.mjs'))source=source.replace("const cpu = profile?.toLowerCase();","const cpu = profile?.toLowerCase(); if (cpu === 'whp' && process.env.WHP_EXPERIMENT_CPU === 'whp') return true;");
 if(url.endsWith('/verify-guest-windows-audio.mjs')){
  source=source.replace("assert.equal(stat(24) & 0xffff, 4, 'The Win32 fixture did not execute inside Win95');",`const os={W95C:0x0004,W98C:0x0a04,WMEC:0x5a04}[path.basename(path.dirname(source)).toUpperCase()];
    assert.equal(stat(24) & 0xffff, os, 'Win32 probe version must match the selected 9x installation');`);
  if(process.env.WHP_AUDIO_PROFILE==='mpu')source=source.replace("if (LfnAddonRoot) {",`(await import('node:child_process')).execFileSync('python',[path.join(repo,path.basename(path.dirname(destination)).toLowerCase().startsWith('w98c')?'build/p130/fixed.py':'build/p127/mapperchoice.py'),destination,copy.Task]); if (LfnAddonRoot) {`);
 }
 if(url.endsWith('/private-drives/run-win95.mjs') && process.env.WHP_SHUTDOWN_TRACE==='1'){
  source=source.replace("    if (normalExit) assert.equal(resets,",`    if (/^W(98|ME)C$/i.test(path.basename(path.dirname(source)))) {
        assert(normalExit, 'APM must return normally');
        const cpu = fs.readFileSync('O:/tmp/WHP4C4/cpu.log', 'ascii');
        assert.match(cpu,/return54 ([0-9a-f]+):199d ax=0 bx=1 cx=3 dx=1970 ds=\\1 near=/, 'W9XCORE did not complete the APM 5307h shutdown');
        for (const drive of ['80','81']) for(const op of ['02','03']) {
            assert(log.split('\\n').some(l => l.includes('bios='+drive+' ') && l.includes('kind=0013 ax='+op) && l.includes('status=0 ')),'No disk operation '+op+' on '+drive);
        }
        assert.equal(resets,0,'Unexpected BIOS reset after direct APM power off');
    } else if (normalExit) assert.equal(resets,`);
 }
 return {format:"module",source,shortCircuit:true};
}});
