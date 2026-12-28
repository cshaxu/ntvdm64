import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, runOwned } from '../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, ReportPath, Case: selection, Rounds = '12' } =
    fixtureOptions(['Observer', 'PackageRoot', 'ReportPath', 'Case'], ['Rounds']);
assert(['cooked-return', 'rapid-relaunch'].includes(selection), 'Unknown frontend relaunch case');
const rounds = Number(Rounds);
assert(Number.isInteger(rounds) && rounds >= 2 && rounds <= 100, 'Expected 2-100 rounds');
const observer = fs.realpathSync(Observer);
const root = fs.realpathSync(PackageRoot);
const binary = packageBinaryRoot(root);
const report = buildOwnedPath(ReportPath);
assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
await verify(selection, report);
if (selection === 'rapid-relaunch') await verify('interactive-relaunch', report + '.interactive.txt');

async function verify(Case, report) {
    assert(!fs.existsSync(report), 'Require a fresh build-root report');

    const launcher = '"' + path.join(binary, 'run16.exe') + '" --id=' + process.pid;
    const interactive = Case === 'interactive-relaunch';
    const cooked = Case === 'cooked-return';
    const env = { ...process.env };
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    const shell = path.join(process.env.WINDIR, 'System32/cmd.exe');
    const args = [shell, interactive ? root : binary, report, '/d'];
    const read = suffix => fs.readFileSync(report + suffix, 'utf8');
    if (cooked) {
        env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        env.PATH = binary + ';' + path.join(process.env.SystemRoot, 'System32');
        // CMD still launches the quoted absolute image and the same instance.
        // The number of typed keys no longer depends on the staging path.
        env.R16 = launcher;
        const input = ['%R16% command', 'mem', 'exit', '%R16% cmd /c ver', '%R16% command',
            'mem', 'exit', 'exit /b 19', ''].join('\r');
        args.push('/k', '--observe-console-input-text', input, '--observe-console-line-delay-ms', '1',
            '--observation-timeout-ms', '40000');
    } else {
        const batch = report.slice(0, report.length - path.extname(report).length) + '.cmd';
        const lines = ['@echo off'];
        for (let round = 1; round <= rounds; ++round) {
            if (interactive) {
                lines.push(launcher + ' cmd /d /k echo S10-INTERACTIVE-' + round + '-READY',
                    'if errorlevel 1 (echo S10-INTERACTIVE-FAILURE-' + round + '-code-%errorlevel% & exit /b 81)');
            } else {
                lines.push(launcher + ' cmd /d /c echo S10-NATIVE-' + round, 'if errorlevel 1 exit /b 81',
                    launcher + ' command /c mem', 'if errorlevel 1 exit /b 82');
            }
        }
        lines.push(launcher + ' cmd /d /c echo ' + (interactive ? 'S10-INTERACTIVE' : 'S10-NATIVE') + '-FINAL',
            'if errorlevel 1 exit /b ' + (interactive ? '82' : '83'),
            'echo ' + (interactive ? 'S10-INTERACTIVE' : 'S10-RAPID') + '-COMPLETE', 'exit /b 19', '');
        fs.writeFileSync(batch, lines.join('\r\n'), { flag: 'wx', encoding: 'ascii' });
        args.push('/c', batch);
        if (interactive) {
            env.MVDM_OBSERVER_ROUND_PREFIX = 'S10-INTERACTIVE-';
            env.NTVWM_GEOMETRY_ERROR_LOG = report + '.ntvwm-error.txt';
            args.push('--observe-console-input-text', 'exit\r'.repeat(rounds), '--observe-console-line-delay-ms', '0');
        }
        args.push('--observation-timeout-ms', '60000');
    }
    const result = await runOwned(observer, args, { stdout: report + '.observer.stdout.txt',
        stderr: report + '.observer.stderr.txt', env, timeout: cooked ? 55000 : 75000 });
    assert.equal(result.exit, 0, 'Observer failed: ' + Case);
    const observation = read('').split(/\r?\n/);
    assert(observation.includes('result=exited') && observation.includes('exit=0x00000013'), 'Outer CMD did not exit with 19');
    if (cooked) {
        assert.match(read(''), /^milestone-input=1 milestone-waits=[1-9]/m);
        for (const line of ['02', '04', '06']) {
            const ver = line === '04';
            const parts = read('.line-' + line + '.console.txt').split(ver ? ' cmd /c ver' : '>mem');
            assert(parts.length > 1, 'Missing command echo at line ' + line);
            assert.match(parts.at(-1), ver ? /Microsoft Windows/i : /bytes total conventional memory/i);
        }
        assert.match(read('.line-03.console.txt'), /bytes total conventional memory/i);
        assert.match(read('.line-05.console.txt'), /Microsoft Windows/i);
        assert.match(read('.line-07.console.txt'), /bytes total conventional memory/i);
    } else {
        const screen = read('.console.txt');
        if (interactive) {
            assert(observation.some(row => row.includes('milestone-waits=' + rounds + ' ')));
            assert(observation.includes('scripted-console-input=delivered'));
            assert.match(screen, /S10-INTERACTIVE-FINAL/);
            assert.match(screen, /S10-INTERACTIVE-COMPLETE/);
        } else {
            assert.match(screen, /S10-NATIVE-FINAL/);
            assert.match(screen, /bytes total conventional memory/i);
            assert.match(screen, /S10-RAPID-COMPLETE/);
        }
    }
    console.log('PASS ' + Case + ' outer CMD exit 19 and expected console evidence');
}
