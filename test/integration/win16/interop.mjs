import { guestMedia } from '../../support/test-media.mjs';
import { win16Image } from './images.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { machine } from '../../support/pe-image.mjs';
import { assertBatchJournal } from '../../support/batch-journal.mjs';

// The same NE file has a DOS stub and a Win16 program. A real WOW callback
// validates the route and the guest's nested Pascal/CDECL calls on return.
function callbacks(file) {
    const data = fs.readFileSync(file);
    assert.equal(data.length, 3 * 18);
    for (const [step, calls, freed] of [[0, 0, 0], [1, 3, 0], [2, 3, 3]]) {
        const row = data.subarray(step * 18);
        assert.equal(row.toString('ascii', 0, 4), 'GEN1');
        assert.deepEqual(Array.from({length: 6}, (_, i) => row.readUInt16LE(4 + i * 2)),
            [step, 0, calls, Number(step !== 0), Number(step !== 0), freed]);
    }
}

async function oldApp(bin, launcher, env, dir) {
    const start = performance.now();
    const file = name => path.join(dir, name);
    assert.equal(hashFile(path.join(bin, 'WINOLDAP.MOD')), guestMedia.files.find(row => row.path === 'WINNT/SYSTEM32/WINOLDAP.MOD').sha256.toUpperCase());
    const result = await runOwned(launcher, ['--wait', guestPayload(dir, win16Image('WOACALL.EXE'))],
        {cwd: dir, env, timeout: 45000});
    assert.equal(result.exit, 0, result.stderr);
    const launch = fs.readFileSync(file('RESULT.BIN'));
    assert.equal(launch.length, 8);
    assert.equal(launch.toString('ascii', 0, 4), 'WOA1');
    assert(launch.readUInt16LE(4) > 31);
    assert.equal(launch.readUInt16LE(6), 0);
    assert.equal(fs.readFileSync(file('CHILD.TXT'), 'ascii').trim(), 'WOA-NATIVE');
    console.log('Win16 oldapp ms', Math.round(performance.now() - start));
}

// Each CMD width must actually launch a Win16 program. Keep the return
// trip through WINOLDAP, the alternate DOS route and the batch tail in
// that same invocation. Distinct folders prevent stale receipts.
const { PackageRoot, Observer } = fixtureOptions(['PackageRoot', 'Observer']);
const observer = fs.realpathSync(Observer);
await withPhysicalRuntimeStage(PackageRoot, observer, async (cwd, bin) => {
    const env = { ...process.env, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    const launcher = path.join(bin, 'run16.exe');
    for (const [bits, system, arch] of [[32, 'SysWOW64', 'x86'], [64, 'System32', 'AMD64']]) {
        const dir = path.join(cwd, 'W' + bits);
        fs.mkdirSync(dir);
        const file = name => path.join(dir, name);
        const script = (name, lines) => fs.writeFileSync(file(name), lines.join('\r\n') + '\r\n', 'ascii');
        const host = (...parts) => path.join(repo, 'assets/test/host', ...parts);
        if (bits === 32) await oldApp(bin, launcher, env, dir);
        const start = performance.now();
        const dual = guestPayload(dir, win16Image('DUAL.EXE'));
        // The WOW worker is already running by the time BRIDGE.BAT starts.
        // DUAL calls LoadLibraryEx32W("GENHOST.DLL") in its own DOS CWD.
        fs.copyFileSync(host('GENHOST.DLL'), file('GENHOST.DLL'), fs.constants.COPYFILE_EXCL);

        // Exercise the explicit launcher from a real COMMAND batch as well
        // as the implicit native path. The stub and NE have separate receipts.
        const wide = bits === 64;
        if (wide) script('LEGACY.BAT', [
            '@echo off',
            'echo BEGIN>>FLOW.TXT',
            'RUN16.EXE --wait "' + dual + '"',
            'if errorlevel 1 goto end',
            'echo COMMAND>>FLOW.TXT',
            ':end'
        ]);
        script('BRIDGE.BAT', [
            '@echo off',
            '>FLOW.TXT echo %PROCESSOR_ARCHITECTURE%',
            ...(wide ? ['RUN16.EXE --wait COMMAND.COM /c LEGACY.BAT', 'if not exist GENPROBE.BIN exit /b 43', 'ren GENPROBE.BIN LEGACY.BIN'] : []),
            '"' + host('forcedos-parent.exe') + '" "' + dual + '"' + (wide ? ' 0x2000 ROUTE.TXT sequence' : ' 0 ROUTE.TXT ansi'),
            'if errorlevel 1 exit /b 44',
            '"' + host(wide ? 'x64' : 'x86', 'mixed-batch-cui.exe') + '" FLOW.TXT FINAL 19'
        ]);
        const cmd = path.join(env.SystemRoot, system, 'cmd.exe');
        assert.equal(machine(cmd), wide ? 0x8664 : 0x14c);
        const run = await runOwned(launcher, ['--wait', cmd, '/d', '/c', 'BRIDGE.BAT'],
            {cwd: dir, env, timeout: 45000});
        assert.equal(run.exit, 19, arch + ' ' + run.stderr);
        assertBatchJournal(fs.readFileSync(file('FLOW.TXT'), 'utf8').trimEnd().split(/\r?\n/),
            [arch, ...(wide ? ['BEGIN', 'COMMAND'] : []), 'FINAL|bits=' + bits + '|arg=|hook=1']);
        const route = fs.readFileSync(file('ROUTE.TXT'), 'ascii');
        assert.equal(route.match(/FORCEDOS_STUB_MARKER/g)?.length ?? 0, wide ? 1 : 0);
        if (wide) callbacks(file('LEGACY.BIN'));
        callbacks(file('GENPROBE.BIN'));
        console.log('Win16 interop', arch, 'ms', Math.round(performance.now() - start));
    }
}, {retireOwnedUsers: true});
