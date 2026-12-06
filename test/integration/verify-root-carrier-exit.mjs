import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, runOwned } from '../observation/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../observation/guest-archive.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { Observer, DirectObserver, PackageRoot, ReportPrefix, SelectedCases } =
    fixtureOptions(['Observer', 'DirectObserver', 'PackageRoot', 'ReportPrefix'], ['SelectedCases']);
const observer = fs.realpathSync(Observer);
const direct = fs.realpathSync(DirectObserver);
const prefix = buildOwnedPath(ReportPrefix);
const nativeMarker = 'Microsoft Windows';
const dosMarker = 'bytes total conventional memory';
const verMem = [[nativeMarker, 'ver'], [dosMarker, 'mem']];
const memVer = [verMem[1], verMem[0]];
const cases = [
    ['root-cmd-exit', 0, []],
    ['root-command-exit', 0, []],
    ['root-cmd-ver-mem-exit', 0, verMem],
    ['root-cmd-mem-ver-exit', 0, memVer],
    ['root-command-ver-mem-exit', 1, verMem],
    ['root-command-mem-ver-exit', 1, memVer],
    ['outer-cmd-cmd-ver-mem-exit', 23, verMem, 'cmd.exe'],
    ['outer-cmd-cmd-mem-ver-exit', 23, memVer, 'cmd.exe'],
    ['outer-cmd-command-ver-mem-exit', 23, verMem, 'COMMAND.COM'],
    ['outer-cmd-command-mem-ver-exit', 23, memVer, 'COMMAND.COM']
];
const selected = SelectedCases ? SelectedCases.split(',') : cases.map(([name]) => name);
assert(selected.every(name => cases.some(([candidate]) => candidate === name)), 'Unrecognized root-carrier case');

await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
    const banner = verifiedGuestCommandBanner(path.join(binary, 'COMMAND.COM'));
    for (const [name, expected, steps, inner] of cases) {
        if (!selected.includes(name)) continue;
        const report = prefix + '-' + name + '.txt';
        assert(!fs.existsSync(report), 'Use a fresh report prefix');
        const env = Object.fromEntries(['SystemRoot', 'WINDIR', 'COMSPEC', 'PATHEXT']
            .filter(key => process.env[key]).map(key => [key, process.env[key]]));
        env.PATH = binary + ';' + path.join(process.env.SystemRoot, 'System32');
        let args;
        if (inner) {
            env.MVDM_OBSERVER_PRIVATE_DESKTOP = '1';
            env.MVDM_OBSERVER_OWN_JOB = '1';
            const [[firstMarker, firstCommand], [secondMarker, secondCommand]] = steps;
            args = [path.join(binary, 'run16.exe'), root, report, 'cmd.exe', '/d',
                '--observe-console-input-escaped', 'run16.exe ' + inner + '\\r',
                '--observe-console-input-next-marker', inner === 'COMMAND.COM' ? banner : nativeMarker,
                '--observe-console-input-next-escaped', firstCommand + '\\r',
                '--observe-console-input-next2-marker', firstMarker,
                '--observe-console-input-next2-escaped', secondCommand + '\\r',
                '--observe-console-input-next3-marker', secondMarker,
                '--observe-console-input-next3-escaped', 'exit\\r',
                '--observe-console-input-next4-marker', root,
                '--observe-console-input-next4-escaped', 'exit /b 23\\r',
                '--observation-timeout-ms', '35000'];
        } else {
            env.MVDM_DIRECT_PRIVATE_DESKTOP = '1';
            args = [root, report, name];
        }
        const result = await runOwned(inner ? observer : direct, args, { env, timeout: 60000,
            stdout: report + '.observer.stdout.txt', stderr: report + '.observer.stderr.txt' });
        assert.equal(result.exit, 0, 'Root-carrier observer failed: ' + name);
        const record = fs.readFileSync(report, 'utf8');
        const lines = record.split(/\r?\n/);
        if (inner) {
            const code = '0x' + expected.toString(16).padStart(8, '0');
            for (const line of ['result=exited', 'exit=' + code, 'scripted-console-input=delivered']) {
                assert(lines.includes(line), 'Missing witness for ' + name + ': ' + line);
            }
            const screen = fs.readFileSync(report + '.console.txt', 'utf8').toLowerCase();
            for (const [marker] of steps) assert(screen.includes(marker.toLowerCase()), 'Missing command output: ' + marker);
        } else {
            for (const line of ['exit=' + expected, 'detached-before-exit-wait=1', 'frontend-exited=1']) {
                assert(lines.includes(line), 'Missing independent Console witness for ' + name + ': ' + line);
            }
            assert.match(record, /initial-ready=1 submitted=1/);
            assert.match(record, /console-observed=1 observed=1/);
            for (const [index, [marker]] of steps.entries()) {
                assert(record.includes('step=' + index + ' output=' + marker), 'Missing independent Console output: ' + marker);
            }
        }
        console.log('PASS ' + name + ' carrier, output and exit');
    }
}, { freshPackageIdentity: true });
