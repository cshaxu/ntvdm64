import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { verifiedGuestCommandBanner } from '../support/guest-archive.mjs';
import { packageBinaryRoot, withRetirementBatch,
    isRuntimeSlot, runtimePackageUsers, saveRuntimeManifest, verifiedPackageManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { assertTypeaheadWitness } from '../support/typeahead-witness.mjs';
import { mergeConsoleTextSnapshots } from '../../tools/audit/Merge-ConsoleTextSnapshots.mjs';

const readText = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
const mem = 'bytes total conventional memory';
const dosVer = 'MS-DOS Version';
const nativeVer = 'Microsoft Windows [Version';
const resolutionFailure = 'is not recognized as an internal or external command';
const exitSevenBytes = Buffer.concat([Buffer.from('ba0c01b409cd21b8074ccd21', 'hex'), Buffer.from('S10_GUEST_SEVEN$')]);
const fixtures = {
    'STREAM.CMD': '@echo off\r\necho S10_STDOUT\r\necho S10_STDERR 1>&2\r\n' +
        'echo S10_EOF\r\nmore <nul\r\necho S10_AFTER_READ\r\nexit /b 37\r\n',
    'D7.CMD': '@echo off\r\necho S10_DIRECT_SEVEN\r\nexit /b 7\r\n',
};

function commandCases(root, banner) {
    const test = file => path.join(root, 'tests', file);
    const invokeNative = file => ['COMMAND.COM', '/c', 'cmd', '/c', test(file)];
    return [
        { name: 'empty', text: 'exit\r', code: 0, markers: [banner], count: 1 },
        { name: 'caps-negative', supplemental: true, text: 'ver\rexit\r', code: 'input-rejected' },
        { name: 'native-zero', text: 'ver\rexit\r', code: 0, markers: [nativeVer] },
        { name: 'missing', text: 'missing\rver\rexit\r', code: 0, markers: [resolutionFailure, nativeVer], expectedGuestError: true },
        { name: 'native-seven', args: invokeNative('D7.CMD'), code: 0, markers: ['S10_DIRECT_SEVEN'] },
        // Same command, bypassing COMMAND.COM. Only the direct route returns 7.
        // This noninteractive control never selects a Window input route.
        { name: 'direct-seven', args: ['cmd.exe', '/c', test('D7.CMD')], code: 7, markers: ['S10_DIRECT_SEVEN'] },
        { name: 'native-streams', args: invokeNative('STREAM.CMD'), code: 0,
            markers: ['S10_STDOUT', 'S10_STDERR', 'S10_EOF', 'S10_AFTER_READ'] },
        { name: 'mem', text: 'mem\rexit\r', code: 1, markers: [mem] },
        // Keep the cold missing-command path independent of DOS built-ins.
        { name: 'nested-empty', text: 'cd\recho %project%\rcommand\rexit\rexit\r', lineDelay: 1000,
            variables: { PROJECT: 'DOSWORK' }, exact: [root, 'DOSWORK'], code: 1, markers: [banner], count: 2 },
        // After both nested shells return, exercise two consecutive MEMs in the
        // root shell. The separate single-MEM case still covers a cold exit.
        { name: 'nested-mem', text: 'command\rcommand\rmem\rexit\rmem\rexit\rmem\rmem\rexit\r', lineDelay: 1000,
            code: 1, markers: [mem], count: 2, memLines: [3, 5, 7, 8] },
        { name: 'direct-mem', args: ['MEM.EXE'], code: 0, markers: [mem] },
        { name: 'command-c', args: ['COMMAND.COM', '/c', 'ver'], code: 0, markers: [dosVer] },
        { name: 'guest-seven', args: [test('G7.COM')], code: 7, markers: ['S10_GUEST_SEVEN'] },
        { name: 'command-c-mem', args: ['COMMAND.COM', '/c', 'MEM.EXE'], code: 0, markers: [mem] },
        { name: 'edit', edit: true, code: 1, markers: [mem] },
        { name: 'nested-mem-typeahead', supplemental: true, text: 'command\rcommand\rmem\rexit\rmem\rexit\rmem\rexit\r',
            lineDelay: 0, code: 1, markers: [mem], witnesses: ['mem', 'mem', 'mem'], witnessLines: [3, 5, 7] },
        { name: 'dos-native-typeahead', supplemental: true, text: 'cmd.exe /d\rrun16 mem\rexit\rmem\rexit\r',
            lineDelay: 0, code: 1, markers: [mem, nativeVer], witnesses: ['run16 mem', 'mem'], witnessLines: [2, 4],
            independentFrontend: true },
        { name: 'dos-native-returns', supplemental: true, independentFrontend: true, merge: true,
            text: 'cmd.exe /d\recho NATIVE-INTERACTIVE-OK\rexit\rmem\r' +
                'cmd\rrun16 command\rmem\rexit\recho window-native-return\rexit\rmem\r' +
                'cmd.exe /d\rrun16 mem\rexit\rmem\rexit\r',
            lineDelay: 1000, code: 1, markers: [mem, nativeVer], count: 5, memLines: [4, 7, 11, 13, 15],
            exact: ['NATIVE-INTERACTIVE-OK', 'window-native-return'] },
        { name: 'native-surviving-client', supplemental: true, args: [test('SURVIVE.EXE')], text: 'survivor\r',
            inputMarker: 'NATIVE-PARENT-EXIT-37', code: 37, markers: ['NATIVE-PARENT-EXIT-37', 'NATIVE-SURVIVOR-INPUT-OK'],
            independentFrontend: true, waitFrontend: true },
        { name: 'native-cmd-dos', supplemental: true, args: ['cmd.exe', '/d', '/c', 'run16', 'MEM.EXE'],
            code: 0, markers: [mem] },
        { name: 'native-root-frontend', supplemental: true, args: ['cmd.exe', '/d', '/c', 'run16', 'MEM.EXE'],
            code: 0, markers: [mem], independentFrontend: true },
        { name: 'direct-graphics-return', supplemental: true, args: [test('VTGRAPH.COM')], code: 0, markers: ['S23_GRAPHICS_VRAM_OK'] },
        { name: 'graphics-return', supplemental: true, text: test('VTGRAPH.COM') + '\rmem\rexit\r', lineDelay: 1000,
            code: 1, markers: ['S23_GRAPHICS_VRAM_OK', mem] },
        { name: 'native-cmd-dos-repeat', supplemental: true,
            args: ['cmd.exe', '/d', '/c', test('MEM2.CMD')],
            code: 0, markers: [mem], count: 2, independentFrontend: true },
        { name: 'frontend-chain-a', supplemental: true, independentFrontend: true, merge: true, nativeExits: [37, 23], timeout: 45000,
            text: 'cmd.exe /d\rrun16 command.com\rcmd.exe /d\recho S3-A-NATIVE-INNER\rexit /b 37\rmem\rexit\recho S3-A-PARENT-RETURN-%errorlevel%\rexit /b 23\rmem\rexit\r',
            lineDelay: 1000, code: 1, markers: [mem, nativeVer], count: 2,
            exact: ['S3-A-NATIVE-INNER', 'S3-A-PARENT-RETURN-1'] },
        { name: 'frontend-chain-b', supplemental: true, independentFrontend: true, merge: true, nativeExits: [37, 23], timeout: 45000,
            args: ['cmd.exe', '/d'],
            text: 'run16 command.com\rcmd.exe /d\rrun16 command.com\rmem\rexit\recho S3-B-INNER-RETURN-%errorlevel%\rexit /b 37\rmem\rexit\recho S3-B-ROOT-RETURN-%errorlevel%\rexit /b 23\r',
            lineDelay: 1000, code: 23, markers: [mem, nativeVer], count: 2,
            exact: ['S3-B-INNER-RETURN-1', 'S3-B-ROOT-RETURN-1'] },
        { name: 'worker-version-rejection', supplemental: true, args: ['MEM.EXE'], code: 1306, markers: [], legacyBrokerTrace: true },
    ];
}

const stripRows = text => text.replace(/^\[\d+\]\s?/gm, '').replace(/\s/g, '');
const markerKey = marker => marker.replace(/\s/g, '');
function checkConsole(caseData, report, window) {
    const actualPath = report + '.console.txt';
    let screen = readText(actualPath);
    if (caseData.text && !caseData.witnesses && (caseData.merge || (window && !caseData.memLines))) {
        const folder = path.dirname(report);
        const prefix = path.basename(report) + '.line-';
        const snapshots = fs.readdirSync(folder).filter(name => name.startsWith(prefix) && name.endsWith('.console.txt')).sort();
        assert(snapshots.length, 'Missing Window command snapshots: ' + caseData.name);
        screen = mergeConsoleTextSnapshots([...snapshots.map(name => readText(path.join(folder, name))), screen]);
        fs.writeFileSync(report + '.transcript.txt', screen, { flag: 'wx' });
    }
    if (caseData.witnesses) {
        const before = readText(report + '.pre-input-console.txt.console.txt');
        const count = [...caseData.text.matchAll(/\r/g)].length;
        const pages = Array.from({ length: count }, (_, index) => ({
            line: index + 1, text: readText(report + '.line-' + String(index + 1).padStart(2, '0') + '.console.txt'),
        }));
        pages.push({ line: count + 1, text: screen });
        writeJson(report + '.execution.json', assertTypeaheadWitness(before, pages, caseData.witnesses, caseData.witnessLines));
        screen += pages.map(page => page.text).join('\n');
    }
    for (const exact of caseData.exact ?? []) {
        assert(screen.split(/\r?\n/).some(line => line.replace(/^\[\d+\]\s*/, '').trimEnd().toLowerCase() === exact.toLowerCase()),
            'Missing executed Console line: ' + exact);
    }
    const plain = stripRows(screen);
    const failures = plain.match(/badcommandorfilename|isnotrecognizedasaninternalorexternalcommand/gi);
    assert.equal(failures?.length ?? 0, caseData.expectedGuestError ? 1 : 0, 'Command failures: ' + caseData.name);
    if (caseData.expectedGuestError) assert.match(plain, />missing'missing'isnotrecognizedasaninternalorexternalcommand.*>verMicrosoftWindows\[Version/i);
    for (const marker of caseData.markers) {
        assert(plain.toLowerCase().includes(markerKey(marker).toLowerCase()), 'Missing Console marker: ' + caseData.name + ' ' + marker);
    }
    for (const line of caseData.memLines ?? []) {
        const step = stripRows(readText(report + '.line-' + String(line).padStart(2, '0') + '.console.txt')).toLowerCase();
        const command = step.lastIndexOf('>' + markerKey(caseData.text.split('\r')[line - 1]));
        assert(command >= 0 && step.indexOf(markerKey(mem), command) >= 0, 'MEM output not attributed to its own command: ' + line);
    }
    if (caseData.count) assert.equal(plain.split(markerKey(caseData.markers[0])).length - 1, caseData.count, 'Unexpected marker count');
    if (caseData.name === 'nested-mem') {
        assert.match(plain, />mem[^>]*bytestotalconventionalmemory[^>]*>mem[^>]*bytestotalconventionalmemory/i,
            'Final MEMs must both complete without a shell transition');
    }
    if (caseData.name === 'native-streams') {
        for (const marker of caseData.markers) assert.equal(screen.split(marker).length, 2, 'Duplicate or missing native stream marker');
        assert(screen.indexOf('S10_EOF') < screen.indexOf('S10_AFTER_READ'), 'Missing return from redirected input');
    }
}

function checkResult(caseData, report, window, timeout, graphicsHandshake) {
    const record = readText(report);
    const fields = Object.fromEntries(record.split(/\r?\n/).flatMap(line => {
        const match = /^([a-z][a-z0-9-]*)=(.*)$/.exec(line);
        return match ? [[match[1], match[2]]] : [];
    }));
    const input = fields['scripted-console-input'] || 'unreported';
    assert(/^\d+$/.test(fields.pid), 'Missing test launcher identity: ' + report);
    if (caseData.code === 'input-rejected') {
        assert.equal(fields.result, 'input-rejected', 'Expected a live prompt with a rejected echo');
        assert.equal(fields.exit, '0x000004c7', 'Expected observer cancellation after rejection');
        assert(window && fields['timeout-ms'] === '20000' && input === 'failed' &&
            /^1 milestone-waits=1 /.test(fields['milestone-input']) &&
            fields['window-key-message-count'] === '6 window-enter-count=0' &&
            /^none error=0 /.test(fields['window-key-failure']) &&
            /^\[\d+\] [A-Za-z]:\\[^>\r\n]*>VER\s*$/m.test(readText(report + '.console.txt')),
            'Wrong Caps was accepted before Enter');
        return fields.result;
    }
    if (fields.result === 'timeout') {
        throw new Error('Observation timed out for ' + caseData.name + ' after ' + (fields['timeout-ms'] ?? timeout) +
            ' ms (scripted input: ' + input + '). Report: ' + report);
    }
    assert.equal(fields.result, 'exited', 'Expected actual launcher exit: ' + report);
    assert(/^0x[0-9a-f]{1,8}$/i.test(fields.exit), 'Missing or invalid launcher exit code: ' + report);
    const actual = Number(fields.exit);
    assert.equal(actual, caseData.code, 'Wrong exit: ' + caseData.name);
    if (caseData.text || caseData.edit) {
        assert.equal(input, 'delivered', 'Input was not delivered: ' + caseData.name);
        const keys = /^(\d+) window-enter-count=(\d+)$/.exec(fields['window-key-message-count']);
        assert(keys && (Number(keys[1]) > 0) === window, 'Wrong input route: ' + caseData.name);
        const enters = caseData.edit ? 3 : caseData.text.split('\r').length - 1;
        assert.equal(Number(keys[2]), window ? enters : 0, 'Window Enter count: ' + caseData.name);
        assert.match(fields['window-key-failure'], /^none error=0 /);
    }
    if (caseData.witnesses) assert.match(fields['milestone-input'], /^0 milestone-waits=0 /, 'Typeahead must use continuous input');
    if (graphicsHandshake) assert.equal(fields['graphics-handshake'], 'pass', 'Graphics Window/text handoff failed');
    if (caseData.nativeExits) {
        assert.equal(fields['cmd-receipts-complete'], '1', 'Incomplete native CMD receipt scan');
        const receipts = [...record.matchAll(/^cmd-exit pid=(\d+) code=([0-9a-f]{8})\r?$/gim)]
            .map(([, pid, code]) => ({ ProcessId: Number(pid), Ended: true, Code: parseInt(code, 16) }));
        writeJson(report + '.native-results.json', receipts);
        assert.deepEqual(receipts.map(row => row.Code).sort(), [...caseData.nativeExits].sort(), 'Native CMD completions');
        assert.equal(new Set(receipts.map(row => row.ProcessId)).size, receipts.length, 'Repeated CMD receipt');
    }
    if (caseData.legacyBrokerTrace) {
        const trace = readText(report + '.broker.log');
        assert(/phase=prepare/.test(trace) && [...trace.matchAll(/phase=empty-grace/g)].length >= 2,
            'Trace-enabled legacy broker did not return to empty after version rejection');
    }
    checkConsole(caseData, report, window);
    return actual;
}

function admittedProbe(file) {
    assert(file, 'Case requires a verified build-root fixture');
    const input = fs.realpathSync(file);
    const delta = path.relative(fs.realpathSync(path.join(repo, 'build')), input);
    assert(delta && !path.isAbsolute(delta) && !delta.split(path.sep).includes('..'), 'Fixture must stay below build');
    return input;
}

function guestProbe(file) {
    const input = admittedProbe(file);
    const image = fs.readFileSync(input);
    assert(image.equals(exitSevenBytes), 'Guest fixture does not contain the expected exit-seven witness');
    return image;
}

async function runCaseObserver(observer, args, options, root, binary, report, caseData, instrumented) {
    if (!caseData.independentFrontend || instrumented) return runOwned(observer, args, options);
    // One sampler per observer lifetime. Keep the full image check and
    // collect all matching PIDs, including replacements between commands.
    const capture = {};
    let sample;
    let result;
    try {
        result = await runOwned(observer, args, { ...options, onSpawn(pid) {
            sample = runOwned(observer, ['--watch-frontends', root, String(pid)],
                { capture, timeout: options.timeout + 1000 }).catch(error => ({ error }));
        } });
    } finally {
        const receipt = await sample;
        if (receipt?.error) throw receipt.error;
        if (receipt) assert.equal(receipt.exit, 0, 'Frontend sampler failed');
    }
    const parentImage = path.join(binary, 'ntcon.exe').toLowerCase();
    const frontends = new Set();
    for (const line of capture.stdout.trim().split(/\r?\n/)) {
        const [pid, image] = line.split('\t');
        if (image?.toLowerCase() === parentImage) frontends.add(Number(pid));
    }
    const found = [...frontends];
    writeJson(report + '.frontend-pids.json', found);
    const launcher = Number(/^pid=(\d+)\r?$/m.exec(readText(report))?.[1]);
    assert(found.length === 1 && found[0] !== launcher, 'Expected one observed independent frontend');
    if (caseData.waitFrontend) {
        const deadline = Date.now() + 10000;
        while (runtimePackageUsers(observer, root).split(/\r?\n/).some(line => line.startsWith(found[0] + '\t'))) {
            assert(Date.now() < deadline, 'Frontend did not retire after the surviving client completed');
            await delay(100);
        }
    }
    return result;
}

export async function verifyCommandExitStatus({ WindowRecovery, Observer, PackageRoot, ProcessPackageRoot, LogRoot, LogPrefix,
    Cases, GuestFixturePath, VideoGuestFixturePath, NativeSurvivorFixture, FrontendObserver, ManifestPath, ObservationTimeoutMs = '20000', XpGuestMedia = '0', env = process.env }) {
    assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid report prefix');
    const timeout = Number(ObservationTimeoutMs);
    assert(Number.isInteger(timeout) && timeout >= 1000 && timeout <= 60000, 'Invalid observation timeout');
    assert(['0', '1'].includes(XpGuestMedia), 'XpGuestMedia requires 0 or 1');
    const observer = fs.realpathSync(Observer);
    const launch = fs.realpathSync(PackageRoot);
    const source = fs.realpathSync(ProcessPackageRoot ?? launch);
    const binary = packageBinaryRoot(source);
    const launched = packageBinaryRoot(launch);
    for (const name of ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe']) {
        const file = path.join(binary, name);
        if (name !== 'ntvwm.exe' || fs.existsSync(file)) {
            if (binary === launched) fs.accessSync(file, fs.constants.R_OK);
            else assert(fs.readFileSync(file).equals(fs.readFileSync(path.join(launched, name))), 'Process package differs: ' + name);
        }
    }
    const prefix = buildOwnedPath(path.join(LogRoot, LogPrefix));
    const selection = Cases?.split(',');
    const window = Boolean(env.MVDM_OBSERVER_WINDOW_INPUT);
    const ownedConsole = window && env.MVDM_OBSERVER_PRIVATE_DESKTOP !== '1';
    if (ownedConsole) {
        assert(env.MVDM_OBSERVER_CAF_OWNED_CONSOLE === '1' &&
            env.MVDM_OBSERVER_CAF_OUTER_COMMAND === '"' + path.join(binary, 'run16.exe') + '"',
        'Window input requires the exact launcher of an explicitly owned Console');
    }
    const banner = verifiedGuestCommandBanner(path.join(binary, 'COMMAND.COM'), XpGuestMedia === '1');
    const known = commandCases(source, banner).map(entry => entry.name);
    assert(!selection || (new Set(selection).size === selection.length && selection.every(name => known.includes(name))),
        'Unknown or duplicate ordinary command case');
    const hasGuest = selection ? selection.includes('guest-seven') : !window;
    const program = hasGuest ? guestProbe(GuestFixturePath) : null;
    const graphics = selection?.some(name => ['graphics-return', 'direct-graphics-return'].includes(name));
    const graphicsHandshake = env.MVDM_OBSERVER_GRAPHICS_RETURN === '1';
    const extra = {};
    if (graphics) {
        const input = admittedProbe(VideoGuestFixturePath);
        const manifest = JSON.parse(readText(path.join(path.dirname(input), 'manifest.json')));
        assert(manifest.route === 'graphics-vram' && hashFile(input) === manifest.sha256.toUpperCase(), 'Invalid graphics fixture');
        assert(!graphicsHandshake || (manifest.windowHandshake && selection.length === 1 && selection[0] === 'direct-graphics-return'),
            'Graphics Window handshake requires the held direct-graphics fixture');
        extra['VTGRAPH.COM'] = fs.readFileSync(input);
    }
    if (selection?.includes('native-surviving-client')) {
        extra['SURVIVE.EXE'] = fs.readFileSync(admittedProbe(NativeSurvivorFixture));
    }
    if (FrontendObserver) {
        assert.equal(hashFile(admittedProbe(FrontendObserver)), hashFile(path.join(binary, 'ntcon.exe')),
            'Diagnostic frontend identity differs from the supplied package');
    }
    const rows = [];
    async function verify(root, stageBinary, retire) {
        const tests = path.join(root, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        assert.equal(fs.realpathSync(tests).toLowerCase(), tests.toLowerCase(), 'Test directory is linked');
        const generated = [];
        const inputs = { ...fixtures, 'MEM2.CMD': '@run16 MEM.EXE\r\n@run16 MEM.EXE\r\n', ...extra, ...(program ? { 'G7.COM': program } : {}) };
        // Without injected input the observer never switches to Window.
        const selected = commandCases(root, banner).filter(item => selection ? selection.includes(item.name) :
            item.name === 'caps-negative' ? window && WindowRecovery === '1' :
            !item.supplemental && (!window || item.text || item.edit));
        try {
            for (const [file, bytes] of Object.entries(inputs)) {
                const destination = path.join(tests, file);
                if (!selected.some(item => item.args?.includes(destination) || item.text?.includes(destination))) continue;
                fs.writeFileSync(destination, bytes, { flag: 'wx' });
                generated.push(destination);
            }
            for (const caseData of selected) {
                const report = prefix + '-' + caseData.name + '.txt';
                assert(!fs.existsSync(report), 'Use a fresh observation report');
                const args = [path.join(stageBinary, 'run16.exe'), root, report, ...(caseData.args ?? ['COMMAND.COM'])];
                if (caseData.text) {
                    args.push('--observe-console-input-text', caseData.text);
                    if (caseData.inputMarker) args.push('--observe-console-input-marker', caseData.inputMarker);
                    if (caseData.lineDelay !== undefined) args.push('--observe-console-line-delay-ms', String(caseData.lineDelay));
                }
                const document = caseData.edit && !window && path.join(root, 'notes.txt');
                if (document) assert(!fs.existsSync(document), 'EDIT requires a new document');
                if (caseData.edit) args.push('--observe-console-edit-return');
                const budget = Math.max(caseData.timeout ?? 0, timeout);
                args.push('--observation-timeout-ms', String(budget));
                const childEnv = { ...env, ...caseData.variables, PATH: stageBinary + ';' + path.join(process.env.SystemRoot, 'System32'),
                    MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
                if (caseData.name === 'caps-negative') childEnv.MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC = '1';
                else delete childEnv.MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC;
                if (caseData.legacyBrokerTrace) childEnv.MVDM_BASESRV_TRACE_PATH = report + '.broker.log';
                if (process.env.NTVDM_TRACE_ENTRY === 'images') childEnv.MVDM_OBSERVER_PERFORMANCE = '1';
                if (!window && !graphics) delete childEnv.MVDM_OBSERVER_PRIVATE_DESKTOP;
                if (caseData.waitFrontend) delete childEnv.MVDM_OBSERVER_MILESTONE_INPUT;
                delete childEnv.MVDM_TEST_FRAME_REPORT;
                if (FrontendObserver && caseData.independentFrontend) childEnv.MVDM_TEST_FRAME_REPORT = report + '.frontend.log';
                if (caseData.nativeExits) childEnv.MVDM_OBSERVER_CAPTURE_CMD_EXITS = '1';
                const started = Date.now();
                let observed;
                try {
                    const result = await runCaseObserver(observer, args, { cwd: root, env: childEnv, timeout: Math.max(55000, budget + 15000),
                        stdout: report + '.observer-out.txt', stderr: report + '.observer-err.txt' },
                    root, stageBinary, report, caseData, Boolean(FrontendObserver));
                    assert.equal(result.exit, 0, 'Observer failed: ' + caseData.name);
                    if (FrontendObserver && caseData.independentFrontend) {
                        const identities = [...readText(report + '.frontend.log').matchAll(/^RECEIVER pid=(\d+)\r?$/gm)];
                        const owner = /^pid=(\d+)\r?$/m.exec(readText(report));
                        assert(identities.length === 1 && owner && identities[0][1] !== owner[1], 'Expected one independent diagnostic frontend');
                    }
                    observed = { Case: caseData.name, Expected: caseData.code, Actual: checkResult(caseData, report, window, budget, graphicsHandshake),
                        Report: report, BodyMs: Date.now() - started, CleanupMs: 0 };
                    if (document) assert.equal(fs.readFileSync(document, 'ascii'), 'notes\r\n', 'EDIT saved document');
                    rows.push(observed);
                    console.log('PASS ' + caseData.name + ': ' + observed.Actual);
                } finally {
                    const cleanup = Date.now();
                    await retire();
                    if (document) fs.rmSync(document, { force: true });
                    if (observed) observed.CleanupMs = Date.now() - cleanup;
                }
            }
        } finally {
            for (const file of generated) fs.unlinkSync(file);
        }
    }
    try {
        if (isRuntimeSlot(source)) {
            const owner = path.join(source, '.ntvdm64-test-stage.json');
            assert(fs.lstatSync(owner).isFile(), 'Require an owned physical runtime');
            if (ManifestPath) saveRuntimeManifest(source, ManifestPath);
            else verifiedPackageManifest(source);
            await withRetirementBatch({ root: source, source: JSON.parse(readText(owner)).source }, observer,
                retire => verify(source, binary, retire));
        } else {
            assert(!ownedConsole, 'Owned Console input requires its already staged runtime');
            await withPhysicalRuntimeStage(source, observer, verify, { retireOwnedUsers: true, serialRetirement: true });
        }
    } finally {
        writeJson(prefix + '-summary.json', rows);
    }
    return rows;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const options = fixtureOptions(['Observer', 'PackageRoot', 'LogRoot', 'LogPrefix'],
        ['WindowRecovery', 'ProcessPackageRoot', 'Cases', 'GuestFixturePath', 'VideoGuestFixturePath', 'NativeSurvivorFixture', 'FrontendObserver',
            'ObservationTimeoutMs', 'XpGuestMedia']);
    await verifyCommandExitStatus(options);
}
