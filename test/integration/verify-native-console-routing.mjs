import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, retirePhysicalRuntimeUsers, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, OutputRoot, Case, Probe, GuiProbe, IdentityProbe, SelectedCases } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case'], ['Probe', 'GuiProbe', 'IdentityProbe', 'SelectedCases']);
assert(['host-root', 'redirection', 'root-console'].includes(Case), 'Select host-root, redirection or root-console');
assert(Case !== 'host-root' || Probe, 'Host-root requires the native witness executable');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
const probe = Probe && fs.realpathSync(Probe);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const selected = SelectedCases?.split(',');
assert(Case !== 'redirection' || !selected, 'Case selection is only supported for root-console');
const wants = name => !selected || selected.includes(name);
const fixtures = [];
function fixture(value, kind) {
    assert(value, 'Missing ' + kind + ' probe');
    const image = fs.realpathSync(value);
    fixtures.push(image);
    return path.basename(image);
}
const guiName = Case === 'root-console' && (wants('gui-boundary') || wants('gui-segments')) && fixture(GuiProbe, 'GUI');
const identityName = Case === 'root-console' && wants('gui-segments') && fixture(IdentityProbe, 'frontend identity');
const results = [];
await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const system32 = path.join(process.env.SystemRoot, 'System32');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$|NtvdmSystemRoot$|HOST_ROOT_REPORT$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + system32, ...ownedDesktop });
    const run16 = path.join(bin, 'run16.exe');
    if (Case === 'host-root') {
        await verifyHostRoot({ root, bin, run16, env });
    } else if (Case === 'root-console') {
        delete env.MVDM_OBSERVER_OWN_JOB; // Check natural retirement before cleanup.
        await verifyRootConsole({ root, bin, run16, env });
    } else {
        await verifyRedirection({ run16, system32, env });
    }
}, { retireOwnedUsers: true, testFiles: fixtures, testBesideBinary: fixtures.length > 0 });
writeJson(path.join(out, 'result.json'), results);

async function observe(name, image, cwd, args, env, timeout, exit) {
    const report = path.join(out, name + '.txt');
    const result = await runOwned(observer, [image, cwd, report, ...args], {
        cwd, env, timeout, stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr')
    });
    const fields = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && fields.includes('result=exited') &&
        fields.includes('exit=0x' + exit.toString(16).padStart(8, '0')), 'Wrong exit evidence: ' + name);
    return { report, fields, screen: fs.readFileSync(report + '.console.txt', 'utf8') };
}

async function verifyHostRoot({ root, bin, run16, env }) {
    const cwd = path.join(root, 'tests');
    fs.mkdirSync(cwd, { recursive: true });
    const guestProbe = path.join(cwd, 'HROOT.EXE');
    fs.copyFileSync(probe, guestProbe, fs.constants.COPYFILE_EXCL);
    writeJson(path.join(out, 'inputs.json'), [probe, observer].map(file => ({ file, sha256: hashFile(file) })));
    const command = path.join(bin, 'COMMAND.COM');
    for (const [name, args] of [
        ['direct', [guestProbe]],
        ['dos-native', [command, '/c', 'HROOT.EXE']],
        ['nested-dos-native', [command, '/c', 'COMMAND.COM', '/c', 'HROOT.EXE']]
    ]) {
        if (!wants(name)) continue;
        const host = path.join(out, name + '.host.txt');
        const { screen } = await observe(name, run16, cwd, [...args, '--observation-timeout-ms', '20000'],
            { ...env, MVDM_OBSERVER_SHORT_HISTORY: '1', HOST_ROOT_REPORT: host, NtvdmSystemRoot: 'C:\\wrong-root' }, 30000, 0);
        const rootPath = process.env.SystemRoot;
        const witness = fs.readFileSync(host, 'utf16le').split(/\r?\n/).map(line => line.toLowerCase());
        for (const [key, value] of [['SYSTEMROOT', rootPath], ['Windows', rootPath], ['System', path.join(rootPath, 'System32')]]) {
            assert(witness.includes((key + '=' + value).toLowerCase()), 'Native host root changed: ' + name + ' ' + key);
        }
        assert(screen.includes('NATIVE-HOST-ROOT-PASS'), 'Missing actual native output: ' + name);
        results.push({ name, exit: 0, rootPreserved: true });
        console.log('PASS native host root: ' + name);
    }
}

