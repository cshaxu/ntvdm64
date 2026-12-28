import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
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

// Each CMD width must actually launch a Win16 program. Keep the return
// trip through WINOLDAP, the alternate DOS route and the batch tail in
// that same invocation. Distinct folders prevent stale receipts.
const { PackageRoot, Observer, OutputRoot } = fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot']);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const out = file => path.join(root, file);
const observer = fs.realpathSync(Observer);
const tool = file => path.join(repo, 'build/.ninja/fixtures-x86', file);
await withPhysicalRuntimeStage(PackageRoot, observer, async (cwd, bin) => {
    const env = { ...process.env, ...privateDesktop, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    const launcher = path.join(bin, 'run16.exe');
    for (const [bits, system, arch] of [[32, 'SysWOW64', 'x86'], [64, 'System32', 'AMD64']]) {
        const start = performance.now();
        const dir = path.join(cwd, 'W' + bits);
        fs.mkdirSync(dir);
        const file = name => path.join(dir, name);
        const script = (name, lines) => fs.writeFileSync(file(name), lines.join('\r\n') + '\r\n', 'ascii');
        const copy = (source, name) => fs.copyFileSync(source, file(name), fs.constants.COPYFILE_EXCL);
        if (bits === 32) {
            assert.equal(hashFile(path.join(bin, 'WINOLDAP.MOD')), '506718E946B08B485E637DCCD62BD786B242618045DFD2F51E8FD6DE830A29DD');
            copy(tool('guest-probes/win16/WOACALL.EXE'), 'WOACALL.EXE');
            const receipt = out('winexec.txt');
            const result = await runOwned(observer, [launcher, dir, receipt, '--wait', file('WOACALL.EXE'),
                '--observation-timeout-ms', '40000'], {cwd: dir, env, stdout: receipt + '.out', timeout: 45000});
            assert.equal(result.exit, 0);
            const status = fs.readFileSync(receipt, 'utf8');
            assert.match(status, /^result=exited\r?$/m);
            assert.match(status, /^exit=0x00000000\r?$/m);
            const launch = fs.readFileSync(file('RESULT.BIN'));
            assert.equal(launch.length, 8);
            assert.equal(launch.toString('ascii', 0, 4), 'WOA1');
            assert(launch.readUInt16LE(4) > 31);
            assert.equal(launch.readUInt16LE(6), 0);
            assert.equal(fs.readFileSync(file('CHILD.TXT'), 'ascii').trim(), 'WOA-NATIVE');
        }
        copy(tool('guest-probes/forcedos/DUAL.EXE'), 'DUAL.EXE');
        copy(tool('guest-probes/generic-normal/GENHOST.DLL'), 'GENHOST.DLL');
        copy(tool('forcedos-parent.exe'), 'PARENT.EXE');
        copy(tool(bits === 32 ? 'mixed-batch-cui.exe' : '../fixtures-x64/mixed-batch-cui.exe'), 'FINAL.EXE');

        // Exercise the explicit launcher from a real COMMAND batch as well
        // as the implicit native path. The stub and NE have separate receipts.
        const wide = bits === 64;
        if (wide) script('LEGACY.BAT', [
            '@echo off',
            'echo BEGIN>>FLOW.TXT',
            'RUN16.EXE --wait DUAL.EXE',
            'if errorlevel 1 goto end',
            'echo COMMAND>>FLOW.TXT',
            ':end'
        ]);
        script('BRIDGE.BAT', [
            '@echo off',
            '>FLOW.TXT echo %PROCESSOR_ARCHITECTURE%',
            ...(wide ? ['RUN16.EXE --wait COMMAND.COM /c LEGACY.BAT', 'if not exist GENPROBE.BIN exit /b 43', 'ren GENPROBE.BIN LEGACY.BIN'] : []),
            'PARENT.EXE "' + file('DUAL.EXE') + '"' + (wide ? ' 0x2000 ROUTE.TXT sequence' : ' 0 ROUTE.TXT ansi'),
            'if errorlevel 1 exit /b 44',
            'FINAL.EXE FLOW.TXT FINAL 19'
        ]);
        const cmd = path.join(env.SystemRoot, system, 'cmd.exe');
        assert.equal(machine(cmd), wide ? 0x8664 : 0x14c);
        const report = out('bridge' + bits + '.txt');
        const run = await runOwned(observer, [launcher, dir, report, '--wait', cmd, '/d', '/c', 'BRIDGE.BAT',
            '--observation-timeout-ms', '45000'], {cwd: dir, env, stdout: report + '.stdout', timeout: 55000});
        assert.equal(run.exit, 0, report);
        const log = fs.readFileSync(report, 'utf8');
        assert.match(log, /^result=exited\r?$/m);
        assert.match(log, /^exit=0x00000013\r?$/im);
        assertBatchJournal(fs.readFileSync(file('FLOW.TXT'), 'utf8').trimEnd().split(/\r?\n/),
            [arch, ...(wide ? ['BEGIN', 'COMMAND'] : []), 'FINAL|bits=' + bits + '|arg=|hook=1']);
        const route = fs.readFileSync(file('ROUTE.TXT'), 'ascii');
        assert.equal(route.match(/FORCEDOS_STUB_MARKER/g)?.length ?? 0, wide ? 1 : 0);
        if (wide) callbacks(file('LEGACY.BIN'));
        callbacks(file('GENPROBE.BIN'));
        console.log('Win16 interop', arch, 'ms', Math.round(performance.now() - start));
    }
}, {retireOwnedUsers: true});