async function verifyRedirection({ run16, system32, env }) {
    const file = path.join(out, 'redirect.txt');
    const pipe = path.join(out, 'pipe.txt');
    const ver = path.join(out, 'ver.txt');
    // CMD starts outside RUN16. Use the staged PATH after the absolute launch
    // and type relative filenames from the isolated evidence directory.
    // Keep the echoed command on one row so the observer can acknowledge it.
    Object.assign(env, { PROMPT: '$N:$G', R16: run16, MVDM_OBSERVER_MILESTONE_INPUT: '1' });
    const launcher = 'run16 --id=' + process.pid;
    const commands = [
        '"%R16%" --id=' + process.pid + ' cmd /d /c echo REDIRECT-ONE > "redirect.txt"',
        launcher + ' cmd /d /c echo APPEND-TWO >> "redirect.txt"',
        launcher + ' cmd /d /c echo PIPE-THREE | findstr PIPE-THREE > "pipe.txt"',
        launcher + ' cmd /c ver > "ver.txt"',
        'exit /b 23'
    ];
    const text = commands.join('\r') + '\r';
    await observe('redirection', path.join(system32, 'cmd.exe'), out,
        ['/d', '/k', '--observe-console-input-text', text, '--observe-console-line-delay-ms', '1800', '--observation-timeout-ms', '35000'],
        env, 45000 + 100 * text.length + 1800 * commands.length, 23);
    assert.match(fs.readFileSync(file, 'utf8'), /REDIRECT-ONE\s+APPEND-TWO/);
    assert.equal(fs.readFileSync(pipe, 'utf8').trim(), 'PIPE-THREE');
    assert.match(fs.readFileSync(ver, 'utf8'), /Microsoft Windows \[Version/);
    results.push({ name: 'redirection', exit: 23, witnesses: ['redirect', 'append', 'pipeline', 'ver'] });
    console.log('PASS native Console redirection, append, pipeline and cmd /c ver');
}

async function verifyRootConsole({ root, bin, run16, env }) {
    const stage = inspectPhysicalRuntimeStage(root);
    const batch = name => path.join(repo, 'test/integration/native-console', name + '.cmd');
    const gui = guiName && path.join(bin, guiName);
    const identity = identityName && path.join(bin, identityName);
    const cases = [
        { name: 'output', args: ['cmd.exe', '/d', '/c', 'echo ROOT-NATIVE-VISIBLE & exit /b 37'], exit: 37, marker: 'ROOT-NATIVE-VISIBLE' },
        { name: 'input', args: ['cmd.exe', '/d'], input: 'echo ROOT-INPUT-OK\rexit /b 23\r', exit: 23, marker: 'ROOT-INPUT-OK' },
        { name: 'shell', args: ['echo', 'ROOT-SHELL-VISIBLE'], exit: 0, marker: 'ROOT-SHELL-VISIBLE' },
        { name: 'native-nested', args: ['cmd.exe', '/d', '/c', batch('native-console-nested'), run16], exit: 23, marker: 'INNER-NATIVE-RETURNED' },
        { name: 'native-interactive', args: ['cmd.exe', '/d'],
            input: '"' + run16 + '" cmd.exe /d\recho INNER-INTERACTIVE-OK\rexit /b 37\recho OUTER-INTERACTIVE-RETURN-%errorlevel%\rexit /b 23\r',
            exit: 23, marker: 'OUTER-INTERACTIVE-RETURN-37' },
        { name: 'history', args: ['cmd.exe', '/d', '/c', 'echo ROOT-HISTORY-OK & exit /b 19'], exit: 19, marker: 'ROOT-HISTORY-OK' },
        { name: 'gui-boundary', args: ['cmd.exe', '/d', '/c', batch('frontend-gui-boundary'), run16, gui, path.join(out, 'gui-output.txt')],
            exit: 37, marker: 'GUI-NO-FRONTEND-CAPABILITY' },
        { name: 'gui-segments', args: ['cmd.exe', '/d', '/c', batch('frontend-segments'), run16, gui, identity,
            path.join(out, 'gui-segments-output.txt'), String(process.pid)],
            exit: 37, marker: 'GUI-NO-FRONTEND-CAPABILITY' }
    ];
    assert(!selected || selected.every(name => cases.some(test => test.name === name)), 'Unknown root Console case');
    for (const test of cases.filter(test => wants(test.name))) {
        const { name, args, input, exit, marker } = test;
        const observerArgs = ['--observation-timeout-ms', '20000'];
        if (input) {
            env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
            observerArgs.push('--observe-console-input-text', input, '--observe-console-line-delay-ms', '1500');
        } else delete env.MVDM_OBSERVER_MILESTONE_INPUT;
        const caseEnv = name === 'history' ? { ...env, MVDM_OBSERVER_SHORT_HISTORY: '1' } : env;
        const { screen, fields } = await observe(name, run16, root, [...observerArgs, ...args], caseEnv, 30000 + 100 * (input?.length ?? 0), exit);
        assert(screen.includes(marker), 'Missing visible marker: ' + name);
        if (input) {
            assert(fields.some(line => line.startsWith('scripted-console-input=delivered')) &&
                screen.split(/\r?\n/).some(line => /^\[\d+\] /.test(line) && line.endsWith('] ' + marker)),
                'Missing executed input witness: ' + name);
        }
        if (name === 'history') {
            assert(screen.startsWith('# buffer=80,300') && screen.includes('prior shell output'), 'Console history or geometry lost');
        }
        if (name === 'gui-boundary') assert(screen.includes('GUI-RETURN-37'), 'Missing GUI direct-target result');
        let owners;
        if (name === 'gui-segments') {
            assert.equal(screen.split(marker).length - 1, 3, 'Expected three GUI boundaries');
            owners = Object.fromEntries(['BEFORE', 'INNER', 'AFTER'].map(label => {
                const matches = Array.from(screen.matchAll(new RegExp('FRONTEND-' + label + '=(\\d+)', 'g')));
                assert.equal(matches.length, 1, 'Missing or duplicate frontend identity: ' + label);
                return [label, Number(matches[0][1])];
            }));
            assert(owners.BEFORE && owners.INNER && owners.BEFORE === owners.AFTER && owners.BEFORE !== owners.INNER,
                'GUI-separated character sessions shared or lost frontend identity');
        }
        assert(!/not recognized as an internal|Bad command or filename/i.test(screen), 'Command failed despite exit status');
        const deadline = Date.now() + 10000;
        let active;
        do {
            active = runtimePackageUsers(observer, root).split(/\r?\n/).filter(line => /\\(?:ntcon|ntvwm)\.exe$/i.test(line));
            if (!active.length) break;
            await delay(100);
        } while (Date.now() < deadline);
        assert.equal(active.length, 0, 'Native frontends did not retire: ' + active.join(', '));
        // The broker can outlive a case. End this package's broker before the next private desktop.
        retirePhysicalRuntimeUsers(stage, observer);
        results.push({ name, exit, marker, frontendRetired: true, owners });
        console.log('PASS native root Console: ' + name);
    }
}
